#include <vgui_controls/TestScriptController.h>
#include "vgui_controls/Controls.h"
#include "vgui/IInput.h"
#include "vgui/IPanel.h"
#include "vgui/ISurface.h"
#include "vgui/ISystem.h"
#include "vgui/IVGui.h"
#include "vgui/KeyValues.h"
#include "FileSystem.h"
#include "filesystem_helpers.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

using namespace vgui2;

TestScriptController::TestScriptController() : Panel( NULL, "TestScriptController" ),
	m_TargetSymbols( 0, 256, true )
{
	SetVisible( false );
	ClearScriptCommandBuffer();
	ivgui()->AddTickSignal( GetVPanel(), 50 );
	m_szUniqueTestString[0] = 0;
	m_bParsingErrorOccured = false;
	m_flTimeBetweenRunningEachScriptLine = 0.1f;
	m_ScriptFunctions.EnsureCapacity( 256 );
}

TestScriptController::~TestScriptController()
{
}

void TestScriptController::OnTick()
{
	if ( m_flNextScriptCommandExecTime != 0.0f && m_flNextScriptCommandExecTime <= system()->GetFrameTime() )
	{
		AbortOnAnyErrorLogsPresent();
		ExecuteNextScriptCommand();
	}
}

void TestScriptController::ExecuteNextScriptCommand()
{
	if ( !m_CurrentScriptCommandIndex.Count() )
		return;
	ScriptProgramCounter_t &pc = m_CurrentScriptCommandIndex[m_CurrentScriptCommandIndex.Count() - 1];
	ScriptFunction_t &function = m_ScriptFunctions[pc.currentScriptFunctionIndex];
	if ( !function.scriptCommands.IsValidIndex( ++pc.currentScriptCommandIndex ) )
	{
		if ( !pc.currentScriptFunctionIndex )
		{
			ivgui()->DPrintf( "TestScriptController : script completed successfully\n" );
			m_flNextScriptCommandExecTime = 0.0f;
			pc.currentScriptCommandIndex = 0;
			return;
		}
		m_CurrentScriptCommandIndex.Remove( m_CurrentScriptCommandIndex.Count() - 1 );
		m_flNextScriptCommandExecTime = system()->GetFrameTime();
		return;
	}
	ScriptCommand_t &command = function.scriptCommands[pc.currentScriptCommandIndex];
	const char *targetName = m_TargetSymbols.String( command.target );
	VPANEL target = FindMessageTarget( targetName );
	bool bRunNextLineImmediately = false;
	bool bOutputTrace = true;
	if ( command.cmd == SCRIPTCOMMAND_EXEC )
	{
		int functionIndex = -1;
		for ( int i = 0; i < m_ScriptFunctions.Count(); i++ )
		{
			if ( m_ScriptFunctions[i].name == command.target )
			{
				functionIndex = i;
				break;
			}
		}
		if ( !m_ScriptFunctions.IsValidIndex( functionIndex ) )
			OnPanelNotFoundError( m_TargetSymbols.String( command.target ) );
		int pcindex = m_CurrentScriptCommandIndex.AddToTail();
		m_CurrentScriptCommandIndex[pcindex].currentScriptFunctionIndex = functionIndex;
		m_CurrentScriptCommandIndex[pcindex].currentScriptCommandIndex = -1;
		bRunNextLineImmediately = true;
	}
	else if ( command.cmd == SCRIPTCOMMAND_MESSAGE )
	{
		if ( target )
			PostMessage( target, command.msg->MakeCopy(), 0.0f );
		else
			OnPanelNotFoundError( m_TargetSymbols.String( command.target ) );
	}
	else if ( command.cmd == SCRIPTCOMMAND_WAITUNTILVISIBLE )
	{
		if ( !target || !ipanel()->IsVisible( target ) )
		{
			pc.currentScriptCommandIndex--;
			bOutputTrace = false;
		}
	}
	else if ( command.cmd == SCRIPTCOMMAND_WAITUNTILENABLED )
	{
		if ( !target )
			OnPanelNotFoundError( m_TargetSymbols.String( command.target ) );
		else if ( !ipanel()->IsEnabled( target ) )
		{
			pc.currentScriptCommandIndex--;
			bOutputTrace = false;
		}
	}
	else if ( command.cmd == SCRIPTCOMMAND_REGISTRYSET )
	{
		if ( !strcasecmp( command.msg->GetName(), "Set" ) )
			system()->SetRegistryString( command.msg->GetString( "key", "" ), command.msg->GetString( "value", "" ) );
		else if ( !strcasecmp( command.msg->GetName(), "Delete" ) )
			system()->DeleteRegistryKey( command.msg->GetString( "key", "" ) );
		m_flNextScriptCommandExecTime = system()->GetFrameTime();
		return;
	}
	m_flNextScriptCommandExecTime = system()->GetFrameTime();
	if ( !bRunNextLineImmediately )
		m_flNextScriptCommandExecTime += m_flTimeBetweenRunningEachScriptLine;
}

VPANEL TestScriptController::FindMessageTarget( const char *targetName )
{
	VPANEL context = input()->GetFocus();
	if ( !context )
		context = surface()->GetEmbeddedPanel();
	while ( context )
	{
		VPANEL target = FindMessageTargetInSubPanel( context, targetName );
		if ( target )
			return target;
		context = ipanel()->GetParent( context );
	}
	return !strcasecmp( "TestScriptController", targetName ) ? GetVPanel() : 0;
}

VPANEL TestScriptController::FindMessageTargetInSubPanel( VPANEL parent, const char *targetName )
{
	if ( !parent )
		return 0;
	char searchName[256];
	strcpy( searchName, targetName );
	char *separator = strchr( searchName, '.' );
	const char *remainder = NULL;
	if ( separator )
	{
		*separator = 0;
		remainder = strchr( targetName, '.' ) + 1;
	}
	if ( !strcasecmp( ipanel()->GetName( parent ), searchName ) )
		return remainder ? FindMessageTargetInSubPanel( parent, remainder ) : parent;
	for ( int i = 0; i < ipanel()->GetChildCount( parent ); i++ )
	{
		VPANEL child = ipanel()->GetChild( parent, i );
		if ( !strcasecmp( ipanel()->GetName( child ), searchName ) )
			return remainder ? FindMessageTargetInSubPanel( child, remainder ) : child;
	}
	return 0;
}

void TestScriptController::OnPanelNotFoundError( const char *targetName )
{
	char contextPanel[512];
	CalculateFullNameForPanel( input()->GetFocus(), contextPanel, sizeof( contextPanel ) );
	ivgui()->DPrintf( "TestScriptController: couldn't find target '%s' in context '%s'\n", targetName, contextPanel );
	ivgui()->DPrintf( "TestScriptController: couldn't find target '%s'\n", targetName );
	ivgui()->DPrintf( "Panels with matching names: \n" );
	if ( PrintMatchingPanels( surface()->GetEmbeddedPanel(), targetName ) <= 0 )
		ivgui()->DPrintf( "\t< no matching names >\n" );
}

int TestScriptController::PrintMatchingPanels( VPANEL startPanel, const char *targetName )
{
	int matches = 0;
	for ( int i = 0; i < ipanel()->GetChildCount( startPanel ); i++ )
	{
		VPANEL child = ipanel()->GetChild( startPanel, i );
		matches += PrintMatchingPanels( child, targetName );
		VPANEL target = FindMessageTargetInSubPanel( child, targetName );
		if ( target )
		{
			matches++;
			char name[256];
			CalculateFullNameForPanel( target, name, sizeof( name ) );
			ivgui()->DPrintf( "\t%s\n", name );
		}
	}
	return matches;
}

void TestScriptController::CalculateFullNameForPanel( VPANEL panel, char *name, int nameBufSize )
{
	if ( !panel )
	{
		strcpy( name, "< NULL >" );
		return;
	}
	name[0] = 0;
	char buf[256];
	VPANEL parent = ipanel()->GetParent( panel );
	if ( parent )
	{
		CalculateFullNameForPanel( parent, buf, sizeof( buf ) );
		strcpy( name, buf );
		strcat( name, "." );
	}
	const char *panelName = ipanel()->GetName( panel );
	strcat( name, panelName && panelName[0] ? panelName : "< unnamed >" );
}

bool TestScriptController::LoadScriptFile( const char *scriptFile )
{
	char path[512];
	snprintf( path, sizeof( path ), "testscripts/%s", scriptFile );
	FileHandle_t f = filesystem()->Open( path, "rt", NULL );
	if ( !f )
		f = filesystem()->Open( scriptFile, "rt", NULL );
	if ( !f )
	{
		ivgui()->DPrintf( "Couldn't find script file %s\n", path );
		m_CurrentScriptCommandIndex.RemoveAll();
		m_flNextScriptCommandExecTime = system()->GetFrameTime();
		m_flNextScriptCommandExecTime += m_flTimeBetweenRunningEachScriptLine;
		return false;
	}
	int size = filesystem()->Size( f );
	char *pMem = (char *)malloc( size );
	int bytesRead = filesystem()->Read( pMem, size, f );
	pMem[bytesRead] = 0;
	filesystem()->Close( f );
	bool success = ParseScriptFile( pMem, size );
	free( pMem );
	return success;
}

bool TestScriptController::ExecuteScript( const char *scriptFile )
{
	CreateNewUniqueTestString();
	ClearScriptCommandBuffer();
	m_ScriptFunctions.AddToTail();
	ScriptFunction_t &mainFunction = m_ScriptFunctions[0];
	mainFunction.name = m_TargetSymbols.AddString( "Main" );
	if ( !LoadScriptFile( scriptFile ) )
	{
		if ( mainFunction.scriptCommands.Count() > 1 )
		{
			ScriptCommand_t &command = mainFunction.scriptCommands[mainFunction.scriptCommands.Count() - 2];
			ivgui()->DPrintf( "Failure parsing script file %s after line:\n\t%s\n", scriptFile, command.originalLine );
		}
		else
			ivgui()->DPrintf( "Failure parsing script file %s on first line.", scriptFile );
	}
	m_CurrentScriptCommandIndex.AddToTail();
	m_CurrentScriptCommandIndex[0].currentScriptFunctionIndex = 0;
	m_CurrentScriptCommandIndex[0].currentScriptCommandIndex = -1;
	m_flNextScriptCommandExecTime = system()->GetFrameTime();
	m_flNextScriptCommandExecTime += m_flTimeBetweenRunningEachScriptLine;
	return true;
}

void TestScriptController::ClearScriptCommandBuffer()
{
	m_flNextScriptCommandExecTime = 0.0f;
	for ( int i = 0; i < m_ScriptFunctions.Count(); i++ )
	{
		ScriptFunction_t &function = m_ScriptFunctions[i];
		for ( int j = 0; j < function.scriptCommands.Count(); j++ )
			if ( function.scriptCommands[j].msg )
				function.scriptCommands[j].msg->deleteThis();
		function.scriptCommands.RemoveAll();
	}
	m_ScriptFunctions.RemoveAll();
	m_CurrentScriptCommandIndex.RemoveAll();
}

void TestScriptController::MakeValueString( const char *value, char *output, int outputBufferSize )
{
	const char *sz = value;
	while ( *sz )
	{
		if ( !strncasecmp( sz, "%unique%", 8 ) )
		{
			strcpy( output, m_szUniqueTestString );
			output += strlen( m_szUniqueTestString );
			sz += 8;
			continue;
		}

		*output = *sz;
		++output;
		++sz;
	}
	*output = 0;
}

bool IsNextTokenNewline( const char *pMem )
{
	while ( true )
	{
		if ( !*pMem ) return true;
		if ( *pMem == '\n' ) return true;
		if ( pMem[0] == '/' && pMem[1] == '/' )
			return true;
		if ( isalnum( *pMem ) )
			return false;
		pMem++;
	}
	return true;
}

bool TestScriptController::ParseScriptFile( const char *pMem, int length )
{
	ScriptFunction_t &mainFunction = m_ScriptFunctions[0];
	m_bParsingErrorOccured = false;
	ParseFunction( mainFunction, pMem );
	return !m_bParsingErrorOccured;
}

const char *TestScriptController::ParseFunction( ScriptFunction_t &function, const char *pMem )
{
	characterset_t breakSet;
	char token[512];
	CharacterSetBuild( &breakSet, "{}()'=" );
	pMem = ParseFile( pMem, token, NULL, &breakSet );
	while ( token[0] && token[0] != '}' )
	{
		if ( !strcasecmp( token, "#include" ) )
		{
			pMem = ParseFile( pMem, token, NULL, &breakSet );
			if ( !LoadScriptFile( token ) )
				goto parsingError;
			pMem = ParseFile( pMem, token, NULL, &breakSet );
			continue;
		}
		if ( !strcasecmp( token, "function" ) )
		{
			pMem = ParseFile( pMem, token, NULL, &breakSet );
			int i = m_ScriptFunctions.AddToTail();
			ScriptFunction_t &newFunction = m_ScriptFunctions[i];
			newFunction.name = m_TargetSymbols.AddString( token );
			pMem = ParseFile( pMem, token, NULL, &breakSet );
			pMem = ParseFunction( newFunction, pMem );
			pMem = ParseFile( pMem, token, NULL, &breakSet );
			continue;
		}
		int i = function.scriptCommands.AddToTail();
		ScriptCommand_t &command = function.scriptCommands[i];
		const char *lineStart = pMem - strlen( token );
		if ( !strcasecmp( token, "exec" ) )
		{
			command.cmd = SCRIPTCOMMAND_EXEC;
			command.msg = NULL;
			pMem = ParseFile( pMem, token, NULL, &breakSet );
			if ( !pMem )
				goto parsingError;
			command.target = m_TargetSymbols.AddString( token );
		}
		else if ( !strcasecmp( token, "wait" ) )
		{
			command.cmd = SCRIPTCOMMAND_WAITUNTILVISIBLE;
			command.msg = NULL;
			pMem = ParseFile( pMem, token, NULL, &breakSet );
			if ( !pMem || strcasecmp( token, "until" ) )
				goto parsingError;
			pMem = ParseFile( pMem, token, NULL, &breakSet );
			if ( !pMem )
				goto parsingError;
			command.target = m_TargetSymbols.AddString( token );
			pMem = ParseFile( pMem, token, NULL, &breakSet );
			if ( !pMem || strcasecmp( token, "is" ) )
				goto parsingError;
			pMem = ParseFile( pMem, token, NULL, &breakSet );
			if ( !pMem )
				goto parsingError;
			if ( !strcasecmp( token, "visible" ) )
				command.cmd = SCRIPTCOMMAND_WAITUNTILVISIBLE;
			else if ( !strcasecmp( token, "enabled" ) )
				command.cmd = SCRIPTCOMMAND_WAITUNTILENABLED;
			else
				goto parsingError;
		}
		else
		{
			command.cmd = !strcasecmp( token, "Registry" ) ? SCRIPTCOMMAND_REGISTRYSET : SCRIPTCOMMAND_MESSAGE;
			command.target = m_TargetSymbols.AddString( token );
			pMem = ParseFile( pMem, token, NULL, &breakSet );
			if ( !pMem )
				goto parsingError;
			command.msg = new KeyValues( token );
			while ( !IsNextTokenNewline( pMem ) )
			{
				pMem = ParseFile( pMem, token, NULL, &breakSet );
				if ( !pMem )
					goto parsingError;
				char key[512];
				strncpy( key, token, sizeof( key ) - 1 );
				key[sizeof( key ) - 1] = 0;
				pMem = ParseFile( pMem, token, NULL, &breakSet );
				if ( !pMem || token[0] != '=' )
					goto parsingError;
				pMem = ParseFile( pMem, token, NULL, &breakSet );
				if ( !pMem )
					goto parsingError;
				char value[512];
				MakeValueString( token, value, sizeof( value ) );
				command.msg->SetString( key, value );
			}
		}
		const char *lineEnd = pMem;
		int lineLen = lineEnd - lineStart;
		command.originalLine = new char[lineLen + 1];
		strncpy( command.originalLine, lineStart, lineLen );
		command.originalLine[lineLen] = 0;
		pMem = ParseFile( pMem, token, NULL, &breakSet );
	}
	return pMem;

parsingError:
	m_bParsingErrorOccured = true;
	return NULL;
}

void TestScriptController::AbortOnAnyErrorLogsPresent()
{
	FileFindHandle_t handle;
	const char *name = filesystem()->FindFirst( "errorlogs/*", &handle, NULL );
	if ( name )
	{
		while ( name && name[0] )
		{
			if ( name[0] != '.' )
			{
				ClearScriptCommandBuffer();
				PostMessage( surface()->GetEmbeddedPanel(), new KeyValues( "Quit" ), 0.0f );
				system()->ShellExecute( "open", "errorlogs\\errorlog00001.txt" );
			}
			name = filesystem()->FindNext( handle );
		}
		filesystem()->FindClose( handle );
	}
}

void TestScriptController::CreateNewUniqueTestString()
{
	const char *hostname = getenv( "COMPUTERNAME" );
	int regcount = 0;
	system()->GetRegistryInteger( "HKEY_CURRENT_USER\\Software\\Valve\\Steam\\TestSuite\\TestRunId", regcount );
	snprintf( m_szUniqueTestString, sizeof( m_szUniqueTestString ), "%s%d", hostname, regcount );
	system()->SetRegistryInteger( "HKEY_CURRENT_USER\\Software\\Valve\\Steam\\TestSuite\\TestRunId", ++regcount );
}

void TestScriptController::OnDelay( float time )
{
	if ( m_flNextScriptCommandExecTime != 0.0f )
	{
		float currentTime = system()->GetFrameTime();
		m_flNextScriptCommandExecTime = currentTime + time;
	}
}

void TestScriptController::OnSetScriptRunRate( float time )
{
	m_flTimeBetweenRunningEachScriptLine = time < 0.1f ? 0.1f : time;
}
