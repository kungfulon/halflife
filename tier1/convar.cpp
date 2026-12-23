#include "../common/compiler.h"
#include <tier1/convar.h>
#include <tier0/dbg.h>
#include <vstdlib/strtools.h>
#include HLSDK_ALLOCA_HEADER
#include <stdlib.h>
#include <string.h>

ConCommandBase *ConCommandBase::s_pConCommandBases = NULL;
IConCommandBaseAccessor *ConCommandBase::s_pAccessor = NULL;
bool ConCommandBaseMgr::g_bReplicatedReadOnly = false;

void ConCommandBaseMgr::OneTimeInit( IConCommandBaseAccessor *pAccessor )
{
	ConCommandBase::s_pAccessor = pAccessor;
	ConCommandBase *pCur, *pNext;
	for ( pCur = ConCommandBase::s_pConCommandBases; pCur; pCur = pNext )
	{
		pNext = pCur->m_pNext;
		pCur->Init();
	}
}

ConCommandBase::ConCommandBase()
{
	m_bRegistered = false;
	m_pszName = NULL;
	m_pszHelpString = NULL;
	m_nFlags = 0;
	m_pNext = NULL;
}

ConCommandBase::ConCommandBase( const char *pName, const char *pHelpString, uint64 flags )
{
	Create( pName, pHelpString, flags );
}

ConCommandBase::~ConCommandBase() {}

bool ConCommandBase::IsCommand() const
{
	return true;
}

void ConCommandBase::Create( const char *pName, const char *pHelpString, uint64 flags )
{
	const char *empty_string = "";
	m_bRegistered = false;
	m_pszName = pName;
	m_pszHelpString = pHelpString ? pHelpString : empty_string;
	m_nFlags = flags;
	if ( !( flags & FCVAR_UNREGISTERED ) )
	{
		m_pNext = s_pConCommandBases;
		s_pConCommandBases = this;
	}
	else
		m_pNext = NULL;
	if ( s_pAccessor )
		Init();
}

void ConCommandBase::Init()
{
	if ( s_pAccessor && !m_bRegistered )
	{
		s_pAccessor->RegisterConCommandBase( this );
		m_bRegistered = true;
	}
}

const ConCommandBase *ConCommandBase::FindCommand( const char *name )
{
	for ( const ConCommandBase *cmd = GetCommands(); cmd; cmd = cmd->GetNext() )
	{
		if ( !Q_stricmp( name, cmd->GetName() ) )
			return cmd;
	}
	return NULL;
}

const ConCommandBase *ConCommandBase::GetCommands()
{
	return s_pConCommandBases;
}

void ConCommandBase::AddToList( ConCommandBase *var )
{
	var->m_pNext = s_pConCommandBases;
	s_pConCommandBases = var;
}

const char *ConCommandBase::GetName() const
{
	return m_pszName;
}

void ConCommandBase::RemoveFlaggedCommands( uint64 flag )
{
	ConCommandBase *pNewList = NULL;
	ConCommandBase *pCommand, *pNext;
	for ( pCommand = s_pConCommandBases; pCommand; pCommand = pNext )
	{
		pNext = pCommand->m_pNext;
		if ( pCommand->m_nFlags & flag )
			pCommand->m_pNext = NULL;
		else
		{
			pCommand->m_pNext = pNewList;
			pNewList = pCommand;
		}
	}
	s_pConCommandBases = pNewList;
}

void ConCommandBase::RevertFlaggedCvars( uint64 flag )
{
	for ( const ConCommandBase *var = GetCommands(); var; var = var->GetNext() )
	{
		if ( var->IsCommand() )
			continue;
		ConVar *cvar = (ConVar *)var;
		if ( !cvar->IsBitSet( flag ) )
			continue;
		if ( Q_strcasecmp( cvar->GetDefault(), cvar->GetString() ) )
			cvar->Revert();
	}
}

bool ConCommandBase::IsBitSet( uint64 flag ) const
{
	return ( m_nFlags & flag ) != 0;
}

void ConCommandBase::AddFlags( uint64 flags )
{
	m_nFlags |= flags;
}

uint64 ConCommandBase::GetFlags() const
{
	return m_nFlags;
}

const ConCommandBase *ConCommandBase::GetNext() const
{
	return m_pNext;
}

void ConCommandBase::SetNext( ConCommandBase *next )
{
	m_pNext = next;
}

char *ConCommandBase::CopyString( const char *from )
{
	int len = Q_strlen( from );
	char *to;
	if ( len > 0 )
	{
		to = new char[len + 1];
		Q_strncpy( to, from, len + 1 );
	}
	else
	{
		to = new char[1];
		to[0] = 0;
	}
	return to;
}

const char *ConCommandBase::GetHelpText() const
{
	return m_pszHelpString;
}

bool ConCommandBase::IsRegistered() const
{
	return m_bRegistered;
}

ConCommand::ConCommand( const char *pName, FnCommandCallback callback, const char *pHelpString, uint64 flags,
    FnCommandCompletionCallback completionFunc, FnRemoteCommandCallback remotecallback )
{
	Create( pName, callback, pHelpString, flags, completionFunc, remotecallback );
}

ConCommand::~ConCommand() {}

bool ConCommand::IsCommand() const
{
	return true;
}

void ConCommand::Dispatch( void *pvTarget, ConParams &params )
{
	if ( m_fnCommandCallback )
		m_fnCommandCallback( pvTarget, params );
}

int DefaultCompletionFunc( const char *partial, char ( *commands )[64] )
{
	return 0;
}

void ConCommand::Create( const char *pName, FnCommandCallback callback, const char *pHelpString, uint64 flags,
    FnCommandCompletionCallback completionFunc, FnRemoteCommandCallback remotecallback )
{
	m_fnCommandCallback = callback;
	m_fnRemoteCommandCallback = remotecallback;
	m_fnCompletionCallback = completionFunc ? completionFunc : DefaultCompletionFunc;
	m_bHasCompletionCallback = completionFunc != NULL;
	ConCommandBase::Create( pName, pHelpString, flags );
}

int ConCommand::AutoCompleteSuggest( const char *partial, char ( *commands )[64] )
{
	if ( m_fnCompletionCallback )
		return m_fnCompletionCallback( partial, commands );
	return 0;
}

void ConCommand::SetCompletionFunc( FnCommandCompletionCallback fn )
{
	m_fnCompletionCallback = fn;
	m_bHasCompletionCallback = true;
}

bool ConCommand::CanAutoComplete()
{
	return m_bHasCompletionCallback;
}

ConVar::ConVar( const char *pName, const char *pDefaultValue, uint64 flags )
{
	Create( pName, pDefaultValue, flags, NULL, false, 0, false, 0, NULL );
}

ConVar::ConVar( const char *pName, const char *pDefaultValue, uint64 flags, const char *pHelpString )
{
	Create( pName, pDefaultValue, flags, pHelpString, false, 0, false, 0, NULL );
}

ConVar::ConVar( const char *pName, const char *pDefaultValue, uint64 flags, const char *pHelpString, bool bMin,
    float fMin, bool bMax, float fMax )
{
	Create( pName, pDefaultValue, flags, pHelpString, bMin, fMin, bMax, fMax, NULL );
}

ConVar::ConVar(
    const char *pName, const char *pDefaultValue, uint64 flags, const char *pHelpString, FnChangeCallback callback )
{
	Create( pName, pDefaultValue, flags, pHelpString, false, 0, false, 0, callback );
}

ConVar::ConVar( const char *pName, const char *pDefaultValue, uint64 flags, const char *pHelpString, bool bMin,
    float fMin, bool bMax, float fMax, FnChangeCallback callback )
{
	Create( pName, pDefaultValue, flags, pHelpString, bMin, fMin, bMax, fMax, callback );
}

ConVar::~ConVar()
{
	if ( m_pszString )
		delete[] m_pszString;
}

void ConVar::InstallChangeCallback( FnChangeCallback callback )
{
	m_fnChangeCallback = callback;
	if ( m_fnChangeCallback )
		m_fnChangeCallback( this, m_pszString );
}

bool ConVar::IsBitSet( uint64 flag ) const
{
	return ( m_pParent->m_nFlags & flag ) != 0;
}

const char *ConVar::GetHelpText() const
{
	return m_pParent->m_pszHelpString;
}

void ConVar::AddFlags( uint64 flags )
{
	m_pParent->m_nFlags |= flags;
}

bool ConVar::IsRegistered() const
{
	return m_pParent->m_bRegistered;
}

const char *ConVar::GetName() const
{
	return m_pParent->m_pszName;
}

bool ConVar::IsCommand() const
{
	return false;
}

void ConVar::Init()
{
	ConCommandBase::Init();
}

void ConVar::InternalSetValue( const char *value )
{
	float fNewValue;
	char tempVal[32];
	char *val = (char *)value;
	fNewValue = atof( value );
	if ( ClampValue( fNewValue ) )
	{
		Q_snprintf( tempVal, sizeof( tempVal ), "%f", fNewValue );
		val = tempVal;
	}
	m_fValue = fNewValue;
	m_nValue = (int)fNewValue;
	if ( !( m_nFlags & FCVAR_NEVER_AS_STRING ) )
		ChangeStringValue( val );
	m_bReplicated = false;
}

void ConVar::ChangeStringValue( const char *tempVal )
{
	char *pszOldValue = (char *)HLSDK_ALLOCA( m_StringLength );
	if ( m_fnChangeCallback )
		memcpy( pszOldValue, m_pszString, m_StringLength );
	int len = Q_strlen( tempVal ) + 1;
	if ( len > m_StringLength )
	{
		if ( m_pszString )
			delete[] m_pszString;
		m_pszString = new char[len];
		m_StringLength = len;
	}
	memcpy( m_pszString, tempVal, len );
	if ( m_fnChangeCallback )
		m_fnChangeCallback( this, pszOldValue );
}

bool ConVar::ClampValue( float &value )
{
	if ( m_bHasMin && value < m_fMinVal )
	{
		value = m_fMinVal;
		return true;
	}
	if ( m_bHasMax && value > m_fMaxVal )
	{
		value = m_fMaxVal;
		return true;
	}
	return false;
}

void ConVar::InternalSetFloatValue( float fNewValue )
{
	if ( m_fValue == fNewValue )
		return;
	ClampValue( fNewValue );
	m_fValue = fNewValue;
	m_nValue = (int)fNewValue;
	if ( !( m_nFlags & FCVAR_NEVER_AS_STRING ) )
	{
		char tempVal[32];
		Q_snprintf( tempVal, sizeof( tempVal ), "%f", fNewValue );
		ChangeStringValue( tempVal );
	}
	m_bReplicated = false;
}

void ConVar::InternalSetIntValue( int nValue )
{
	if ( nValue == m_nValue )
		return;
	float fValue = nValue;
	if ( ClampValue( fValue ) )
		nValue = (int)fValue;
	m_fValue = fValue;
	m_nValue = nValue;
	if ( !( m_nFlags & FCVAR_NEVER_AS_STRING ) )
	{
		char tempVal[32];
		Q_snprintf( tempVal, sizeof( tempVal ), "%d", nValue );
		ChangeStringValue( tempVal );
	}
	m_bReplicated = false;
}

void ConVar::Create( const char *pName, const char *pDefaultValue, uint64 flags, const char *pHelpString, bool bMin,
    float fMin, bool bMax, float fMax, FnChangeCallback callback )
{
	const char *const empty_string = "";
	m_pParent = this;
	m_bReplicated = true;
	m_bLocked = false;
	m_pszDefaultValue = pDefaultValue ? pDefaultValue : empty_string;
	m_StringLength = Q_strlen( m_pszDefaultValue ) + 1;
	m_pszString = new char[m_StringLength];
	memcpy( m_pszString, m_pszDefaultValue, m_StringLength );
	m_bHasMin = bMin;
	m_fMinVal = fMin;
	m_bHasMax = bMax;
	m_fMaxVal = fMax;
	m_fnChangeCallback = callback;
	m_fValue = atof( m_pszString );
	m_nValue = (int)m_fValue;
	ConCommandBase::Create( pName, pHelpString, flags );
	if ( m_fnChangeCallback )
		m_fnChangeCallback( this, m_pszString );
}

bool ConVar::Locked()
{
	if ( m_bLocked )
		return true;
	ConVar *var = m_pParent;
	if ( ConCommandBaseMgr::BReplicatedReadOnly() && var->IsBitSet( FCVAR_REPLICATED ) )
		return true;
	return false;
}

void ConVar::SetLock( bool bLock )
{
	m_bLocked = bLock;
}

void ConVar::SetValue( const char *value )
{
	ConVar *var = m_pParent;
	if ( Locked() )
	{
		_DMsg( "console", 1, "Attempted to change replicated CVar when you are not the GM\n" );
		return;
	}
	var->InternalSetValue( value );
}

void ConVar::SetValue( float value )
{
	ConVar *var = m_pParent;
	if ( Locked() )
	{
		_DMsg( "console", 1, "Attempted to change replicated CVar when you are not the GM\n" );
		return;
	}
	var->InternalSetFloatValue( value );
}

void ConVar::SetValue( int value )
{
	ConVar *var = m_pParent;
	if ( Locked() )
	{
		_DMsg( "console", 1, "Attempted to change replicated CVar when you are not the GM\n" );
		return;
	}
	var->InternalSetIntValue( value );
}

void ConVar::Revert()
{
	ConVar *var = m_pParent;
	if ( Locked() )
	{
		_DMsg( "console", 1, "Attempted to change replicated CVar when you are not the GM\n" );
		return;
	}
	var->SetValue( var->m_pszDefaultValue );
}

void ConVar::RevertAll()
{
	for ( ConCommandBase *p = s_pConCommandBases; p; p = p->m_pNext )
	{
		if ( p->IsCommand() )
			continue;
		ConVar *var = (ConVar *)p;
		var->Revert();
	}
}

bool ConVar::GetMin( float &minVal ) const
{
	minVal = m_pParent->m_fMinVal;
	return m_pParent->m_bHasMin;
}

bool ConVar::GetMax( float &maxVal ) const
{
	maxVal = m_pParent->m_fMaxVal;
	return m_pParent->m_bHasMax;
}

const char *ConVar::GetDefault() const
{
	return m_pParent->m_pszDefaultValue;
}

ConParams::ConParams()
{
	m_rgchCmd[0] = 0;
}

void ConParams::Set( const char *pchInput )
{
	const char *pchT = pchInput;
	char *pchT2 = m_rgchCmd;
	*pchT2 = 0;
	// The original expects the command and each token to fit k_cchMaxArg.
	while ( *pchT && *pchT != ' ' )
		*pchT2++ = *pchT++;
	*pchT2 = 0;
	while ( *pchT == ' ' )
		pchT++;
	m_VecArgs.RemoveAll();
	bool bInQuotedString = false;
	for ( int cArgs = 0; cArgs < k_cMaxArgs; cArgs++ )
	{
		if ( !*pchT )
			break;
		int iChar = m_VecArgs.AddToTail();
		pchT2 = m_VecArgs[iChar].m_rgchName;
		*pchT2 = 0;
		bInQuotedString = *pchT == '"';
		if ( bInQuotedString )
			pchT++;
		bool bEndQuotedString = false;
		while ( *pchT )
		{
			if ( *pchT == ' ' && ( !bInQuotedString || bEndQuotedString ) )
				break;
			bEndQuotedString = *pchT == '"';
			*pchT2++ = *pchT++;
		}
		if ( bInQuotedString && bEndQuotedString )
			*--pchT2 = 0;
		*pchT2 = 0;
		while ( *pchT == ' ' )
			pchT++;
	}
}

void ConParams::Set(
    const char *pchCmd, const char *pchArgv1, const char *pchArgv2, const char *pchArgv3, const char *pchArgv4 )
{
	Q_strncpy( m_rgchCmd, pchCmd, sizeof( m_rgchCmd ) );
	m_VecArgs.RemoveAll();
	if ( pchArgv1 && Q_strlen( pchArgv1 ) > 0 )
		AddParm( PARM_TAIL, pchArgv1 );
	if ( pchArgv2 && Q_strlen( pchArgv2 ) > 0 )
		AddParm( PARM_TAIL, pchArgv2 );
	if ( pchArgv3 && Q_strlen( pchArgv3 ) > 0 )
		AddParm( PARM_TAIL, pchArgv3 );
	if ( pchArgv4 && Q_strlen( pchArgv4 ) > 0 )
		AddParm( PARM_TAIL, pchArgv4 );
}

void ConParams::Set( const char *pchCmd, const CUtlVector<char const *, CUtlMemory<char const *>> &rgchArgs )
{
	Q_strncpy( m_rgchCmd, pchCmd, sizeof( m_rgchCmd ) );
	for ( int i = 0; i < rgchArgs.Count(); ++i )
		if ( Q_strlen( rgchArgs[i] ) > 0 )
			AddParm( PARM_TAIL, rgchArgs[i] );
}

char *ConParams::PchCmd()
{
	return m_rgchCmd;
}

int ConParams::CArgs()
{
	return m_VecArgs.Count();
}

char *ConParams::PchArg( int iArg )
{
	return m_VecArgs[iArg - 1].m_rgchName;
}

int ConParams::NArg( int iArg )
{
	return atoi( PchArg( iArg ) );
}

bool ConParams::BVerifyArgCount( int cArgs )
{
	if ( CArgs() != cArgs )
	{
		_DMsg(
		    "console", 1, "Incorrect number of arguments.  %d arguments required, %d were given.\n", cArgs, CArgs() );
		return false;
	}
	return true;
}

void ConParams::AddParm( ConParams::EPosition ePosition, const char *pchValueSrc )
{
	char *pchValueDst;
	int iChar;
	if ( ePosition == PARM_HEAD )
	{
		iChar = m_VecArgs.AddToHead();
		pchValueDst = m_VecArgs[iChar].m_rgchName;
	}
	else
	{
		iChar = m_VecArgs.AddToTail();
		pchValueDst = m_VecArgs[iChar].m_rgchName;
	}
	Q_strncpy( pchValueDst, pchValueSrc, k_cchMaxArg );
}
