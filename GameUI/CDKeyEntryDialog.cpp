#include "CDKeyEntryDialog.h"
#include "EngineInterface.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/MessageBox.h"
#include "vgui_controls/TextEntry.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISystem.h"
#include "vgui/ISurface.h"
#include "vgui/IInput.h"
#include "vgui/IPanel.h"
#include <string.h>
#include "../common/stricmp.h"
#include <wctype.h>

using namespace vgui2;

class CUpperCaseTextEntry : public TextEntry
{
public:
	CUpperCaseTextEntry( Panel *parent, const char *panelName ) : TextEntry( parent, panelName ) {}
	virtual void OnKeyTyped( wchar_t unichar )
	{
		if ( iswalnum( unichar ) )
		{
			if ( unichar >= 'a' && unichar <= 'z' )
			{
				TextEntry::OnKeyTyped( unichar - ( 'a' - 'A' ) );
				return;
			}
			TextEntry::OnKeyTyped( unichar );
		}
	}
};

class CloseMessageBox : public MessageBox
{
public:
	CloseMessageBox( const char *title, const char *text, Panel *parent ) : MessageBox( title, text, parent ) {}
	virtual void OnClose() { engine->pfnClientCmd( "quit\n" ); }
};

CCDKeyEntryDialog::CCDKeyEntryDialog( Panel *parent, bool inConnect ) : CTaskFrame( parent, "CDKeyEntryDialog", true, false )
{
	m_bIsValveCDKey = true;
	m_bInConnect = inConnect;
	m_iErrCount = 0;
	char cdKeyType[64];
	if ( engine->CheckParm( "-forcevalve", NULL ) || system()->GetRegistryString(
		"HKEY_CURRENT_USER\\Software\\Valve\\Half-Life\\Settings\\ValveKey", cdKeyType, sizeof( cdKeyType ) ) )
		m_bIsValveCDKey = true;
	m_pOK = new Button( this, "OKButton", "#GameUI_OK" );
	m_pQuitGame = new Button( this, "CancelButton", "#GameUI_Quit" );
	m_pEntry1 = new CUpperCaseTextEntry( this, "Entry1" );
	m_pEntry2 = new CUpperCaseTextEntry( this, "Entry2" );
	m_pEntry3 = new CUpperCaseTextEntry( this, "Entry3" );
	m_pEntry4 = new CUpperCaseTextEntry( this, "Entry4" );
	m_pEntry5 = new CUpperCaseTextEntry( this, "Entry5" );
	if ( m_bIsValveCDKey )
	{
		m_pEntry1->SetMaximumCharCount( 5 );
		m_pEntry2->SetMaximumCharCount( 5 );
		m_pEntry3->SetMaximumCharCount( 5 );
		m_pEntry4->SetMaximumCharCount( 5 );
		m_pEntry5->SetMaximumCharCount( 5 );
	}
	SetSizeable( false );
	SetSize( 360, 224 );
	SetTitle( "#GameUI_CDKey", true );
	if ( m_bIsValveCDKey ) LoadControlSettings( "Resource/ValveCDKeyEntryDialog.res", NULL );
	else LoadControlSettings( "Resource/CDKeyEntryDialog.res", NULL );
	SetMinimizeButtonVisible( false );
	SetMaximizeButtonVisible( false );
	m_pOK->SetEnabled( false );
}

CCDKeyEntryDialog::~CCDKeyEntryDialog() {}

void CCDKeyEntryDialog::OnCommand( const char *command )
{
	if ( !stricmp( command, "OK" ) )
	{
		if ( !IsEnteredKeyValid() )
		{
			MessageBox *box = new MessageBox( "#GameUI_CDKey_Invalid_Title", "#GameUI_CDKey_Invalid_Text", this );
			box->ShowWindow( this );
		}
	}
	else if ( !stricmp( command, "Cancel" ) || !stricmp( command, "Close" ) ) Frame::OnCommand( "Close" );
	else Frame::OnCommand( command );
	if ( ++m_iErrCount >= MAX_CDKEY_ERRORS )
	{
		CloseMessageBox *box = new CloseMessageBox( "#GameUI_CDKey_Invalid_Title", "#GameUI_CDKey_TooManyTries", this );
		box->ShowWindow( this );
	}
}

void CCDKeyEntryDialog::OnClose()
{
	engine->pfnClientCmd( "quit\n" );
	Frame::OnClose();
	MarkForDeletion();
}

void CCDKeyEntryDialog::OnThink()
{
	surface()->RestrictPaintToSinglePanel( GetVPanel() );
	if ( !input()->GetFocus() || !ipanel()->HasParent( input()->GetFocus(), GetVPanel() ) ) Activate();
	Panel::OnThink();
}

bool CCDKeyEntryDialog::IsEnteredKeyValid()
{
	return false;
}

void CCDKeyEntryDialog::OnTextChanged( Panel *entry )
{
	char cdkey[32];
	if ( m_bIsValveCDKey )
	{
		m_pEntry1->GetText( cdkey, 6 );
		m_pEntry2->GetText( cdkey + 6, 6 );
		m_pEntry3->GetText( cdkey + 12, 6 );
		m_pEntry4->GetText( cdkey + 18, 6 );
		m_pEntry5->GetText( cdkey + 24, 6 );
		cdkey[5] = '-';
		cdkey[11] = '-';
		cdkey[17] = '-';
		cdkey[23] = '-';
	}
	if ( m_bIsValveCDKey && strlen( cdkey ) == 29 )
	{
		m_pOK->SetEnabled( true );
		return;
	}
	memset( cdkey, 0, sizeof( cdkey ) );
	if ( entry == m_pEntry1 )
	{
		m_pEntry1->GetText( cdkey, 6 );
		if ( (int)strlen( cdkey ) >= ( m_bIsValveCDKey ? 5 : 4 ) ) m_pEntry2->RequestFocus( 0 );
	}
	else if ( entry == m_pEntry2 )
	{
		m_pEntry2->GetText( cdkey, 6 );
		if ( strlen( cdkey ) >= 5 ) m_pEntry3->RequestFocus( 0 );
	}
	else if ( m_bIsValveCDKey )
	{
		if ( entry == m_pEntry3 )
		{
			m_pEntry3->GetText( cdkey, 6 );
			if ( strlen( cdkey ) >= 5 ) m_pEntry4->RequestFocus( 0 );
		}
		else if ( entry == m_pEntry4 )
		{
			m_pEntry4->GetText( cdkey, 6 );
			if ( strlen( cdkey ) >= 5 ) m_pEntry5->RequestFocus( 0 );
		}
	}
	m_pOK->SetEnabled( false );
}

void CCDKeyEntryDialog::Activate()
{
	Frame::Activate();
	m_pEntry1->RequestFocus( 0 );
}
