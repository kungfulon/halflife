#include "../common/compiler.h"
#include "GameConsoleDialog.h"
#include "EngineInterface.h"
#include "LoadingDialog.h"
#include "BaseUI/IBaseUI.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Menu.h"
#include "vgui_controls/TextEntry.h"
#include "vgui_controls/RichText.h"
#include "vgui_controls/FocusNavGroup.h"
#include "vgui/IInput.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/KeyValues.h"
#include "FileSystem.h"
#include "cvardef.h"
#include HLSDK_ALLOCA_HEADER
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../common/stricmp.h"

using namespace vgui2;

extern IBaseUI *baseuifuncs;
CLoadingDialog *LoadingDialog();

class TabCatchingTextEntry : public TextEntry
{
public:
	TabCatchingTextEntry( Panel *parent, const char *panelName, VPANEL completionList )
		: TextEntry( parent, panelName )
	{
		m_pCompletionList = completionList;
		SetAllowNonAsciiCharacters( true );
	}

	virtual void OnKeyCodeTyped( KeyCode code )
	{
		if ( code == KEY_PAD_ENTER )
			code = KEY_ENTER;
		if ( code != KEY_ENTER )
			GetParent()->OnKeyCodeTyped( code );
		TextEntry::OnKeyCodeTyped( code );
	}
	virtual void OnKeyTyped( wchar_t unichar )
	{
		if ( !m_bIgnoreKeyTyped )
			TextEntry::OnKeyTyped( unichar );
		m_bIgnoreKeyTyped = false;
	}
	virtual void IgnoreNextTextInput( bool bIgnore )
	{
		m_bIgnoreKeyTyped = bIgnore;
	}
	virtual void OnKillFocus()
	{
		if ( input()->GetFocus() != m_pCompletionList )
			PostMessage( GetParent(), new KeyValues( "CloseCompletionList" ), 0.0f );
	}

private:
	VPANEL m_pCompletionList;
	bool m_bIgnoreKeyTyped;
};






CHistoryItem::CHistoryItem()
{
	m_text = NULL;
	m_extraText = NULL;
	m_bHasExtra = false;
}

CHistoryItem::CHistoryItem( const char *text, const char *extra )
{
	m_text = NULL;
	m_extraText = NULL;
	m_bHasExtra = false;
	SetText( text, extra );
}

CHistoryItem::CHistoryItem( const CHistoryItem &src )
{
	m_text = NULL;
	m_extraText = NULL;
	m_bHasExtra = false;
	SetText( src.GetText(), src.GetExtra() );
}

CHistoryItem::~CHistoryItem()
{
	delete [] m_text;
	delete [] m_extraText;
}

const char *CHistoryItem::GetText() const
{
	if ( m_text )
	{
		return m_text;
	}

	return "";
}

const char *CHistoryItem::GetExtra() const
{
	return m_extraText;
}

void CHistoryItem::SetText( const char *text, const char *extra )
{
	delete [] m_text;
	m_text = new char[strlen( text ) + 1];
	memset( m_text, 0, strlen( text ) + 1 );
	strcpy( m_text, text );
	if ( extra )
	{
		m_bHasExtra = true;
		delete [] m_extraText;
		m_extraText = new char[strlen( extra ) + 1];
		memset( m_extraText, 0, strlen( extra ) + 1 );
		strcpy( m_extraText, extra );
	}
	else
	{
		m_bHasExtra = false;
	}
}

class CNoKeyboardInputRichText : public RichText
{
public:
	CNoKeyboardInputRichText( Panel *parent, const char *panelName, Panel *focusPanel )
		: RichText( parent, panelName, true )
	{
		m_pFocusPanel = focusPanel;
	}
	virtual ~CNoKeyboardInputRichText() {}
	virtual void OnRequestFocus( VPANEL subFocus, VPANEL defaultPanel )
	{
		m_pFocusPanel->RequestFocus( 0 );
	}
	virtual void OnKeyCodeTyped( KeyCode code )
	{
		RichText::OnKeyCodeTyped( code );
	}
	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		RichText::ApplySchemeSettings( pScheme );
		if ( gEngfuncs.pfnGetCvarFloat( "con_mono" ) > 0 )
			SetFont( pScheme->GetFontEx( "GameConsole_Mono", IsProportional(), IsHDProportional() ) );
	}

private:
	Panel *m_pFocusPanel;
};




CGameConsoleDialog::CGameConsoleDialog()
	: CTaskFrame( NULL, "GameConsole", true, true )
{
	SetHDProportional( true );
	MakePopup( true, false );
	SetVisible( false );
	SetMinimumSize( GetProportionalScaledValue( 100 ), GetProportionalScaledValue( 100 ) );
	g_pTaskbar->AddTask( GetVPanel() );
	SetTitle( "#GameUI_Console", true );
	m_pSubmit = new Button( this, "ConsoleSubmit", "#GameUI_Submit" );
	m_pSubmit->SetCommand( "submit" );
	m_pCompletionList = new Menu( this, "CompletionList" );
	m_pCompletionList->MakePopup( true, false );
	m_pCompletionList->SetVisible( false );
	m_pEntry = new TabCatchingTextEntry( this, "ConsoleEntry", m_pCompletionList->GetVPanel() );
	m_pEntry->AddActionSignalTarget( this );
	m_pEntry->SendNewLine( true );
	m_pEntry->SetTabPosition( 1 );
	m_pHistory = new CNoKeyboardInputRichText( this, "ConsoleHistory", m_pEntry );
	m_pHistory->SetVerticalScrollbar( true );
	m_bAutoCompleteMode = false;
	m_szPartialText[0] = 0;
}

CGameConsoleDialog::~CGameConsoleDialog()
{
}

void CGameConsoleDialog::Activate()
{
	Frame::Activate();
	m_pEntry->RequestFocus( 0 );
	m_pEntry->IgnoreNextTextInput( false );
	m_pHistory->InvalidateLayout( false, true );
}

void CGameConsoleDialog::Clear()
{
	m_pHistory->SetText( "" );
}

void CGameConsoleDialog::Print( const char *msg )
{
	m_pHistory->InsertColorChange( m_PrintColor );
	m_pHistory->InsertString( msg );
}

void CGameConsoleDialog::DPrint( const char *msg )
{
	m_pHistory->InsertColorChange( m_DPrintColor );
	m_pHistory->InsertString( msg );
}

void CGameConsoleDialog::RebuildCompletionList( const char *text )
{
	m_CompletionList.RemoveAll();
	int len = strlen( text );
	if ( len <= 0 )
	{
		for ( int i = 0; i < m_CommandHistory.Count(); ++i )
		{
			CHistoryItem *item = &m_CommandHistory[i];
			CompletionItem *comp = &m_CompletionList[m_CompletionList.AddToTail()];
			comp->iscommand = false;
			comp->m_text = new CHistoryItem( *item );
		}
		return;
	}
	if ( strstr( text, " " ) )
		return;
	unsigned int cmd;
	for ( cmd = engine->GetFirstCmdFunctionHandle(); cmd; cmd = engine->GetNextCmdFunctionHandle( cmd ) )
	{
		if ( strnicmp( text, engine->GetCmdFunctionName( cmd ), len ) )
			continue;
		int node = m_CompletionList.AddToTail();
		CompletionItem *item = &m_CompletionList[node];
		item->iscommand = true;
		item->cmd.cmd = cmd;
		item->cmd.cvar = NULL;
		item->m_text = new CHistoryItem( engine->GetCmdFunctionName( cmd ), NULL );
	}
	cvar_t *cvar;
	for ( cvar = engine->GetFirstCvarPtr(); cvar; cvar = cvar->next )
	{
		if ( strnicmp( text, cvar->name, len ) )
			continue;
		int node = m_CompletionList.AddToTail();
		CompletionItem *item = &m_CompletionList[node];
		item->iscommand = true;
		item->cmd.cmd = 0;
		item->cmd.cvar = cvar;
		item->m_text = new CHistoryItem( cvar->name, cvar->string );
	}
}

void CGameConsoleDialog::OnAutoComplete( bool reverse )
{
	char completedText[256];
	if ( !m_bAutoCompleteMode )
	{
		m_iNextCompletion = 0;
		m_bAutoCompleteMode = true;
	}
	if ( reverse )
	{
		m_iNextCompletion -= 2;
		if ( m_iNextCompletion < 0 )
			m_iNextCompletion = m_CompletionList.Count() - 1;
	}
	if ( !m_CompletionList.IsValidIndex( m_iNextCompletion ) )
		m_iNextCompletion = 0;
	if ( !m_CompletionList.IsValidIndex( m_iNextCompletion ) )
		return;
	CompletionItem *item = &m_CompletionList[m_iNextCompletion];
	if ( item->iscommand )
		strncpy( completedText, item->GetCommand(), 254 );
	else
		strncpy( completedText, item->GetItemText(), 254 );
	completedText[254] = 0;
	completedText[255] = 0;
	if ( !strstr( completedText, " " ) )
		strcat( completedText, " " );
	m_pEntry->SetText( completedText );
	m_pEntry->SelectNone();
	m_pEntry->GotoTextEnd();
	++m_iNextCompletion;
}

void CGameConsoleDialog::OnTextChanged( Panel *panel )
{
	if ( panel != m_pEntry )
		return;
	m_pEntry->GetText( m_szPartialText, sizeof( m_szPartialText ) );
	int len = strlen( m_szPartialText );
	if ( !m_bAutoCompleteMode && len > 0 && m_szPartialText[len - 1] == ' ' )
	{
		m_iNextCompletion = 0;
		OnAutoComplete( false );
	}
	m_bAutoCompleteMode = false;
	RebuildCompletionList( m_szPartialText );
	if ( m_CompletionList.Count() <= 0 )
	{
		m_pCompletionList->SetVisible( false );
	}
	else
	{
		m_pCompletionList->SetVisible( true );
		m_pCompletionList->DeleteAllItems();
		const int MAX_MENU_ITEMS = 7;
		for ( int i = 0; i < m_CompletionList.Count() && i < MAX_MENU_ITEMS; ++i )
		{
			char text[256];
			text[0] = 0;
			if ( i == MAX_MENU_ITEMS - 1 )
				strncpy( text, "...", sizeof( text ) );
			else
				strncpy( text, m_CompletionList[i].GetItemText(), sizeof( text ) );
			text[255] = 0;
			KeyValues *kv = new KeyValues( "CompletionCommand" );
			kv->SetString( "command", text );
			m_pCompletionList->AddMenuItem( text, kv, this, NULL );
		}
		UpdateCompletionListPosition();
	}
	RequestFocus( 0 );
	m_pEntry->RequestFocus( 0 );
}

void CGameConsoleDialog::OnKeyCodeTyped( KeyCode code )
{
	Frame::OnKeyCodeTyped( code );
	KeyCode consolecode = gameuifuncs->GetVGUI2KeyCodeForBind( "toggleconsole" );
	bool bShiftPressed = input()->IsKeyDown( KEY_LSHIFT ) || input()->IsKeyDown( KEY_RSHIFT );
	if ( input()->GetFocus() == m_pEntry->GetVPanel() )
	{
		if ( code == KEY_TAB )
		{
			bool reverse = false;
			if ( input()->IsKeyDown( KEY_LSHIFT ) || input()->IsKeyDown( KEY_RSHIFT ) )
				reverse = true;
			OnAutoComplete( reverse );
			m_pEntry->RequestFocus( 0 );
		}
		else if ( code == KEY_DOWN )
		{
			OnAutoComplete( false );
			m_pEntry->RequestFocus( 0 );
		}
		else if ( code == KEY_UP )
		{
			OnAutoComplete( true );
			m_pEntry->RequestFocus( 0 );
		}
	}
	{
		m_pEntry->GetText( m_szPartialText, sizeof( m_szPartialText ) );
		bool bCtrlDown = input()->IsKeyDown( KEY_LCONTROL ) || input()->IsKeyDown( KEY_RCONTROL );
		bool bWinDown = input()->IsKeyDown( KEY_LWIN ) || input()->IsKeyDown( KEY_RWIN );
		if ( !m_szPartialText[0] && bCtrlDown )
		{
			if ( code == KEY_C || code == KEY_X )
				m_pHistory->CopySelected();
			if ( code == KEY_A )
				m_pHistory->SelectAllText();
		}
	}
	if ( !bShiftPressed )
	{
		if ( consolecode && code == consolecode )
		{
			m_pEntry->SetText( "" );
			m_pEntry->IgnoreNextTextInput( true );
			PostMessage( this, new KeyValues( "Close" ), 0.0f );
			if ( baseuifuncs )
			{
				if ( !LoadingDialog() )
					baseuifuncs->HideGameUI();
				else
					surface()->RestrictPaintToSinglePanel( LoadingDialog()->GetVPanel() );
			}
		}
	}
}

void CGameConsoleDialog::PerformLayout()
{
	Frame::PerformLayout();
	GetFocusNavGroup().SetDefaultButton( m_pSubmit );
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	m_pEntry->SetBorder( pScheme->GetBorder( "DepressedButtonBorder" ) );
	m_pHistory->SetBorder( pScheme->GetBorder( "DepressedButtonBorder" ) );
	int wide, tall;
	GetSize( wide, tall );
	const int inset = GetProportionalScaledValue( 8 );
	const int entryHeight = GetProportionalScaledValue( 24 );
	const int topHeight = GetProportionalScaledValue( 28 );
	const int entryInset = GetProportionalScaledValue( 4 );
	const int submitWide = GetProportionalScaledValue( 64 );
	m_pHistory->SetPos( inset, inset + topHeight );
	m_pHistory->SetSize( wide - 2 * inset, tall - ( topHeight + 2 * ( inset + entryInset ) + entryHeight ) );
	m_pEntry->SetPos( inset, tall - ( entryHeight + 2 * entryInset ) );
	m_pEntry->SetSize( wide - ( submitWide + 3 * inset ), entryHeight );
	m_pSubmit->SetPos( wide - ( submitWide + inset ), tall - ( entryHeight + 2 * entryInset ) );
	m_pSubmit->SetSize( submitWide, entryHeight );
	UpdateCompletionListPosition();
}

void CGameConsoleDialog::UpdateCompletionListPosition()
{
	int ex, ey, x, y;
	GetPos( x, y );
	m_pEntry->GetPos( ex, ey );
	m_pCompletionList->SetPos( x + ex, y + ey + GetProportionalScaledValue( 32 ) );
	m_pEntry->RequestFocus( 0 );
	MoveToFront();
}

void CGameConsoleDialog::CloseCompletionList()
{
	m_pCompletionList->SetVisible( false );
}

void CGameConsoleDialog::ApplySchemeSettings( IScheme *pScheme )
{
	Frame::ApplySchemeSettings( pScheme );
	m_PrintColor = GetFgColor();
	m_DPrintColor = GetSchemeColor( "BrightControlText", pScheme );
	InvalidateLayout( false, false );
}

void CGameConsoleDialog::OnMenuItemSelected( const char *command )
{
	if ( strstr( command, "..." ) )
	{
		m_pCompletionList->SetVisible( true );
	}
	else
	{
		m_pEntry->SetText( command );
		m_pEntry->GotoTextEnd();
		m_pEntry->InsertChar( ' ' );
		m_pEntry->GotoTextEnd();
	}
}

void CGameConsoleDialog::Hide()
{
	Frame::Close();
	m_iNextCompletion = 0;
}

void CGameConsoleDialog::AddToHistory( const char *commandText, const char *extraText )
{
	// Evict old entries before checking for duplicates.
	while ( m_CommandHistory.Count() >= MAX_HISTORY_ITEMS )
	{
		// Trimming starts with the oldest item.
		m_CommandHistory.Remove( 0 );
	}

	// Keep the command on the stack until SetText copies it.
	char *command = (char *)HLSDK_ALLOCA( strlen( commandText ) + 1 );

	// Leave a terminator after the copied text.
	memset( command, 0, strlen( commandText ) + 1 );
	strncpy( command, commandText, strlen( commandText ) );
	if ( command[strlen( command ) - 1] == ' ' )
	{
		command[strlen( command ) - 1] = 0;
	}

	// A missing argument and an empty argument are distinct.
	// Keep NULL when the caller omitted the argument.
	char *extra = NULL;

	if ( extraText )
	{
		extra = (char *)malloc( strlen( extraText ) + 1 );
		if ( extra )
		{
			memset( extra, 0, strlen( extraText ) + 1 );
			strncpy( extra, extraText, strlen( extraText ) );

			// Remove all trailing spaces from the argument.
			int i = strlen( extra ) - 1;
			while ( i >= 0 &&
					extra[i] == ' ' )
			{
				extra[i] = 0;
				i--;
			}
		}
	}

	// Walk backwards so compaction cannot skip a duplicate.
	CHistoryItem *item = NULL;
	for ( int i = m_CommandHistory.Count() - 1; i >= 0; --i )
	{
		item = &m_CommandHistory[i];
		if ( !item )
			continue;

		if ( !stricmp( item->GetText(), command ) )
		{
			// If either entry has an argument, both must have the same one.
			if ( extra || item->GetExtra() )
			{
				if ( item->GetExtra() && extra )
				{
					if ( stricmp( item->GetExtra(), extra ) ) continue;
				}
				else continue;
			}
			m_CommandHistory.Remove( i );
		}
	}
	item = &m_CommandHistory[m_CommandHistory.AddToTail()];

	item->SetText( command, extra );

	m_iNextCompletion = 0;
	RebuildCompletionList( m_szPartialText );

	free( extra );
}

void CGameConsoleDialog::OnCommand( const char *command )
{
	if ( !stricmp( command, "Submit" ) )
	{
		char szCommand[256];
		m_pEntry->GetText( szCommand, sizeof( szCommand ) );
		engine->pfnClientCmd( szCommand );
		Print( "] " );
		Print( szCommand );
		Print( "\n" );
		m_pEntry->SetText( "" );
		OnTextChanged( m_pEntry );
		m_pHistory->GotoTextEnd();
		char *extra = strchr( szCommand, ' ' );
		if ( extra )
		{
			*extra = 0;
			++extra;
		}
		AddToHistory( szCommand, extra );
		m_pCompletionList->SetVisible( false );
	}
	else
	{
		Frame::OnCommand( command );
	}
}

void CGameConsoleDialog::DumpConsoleTextToFile()
{
	const int CONDUMP_FILES_MAX_NUM = 1000;
	FileHandle_t handle;
	bool found = false;
	char szfile[512];
	for ( int i = 0; i < CONDUMP_FILES_MAX_NUM; ++i )
	{
		snprintf( szfile, sizeof( szfile ), "condump%03d.txt", i );
		if ( !filesystem()->FileExists( szfile ) )
		{
			found = true;
			break;
		}
	}
	if ( !found )
	{
		Print( "Can't condump! Too many existing condump output files in the gamedir!\n" );
		return;
	}
	handle = filesystem()->Open( szfile, "wb", NULL );
	if ( handle )
	{
		int pos = 0;
		for ( ;; )
		{
			wchar_t buf[512];
			char ansi[512];
			m_pHistory->GetText( pos, buf, sizeof( buf ) );
			pos += 512;
			if ( !buf[0] )
				break;
			localize()->ConvertUnicodeToANSI( buf, ansi, sizeof( ansi ) );
			int len = strlen( ansi );
			for ( int i = 0; i < len; ++i )
			{
				if ( ansi[i] == '\n' )
				{
					char ret = '\r';
					filesystem()->Write( &ret, 1, handle );
				}
				filesystem()->Write( &ansi[i], 1, handle );
			}
		}
		filesystem()->Close( handle );
		Print( "console dumped to " );
		Print( szfile );
		Print( "\n" );
	}
	else
	{
		Print( "Unable to condump to " );
		Print( szfile );
		Print( "\n" );
	}
}
