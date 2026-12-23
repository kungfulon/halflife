#include "../../../../common/compiler.h"
#include "hud.h"
#include "cl_entity.h"
#include "ClientScoreBoardDialog.h"
#include "iviewport.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/ImageList.h"
#include "vgui/IImage.h"
#include "vgui/ILocalize.h"
#include "vgui/IScheme.h"
#include "vgui/KeyValues.h"
#include "IKeyValues.h"
#include HLSDK_ALLOCA_HEADER
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "../../../../common/stricmp.h"

using namespace vgui2;

hud_player_info_t g_PlayerInfoList[MAX_PLAYERS + 1];
extra_player_info_t g_PlayerExtraInfo[MAX_PLAYERS + 1];
team_info_t g_TeamInfo[MAX_TEAMS + 1];
int g_IsSpectator[MAX_PLAYERS + 1];

CClientScoreBoardDialog::CClientScoreBoardDialog( Panel *parent ) : Frame( parent, "ClientScoreBoard", true, false )
{
	m_iNumTeams = 0;
	m_iPlayerIndexSymbol = keyvalues()->GetSymbolForString( "playerIndex" );
	memset( s_VoiceImage, 0, sizeof( s_VoiceImage ) );
	TrackerImage = 0;
	SetProportional( true );
	SetKeyBoardInputEnabled( false );
	SetMouseInput( false );
	SetSizeable( false );
	SetTitleBarVisible( false );
	SetScheme( "ClientScheme" );

	m_pPlayerList = new SectionedListPanel( this, "PlayerList" );
	m_pPlayerList->SetVerticalScrollbar( false );

	LoadControlSettings( "Resource/UI/ScoreBoard.res", NULL );
	m_iDesiredHeight = GetTall();
	m_pPlayerList->SetVisible( false );
}

CClientScoreBoardDialog::~CClientScoreBoardDialog()
{
}

void CClientScoreBoardDialog::Reset()
{
	m_pPlayerList->DeleteAllItems();
	m_pPlayerList->RemoveAllSections();
	InitScoreboardSections();
}

void CClientScoreBoardDialog::InitScoreboardSections()
{
}

void CClientScoreBoardDialog::ApplySchemeSettings( IScheme *pScheme )
{
	Frame::ApplySchemeSettings( pScheme );
	ImageList *imageList = new ImageList( false );
	s_VoiceImage[0] = 0;
	s_VoiceImage[3] = imageList->AddImage( scheme()->GetImage( "gfx/vgui/640_speaker1", false ) );
	s_VoiceImage[4] = imageList->AddImage( scheme()->GetImage( "gfx/vgui/640_speaker2", false ) );
	s_VoiceImage[1] = imageList->AddImage( scheme()->GetImage( "gfx/vgui/640_speaker3", false ) );
	s_VoiceImage[2] = imageList->AddImage( scheme()->GetImage( "gfx/vgui/640_voiceblocked", false ) );
	TrackerImage = imageList->AddImage( scheme()->GetImage( "gfx/vgui/640_scoreboardtracker", true ) );

	for ( int i = 0; i < imageList->GetImageCount(); i++ )
	{
		int wide, tall;
		imageList->GetImage( i )->GetSize( wide, tall );
		imageList->GetImage( i )->SetSize( scheme()->GetProportionalScaledValue( wide ), scheme()->GetProportionalScaledValue( tall ) );
	}
	m_pPlayerList->SetImageList( imageList, false );
	m_pPlayerList->SetVisible( true );
}

void CClientScoreBoardDialog::Activate( bool spectatorUIVisible )
{
	Frame::Activate();
	SetVisible( true );
	SetMenuButtonVisible( spectatorUIVisible );
	SetMinimizeButtonVisible( spectatorUIVisible );
	SetMaximizeButtonVisible( spectatorUIVisible );
	SetCloseButtonVisible( spectatorUIVisible );
	SetKeyBoardInputEnabled( spectatorUIVisible );
	SetMouseInputEnabled( spectatorUIVisible );
}

void CClientScoreBoardDialog::Update( const char *servername, bool teamplay, bool spectator )
{
	if ( servername )
	{
		SetControlString( "ServerName", servername );
		MoveLabelToFront( "ServerName" );
	}

	if ( !IsVisible() )
		return;

	FillScoreBoard();
	int wide, tall;
	m_pPlayerList->GetContentSize( wide, tall );
	if ( tall > m_iDesiredHeight )
		SetSize( GetWide(), tall );
	else
		SetSize( GetWide(), m_iDesiredHeight );

	MoveToCenterOfScreen();
}

void CClientScoreBoardDialog::UpdateTeamInfo()
{
	int i;
	for ( i = 1; i <= m_iNumTeams; i++ )
	{
		if ( !g_TeamInfo[i].scores_overriden )
			g_TeamInfo[i].frags = g_TeamInfo[i].deaths = 0;
		g_TeamInfo[i].ping = g_TeamInfo[i].packetloss = 0;
	}

	for ( i = 1; i < MAX_PLAYERS; i++ )
	{
		if ( !g_PlayerInfoList[i].name || !g_PlayerExtraInfo[i].teamname[0] )
			continue;

		int j;
		for ( j = 1; j <= m_iNumTeams; j++ )
		{
			if ( !stricmp( g_PlayerExtraInfo[i].teamname, g_TeamInfo[j].name ) )
				break;
		}
		if ( j > m_iNumTeams )
			continue;

		if ( !g_TeamInfo[j].scores_overriden )
		{
			g_TeamInfo[j].frags += g_PlayerExtraInfo[i].frags;
			g_TeamInfo[j].deaths += g_PlayerExtraInfo[i].deaths;
		}
		g_TeamInfo[j].ping += g_PlayerInfoList[i].ping;
		g_TeamInfo[j].packetloss += g_PlayerInfoList[i].packetloss;
		g_TeamInfo[j].ownteam = (g_PlayerInfoList[i].thisplayer != 0);
		g_TeamInfo[j].teamnumber = g_PlayerExtraInfo[i].teamnumber;
	}

	for ( i = 1; i <= m_iNumTeams; i++ )
	{
		g_TeamInfo[i].already_drawn = false;
		if ( g_TeamInfo[i].players > 0 )
		{
			g_TeamInfo[i].ping /= g_TeamInfo[i].players;
			g_TeamInfo[i].packetloss /= g_TeamInfo[i].players;
		}
	}

	while ( true )
	{
		int highest_frags = -99999, lowest_deaths = 99999;
		int best_team = 0;
		for ( i = 1; i <= m_iNumTeams; i++ )
		{
			if ( g_TeamInfo[i].players < 1 )
				continue;

			if ( !g_TeamInfo[i].already_drawn && g_TeamInfo[i].frags >= highest_frags )
			{
				if ( g_TeamInfo[i].frags > highest_frags || g_TeamInfo[i].deaths < lowest_deaths )
				{
					best_team = i;
					lowest_deaths = g_TeamInfo[i].deaths;
					highest_frags = g_TeamInfo[i].frags;
				}
			}
		}
		if ( !best_team )
			break;
		g_TeamInfo[best_team].already_drawn = true;
	}
}

void CClientScoreBoardDialog::UpdatePlayerInfo()
{
	int selectedRow = -1;
	m_iSectionId = 0;
	for ( int i = 1; i < MAX_PLAYERS; i++ )
	{
		cl_entity_t *ent = gEngfuncs.GetEntityByIndex( i );
		if ( ent && g_PlayerInfoList[i].name )
		{
			KeyValues *playerData = new KeyValues( "data" );
			GetPlayerScoreInfo( i, playerData );

			int itemID = FindItemIDForPlayerIndex( i );
			int sectionID = g_PlayerExtraInfo[i].teamnumber;
			if ( !sectionID )
				sectionID = 3;
			if ( g_PlayerInfoList[i].thisplayer )
				selectedRow = itemID;

			if ( itemID == -1 )
				itemID = m_pPlayerList->AddItem( sectionID, playerData );
			else
				m_pPlayerList->ModifyItem( itemID, sectionID, playerData );

			m_pPlayerList->SetItemFgColor( itemID, GetTeamColor( g_PlayerExtraInfo[i].teamnumber ) );
			playerData->deleteThis();
		}
		else
		{
			int itemID = FindItemIDForPlayerIndex( i );
			if ( itemID != -1 )
				m_pPlayerList->RemoveItem( itemID );
		}
	}
	if ( selectedRow != -1 )
		m_pPlayerList->SetSelectedItem( selectedRow );
}

void CClientScoreBoardDialog::RebuildTeams( const char *servername, bool teamplay, bool spectator )
{
}

void CClientScoreBoardDialog::AddHeader()
{
	m_pPlayerList->AddSection( m_iSectionId, "", NULL );
	m_pPlayerList->SetSectionAlwaysVisible( m_iSectionId, true );
	m_pPlayerList->AddColumnToSection( m_iSectionId, "name", "#PlayerName", 0, scheme()->GetProportionalScaledValue( 160 ), 0 );
	m_pPlayerList->AddColumnToSection( m_iSectionId, "frags", "#PlayerScore", 0, scheme()->GetProportionalScaledValue( 60 ), 0 );
	m_pPlayerList->AddColumnToSection( m_iSectionId, "deaths", "#PlayerDeath", 0, scheme()->GetProportionalScaledValue( 60 ), 0 );
	m_pPlayerList->AddColumnToSection( m_iSectionId, "ping", "#PlayerPing", 0, scheme()->GetProportionalScaledValue( 80 ), 0 );
}

void CClientScoreBoardDialog::AddSection( int teamType, team_info_t *team_info )
{
	if ( teamType == 1 )
	{
		KeyValues *kv = new KeyValues( "data" );
		wchar_t *teamName = localize()->Find( team_info->name );
		wchar_t name[64];
		wchar_t string1[1024];
		wchar_t wNumPlayers[6];
		swprintf( wNumPlayers, 6, L"%i", team_info->players );
		if ( !teamName )
		{
			localize()->ConvertANSIToUnicode( team_info->name, name, sizeof( name ) );
			teamName = name;
		}
		if ( team_info->players == 1 )
			localize()->ConstructString( string1, sizeof( string1 ), localize()->Find( "#Player" ), 2, teamName, wNumPlayers );
		else
			localize()->ConstructString( string1, sizeof( string1 ), localize()->Find( "#Players" ), 2, teamName, wNumPlayers );

		m_pPlayerList->AddSection( m_iSectionId, "", StaticPlayerSortFunc );
		m_pPlayerList->AddColumnToSection( m_iSectionId, "name", string1, 0, scheme()->GetProportionalScaledValue( 160 ), 0 );
		kv->SetInt( "frags", team_info->frags );
		kv->SetInt( "deaths", team_info->deaths );
		kv->SetInt( "ping", team_info->ping );
		m_pPlayerList->AddColumnToSection( m_iSectionId, "frags", kv->GetString( "frags" ), 0, scheme()->GetProportionalScaledValue( 60 ), 0 );
		m_pPlayerList->AddColumnToSection( m_iSectionId, "deaths", kv->GetString( "deaths" ), 0, scheme()->GetProportionalScaledValue( 60 ), 0 );
		m_pPlayerList->AddColumnToSection( m_iSectionId, "ping", kv->GetString( "ping" ), 0, scheme()->GetProportionalScaledValue( 80 ), 0 );
		kv->deleteThis();
	}
	else if ( teamType == 2 )
	{
		m_pPlayerList->AddSection( m_iSectionId, "", NULL );
		m_pPlayerList->AddColumnToSection( m_iSectionId, "name", "#Spectators", 0, 100, 0 );
	}
}

bool CClientScoreBoardDialog::StaticPlayerSortFunc( SectionedListPanel *list, int itemID1, int itemID2 )
{
	KeyValues *it1 = list->GetItemData( itemID1 );
	KeyValues *it2 = list->GetItemData( itemID2 );
	int v1 = it1->GetInt( "frags" );
	int v2 = it2->GetInt( "frags" );
	if ( v1 > v2 )
		return true;
	if ( v1 < v2 )
		return false;
	v1 = it1->GetInt( "deaths" );
	v2 = it2->GetInt( "deaths" );
	if ( v1 > v2 )
		return false;
	if ( v1 < v2 )
		return true;
	return itemID1 < itemID2;
}

bool CClientScoreBoardDialog::GetPlayerScoreInfo( int playerIndex, KeyValues *kv )
{
	kv->SetInt( "deaths", g_PlayerExtraInfo[playerIndex].deaths );
	kv->SetInt( "frags", g_PlayerExtraInfo[playerIndex].frags );
	kv->SetInt( "ping", g_PlayerInfoList[playerIndex].ping );
	kv->SetString( "name", g_PlayerInfoList[playerIndex].name );
	kv->SetInt( "playerIndex", playerIndex );
	return true;
}

Color CClientScoreBoardDialog::GetTeamColor( int teamNumber )
{
	switch ( teamNumber )
	{
	case 1: return Color( 255, 64, 64, 255 );
	case 2: return Color( 153, 204, 255, 255 );
	case 3: return Color( 255, 178, 0, 255 );
	case 4: return Color( 153, 255, 153, 255 );
	default: return Color( 204, 204, 204, 255 );
	}
}

void CClientScoreBoardDialog::FillScoreBoard()
{
	UpdateTeamInfo();
	UpdatePlayerInfo();
}

void CClientScoreBoardDialog::DeathMsg( int killer, int victim )
{
}

int CClientScoreBoardDialog::FindItemIDForPlayerIndex( int playerIndex )
{
	for ( int i = 0; i <= m_pPlayerList->GetHighestItemID(); i++ )
	{
		if ( m_pPlayerList->IsItemIDValid( i ) )
		{
			KeyValues *kv = m_pPlayerList->GetItemData( i );
			kv = kv->FindKey( m_iPlayerIndexSymbol );
			if ( kv && kv->GetInt() == playerIndex )
				return i;
		}
	}
	return -1;
}

void CClientScoreBoardDialog::MoveLabelToFront( const char *textEntryName )
{
	Panel *child = FindChildByName( textEntryName, false );
	if ( child )
	{
		Label *label = dynamic_cast<Label *>( child );
		if ( label )
			label->MoveToFront();
	}
}
