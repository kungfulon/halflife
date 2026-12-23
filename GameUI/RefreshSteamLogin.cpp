#include "RefreshSteamLogin.h"
#include "EngineInterface.h"
#include "ienginevgui.h"
#include "vgui_controls/TextEntry.h"
#include "vgui_controls/CheckButton.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/MessageBox.h"
#include "vgui/IInput.h"
#include "vgui/IPanel.h"
#include "vgui/ISurface.h"
#include "../common/stricmp.h"

using namespace vgui2;

IEngineVGui &EngineVGUI();

CRefreshSteamLogin::CRefreshSteamLogin( Panel *parent, const char *username ) :
	CTaskFrame( parent, "RefreshSteamLogin", true, false )
{
	m_bLoggingIn = false;
	SetSizeable( false );
	SetSize( 360, 224 );
	SetTitle( "#GameUI_RefreshLogin", true );
	m_pUserName = new TextEntry( this, "username" );
	m_pPassword = new TextEntry( this, "password" );
	m_pSavePassword = new CheckButton( this, "SavePasswordCheck", "" );
	m_pSavePassword->SetSelected( true );
	m_pLoginButton = new Button( this, "OKButton", "" );
	LoadControlSettings( "Resource/RefreshLogin.res", NULL );
	SetMinimizeButtonVisible( false );
	SetMaximizeButtonVisible( false );
	m_pUserName->SetEnabled( false );
	m_pUserName->SetText( username );
}

CRefreshSteamLogin::~CRefreshSteamLogin()
{
}

void CRefreshSteamLogin::OnCommand( const char *command )
{
	if ( !stricmp( command, "Login" ) )
	{
		char password[128];
		m_pPassword->GetText( password, sizeof( password ) );
		bool savePassword = m_pSavePassword->IsSelected();
		if ( !EngineVGUI().SteamRefreshLogin( password, savePassword ) )
		{
			input()->ReleaseAppModalSurface();
			MessageBox *box = new MessageBox( "#GameUI_Login_ErrorTitle", "#GameUI_ErrorLoginFailed", this );
			box->SetCommand( "errorclose" );
			box->DoModal( NULL );
			m_RestrictedPaintPanel = box->GetVPanel();
			return;
		}
		m_bLoggingIn = true;
		m_pPassword->SetEnabled( false );
		m_pLoginButton->SetEnabled( false );
	}
	else if ( !stricmp( command, "Close" ) )
	{
		Close();
	}
	else if ( !stricmp( command, "errorclose" ) )
	{
		m_RestrictedPaintPanel = GetVPanel();
	}
	else
	{
		Frame::OnCommand( command );
	}
}

void CRefreshSteamLogin::OnClose()
{
	input()->ReleaseAppModalSurface();
	Frame::OnClose();
	MarkForDeletion();
}

void CRefreshSteamLogin::OnThink()
{
	surface()->RestrictPaintToSinglePanel( m_RestrictedPaintPanel );
	if ( !input()->GetFocus() || !ipanel()->HasParent( input()->GetFocus(), GetVPanel() ) )
		Activate();
	if ( m_bLoggingIn )
	{
		TSteamProgress progress;
		TSteamError steamError;
		bool finished;
		if ( !EngineVGUI().SteamProcessCall( &finished, &progress, &steamError ) )
		{
			m_pPassword->SetEnabled( true );
			m_pLoginButton->SetEnabled( true );
			m_bLoggingIn = false;
			input()->ReleaseAppModalSurface();
			MessageBox *box = new MessageBox( "#GameUI_Login_ErrorTitle", "#GameUI_ErrorLoginFailed", this );
			box->SetCommand( "errorclose" );
			box->DoModal( NULL );
			m_RestrictedPaintPanel = box->GetVPanel();
			return;
		}
		if ( finished )
		{
			if ( steamError.eSteamError == eSteamErrorNone )
			{
				engine->pfnClientCmd( "retry\n" );
				Close();
			}
			else
			{
				input()->ReleaseAppModalSurface();
				MessageBox *box = new MessageBox( "#GameUI_Login_ErrorTitle", "#GameUI_ErrorLoginFailed", this );
				box->SetCommand( "errorclose" );
				box->DoModal( NULL );
				m_RestrictedPaintPanel = box->GetVPanel();
			}
			m_bLoggingIn = false;
			m_pLoginButton->SetEnabled( true );
			m_pPassword->SetEnabled( true );
		}
	}
	Panel::OnThink();
}

void CRefreshSteamLogin::Activate()
{
	Frame::Activate();
	m_pPassword->RequestFocus( 0 );
	m_RestrictedPaintPanel = GetVPanel();
}
