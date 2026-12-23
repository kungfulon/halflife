#include "ContentControlDialog.h"
#include "EngineInterface.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/TextEntry.h"
#include "vgui/ISystem.h"
#include "vgui/IInput.h"
#include "vgui/KeyValues.h"
#include "checksum_md5.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "../common/stricmp.h"

using namespace vgui2;

CContentControlDialog::CContentControlDialog( Panel *parent ) : CTaskFrame( parent, "ContentControlDialog", true, false )
{
	SetBounds( 0, 0, 372, 160 );
	SetSizeable( false );
	SetCloseSound( "sound/UI/launch_dnmenu1.wav" );
	g_pTaskbar->AddTask( GetVPanel() );
	SetTitle( "#GameUI_ContentLock", true );
	m_pStatus = new Label( this, "ContentStatus", "" );
	m_pPasswordLabel = new Label( this, "PasswordPrompt", "#GameUI_PasswordPrompt" );
	m_pPassword2Label = new Label( this, "PasswordReentryPrompt", "#GameUI_PasswordReentryPrompt" );
	m_pExplain = new Label( this, "ContentControlExplain", "" );
	m_pPassword = new TextEntry( this, "Password" );
	m_pPassword2 = new TextEntry( this, "Password2" );
	m_pOK = new Button( this, "Ok", "#GameUI_OK" );
	m_pOK->SetCommand( "Ok" );
	Button *cancel = new Button( this, "Cancel", "#GameUI_Cancel" );
	cancel->SetCommand( "Cancel" );
	m_szGorePW[0] = 0;
	ResetPassword();
	LoadControlSettings( "Resource\\ContentControlDialog.res", NULL );
}

CContentControlDialog::~CContentControlDialog()
{
}

void CContentControlDialog::OnClose()
{
	Frame::OnClose();
	PostActionSignal( new KeyValues( "ContentControlClose" ) );
}

void CContentControlDialog::ResetPassword()
{
	if ( !system()->GetRegistryString( "Software\\Valve\\Half-Life\\Settings\\User Token 2", m_szGorePW, sizeof( m_szGorePW ) ) )
		m_szGorePW[0] = 0;
}

void CContentControlDialog::ApplyPassword()
{
	WriteToken( m_szGorePW );
}

void CContentControlDialog::Explain( const char *fmt, ... )
{
	if ( !m_pExplain )
		return;
	va_list argptr;
	char text[1024];
	va_start( argptr, fmt );
	vsnprintf( text, sizeof( text ), fmt, argptr );
	m_pExplain->SetText( text );
	va_end( argptr );
}

char *CContentControlDialog::BinPrintf( unsigned char *buf, int nLen )
{
	static char szReturn[1024];
	unsigned char c;
	char szChunk[10];
	int i;
	memset( szReturn, 0, sizeof( szReturn ) );
	for ( i = 0; i < nLen; i++ )
	{
		c = buf[i];
		snprintf( szChunk, sizeof( szChunk ), "%02x", c );
		strncat( szReturn, szChunk, sizeof( szReturn ) - strlen( szReturn ) - 1 );
	}
	return szReturn;
}

void CContentControlDialog::WriteToken( const char *str )
{
	system()->SetRegistryString( "Software\\Valve\\Half-Life\\Settings\\User Token 2", str );
	if ( str != m_szGorePW )
		strcpy( m_szGorePW, str );
	UpdateContentControlStatus();
}

void CContentControlDialog::HashPassword( const char *newPW, char *hashBuffer )
{
	unsigned char md5_hash[16];
	MD5Context_t ctx;
	MD5Init( &ctx );
	MD5Update( &ctx, (const unsigned char *)newPW, strlen( newPW ) );
	MD5Final( md5_hash, &ctx );
	strcpy( hashBuffer, BinPrintf( md5_hash, sizeof( md5_hash ) ) );
}

bool CContentControlDialog::EnablePassword( const char *newPW )
{
	if ( !newPW[0] )
	{
		Explain( "#GameUI_MustEnterPassword" );
		return false;
	}
	char digestedPW[128];
	HashPassword( newPW, digestedPW );
	engine->Cvar_SetValue( "violence_hblood", 0 );
	engine->Cvar_SetValue( "violence_hgibs", 0 );
	engine->Cvar_SetValue( "violence_ablood", 0 );
	engine->Cvar_SetValue( "violence_agibs", 0 );
	strcpy( m_szGorePW, digestedPW );
	return true;
}

bool CContentControlDialog::DisablePassword( const char *oldPW )
{
	if ( !oldPW[0] )
	{
		Explain( "#GameUI_MustEnterPassword" );
		return false;
	}
	char digestedPW[128];
	HashPassword( oldPW, digestedPW );
	if ( stricmp( m_szGorePW, digestedPW ) )
	{
		Explain( "#GameUI_IncorrectPassword" );
		return false;
	}
	m_szGorePW[0] = 0;
	engine->Cvar_SetValue( "violence_hblood", 1 );
	engine->Cvar_SetValue( "violence_hgibs", 1 );
	engine->Cvar_SetValue( "violence_ablood", 1 );
	engine->Cvar_SetValue( "violence_agibs", 1 );
	return true;
}

void CContentControlDialog::OnCommand( const char *command )
{
	if ( !stricmp( command, "Ok" ) )
	{
		bool canclose = false;
		char pw1[256];
		char pw2[256];
		m_pPassword->GetText( pw1, sizeof( pw1 ) );
		m_pPassword2->GetText( pw2, sizeof( pw2 ) );
		if ( IsPasswordEnabledInDialog() )
			canclose = DisablePassword( pw1 );
		else if ( !strcmp( pw1, pw2 ) )
			canclose = EnablePassword( pw1 );
		else
			Explain( "#GameUI_PasswordsDontMatch" );
		if ( canclose )
			OnClose();
	}
	else if ( !stricmp( command, "Cancel" ) )
		OnClose();
	else
		Frame::OnCommand( command );
}

bool CContentControlDialog::IsPasswordEnabledInDialog()
{
	return m_szGorePW[0] != 0;
}

void CContentControlDialog::UpdateContentControlStatus()
{
	bool enabled = IsPasswordEnabledInDialog();
	m_pStatus->SetText( enabled ? "#GameUI_ContentStatusEnabled" : "#GameUI_ContentStatusDisabled" );
	if ( enabled ) m_pPasswordLabel->SetText( "#GameUI_PasswordDisablePrompt" );
	else m_pPasswordLabel->SetText( "#GameUI_PasswordPrompt" );
	m_pPassword2Label->SetVisible( !enabled );
	m_pPassword2->SetVisible( !enabled );
}

void CContentControlDialog::Activate()
{
	Frame::Activate();
	m_pPassword->SetText( "" );
	m_pPassword->RequestFocus( 0 );
	m_pPassword2->SetText( "" );
	Explain( "" );
	UpdateContentControlStatus();
	input()->SetAppModalSurface( GetVPanel() );
}
