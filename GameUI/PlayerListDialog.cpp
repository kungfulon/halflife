#include "PlayerListDialog.h"
#include "vgui_controls/ListPanel.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Controls.h"
#include "vgui/ILocalize.h"
#include "vgui/KeyValues.h"
#include "cl_dll/IGameClientExports.h"
#include "EngineInterface.h"
#include <stdio.h>
#include "../common/stricmp.h"

using namespace vgui2;

IGameClientExports *GameClientExports();

CPlayerListDialog::CPlayerListDialog( Panel *parent ) : Frame( parent, "PlayerListDialog", true, false )
{
	SetMinimumSize( GetProportionalScaledValue( 300 ), GetProportionalScaledValue( 240 ) );
	SetSize( GetProportionalScaledValue( 320 ), GetProportionalScaledValue( 240 ) );
	if ( GameClientExports() )
	{
		wchar_t title[256];
		wchar_t hostname[128];
		localize()->ConvertANSIToUnicode( GameClientExports()->GetServerHostName(), hostname, sizeof( hostname ) );
		localize()->ConstructString( title, sizeof( title ), localize()->Find( "#GameUI_PlayerListDialogTitle" ), 1, hostname );
		SetTitle( title, true );
	}
	else SetTitle( "#GameUI_CurrentPlayers", true );
	m_pMuteButton = new Button( this, "MuteButton", "" );
	m_pPlayerList = new ListPanel( this, "PlayerList" );
	m_pPlayerList->AddColumnHeader( 0, "Name", "#GameUI_PlayerName", GetProportionalScaledValue( 128 ), 0 );
	m_pPlayerList->AddColumnHeader( 1, "Properties", "#GameUI_Properties", GetProportionalScaledValue( 80 ), 0 );
	m_pPlayerList->SetEmptyListText( "#GameUI_NoOtherPlayersInGame" );
	LoadControlSettings( "Resource/PlayerListDialog.res", NULL );
}

CPlayerListDialog::~CPlayerListDialog() {}

void CPlayerListDialog::Activate()
{
	Frame::Activate();
	m_pPlayerList->DeleteAllItems();
	int maxClients = engine->GetMaxClients();
	for ( int i = 1; i <= maxClients; i++ )
	{
		char szPlayerIndex[32];
		sprintf( szPlayerIndex, "%d", i );
		KeyValues *data = new KeyValues( szPlayerIndex );
		const char *playerName = engine->PlayerInfo_ValueForKey( i, "name" );
		if ( !playerName || !*playerName ) continue;
		data->SetString( "Name", playerName );
		data->SetInt( "index", i );
		m_pPlayerList->AddItem( data, 0, false, false );
	}
	RefreshPlayerProperties();
	m_pPlayerList->SetSingleSelectedItem( m_pPlayerList->GetItemIDFromRow( 0 ) );
	OnItemSelected();
}

void CPlayerListDialog::RefreshPlayerProperties()
{
	for ( int i = 0; i <= m_pPlayerList->GetItemCount(); i++ )
	{
		KeyValues *data = m_pPlayerList->GetItem( i );
		if ( !data ) continue;
		int playerIndex = data->GetInt( "index", 0 );
		const char *playerName = engine->PlayerInfo_ValueForKey( playerIndex, "name" );
		if ( !playerName )
		{
			data->SetString( "properties", "Disconnected" );
			continue;
		}
		data->SetString( "name", playerName );
		bool muted = false, friends = false, bot = false;
		if ( GameClientExports() && GameClientExports()->IsPlayerGameVoiceMuted( playerIndex ) )
		{
			muted = true;
		}
		const char *botValue = engine ? engine->PlayerInfo_ValueForKey( playerIndex, "*bot" ) : NULL;
		bot = botValue && !stricmp( "1", botValue );
		if ( bot ) data->SetString( "properties", "CPU Player" );
		else if ( muted ) data->SetString( "properties", "Muted" );
		else data->SetString( "properties", "" );
	}
	m_pPlayerList->RereadAllItems();
}

void CPlayerListDialog::OnCommand( const char *command )
{
	if ( !stricmp( command, "Mute" ) ) ToggleMuteStateOfSelectedUser();
	else Frame::OnCommand( command );
}

void CPlayerListDialog::ToggleMuteStateOfSelectedUser()
{
	KeyValues *data;
	int playerIndex;
	if ( GameClientExports() )
	{
		data = m_pPlayerList->GetItem( m_pPlayerList->GetSelectedItem( 0 ) );
		if ( data )
		{
			playerIndex = data->GetInt( "index", 0 );
			if ( GameClientExports()->IsPlayerGameVoiceMuted( playerIndex ) ) GameClientExports()->UnmutePlayerGameVoice( playerIndex );
			else GameClientExports()->MutePlayerGameVoice( playerIndex );
			RefreshPlayerProperties();
			OnItemSelected();
		}
	}
}

void CPlayerListDialog::OnItemSelected()
{
	RefreshPlayerProperties();
	if ( m_pPlayerList->GetSelectedItemsCount() > 0 )
	{
		KeyValues *data = m_pPlayerList->GetItem( m_pPlayerList->GetSelectedItem( 0 ) );
		const char *botValue = data ? engine->PlayerInfo_ValueForKey( data->GetInt( "index", 0 ), "*bot" ) : NULL;
		bool isValidPlayer = botValue && !stricmp( "1", botValue );
		if ( !engine->PlayerInfo_ValueForKey( data->GetInt( "index", 0 ), "name" ) ) isValidPlayer = true;
		if ( data && !isValidPlayer && GameClientExports() && GameClientExports()->IsPlayerGameVoiceMuted( data->GetInt( "index", 0 ) ) )
			m_pMuteButton->SetText( "#GameUI_UnmuteIngameVoice" );
		else m_pMuteButton->SetText( "#GameUI_MuteIngameVoice" );
		if ( GameClientExports() && !isValidPlayer ) m_pMuteButton->SetEnabled( true );
		else m_pMuteButton->SetEnabled( false );
	}
	else
	{
		m_pMuteButton->SetEnabled( false );
		m_pMuteButton->SetText( "#GameUI_MuteIngameVoice" );
	}
}
