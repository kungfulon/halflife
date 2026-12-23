#include "CreateMultiplayerGameDialog.h"
#include "CreateMultiplayerGameServerPage.h"
#include "CreateMultiplayerGameGameplayPage.h"
#include "CreateMultiplayerGameBotPage.h"
#include "EngineInterface.h"
#include "ModInfo.h"
#include "Taskbar.h"
#include "vgui_controls/RadioButton.h"
#include "vgui_controls/Controls.h"
#include "vgui/ILocalize.h"
#include "vgui/KeyValues.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../common/stricmp.h"

using namespace vgui2;

CCreateMultiplayerGameDialog::CCreateMultiplayerGameDialog( Panel *parent )
	: PropertyDialog( parent, "CreateMultiplayerGameDialog" )
{
	SetHDProportional( true );
	SetSize( GetProportionalScaledValue( 448 ), GetProportionalScaledValue( 460 ) );
	m_bBotsEnabled = false;
	if ( !stricmp( ModInfo().GetGameDescription(), "Condition Zero" ) ) m_bBotsEnabled = true;
	SetCloseSound( "sound/UI/launch_dnmenu1.wav" );
	g_pTaskbar->AddTask( GetVPanel() );
	SetTitle( "#GameUI_CreateServer", true );
	SetOKButtonText( "#GameUI_Start" );
	m_pServerPage = new CCreateMultiplayerGameServerPage( this, "ServerPage" );
	m_pGameplayPage = NULL;
	m_pBotPage = NULL;
	AddPage( m_pServerPage, "#GameUI_Server" );
	m_pGameplayPage = new CCreateMultiplayerGameGameplayPage( this, "GameplayPage" );
	AddPage( m_pGameplayPage, "#GameUI_Game" );
	m_pBotSavedData = new KeyValues( "CSBotConfig" );
	if ( !m_pBotSavedData->LoadFromFile( filesystem(), "CSBotConfig.vdf", "CONFIG" ) )
	{
		m_pBotSavedData->SetString( "bot_difficulty", "0" );
		m_pBotSavedData->SetString( "bot_join_after_player", "1" );
		m_pBotSavedData->SetString( "bot_allow_rogues", "1" );
		m_pBotSavedData->SetString( "bot_allow_pistols", "1" );
		m_pBotSavedData->SetString( "bot_allow_shotguns", "1" );
		m_pBotSavedData->SetString( "bot_allow_sub_machine_guns", "1" );
		m_pBotSavedData->SetString( "bot_allow_machine_guns", "1" );
		m_pBotSavedData->SetString( "bot_allow_rifles", "1" );
		m_pBotSavedData->SetString( "bot_allow_snipers", "1" );
		m_pBotSavedData->SetString( "bot_allow_grenades", "1" );
		m_pBotSavedData->SetString( "bot_allow_shield", "1" );
		m_pBotSavedData->SetString( "bot_join_team", "any" );
		m_pBotSavedData->SetString( "bot_quota", "9" );
		m_pBotSavedData->SetString( "bot_defer_to_human", "0" );
		m_pBotSavedData->SetString( "bot_chatter", "normal" );
	}
	if ( !stricmp( ModInfo().GetGameDescription(), "Condition Zero" ) )
	{
		m_pBotPage = new CCreateMultiplayerGameBotPage( this, "BotPage", m_pBotSavedData );
		AddPage( m_pBotPage, "#GameUI_CPUPlayerOptions" );
	}
	engine->pfnGetCvarFloat( "bot_difficulty" );
	int botDiff;
	if ( engine->pfnGetCvarPointer( "bot_difficulty" ) ) botDiff = (int)engine->pfnGetCvarFloat( "bot_difficulty" );
	else botDiff = m_pBotSavedData->GetInt( "bot_difficulty", 0 );
	if ( engine->pfnGetCvarPointer( "bot_quota" ) ) m_pServerPage->SetBotQuota( (int)engine->pfnGetCvarFloat( "bot_quota" ) );
	else m_pServerPage->SetBotQuota( atoi( m_pBotSavedData->GetString( "bot_quota", "" ) ) );
	if ( m_bBotsEnabled ) m_pServerPage->SetBotsEnabled( botDiff >= 0 );
	else
	{
		m_pServerPage->SetBotsEnabled( false );
		botDiff = -1;
	}
	if ( engine->pfnGetCvarPointer( "sv_use_steam_networking" ) )
		m_pServerPage->SetSteamNetworkingEnabled( (int)engine->pfnGetCvarFloat( "sv_use_steam_networking" ) != 0 );
	const char *startMap = m_pBotSavedData->GetString( "map", "" );
	if ( startMap[0] ) m_pServerPage->SetMap( startMap );
	static const char *buttonName[] = { "SkillLevelEasy", "SkillLevelNormal", "SkillLevelHard", "SkillLevelExpert" };
	botDiff = botDiff > 3 ? 3 : botDiff;
	if ( botDiff < 0 ) botDiff = 0;
	RadioButton *button = (RadioButton *)m_pServerPage->FindChildByName( buttonName[botDiff], false );
	if ( button ) button->SetSelected( true );
}

CCreateMultiplayerGameDialog::~CCreateMultiplayerGameDialog()
{
	if ( m_pBotSavedData )
	{
		m_pBotSavedData->deleteThis();
		m_pBotSavedData = NULL;
	}
}

void CCreateMultiplayerGameDialog::SetTitle( const char *title, bool surfaceTitle )
{
	Frame::SetTitle( title, surfaceTitle );
	if ( g_pTaskbar )
	{
		wchar_t w_szTitle[1024];
		wchar_t *localized = localize()->Find( title );
		if ( !localized )
		{
			localize()->ConvertANSIToUnicode( title, w_szTitle, sizeof( w_szTitle ) );
			localized = w_szTitle;
		}
		g_pTaskbar->SetTitle( GetVPanel(), localized );
	}
}

void CCreateMultiplayerGameDialog::OnOK()
{
	PropertyDialog::OnOK();
	if ( !m_pGameplayPage ) m_pGameplayPage = new CCreateMultiplayerGameGameplayPage( this, "GameplayPage" );
	char szMapName[64], szHostName[64], szPassword[64];
	strncpy( szMapName, m_pServerPage->GetMapName(), sizeof( szMapName ) );
	strncpy( szHostName, m_pGameplayPage->GetHostName(), sizeof( szHostName ) );
	strncpy( szPassword, m_pGameplayPage->GetPassword(), sizeof( szPassword ) );
	char szMapCommand[1024];
	if ( m_bBotsEnabled )
	{
		float botSkill = -1;
		if ( m_pServerPage->GetBotsEnabled() )
		{
			if ( m_pServerPage->GetControlInt( "SkillLevelEasy", 0 ) ) botSkill = 0;
			if ( m_pServerPage->GetControlInt( "SkillLevelNormal", 0 ) ) botSkill = 1;
			if ( m_pServerPage->GetControlInt( "SkillLevelHard", 0 ) ) botSkill = 2;
			if ( m_pServerPage->GetControlInt( "SkillLevelExpert", 0 ) ) botSkill = 3;
		}
		m_pBotSavedData->SetInt( "bot_difficulty", (int)botSkill );
		if ( m_pBotPage ) m_pBotPage->UpdateKeys( m_pBotSavedData );
		m_pBotSavedData->SetInt( "bot_quota", m_pServerPage->GetBotQuota() );
		if ( m_pBotSavedData->GetInt( "bot_difficulty", 0 ) < 0 ) m_pBotSavedData->SetInt( "bot_quota", 0 );
		if ( m_pServerPage->IsRandomMapSelected() )
			m_pBotSavedData->SetString( "map", "" );
		else
			m_pBotSavedData->SetString( "map", szMapName );
		m_pBotSavedData->SaveToFile( filesystem(), "CSBotConfig.vdf", "CONFIG" );
		bool bSteamNetworking = m_pServerPage->GetSteamNetworkingEnabled();
		sprintf( szMapCommand,
			"disconnect\nsv_lan %d\nsv_use_steam_networking %d\nsetmaster enable\nmaxplayers %i\n"
			"sv_password \"%s\"\nhostname \"%s\"\ncd fadeout\nmap %s\n",
			bSteamNetworking ? 0 : 1, bSteamNetworking ? 1 : 0, m_pGameplayPage->GetMaxPlayers(), szPassword, szHostName, szMapName );
		engine->pfnClientCmd( szMapCommand );
		engine->pfnClientCmd( "wait\nwait\n" );
		for ( KeyValues *key = m_pBotSavedData->GetFirstSubKey(); key; key = key->GetNextKey() )
		{
			if ( !stricmp( key->GetName(), "map" ) ) continue;
			static char buffer[128];
			if ( key->GetDataType() == KeyValues::TYPE_STRING ) sprintf( buffer, "%s \"%s\"\n", key->GetName(), key->GetString() );
			else sprintf( buffer, "%s %d\n", key->GetName(), key->GetInt() );
			engine->pfnClientCmd( buffer );
		}
		engine->pfnClientCmd( "mp_autoteambalance 0\n" );
		engine->pfnClientCmd( "mp_limitteams 0\n" );
	}
	else
	{
		bool bSteamNetworking = m_pServerPage->GetSteamNetworkingEnabled();
		sprintf( szMapCommand,
			"disconnect\nsv_lan %d\nsv_use_steam_networking %d\nsetmaster enable\nmaxplayers %i\n"
			"sv_password \"%s\"\nhostname \"%s\"\ncd fadeout\nmap %s\n",
			bSteamNetworking ? 0 : 1, bSteamNetworking ? 1 : 0, m_pGameplayPage->GetMaxPlayers(), szPassword, szHostName, szMapName );
		engine->pfnClientCmd( szMapCommand );
		engine->pfnClientCmd( "wait\nwait\n" );
	}
}

void CCreateMultiplayerGameDialog::OnClose()
{
	MarkForDeletion();
	Frame::OnClose();
}
