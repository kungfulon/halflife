#include "../../common/compiler.h"
#include "game_controls/ClientScoreBoardDialog.h"
#include "game_controls/iviewport.h"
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
#include "../../common/stricmp.h"

using namespace vgui2;

CClientScoreBoardDialog::CClientScoreBoardDialog( Panel *parent ) : Frame( parent, "ClientScoreBoard", true, false )
{
	m_iNumTeams = 0;
	m_iPlayerIndexSymbol = keyvalues()->GetSymbolForString( "playerIndex" );
	memset( s_VoiceImage, 0, sizeof( s_VoiceImage ) );
	memset( m_TeamInfo, 0, sizeof( m_TeamInfo ) );
	memset( &m_BlankTeamInfo, 0, sizeof( m_BlankTeamInfo ) );
	TrackerImage = 0;
	SetProportional( true );
	SetKeyBoardInputEnabled( false );
	SetMouseInputEnabled( false );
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
	m_iSectionId = 0;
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
	s_VoiceImage[3] = imageList->AddImage( scheme()->GetImage( "gfx/vgui/640_speaker1", true ) );
	s_VoiceImage[4] = imageList->AddImage( scheme()->GetImage( "gfx/vgui/640_speaker2", true ) );
	s_VoiceImage[1] = imageList->AddImage( scheme()->GetImage( "gfx/vgui/640_speaker3", true ) );
	s_VoiceImage[2] = imageList->AddImage( scheme()->GetImage( "gfx/vgui/640_voiceblocked", true ) );
	TrackerImage = imageList->AddImage( scheme()->GetImage( "gfx/vgui/640_scoreboardtracker", true ) );

	for ( int i = 0; i < imageList->GetImageCount(); i++ )
	{
		int wide, tall;
		imageList->GetImage( i )->GetSize( wide, tall );
		imageList->GetImage( i )->SetSize( GetProportionalScaledValue( wide ), GetProportionalScaledValue( tall ) );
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
		if ( !m_TeamInfo[i].scores_overriden )
			m_TeamInfo[i].frags = m_TeamInfo[i].deaths = 0;
		m_TeamInfo[i].ping = m_TeamInfo[i].packetloss = 0;
	}

	for ( i = 1; i < gViewPortInterface->GetClientDllInterface()->GetMaxPlayers(); i++ )
	{
		VGuiLibraryPlayer_t playerInfo = gViewPortInterface->GetClientDllInterface()->GetPlayerInfo( i );
		if ( !playerInfo.name || !playerInfo.teamname )
			continue;

		int j;
		for ( j = 1; j <= m_iNumTeams; j++ )
		{
			if ( !stricmp( playerInfo.teamname, m_TeamInfo[j].name ) )
				break;
		}
		if ( j > m_iNumTeams )
			continue;

		if ( !m_TeamInfo[j].scores_overriden )
		{
			m_TeamInfo[j].frags += playerInfo.frags;
			m_TeamInfo[j].deaths += playerInfo.deaths;
		}
		m_TeamInfo[j].ping += playerInfo.ping;
		m_TeamInfo[j].packetloss += playerInfo.packetloss;
		m_TeamInfo[j].ownteam = playerInfo.thisplayer;
		m_TeamInfo[j].teamnumber = playerInfo.teamnumber;
	}

	for ( i = 1; i <= m_iNumTeams; i++ )
	{
		m_TeamInfo[i].already_drawn = false;
		if ( m_TeamInfo[i].players > 0 )
		{
			m_TeamInfo[i].ping /= m_TeamInfo[i].players;
			m_TeamInfo[i].packetloss /= m_TeamInfo[i].players;
		}
	}

	while ( true )
	{
		int highest_frags = -99999, lowest_deaths = 99999;
		int best_team = 0;
		for ( i = 1; i <= m_iNumTeams; i++ )
		{
			if ( m_TeamInfo[i].players < 1 )
				continue;

			if ( !m_TeamInfo[i].already_drawn && m_TeamInfo[i].frags >= highest_frags )
			{
				if ( m_TeamInfo[i].frags > highest_frags || m_TeamInfo[i].deaths < lowest_deaths )
				{
					best_team = i;
					lowest_deaths = m_TeamInfo[i].deaths;
					highest_frags = m_TeamInfo[i].frags;
				}
			}
		}
		if ( !best_team )
			break;
		m_TeamInfo[best_team].already_drawn = true;
	}
}

void CClientScoreBoardDialog::UpdatePlayerInfo()
{
	int selectedRow = -1;
	m_iSectionId = 0;
	for ( int i = 1; i < gViewPortInterface->GetClientDllInterface()->GetMaxPlayers(); i++ )
	{
		VGuiLibraryPlayer_t playerInfo = gViewPortInterface->GetClientDllInterface()->GetPlayerInfo( i );
		if ( playerInfo.name )
		{
			KeyValues *playerData = new KeyValues( "data" );
			GetPlayerScoreInfo( i, playerData );

			const char *oldName = playerData->GetString( "name" );
			int bufsize = strlen( oldName ) * 2;
			char *newName = (char *)HLSDK_ALLOCA( bufsize );
			gViewPortInterface->MakeSafeName( oldName, newName, bufsize );
			playerData->SetString( "name", newName );

			int itemID = FindItemIDForPlayerIndex( i );
			int sectionID = playerInfo.teamnumber;
			if ( playerInfo.thisplayer )
				selectedRow = itemID;

			if ( itemID == -1 )
				itemID = m_pPlayerList->AddItem( sectionID, playerData );
			else
				m_pPlayerList->ModifyItem( itemID, sectionID, playerData );

			m_pPlayerList->SetItemFgColor( itemID, GetTeamColor( playerInfo.teamnumber ) );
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
	m_pPlayerList->AddColumnToSection( m_iSectionId, "name", "#PlayerName", 0, GetProportionalScaledValue( 160 ), 0 );
	m_pPlayerList->AddColumnToSection( m_iSectionId, "frags", "#PlayerScore", 0, GetProportionalScaledValue( 60 ), 0 );
	m_pPlayerList->AddColumnToSection( m_iSectionId, "deaths", "#PlayerDeath", 0, GetProportionalScaledValue( 60 ), 0 );
	m_pPlayerList->AddColumnToSection( m_iSectionId, "ping", "#PlayerPing", 0, GetProportionalScaledValue( 80 ), 0 );
}

void CClientScoreBoardDialog::AddSection( int teamType, VGuiLibraryTeamInfo_t *team_info )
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
		m_pPlayerList->AddColumnToSection( m_iSectionId, "name", string1, 0, GetProportionalScaledValue( 160 ), 0 );
		kv->SetInt( "frags", team_info->frags );
		kv->SetInt( "deaths", team_info->deaths );
		kv->SetInt( "ping", team_info->ping );
		m_pPlayerList->AddColumnToSection( m_iSectionId, "frags", kv->GetString( "frags" ), 0, GetProportionalScaledValue( 60 ), 0 );
		m_pPlayerList->AddColumnToSection( m_iSectionId, "deaths", kv->GetString( "deaths" ), 0, GetProportionalScaledValue( 60 ), 0 );
		m_pPlayerList->AddColumnToSection( m_iSectionId, "ping", kv->GetString( "ping" ), 0, GetProportionalScaledValue( 80 ), 0 );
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
	VGuiLibraryPlayer_t playerInfo = gViewPortInterface->GetClientDllInterface()->GetPlayerInfo( playerIndex );
	kv->SetInt( "deaths", playerInfo.deaths );
	kv->SetInt( "frags", playerInfo.frags );
	kv->SetInt( "ping", playerInfo.ping );
	kv->SetString( "name", playerInfo.name );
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

void CClientScoreBoardDialog::SetTeamName( int index, const char *name )
{
	if ( index < 0 || index > 4 )
		return;
	if ( m_TeamInfo[index].name )
		free( (void *)m_TeamInfo[index].name );
	m_TeamInfo[index].name = (char *)malloc( strlen( name ) + 1 );
	if ( m_TeamInfo[index].name )
		strcpy( (char *)m_TeamInfo[index].name, name );
}

const char *CClientScoreBoardDialog::GetTeamName( int index )
{
	if ( index < 0 || index > 4 )
		return NULL;
	return m_TeamInfo[index].name;
}

void CClientScoreBoardDialog::SetTeamDetails( int index, int frags, int deaths )
{
	if ( index < 0 || index > 4 )
		return;
	m_TeamInfo[index].scores_overriden = true;
	m_TeamInfo[index].frags = frags;
	m_TeamInfo[index].deaths = deaths;
}

VGuiLibraryTeamInfo_t CClientScoreBoardDialog::GetPlayerTeamInfo( int playerIndex )
{
	if ( playerIndex >= 0 && playerIndex <= 4 )
		return m_TeamInfo[playerIndex];
	return m_BlankTeamInfo;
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
