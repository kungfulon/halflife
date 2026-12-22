#include "CreateMultiplayerGameServerPage.h"
#include "CvarToggleCheckButton.h"
#include "EngineInterface.h"
#include "ModInfo.h"
#include "Random.h"
#include "vgui_controls/ComboBox.h"
#include "vgui_controls/TextEntry.h"
#include "vgui_controls/CheckButton.h"
#include "vgui_controls/Controls.h"
#include "vgui/KeyValues.h"
#include "FileSystem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

using namespace vgui2;

bool CaselessStringLessThan( const CUtlSymbol &lhs, const CUtlSymbol &rhs )
{
	if ( !lhs.IsValid() ) return false;
	if ( !rhs.IsValid() ) return true;
	const char *right = rhs.String();
	return strcasecmp( lhs.String(), right ) < 0;
}

CCreateMultiplayerGameServerPage::CCreateMultiplayerGameServerPage( Panel *parent, const char *name )
	: PropertyPage( parent, name, true )
{
	m_MapNames.SetLessFunc( CaselessStringLessThan );
	m_pMapList = new ComboBox( this, "MapList", 12, false );
	m_pBotQuotaCombo = new TextEntry( this, "BotQuotaCombo" );
	m_pEnableTutorCheck = new CCvarToggleCheckButton( this, "CheckButtonTutor", "#CStrike_Tutor_Enabled", "tutor_enable" );
	m_pEnableBotsCheck = new CheckButton( this, "EnableBotsCheck", "Enable bots" );
	m_pEnableSteamNetworkingCheck = new CheckButton( this, "EnableSteamNetworkingCheck", "Enable Steam Networking" );
	LoadControlSettings( "Resource/CreateMultiplayerGameServerPage.res", NULL );
	LoadMapList();
	if ( strcasecmp( ModInfo().GetGameDescription(), "Condition Zero" ) )
		m_pEnableTutorCheck->SetVisible( false );
	m_szMapName[0] = 0;
	m_szHostName[0] = 0;
	m_szPassword[0] = 0;
	m_iMaxPlayers = engine->GetMaxClients();
	if ( m_iMaxPlayers < 2 ) m_iMaxPlayers = 20;
	SetControlString( "ServerNameEdit", ModInfo().GetGameDescription() );
	SetControlString( "PasswordEdit", engine->pfnGetCvarString( "sv_password" ) );
	char szBuffer[4];
	snprintf( szBuffer, 3, "%d", m_iMaxPlayers );
	szBuffer[3] = 0;
	SetControlString( "MaxPlayersEdit", szBuffer );
}

CCreateMultiplayerGameServerPage::~CCreateMultiplayerGameServerPage()
{
}

void CCreateMultiplayerGameServerPage::OnApplyChanges()
{
	strncpy( m_szHostName, GetControlString( "ServerNameEdit", "Half-Life" ), sizeof( m_szHostName ) );
	strncpy( m_szPassword, GetControlString( "PasswordEdit", "" ), sizeof( m_szPassword ) );
	m_iMaxPlayers = atoi( GetControlString( "MaxPlayersEdit", "8" ) );
	strncpy( m_szMapName, m_pMapList->GetActiveItemUserData()->GetString( "mapname", "" ), sizeof( m_szMapName ) );
	if ( !strcasecmp( ModInfo().GetGameDescription(), "Condition Zero" ) )
		m_pEnableTutorCheck->ApplyChanges();
}

void CCreateMultiplayerGameServerPage::LoadMaps( const char *pszPathID )
{
	FileFindHandle_t findHandle = 0;
	const char *pszMPFilter = ModInfo().GetMPFilter();
	if ( pszMPFilter && !*pszMPFilter ) pszMPFilter = NULL;
	const char *pszFilename = filesystem()->FindFirst( "maps/*.bsp", &findHandle, pszPathID );
	while ( pszFilename )
	{
		char mapname[256];
		{
			const char *str = strstr( pszFilename, "maps" );
			if ( str )
			{
				strncpy( mapname, str + 5, sizeof( mapname ) - 1 );
			}
			else
			{
				strncpy( mapname, pszFilename, sizeof( mapname ) - 1 );
			}
		}
		char *str = strstr( mapname, ".bsp" );
		if ( str ) *str = 0;
		if ( !strcasecmp( ModInfo().GetGameDescription(), "Half-Life" ) )
		{
			if ( ( mapname[0] == 'c' || mapname[0] == 't' ) && mapname[2] == 'a' &&
				(unsigned char)( mapname[1] - '0' ) <= 5 )
				goto nextFile;
			if ( !strncmp( mapname, "hldemo", 6 ) )
				goto nextFile;
		}
		if ( !strcasecmp( ModInfo().GetGameDescription(), "Opposing Force" ) && mapname[0] == 'o' && mapname[1] == 'f' )
			goto nextFile;
		if ( pszMPFilter && strstr( mapname, pszMPFilter ) ) goto nextFile;
		if ( m_MapNames.Find( CUtlSymbol( mapname ) ) == m_MapNames.InvalidIndex() )
			m_MapNames.Insert( CUtlSymbol( mapname ) );
nextFile:
		pszFilename = filesystem()->FindNext( findHandle );
	}
	filesystem()->FindClose( findHandle );
}

void CCreateMultiplayerGameServerPage::LoadMapList()
{
	m_pMapList->DeleteAllItems();
	m_MapNames.RemoveAll();
	m_pMapList->AddItem( "#GameUI_RandomMap", new KeyValues( "data", "mapname", "< Random Map >" ) );
	const char *pathID = "GAME";
	if ( !strcasecmp( ModInfo().GetGameDescription(), "Half-Life" ) ) pathID = NULL;
	LoadMaps( pathID );
	const char *pszFallback = ModInfo().GetFallbackDir();
	if ( pathID && *pszFallback && ModInfo().UseFallbackDirMaps() )
		LoadMaps( "GAME_FALLBACK" );
	LoadMaps( "GAMEDOWNLOAD" );
	for ( int i = m_MapNames.FirstInorder(); i != m_MapNames.InvalidIndex(); i = m_MapNames.NextInorder( i ) )
	{
		m_pMapList->AddItem( m_MapNames[i].String(),
			new KeyValues( "data", "mapname", m_MapNames[i].String() ) );
	}
	m_MapNames.RemoveAll();
	m_pMapList->ActivateItem( 0 );
}

void CCreateMultiplayerGameServerPage::SetBotQuota( int quota )
{
	char szBuffer[32];
	sprintf( szBuffer, "%d", quota );
	m_pBotQuotaCombo->SetText( szBuffer );
}

void CCreateMultiplayerGameServerPage::SetBotsEnabled( bool enabled )
{
	m_pEnableBotsCheck->SetSelected( enabled );
}

int CCreateMultiplayerGameServerPage::GetBotQuota()
{
	char buf[32];
	m_pBotQuotaCombo->GetText( buf, sizeof( buf ) );
	return atoi( buf );
}

bool CCreateMultiplayerGameServerPage::GetBotsEnabled()
{
	return m_pEnableBotsCheck->IsSelected();
}

void CCreateMultiplayerGameServerPage::SetSteamNetworkingEnabled( bool enabled )
{
	m_pEnableSteamNetworkingCheck->SetSelected( enabled );
}

bool CCreateMultiplayerGameServerPage::GetSteamNetworkingEnabled()
{
	return m_pEnableSteamNetworkingCheck->IsSelected();
}

bool CCreateMultiplayerGameServerPage::IsRandomMapSelected()
{
	return !strcasecmp( m_pMapList->GetActiveItemUserData()->GetString( "mapname", "" ), "< Random Map >" );
}

const char *CCreateMultiplayerGameServerPage::GetMapName()
{
	int count = m_pMapList->GetItemCount();
	if ( count <= 1 ) return NULL;
	const char *mapname = m_pMapList->GetActiveItemUserData()->GetString( "mapname", "" );
	if ( !strcmp( mapname, "< Random Map >" ) )
	{
		int which = RandomLong( 1, count - 1 );
		return m_pMapList->GetItemUserData( which )->GetString( "mapname", "" );
	}
	return mapname;
}

void CCreateMultiplayerGameServerPage::SetMap( const char *mapName )
{
	for ( int i = 0; i < m_pMapList->GetItemCount(); ++i )
	{
		if ( m_pMapList->IsItemIDValid( i ) &&
			!strcasecmp( m_pMapList->GetItemUserData( i )->GetString( "mapname", "" ), mapName ) )
		{
			m_pMapList->ActivateItem( i );
			return;
		}
	}
}

void CCreateMultiplayerGameServerPage::OnCheckButtonChecked()
{
	SetControlEnabled( "SkillLevelExpert", m_pEnableBotsCheck->IsSelected() );
	SetControlEnabled( "SkillLevelHard", m_pEnableBotsCheck->IsSelected() );
	SetControlEnabled( "SkillLevelNormal", m_pEnableBotsCheck->IsSelected() );
	SetControlEnabled( "SkillLevelEasy", m_pEnableBotsCheck->IsSelected() );
	SetControlEnabled( "BotQuotaCombo", m_pEnableBotsCheck->IsSelected() );
	SetControlEnabled( "BotDifficultyLabel", m_pEnableBotsCheck->IsSelected() );
	SetControlEnabled( "BotLabel1", m_pEnableBotsCheck->IsSelected() );
	SetControlEnabled( "BotLabel2", m_pEnableBotsCheck->IsSelected() );
}
