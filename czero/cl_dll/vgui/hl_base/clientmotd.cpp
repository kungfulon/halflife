#include "vgui_controls/Button.h"
#include "clientmotd.h"
#include "iviewport.h"
#include "vgui_controls/HTML.h"
#include "vgui_controls/Controls.h"
#include "vgui/ILocalize.h"
#include "igameuifuncs.h"
#include "FileSystem.h"
#include <wchar.h>
#include "../../../../common/stricmp.h"

using namespace vgui2;

CClientMOTD::CClientMOTD( Panel *parent ) : Frame( parent, "ClientMOTD", true, false )
{
	m_bFileWritten = false;
	strcpy( m_szTempFileName, "Resource/motd_temp.html" );
	MakePopup( true, false );
	SetVisible( false );
	SetTitle( "", true );
	SetScheme( "ClientScheme" );
	SetMoveable( false );
	SetSizeable( false );
	SetProportional( true );

	m_pMessage = new HTML( this, "Message", false, false );
	m_pOK = new Button( this, "ok", "#PropertyDialog_OK" );
	m_pOK->SetCommand( "okay" );
	LoadControlSettings( "Resource/UI/MOTD.res", NULL );
	InvalidateLayout( false, false );
}

CClientMOTD::~CClientMOTD()
{
	if ( filesystem()->FileExists( m_szTempFileName ) )
		filesystem()->RemoveFile( m_szTempFileName, "GAME" );
}

void CClientMOTD::OnCommand( const char *command )
{
	if ( !stricmp( command, "okay" ) )
	{
		if ( filesystem()->FileExists( m_szTempFileName ) )
			filesystem()->RemoveFile( m_szTempFileName, "GAME" );
		Close();
	}
	Frame::OnCommand( command );
}

void CClientMOTD::Activate( const char *title, const char *msg )
{
	Frame::Activate();
	SetTitle( title, false );
	SetControlString( "serverName", title );
	if ( IsURL( msg ) )
		m_pMessage->OpenURL( msg, "", false );
	else
	{
		if ( filesystem()->FileExists( m_szTempFileName ) )
			filesystem()->RemoveFile( m_szTempFileName, "GAME" );
		FileHandle_t f = filesystem()->Open( m_szTempFileName, "w+", "GAME" );
		if ( f )
		{
			filesystem()->Write( msg, strlen( msg ), f );
			filesystem()->Close( f );
			char localURL[4103];
			strcpy( localURL, "file:///" );
			filesystem()->GetLocalPath( m_szTempFileName, localURL + strlen( localURL ), sizeof(localURL) + strlen( localURL ) );
			m_pMessage->OpenURL( localURL, "", false );
		}
	}
	SetVisible( true );
}

void CClientMOTD::Activate( const wchar_t *title, const wchar_t *msg )
{
	Frame::Activate();
	SetTitle( title, false );
	SetLabelText( "serverName", title );
	char ansiURL[256];
	localize()->ConvertUnicodeToANSI( msg, ansiURL, sizeof(ansiURL) );
	if ( IsURL( ansiURL ) )
		m_pMessage->OpenURL( ansiURL, "", false );
	else
	{
		if ( filesystem()->FileExists( m_szTempFileName ) )
			filesystem()->RemoveFile( m_szTempFileName, "GAME" );
		FileHandle_t f = filesystem()->Open( m_szTempFileName, "w+", "GAME" );
		if ( f )
		{
			// The wide overload uses a character count for Write and adds the URL prefix length.
			filesystem()->Write( msg, wcslen( msg ), f );
			filesystem()->Close( f );
			char localURL[4103];
			strcpy( localURL, "file:///" );
			filesystem()->GetLocalPath( m_szTempFileName, localURL + strlen( localURL ), sizeof(localURL) + strlen( localURL ) );
			m_pMessage->OpenURL( localURL, "", false );
		}
	}
	SetVisible( true );
}

void CClientMOTD::SetLabelText( const char *textEntryName, const wchar_t *text )
{
	Label *entry = dynamic_cast<Label *>( FindChildByName( textEntryName, false ) );
	if ( entry )
		entry->SetText( text );
}

void CClientMOTD::OnKeyCodeTyped( KeyCode key )
{
	Frame::OnKeyCodeTyped( key );
	if ( key == KEY_SPACE )
		OnCommand( "okay" );
}

bool CClientMOTD::IsURL( const char *str )
{
	bool isUrl = false;
	if ( strlen( str ) > 7 &&
		str[0] == 'h' && str[1] == 't' && str[2] == 't' && str[3] == 'p' &&
		str[4] == ':' && str[5] == '/' && str[6] == '/' )
		isUrl = true;
	return isUrl;
}
