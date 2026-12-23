#include "game_controls/clientmotd.h"
#include "game_controls/iviewport.h"
#include "vgui_controls/HTML.h"
#include "vgui_controls/Controls.h"
#include "vgui/ILocalize.h"
#include "igameuifuncs.h"
#include "FileSystem.h"
#include <wchar.h>
#include "../../common/stricmp.h"

using namespace vgui2;

extern IGameUIFuncs *gameuifuncs;

class ClientMOTDHTML : public HTML
{
public:
	ClientMOTDHTML( Panel *parent, const char *name, bool scrollbars ) : HTML( parent, name, scrollbars, false ) {}
	virtual ~ClientMOTDHTML() {}

	virtual bool OnStartURL( const char *url, const char *target, bool first )
	{
		return strnicmp( "steam://", url, 8 ) != 0;
	}
};

CClientMOTD::CClientMOTD( Panel *parent ) : Frame( parent, "ClientMOTD", true, false )
{
	m_bFileWritten = false;
	strcpy( m_szTempFileName, "motd_temp.html" );
	m_iScoreBoardKey = 0;
	SetTitle( "", true );
	SetScheme( "ClientScheme" );
	SetMoveable( false );
	SetSizeable( false );
	SetProportional( true );

	m_pMessage = new ClientMOTDHTML( this, "Message", false );
	LoadControlSettings( "Resource/UI/MOTD.res", NULL );
	InvalidateLayout( false, false );
	m_pServerName = new Label( this, "serverName", "" );
}

CClientMOTD::~CClientMOTD()
{
	if ( filesystem()->FileExists( m_szTempFileName ) )
		filesystem()->RemoveFile( m_szTempFileName, "GAMECONFIG" );
}

void CClientMOTD::OnCommand( const char *command )
{
	if ( !stricmp( command, "okay" ) )
	{
		if ( filesystem()->FileExists( m_szTempFileName ) )
			filesystem()->RemoveFile( m_szTempFileName, "GAMECONFIG" );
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
		m_pMessage->OpenURL( msg, NULL, false );
	else
	{
		if ( filesystem()->FileExists( m_szTempFileName ) )
			filesystem()->RemoveFile( m_szTempFileName, "GAMECONFIG" );
		if ( strstr( msg, "img src=\"view-source:" ) || strstr( msg, "<style>;@/*" ) )
			return;

		FileHandle_t f = filesystem()->Open( m_szTempFileName, "w+", "GAMECONFIG" );
		if ( f )
		{
			filesystem()->Write( msg, strlen( msg ), f );
			filesystem()->Close( f );
			char localURL[4103];
			strcpy( localURL, "file:///" );
			filesystem()->GetLocalPath( m_szTempFileName, localURL + strlen( localURL ), sizeof(localURL) - strlen( localURL ) );
			m_pMessage->OpenURL( localURL, NULL, false );
		}
	}
	if ( !m_iScoreBoardKey )
		m_iScoreBoardKey = gameuifuncs->GetVGUI2KeyCodeForBind( "showscores" );
}

void CClientMOTD::Activate( const wchar_t *title, const wchar_t *msg )
{
	Frame::Activate();
	SetTitle( title, false );
	m_pServerName->SetText( title );
	char ansiURL[256];
	localize()->ConvertUnicodeToANSI( msg, ansiURL, sizeof(ansiURL) );
	if ( IsURL( ansiURL ) )
		m_pMessage->OpenURL( ansiURL, NULL, false );
	else
	{
		if ( filesystem()->FileExists( m_szTempFileName ) )
			filesystem()->RemoveFile( m_szTempFileName, "GAMECONFIG" );
		FileHandle_t f = filesystem()->Open( m_szTempFileName, "w+", "GAMECONFIG" );
		if ( f )
		{
			// The wide overload uses a character count for Write and adds the URL prefix length.
			filesystem()->Write( msg, wcslen( msg ), f );
			filesystem()->Close( f );
			char localURL[4103];
			strcpy( localURL, "file:///" );
			filesystem()->GetLocalPath( m_szTempFileName, localURL + strlen( localURL ), sizeof(localURL) + strlen( localURL ) );
			m_pMessage->OpenURL( localURL, NULL, false );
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
	if ( key == KEY_SPACE || key == KEY_PAD_ENTER )
		OnCommand( "okay" );
	else if ( m_iScoreBoardKey && m_iScoreBoardKey == key )
	{
		if ( !gViewPortInterface->IsScoreBoardVisible() )
		{
			gViewPortInterface->HideBackGround();
			gViewPortInterface->ShowScoreBoard();
			SetVisible( false );
		}
	}
	else
		Frame::OnKeyCodeTyped( key );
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
