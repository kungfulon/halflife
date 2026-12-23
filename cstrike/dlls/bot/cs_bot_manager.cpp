#include "extdll.h"
#include "../../../common/compiler.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "gamerules.h"
#include "debug.h"
#include "cs_bot.h"

CBotManager *TheBots;

bool CCSBotManager::m_isLearningMap;
bool CCSBotManager::m_isAnalysisRequested;
bool CCSBotManager::m_isMapDataLoaded;
NavEditCmdType CCSBotManager::m_editCmd;
extern cvar_t humans_join_team;

extern TeamName SelectDefaultTeam( void );
extern void ClientPutInServer( edict_t *pEntity );
extern BOOL HandleMenu_ChooseTeam( CBasePlayer *player, int slot );
extern void HandleMenu_ChooseAppearance( CBasePlayer *player, int slot );

CCSBotManager::CCSBotManager( void )
{
	m_flNextCVarCheck = 0;
	m_zoneCount = 0;
	SetLooseBomb( NULL );
	m_isBombPlanted = false;
	m_bombDefuser = NULL;
	m_isLearningMap = false;
	m_isAnalysisRequested = false;
	m_editCmd = EDIT_NONE;
	m_navPlace = 0;
	m_roundStartTimestamp = 0;
	m_bServerActive = false;

	TheBotPhrases = new BotPhraseManager;
	TheBotPhrases->Initialize( "BotChatter.db", 0 );

	TheBotProfiles = new BotProfileManager;
	TheBotProfiles->FindVoiceBankIndex( "BotChatter.db" );

	const char *filename;
	if ( g_engfuncs.pfnIsCareerMatch() )
		filename = "MissionPacks/BotPackList.db";
	else
		filename = "BotPackList.db";

	int dataLength;
	char *dataPointer = (char *)LOAD_FILE_FOR_ME( (char *)filename, &dataLength );
	if ( !dataPointer )
		TheBotProfiles->Init( "BotProfile.db" );
	else
	{
		const char *dataFile = SharedParse( dataPointer );
		const char *token;
		while ( dataFile )
		{
			token = SharedGetToken();
			char *clone = CloneString( token );
			TheBotProfiles->Init( clone );
			delete[] clone;
			dataFile = SharedParse( dataFile );
		}

		FREE_FILE( dataPointer );
	}

	const BotProfileManager::VoiceBankList *pVoiceBanks = TheBotProfiles->GetVoiceBanks();
	for ( int i = 1; i < pVoiceBanks->size(); ++i )
		TheBotPhrases->Initialize( (*pVoiceBanks)[i], i );
}

void CCSBotManager::RestartRound( void )
{
	CBotManager::RestartRound();

	SetLooseBomb( NULL );
	m_isBombPlanted = false;
	m_earliestBombPlantTimestamp = gpGlobals->time + RANDOM_FLOAT( 10.0f, 30.0f );
	m_bombDefuser = NULL;
	m_editCmd = EDIT_NONE;
	ResetRadioMessageTimestamps();
	m_lastSeenEnemyTimestamp = -9999.9f;
	m_roundStartTimestamp = gpGlobals->time + CVAR_GET_FLOAT( "mp_freezetime" );

	const float defenseRushChance = 33.3f;
	m_isDefenseRushing = RANDOM_FLOAT( 0.0f, 100.0f ) <= defenseRushChance;

	TheBotPhrases->OnRoundRestart();

	m_isRoundOver = false;
	m_isRespawnStarted = false;
	m_canRespawn = true;
}

void UTIL_DrawBox( Extent *extent, int lifetime, int red, int green, int blue )
{
	Vector v[8];
	v[0].x = extent->lo.x; v[0].y = extent->lo.y; v[0].z = extent->lo.z;
	v[1].x = extent->hi.x; v[1].y = extent->lo.y; v[1].z = extent->lo.z;
	v[2].x = extent->hi.x; v[2].y = extent->hi.y; v[2].z = extent->lo.z;
	v[3].x = extent->lo.x; v[3].y = extent->hi.y; v[3].z = extent->lo.z;
	v[4].x = extent->lo.x; v[4].y = extent->lo.y; v[4].z = extent->hi.z;
	v[5].x = extent->hi.x; v[5].y = extent->lo.y; v[5].z = extent->hi.z;
	v[6].x = extent->hi.x; v[6].y = extent->hi.y; v[6].z = extent->hi.z;
	v[7].x = extent->lo.x; v[7].y = extent->hi.y; v[7].z = extent->hi.z;

	static const int edge[] =
	{
		1, 2, 3, 4, -1,
		5, 6, 7, 8, -5,
		1, -5, 2, -6, 3, -7, 4, -8, 0
	};

	Vector from, to;
	bool restart = true;
	for ( int i = 0; edge[i]; ++i )
	{
		if ( restart )
		{
			from = v[edge[i]-1];
			restart = false;
		}
		else
		{
			int index = edge[i];
			if ( index < 0 )
			{
				restart = true;
				index = -index;
			}

			to = v[index-1];
			UTIL_DrawBeamPoints( from, to, lifetime, red, green, blue );
			UTIL_DrawBeamPoints( to, from, lifetime, red, green, blue );
			from = to;
		}
	}
}

void CCSBotManager::StartFrame( void )
{
	CBotManager::StartFrame();
	MonitorBotCVars();

	if ( cv_bot_debug.value == 5 )
	{
		for ( int z = 0; z < m_zoneCount; ++z )
			UTIL_DrawBox( &m_zone[z].m_extent, 1, 255, 100, 0 );
	}
}

bool CCSBotManager::IsWeaponUseable( CBasePlayerItem *item )
{
	if ( !item )
		return false;
	if ( item->m_iId == WEAPON_C4 )
		return true;

	int weaponClass = WeaponIDToWeaponClass( item->m_iId );
	// The server tests the shotgun class again after rifles.
	if ( ( !AllowShotguns() && weaponClass == WEAPONCLASS_SHOTGUN ) ||
		 ( !AllowMachineGuns() && weaponClass == WEAPONCLASS_MACHINEGUN ) ||
		 ( !AllowRifles() && weaponClass == WEAPONCLASS_RIFLE ) ||
		 ( !AllowShotguns() && weaponClass == WEAPONCLASS_SHOTGUN ) ||
		 ( !AllowSnipers() && weaponClass == WEAPONCLASS_SNIPERRIFLE ) ||
		 ( !AllowSubMachineGuns() && weaponClass == WEAPONCLASS_SUBMACHINEGUN ) ||
		 ( !AllowTacticalShield() && item->m_iId == WEAPON_SHIELDGUN ) ||
		 ( !AllowPistols() && weaponClass == WEAPONCLASS_PISTOL ) ||
		 ( !AllowGrenades() && weaponClass == WEAPONCLASS_GRENADE ) )
		return false;

	return true;
}

bool CCSBotManager::IsOnDefense( const CBasePlayer *player ) const
{
	switch ( m_gameScenario )
	{
	case SCENARIO_RESCUE_HOSTAGES:
		return player->m_iTeam == TERRORIST;
	case SCENARIO_ESCORT_VIP:
		return player->m_iTeam == TERRORIST;
	case SCENARIO_DEFUSE_BOMB:
		return player->m_iTeam == CT;
	}

	return false;
}

bool CCSBotManager::IsOnOffense( const CBasePlayer *player ) const
{
	return !IsOnDefense( player );
}

void CCSBotManager::ServerActivate( void )
{
	DestroyNavigationMap();
	m_isMapDataLoaded = false;
	m_zoneCount = 0;
	m_gameScenario = SCENARIO_DEATHMATCH;
	ValidateMapData();
	RestartRound();
	m_isLearningMap = false;
	m_isAnalysisRequested = false;
	m_bServerActive = true;

	AddServerCommands();
	TheBotPhrases->OnMapChange();
}

void CCSBotManager::AddServerCommand( const char *cmd )
{
	g_engfuncs.pfnAddServerCommand( (char *)cmd, Bot_ServerCommand );
}

void CCSBotManager::AddServerCommands( void )
{
	static bool fFirstTime = true;
	if ( !fFirstTime )
		return;
	fFirstTime = false;

	if ( !UTIL_IsGame( "czero" ) )
		return;

	AddServerCommand( "bot_about" );
	AddServerCommand( "bot_add" );
	AddServerCommand( "bot_add_t" );
	AddServerCommand( "bot_add_ct" );
	AddServerCommand( "bot_kill" );
	AddServerCommand( "bot_kick" );
	AddServerCommand( "bot_knives_only" );
	AddServerCommand( "bot_pistols_only" );
	AddServerCommand( "bot_snipers_only" );
	AddServerCommand( "bot_all_weapons" );
	AddServerCommand( "entity_dump" );
	AddServerCommand( "bot_nav_delete" );
	AddServerCommand( "bot_nav_split" );
	AddServerCommand( "bot_nav_merge" );
	AddServerCommand( "bot_nav_mark" );
	AddServerCommand( "bot_nav_begin_area" );
	AddServerCommand( "bot_nav_end_area" );
	AddServerCommand( "bot_nav_connect" );
	AddServerCommand( "bot_nav_disconnect" );
	AddServerCommand( "bot_nav_splice" );
	AddServerCommand( "bot_nav_crouch" );
	AddServerCommand( "bot_nav_jump" );
	AddServerCommand( "bot_nav_precise" );
	AddServerCommand( "bot_nav_no_jump" );
	AddServerCommand( "bot_nav_analyze" );
	AddServerCommand( "bot_nav_strip" );
	AddServerCommand( "bot_nav_save" );
	AddServerCommand( "bot_nav_load" );
	AddServerCommand( "bot_nav_use_place" );
	AddServerCommand( "bot_nav_place_floodfill" );
	AddServerCommand( "bot_nav_place_pick" );
	AddServerCommand( "bot_nav_toggle_place_mode" );
	AddServerCommand( "bot_nav_toggle_place_painting" );
	AddServerCommand( "bot_goto_mark" );
	AddServerCommand( "bot_memory_usage" );
	AddServerCommand( "bot_nav_mark_unnamed" );
	AddServerCommand( "bot_nav_warp" );
	AddServerCommand( "bot_nav_corner_select" );
	AddServerCommand( "bot_nav_corner_raise" );
	AddServerCommand( "bot_nav_corner_lower" );
	AddServerCommand( "bot_nav_check_consistency" );
}

void CCSBotManager::ServerDeactivate( void )
{
	m_bServerActive = false;
}

void CCSBotManager::ClientDisconnect( CBasePlayer *pPlayer )
{
	if ( !pPlayer )
		return;
	if ( !pPlayer->IsBot() )
		return;

	CCSBot *pBot = static_cast<CCSBot *>( pPlayer );
	pBot->Disconnect();

	edict_t *edict = pPlayer->edict();
	if ( pPlayer->pev->classname )
		RemoveEntityHashValue( pPlayer->pev, STRING( pPlayer->pev->classname ), CLASSNAME );

	FREE_PRIVATE( pPlayer->edict() );

	pPlayer = GetClassPtr( (CBasePlayer *)VARS( edict ) );
	AddEntityHashValue( pPlayer->pev, STRING( pPlayer->pev->classname ), CLASSNAME );
	pPlayer->pev->flags = FL_DORMANT;
}

void PrintAllEntities( void )
{
	edict_t *edict;
	for ( int i = 1; i < gpGlobals->maxEntities; ++i )
	{
		edict = INDEXENT( i );
		if ( edict && edict->v.classname )
			CONSOLE_ECHO( "  %s\n", STRING( edict->v.classname ) );
	}
}

void CCSBotManager::ServerCommand( const char *pcmd )
{
	if ( !m_bServerActive )
		return;
	if ( !UTIL_IsGame( "czero" ) )
		return;

	if ( FStrEq( pcmd, "bot_about" ) )
	{
		const char *msg =
			"\n--------------------------------------------------------------------------\n"
			"The Official Counter-Strike Bot V%d.%02d\n"
			"Created by Michael S. Booth\n"
			"Web: www.turtlerockstudios.com\\csbot\n"
			"E-mail: csbot@turtlerockstudios.com\n"
			"--------------------------------------------------------------------------\n\n";
		char buffer[400];
		sprintf( buffer, msg, 1, 50 );
		CONSOLE_ECHO( buffer );
		HintMessageToAllPlayers( buffer );
	}
	else if ( FStrEq( pcmd, "bot_add" ) )
	{
		BotAddCommand( BOT_TEAM_ANY, true );
	}
	else if ( FStrEq( pcmd, "bot_add_t" ) )
	{
		BotAddCommand( BOT_TEAM_T, true );
	}
	else if ( FStrEq( pcmd, "bot_add_ct" ) )
	{
		BotAddCommand( BOT_TEAM_CT, true );
	}
	else if ( FStrEq( pcmd, "bot_kill" ) )
	{
		bool killThemAll = false;
		if ( CMD_ARGC() == 1 || !stricmp( CMD_ARGV( 1 ), "all" ) )
			killThemAll = true;

		for ( int iIndex = 1; iIndex <= gpGlobals->maxClients; ++iIndex )
		{
			CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( iIndex );
			if ( !pPlayer )
				continue;

			if ( FNullEnt( pPlayer->pev ) )
				continue;

			const char *name = STRING( pPlayer->pev->netname );
			if ( !name[0] )
				continue;

			if ( !pPlayer->IsBot() )
				continue;

			if ( killThemAll || !stricmp( CMD_ARGV( 1 ), name ) )
			{
				pPlayer->TakeDamage( pPlayer->pev, pPlayer->pev, 9999.9f, DMG_CRUSH );
			}
		}
	}
	else if ( FStrEq( pcmd, "bot_kick" ) )
	{
		bool kickThemAll = false;
		if ( CMD_ARGC() == 1 || !stricmp( CMD_ARGV( 1 ), "all" ) )
			kickThemAll = true;

		for ( int iIndex = 1; iIndex <= gpGlobals->maxClients; ++iIndex )
		{
			CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( iIndex );
			if ( !pPlayer )
				continue;

			if ( FNullEnt( pPlayer->pev ) )
				continue;

			const char *name = STRING( pPlayer->pev->netname );
			if ( !name[0] )
				continue;

			if ( !pPlayer->IsBot() )
				continue;

			if ( kickThemAll || !stricmp( CMD_ARGV( 1 ), name ) )
			{
				SERVER_COMMAND( UTIL_VarArgs( "kick \"%s\"\n", STRING( pPlayer->pev->netname ) ) );
				CVAR_SET_FLOAT( "bot_quota", cv_bot_quota.value - 1 );
			}
		}

		if ( kickThemAll || cv_bot_quota.value < 0 )
			CVAR_SET_FLOAT( "bot_quota", 0 );
	}
	else if ( FStrEq( pcmd, "bot_knives_only" ) )
	{
		CVAR_SET_FLOAT( "bot_allow_pistols", 0 );
		CVAR_SET_FLOAT( "bot_allow_shotguns", 0 );
		CVAR_SET_FLOAT( "bot_allow_sub_machine_guns", 0 );
		CVAR_SET_FLOAT( "bot_allow_rifles", 0 );
		CVAR_SET_FLOAT( "bot_allow_machine_guns", 0 );
		CVAR_SET_FLOAT( "bot_allow_grenades", 0 );
		CVAR_SET_FLOAT( "bot_allow_snipers", 0 );
		CVAR_SET_FLOAT( "bot_allow_shield", 0 );
	}
	else if ( FStrEq( pcmd, "bot_pistols_only" ) )
	{
		CVAR_SET_FLOAT( "bot_allow_pistols", 1 );
		CVAR_SET_FLOAT( "bot_allow_shotguns", 0 );
		CVAR_SET_FLOAT( "bot_allow_sub_machine_guns", 0 );
		CVAR_SET_FLOAT( "bot_allow_rifles", 0 );
		CVAR_SET_FLOAT( "bot_allow_machine_guns", 0 );
		CVAR_SET_FLOAT( "bot_allow_grenades", 0 );
		CVAR_SET_FLOAT( "bot_allow_snipers", 0 );
		CVAR_SET_FLOAT( "bot_allow_shield", 0 );
	}
	else if ( FStrEq( pcmd, "bot_snipers_only" ) )
	{
		CVAR_SET_FLOAT( "bot_allow_pistols", 1 );
		CVAR_SET_FLOAT( "bot_allow_shotguns", 0 );
		CVAR_SET_FLOAT( "bot_allow_sub_machine_guns", 0 );
		CVAR_SET_FLOAT( "bot_allow_rifles", 0 );
		CVAR_SET_FLOAT( "bot_allow_machine_guns", 0 );
		CVAR_SET_FLOAT( "bot_allow_grenades", 0 );
		CVAR_SET_FLOAT( "bot_allow_snipers", 1 );
		CVAR_SET_FLOAT( "bot_allow_shield", 0 );
	}
	else if ( FStrEq( pcmd, "bot_all_weapons" ) )
	{
		CVAR_SET_FLOAT( "bot_allow_pistols", 1 );
		CVAR_SET_FLOAT( "bot_allow_shotguns", 1 );
		CVAR_SET_FLOAT( "bot_allow_sub_machine_guns", 1 );
		CVAR_SET_FLOAT( "bot_allow_rifles", 1 );
		CVAR_SET_FLOAT( "bot_allow_machine_guns", 1 );
		CVAR_SET_FLOAT( "bot_allow_grenades", 1 );
		CVAR_SET_FLOAT( "bot_allow_snipers", 1 );
		CVAR_SET_FLOAT( "bot_allow_shield", 1 );
	}
	else if ( FStrEq( pcmd, "entity_dump" ) )
	{
		PrintAllEntities();
	}
	else if ( FStrEq( pcmd, "bot_nav_delete" ) )
	{
		m_editCmd = EDIT_DELETE;
	}
	else if ( FStrEq( pcmd, "bot_nav_split" ) )
	{
		m_editCmd = EDIT_SPLIT;
	}
	else if ( FStrEq( pcmd, "bot_nav_merge" ) )
	{
		m_editCmd = EDIT_MERGE;
	}
	else if ( FStrEq( pcmd, "bot_nav_mark" ) )
	{
		m_editCmd = EDIT_MARK;
	}
	else if ( FStrEq( pcmd, "bot_nav_begin_area" ) )
	{
		m_editCmd = EDIT_BEGIN_AREA;
	}
	else if ( FStrEq( pcmd, "bot_nav_end_area" ) )
	{
		m_editCmd = EDIT_END_AREA;
	}
	else if ( FStrEq( pcmd, "bot_nav_connect" ) )
	{
		m_editCmd = EDIT_CONNECT;
	}
	else if ( FStrEq( pcmd, "bot_nav_disconnect" ) )
	{
		m_editCmd = EDIT_DISCONNECT;
	}
	else if ( FStrEq( pcmd, "bot_nav_splice" ) )
	{
		m_editCmd = EDIT_SPLICE;
	}
	else if ( FStrEq( pcmd, "bot_nav_crouch" ) )
	{
		m_editCmd = EDIT_ATTRIB_CROUCH;
	}
	else if ( FStrEq( pcmd, "bot_nav_jump" ) )
	{
		m_editCmd = EDIT_ATTRIB_JUMP;
	}
	else if ( FStrEq( pcmd, "bot_nav_precise" ) )
	{
		m_editCmd = EDIT_ATTRIB_PRECISE;
	}
	else if ( FStrEq( pcmd, "bot_nav_no_jump" ) )
	{
		m_editCmd = EDIT_ATTRIB_NO_JUMP;
	}
	else if ( FStrEq( pcmd, "bot_nav_analyze" ) )
	{
		RequestAnalysis();
	}
	else if ( FStrEq( pcmd, "bot_nav_strip" ) )
	{
		StripNavigationAreas();
	}
	else if ( FStrEq( pcmd, "bot_nav_save" ) )
	{
		char filename[256];
		GET_GAME_DIR( filename );
		strcat( filename, "\\" );
		strcat( filename, TheBots->GetNavMapFilename() );
		if ( SaveNavigationMap( filename ) )
			CONSOLE_ECHO( "Navigation map '%s' saved.\n", filename );
		else
			CONSOLE_ECHO( "ERROR: Cannot save navigation map '%s'.\n", filename );
	}
	else if ( FStrEq( pcmd, "bot_nav_load" ) )
	{
		ValidateMapData();
	}
	else if ( FStrEq( pcmd, "bot_nav_use_place" ) )
	{
		if ( CMD_ARGC() == 1 )
		{
			const BotPhraseList *placeList = TheBotPhrases->GetPlaceList();
			int i = 0;
			for ( BotPhraseList::const_iterator iter = placeList->begin(); iter != placeList->end(); ++iter )
			{
				if ( (*iter)->GetID() == GetNavPlace() )
					CONSOLE_ECHO( "--> %-26s", (*iter)->GetName() );
				else
					CONSOLE_ECHO( "%-30s", (*iter)->GetName() );
				if ( ++i % 3 == 0 )
					CONSOLE_ECHO( "\n" );
			}
			CONSOLE_ECHO( "\n" );
		}
		else
		{
			const BotPhraseList *placeList = TheBotPhrases->GetPlaceList();
			const BotPhrase *found = NULL;
			bool isAmbiguous = false;
			for ( BotPhraseList::const_iterator iter = placeList->begin(); iter != placeList->end(); ++iter )
			{
				if ( !strnicmp( (*iter)->GetName(), CMD_ARGV( 1 ), strlen( CMD_ARGV( 1 ) ) ) )
				{
					if ( !stricmp( (*iter)->GetName(), CMD_ARGV( 1 ) ) )
					{
						found = *iter;
						isAmbiguous = false;
						break;
					}

					if ( found )
						isAmbiguous = true;
					else
						found = *iter;
				}
			}

			if ( isAmbiguous )
				CONSOLE_ECHO( "Ambiguous\n" );
			else if ( found )
			{
				CONSOLE_ECHO( "Current place set to '%s'\n", found->GetName() );
				SetNavPlace( found->GetID() );
			}
		}
	}
	else if ( FStrEq( pcmd, "bot_nav_toggle_place_mode" ) )
	{
		m_editCmd = EDIT_TOGGLE_PLACE_MODE;
	}
	else if ( FStrEq( pcmd, "bot_nav_place_floodfill" ) )
	{
		m_editCmd = EDIT_PLACE_FLOODFILL;
	}
	else if ( FStrEq( pcmd, "bot_nav_place_pick" ) )
	{
		m_editCmd = EDIT_PLACE_PICK;
	}
	else if ( FStrEq( pcmd, "bot_nav_toggle_place_painting" ) )
	{
		m_editCmd = EDIT_TOGGLE_PLACE_PAINTING;
	}
	else if ( FStrEq( pcmd, "bot_goto_mark" ) )
	{
		CNavArea *area = GetMarkedArea();
		if ( area )
		{
			for ( CBaseEntity *pEntity = UTIL_FindEntityByClassname( NULL, "player" );
			      pEntity && !FNullEnt( pEntity->edict() );
			      pEntity = UTIL_FindEntityByClassname( pEntity, "player" ) )
			{
				if ( !pEntity->IsPlayer() )
					continue;
				if ( pEntity->pev->flags == FL_DORMANT )
					continue;
				CBasePlayer *playerOrBot = GetClassPtr( (CBasePlayer *)pEntity->pev );
				if ( playerOrBot->IsBot() )
				{
					CCSBot *bot = static_cast<CCSBot *>( playerOrBot );
					bot->MoveTo( area->GetCenter(), FASTEST_ROUTE );
					break;
				}
			}
		}
	}
	else if ( FStrEq( pcmd, "bot_memory_usage" ) )
	{
		CONSOLE_ECHO( "Memory usage:\n" );
		CONSOLE_ECHO( "  %d bytes per bot\b", sizeof( CCSBot ) );
		CONSOLE_ECHO( "  %d Navigation Areas @ %d bytes each = %d bytes\n",
			TheNavAreaGrid.GetNavAreaCount(), sizeof( CNavArea ), sizeof( CNavArea ) * TheNavAreaGrid.GetNavAreaCount() );
		CONSOLE_ECHO( "  %d Hiding Spots @ %d bytes each = %d bytes\n",
			TheHidingSpotList.size(), sizeof( HidingSpot ), sizeof( HidingSpot ) * TheHidingSpotList.size() );

		unsigned int encounterMem = 0;
		for ( NavAreaList::iterator iter = TheNavAreaList.begin(); iter != TheNavAreaList.end(); ++iter )
		{
			CNavArea *area = *iter;
			for ( SpotEncounterList::iterator siter = area->m_spotEncounterList.begin();
				siter != area->m_spotEncounterList.end(); ++siter )
			{
				SpotEncounter se = *siter;
				encounterMem += sizeof( SpotEncounter ) + se.spotList.size() * sizeof( SpotOrder );
			}
		}
		CONSOLE_ECHO( "  Encounter Spot data = %d bytes\n", encounterMem );
	}
	else if ( FStrEq( pcmd, "bot_nav_mark_unnamed" ) )
	{
		m_editCmd = EDIT_MARK_UNNAMED;
	}
	else if ( FStrEq( pcmd, "bot_nav_warp" ) )
	{
		m_editCmd = EDIT_WARP_TO_MARK;
	}
	else if ( FStrEq( pcmd, "bot_nav_corner_select" ) )
	{
		m_editCmd = EDIT_SELECT_CORNER;
	}
	else if ( FStrEq( pcmd, "bot_nav_corner_raise" ) )
	{
		m_editCmd = EDIT_RAISE_CORNER;
	}
	else if ( FStrEq( pcmd, "bot_nav_corner_lower" ) )
	{
		m_editCmd = EDIT_LOWER_CORNER;
	}
	else if ( FStrEq( pcmd, "bot_nav_check_consistency" ) )
	{
		if ( CMD_ARGC() == 2 )
			SanityCheckNavigationMap( CMD_ARGV( 1 ) );
		else
			CONSOLE_ECHO( "usage: bot_nav_check_consistency <filename>\n" );
	}
}

BOOL CCSBotManager::ClientCommand( CBasePlayer *pPlayer, const char *pcmd )
{
	if ( pPlayer && UTIL_GetLocalPlayer() && pPlayer == UTIL_GetLocalPlayer() )
	{
		// No local commands in this build.
	}

	return FALSE;
}

float CCSBotManager::m_flNextCVarCheck;

bool CCSBotManager::BotAddCommand( BotProfileTeamType team, bool isFromConsole )
{
	if ( m_isLearningMap )
		return false;
	if ( g_engfuncs.pfnCheckParm( "-nobots", NULL ) )
		return false;

	const BotProfile *profile = NULL;
	if ( isFromConsole && CMD_ARGC() > 1 )
	{
		CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
		// Reconstruct the observed Scout layout of the inlined profile lookup.
		bool ignoreHumans = HLSDK_LIKELY( mp && mp->IsCareer() );
		if ( UTIL_IsNameTaken( CMD_ARGV( 1 ), ignoreHumans ) )
		{
			CONSOLE_ECHO( "Error - %s is already in the game.\n", CMD_ARGV( 1 ) );
			return true;
		}

		profile = TheBotProfiles->GetProfile( CMD_ARGV( 1 ), team );
		if ( !profile )
		{
			CONSOLE_ECHO( "Error - no profile for '%s' exists.\n", CMD_ARGV( 1 ) );
			return true;
		}
	}
	else
	{
		if ( team == BOT_TEAM_ANY )
		{
			if ( !stricmp( cv_bot_join_team.string, "T" ) )
				team = BOT_TEAM_T;
			else if ( !stricmp( cv_bot_join_team.string, "CT" ) )
				team = BOT_TEAM_CT;
		}

		if ( team == BOT_TEAM_ANY )
		{
			TeamName defaultTeam = SelectDefaultTeam();
			switch ( defaultTeam )
			{
			case TERRORIST:
				team = BOT_TEAM_T;
				break;
			case CT:
				team = BOT_TEAM_CT;
				break;
			}
		}

		profile = TheBotProfiles->GetRandomProfile( GetDifficultyLevel(), team );
		if ( !profile )
		{
			CONSOLE_ECHO( "All bot profiles at this difficulty level are in use.\n" );
			return true;
		}
	}

	if ( AddBot( profile, team ) && isFromConsole )
		CVAR_SET_FLOAT( "bot_quota", cv_bot_quota.value + 1 );

	return true;
}

void CCSBotManager::MaintainBotQuota( void )
{
	if ( m_isLearningMap )
		return;

	int totalHumansInGame = UTIL_HumansInGame( false );
	int humanPlayersInGame = UTIL_HumansInGame( true );
	if ( !IS_DEDICATED_SERVER() && !totalHumansInGame )
		return;

	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
	int desiredBotCount = cv_bot_quota.value;
	if ( cv_bot_quota_match.value > 0 )
		desiredBotCount = cv_bot_quota_match.value * humanPlayersInGame;

	if ( cv_bot_join_after_player.value > 0 && humanPlayersInGame == 0 )
		desiredBotCount = 0;

	if ( cv_bot_auto_vacate.value > 0 )
		desiredBotCount = min( desiredBotCount, gpGlobals->maxClients - totalHumansInGame - 1 );
	else
		desiredBotCount = min( desiredBotCount, gpGlobals->maxClients - totalHumansInGame );

	if ( UTIL_BotsInGame() < desiredBotCount )
	{
		if ( !mp->TeamFull( TERRORIST ) || !mp->TeamFull( CT ) )
			BotAddCommand( BOT_TEAM_ANY, false );
	}
	else if ( UTIL_BotsInGame() > desiredBotCount )
	{
		if ( !UTIL_KickBotFromTeam( UNASSIGNED ) )
		{
			TeamName kickTeam;
			if ( mp->m_iNumTerrorist > mp->m_iNumCT )
				kickTeam = TERRORIST;
			else if ( mp->m_iNumTerrorist < mp->m_iNumCT )
				kickTeam = CT;
			else if ( mp->m_iNumTerroristWins > mp->m_iNumCTWins )
				kickTeam = TERRORIST;
			else if ( mp->m_iNumTerroristWins < mp->m_iNumCTWins )
				kickTeam = CT;
			else
				kickTeam = RANDOM_LONG( 0, 1 ) ? TERRORIST : CT;

			if ( kickTeam == TERRORIST )
			{
				if ( !UTIL_KickBotFromTeam( TERRORIST ) )
					UTIL_KickBotFromTeam( CT );
			}
			else if ( !UTIL_KickBotFromTeam( CT ) )
				UTIL_KickBotFromTeam( TERRORIST );
		}
	}
	else if ( mp->IsCareer() )
	{
		bool humansAreCTs = !strcmp( humans_join_team.string, "CT" );
		if ( humansAreCTs && mp->m_iNumCT > 6 )
		{
			UTIL_KickBotFromTeam( CT );
			CVAR_SET_FLOAT( "bot_quota", cv_bot_quota.value - 1 );
		}
		else if ( !humansAreCTs && mp->m_iNumTerrorist > 6 )
		{
			UTIL_KickBotFromTeam( TERRORIST );
			CVAR_SET_FLOAT( "bot_quota", cv_bot_quota.value - 1 );
		}
	}
}

void CCSBotManager::MonitorBotCVars( void )
{
	if ( cv_bot_nav_edit.value )
	{
		EditNavAreas( m_editCmd );
		m_editCmd = EDIT_NONE;
	}

	if ( gpGlobals->time < m_flNextCVarCheck )
		return;

	if ( cv_bot_show_danger.value )
		DrawDanger();

	MaintainBotQuota();
	m_flNextCVarCheck = gpGlobals->time + 0.3f;
}

void CCSBotManager::ValidateMapData( void )
{
	if ( m_isMapDataLoaded )
		return;
	if ( !UTIL_IsGame( "czero" ) )
		return;

	m_isMapDataLoaded = true;
	if ( LoadNavigationMap() != NAV_OK )
	{
		CONSOLE_ECHO( "Failed to load navigation map.\n" );
		return;
	}
	CONSOLE_ECHO( "Navigation map loaded.\n" );

	m_zoneCount = 0;
	m_gameScenario = SCENARIO_DEATHMATCH;

	CBaseEntity *entity;
	int i;
	for ( i = 1; i < gpGlobals->maxEntities; ++i )
	{
		entity = CBaseEntity::Instance( INDEXENT( i ) );
		if ( !entity )
			continue;

		bool found = false;
		bool isLegacy = false;
		if ( FClassnameIs( entity->pev, "func_bomb_target" ) )
		{
			m_gameScenario = SCENARIO_DEFUSE_BOMB;
			found = true;
		}
		else if ( FClassnameIs( entity->pev, "info_bomb_target" ) )
		{
			m_gameScenario = SCENARIO_DEFUSE_BOMB;
			found = true;
			isLegacy = true;
		}
		else if ( FClassnameIs( entity->pev, "func_hostage_rescue" ) )
		{
			m_gameScenario = SCENARIO_RESCUE_HOSTAGES;
			found = true;
		}
		else if ( FClassnameIs( entity->pev, "info_hostage_rescue" ) )
		{
			m_gameScenario = SCENARIO_RESCUE_HOSTAGES;
			found = true;
			isLegacy = true;
		}
		else if ( FClassnameIs( entity->pev, "hostage_entity" ) )
		{
			m_gameScenario = SCENARIO_RESCUE_HOSTAGES;
		}
		else if ( FClassnameIs( entity->pev, "func_vip_safetyzone" ) )
		{
			m_gameScenario = SCENARIO_ESCORT_VIP;
			found = true;
		}

		if ( found )
		{
			if ( m_zoneCount < (int)ARRAYSIZE( m_zone ) )
			{
				m_zone[m_zoneCount].m_center = isLegacy ? entity->pev->origin : (entity->pev->absmin + entity->pev->absmax) / 2.0f;

				m_zone[m_zoneCount].m_isLegacy = isLegacy;
				m_zone[m_zoneCount].m_index = m_zoneCount;
				m_zone[m_zoneCount++].m_entity = entity;
			}
			else
				CONSOLE_ECHO( "Warning: Too many zones, some will be ignored.\n" );
		}
	}

	if ( m_zoneCount == 0 && m_gameScenario == SCENARIO_RESCUE_HOSTAGES )
	{
		for ( entity = UTIL_FindEntityByClassname( NULL, "info_player_start" );
		      entity && !FNullEnt( entity->edict() );
		      entity = UTIL_FindEntityByClassname( entity, "info_player_start" ) )
		{
			if ( m_zoneCount < (int)ARRAYSIZE( m_zone ) )
			{
				m_zone[m_zoneCount].m_center = entity->pev->origin;
				m_zone[m_zoneCount].m_isLegacy = true;
				m_zone[m_zoneCount].m_index = m_zoneCount;
				m_zone[m_zoneCount++].m_entity = entity;
			}
			else
				CONSOLE_ECHO( "Warning: Too many zones, some will be ignored.\n" );
		}
	}

	for ( i = 0; i < m_zoneCount; ++i )
	{
		Zone *zone = &m_zone[i];
		if ( zone->m_isLegacy )
		{
			const float legacyRange = 256.0f;
			zone->m_extent.lo.x = zone->m_center.x - legacyRange;
			zone->m_extent.lo.y = zone->m_center.y - legacyRange;
			zone->m_extent.lo.z = zone->m_center.z - legacyRange;
			zone->m_extent.hi.x = zone->m_center.x + legacyRange;
			zone->m_extent.hi.y = zone->m_center.y + legacyRange;
			zone->m_extent.hi.z = zone->m_center.z + legacyRange;
		}
		else
		{
			zone->m_extent.lo = zone->m_entity->pev->absmin;
			zone->m_extent.hi = zone->m_entity->pev->absmax;
		}

		const float zFudge = 50.0f;
		zone->m_extent.lo.z -= zFudge;
		zone->m_extent.hi.z += zFudge;
		zone->m_areaCount = 0;

		for ( NavAreaList::iterator iter = TheNavAreaList.begin(); iter != TheNavAreaList.end(); ++iter )
		{
			CNavArea *area = *iter;
			const Extent *areaExtent = area->GetExtent();

			if ( areaExtent->hi.x >= zone->m_extent.lo.x && areaExtent->lo.x <= zone->m_extent.hi.x &&
				 areaExtent->hi.y >= zone->m_extent.lo.y && areaExtent->lo.y <= zone->m_extent.hi.y &&
				 areaExtent->hi.z >= zone->m_extent.lo.z && areaExtent->lo.z <= zone->m_extent.hi.z )
			{
				zone->m_area[zone->m_areaCount++] = area;
				if ( zone->m_areaCount == ARRAYSIZE( zone->m_area ) )
					break;
			}
		}
	}
}

bool CCSBotManager::AddBot( const BotProfile *profile, BotProfileTeamType team )
{
	if ( !UTIL_IsGame( "czero" ) )
		return false;

	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
	CCSBot *pBot;
	int nTeamSlot;

	if ( team == BOT_TEAM_ANY )
	{
		if ( !stricmp( cv_bot_join_team.string, "T" ) )
			team = BOT_TEAM_T;
		else if ( !stricmp( cv_bot_join_team.string, "CT" ) )
			team = BOT_TEAM_CT;
	}

	switch ( team )
	{
	case BOT_TEAM_T:
		nTeamSlot = TERRORIST;
		break;

	case BOT_TEAM_CT:
		nTeamSlot = CT;
		break;

	case BOT_TEAM_ANY:
		nTeamSlot = SelectDefaultTeam();
		break;
	}

	if ( nTeamSlot == UNASSIGNED || mp->TeamFull( nTeamSlot ) )
	{
		CONSOLE_ECHO( "Could not add bot to the game: Team is full\n" );
		return false;
	}
	if ( mp->TeamStacked( nTeamSlot, UNASSIGNED ) )
	{
		CONSOLE_ECHO( "Could not add bot to the game: Team is stacked (to disable this check, set mp_limitteams and mp_autoteambalance to zero and restart the round).\n" );
		return false;
	}

	pBot = CreateBot<CCSBot>( profile );
	if ( pBot )
	{
		int nJoinedTeam;
		ClientPutInServer( pBot->edict() );
		SET_CLIENT_KEY_VALUE( pBot->entindex(), g_engfuncs.pfnGetInfoKeyBuffer( pBot->edict() ), "*bot", "1" );

		pBot->m_iMenu = Menu_ChooseTeam;
		pBot->m_iJoiningState = PICKINGTEAM;
		nJoinedTeam = HandleMenu_ChooseTeam( pBot, nTeamSlot );
		if ( nJoinedTeam )
		{
			int skin = profile->GetSkin();
			if ( !skin )
				skin = 6;
			HandleMenu_ChooseAppearance( pBot, skin );

			if ( IS_DEDICATED_SERVER() )
				UTIL_DPrintf( "Added bot %s to server\n", STRING( pBot->pev->netname ) );
			return true;
		}
		else
		{
			SERVER_COMMAND( UTIL_VarArgs( "kick \"%s\"\n", STRING( pBot->pev->netname ) ) );
			CONSOLE_ECHO( "Could not add bot to the game.\n" );
		}
	}

	return false;
}

const CCSBotManager::Zone *CCSBotManager::GetZone( const Vector *pos ) const
{
	for ( int z = 0; z < m_zoneCount; ++z )
		if ( m_zone[z].m_extent.Contains( pos ) )
			return &m_zone[z];

	return NULL;
}

const CCSBotManager::Zone *CCSBotManager::GetClosestZone( const Vector *pos ) const
{
	const Zone *close = NULL;
	float closeRangeSq = 1.0e9f;

	for ( int z = 0; z < m_zoneCount; ++z )
	{
		float rangeSq = ( m_zone[z].m_center - *pos ).LengthSquared();
		if ( rangeSq < closeRangeSq )
		{
			close = &m_zone[z];
			closeRangeSq = rangeSq;
		}
	}

	return close;
}

const Vector *CCSBotManager::GetRandomPositionInZone( const Zone *zone ) const
{
	static Vector pos;

	if ( !zone || !zone->m_areaCount )
		return NULL;

	int a = RANDOM_LONG( 0, zone->m_areaCount - 1 );
	CNavArea *area = zone->m_area[a];
	if ( zone->m_isLegacy )
	{
		area->GetClosestPointOnArea( &zone->m_center, &pos );
	}
	else
	{
		const Extent *areaExtent = area->GetExtent();
		Extent overlap;
		overlap.lo.x = max( areaExtent->lo.x, zone->m_extent.lo.x );
		overlap.lo.y = max( areaExtent->lo.y, zone->m_extent.lo.y );
		overlap.hi.x = min( areaExtent->hi.x, zone->m_extent.hi.x );
		overlap.hi.y = min( areaExtent->hi.y, zone->m_extent.hi.y );

		pos.x = ( overlap.lo.x + overlap.hi.x ) * 0.5f;
		pos.y = ( overlap.lo.y + overlap.hi.y ) * 0.5f;
		pos.z = area->GetZ( &pos );
	}

	return &pos;
}

CNavArea *CCSBotManager::GetRandomAreaInZone( const Zone *zone ) const
{
	if ( !zone->m_areaCount )
		return NULL;

	int a = RANDOM_LONG( 0, zone->m_areaCount - 1 );
	return zone->m_area[a];
}

void CCSBotManager::OnEvent( GameEventType event, CBaseEntity *entity, CBaseEntity *other )
{
	switch ( event )
	{
	case EVENT_TERRORISTS_WIN:
	case EVENT_CTS_WIN:
		m_isRoundOver = true;
		break;

	case EVENT_BOMB_PLANTED:
		m_isBombPlanted = true;
		m_bombPlantTimestamp = gpGlobals->time;
		break;

	case EVENT_BOMB_DEFUSED:
		m_isBombPlanted = false;
		m_bombDefuser = NULL;
		break;

	case EVENT_BOMB_DEFUSING:
		m_bombDefuser = (CBasePlayer *)entity;
		break;

	case EVENT_BOMB_DEFUSE_ABORTED:
		m_bombDefuser = NULL;
		break;

	case EVENT_RADIO_ENEMY_SPOTTED:
		SetLastSeenEnemyTimestamp();
		break;

	case EVENT_ROUND_DRAW:
		m_isRoundOver = true;
		break;
	}

	CBotManager::OnEvent( event, entity, other );
}

float CCSBotManager::GetBombTimeLeft( void ) const
{
	return ((CHalfLifeMultiplay *)g_pGameRules)->m_iC4Timer - (gpGlobals->time - m_bombPlantTimestamp);
}

void CCSBotManager::SetLooseBomb( CBaseEntity *bomb )
{
	m_looseBomb = bomb;
	if ( bomb )
		m_looseBombArea = TheNavAreaGrid.GetNearestNavArea( &bomb->pev->origin );
	else
		m_looseBombArea = NULL;
}

bool CCSBotManager::IsImportantPlayer( CBasePlayer *player ) const
{
	switch ( m_gameScenario )
	{
	case SCENARIO_DEFUSE_BOMB:
		if ( player->m_iTeam == TERRORIST && player->IsBombGuy() )
			return true;
		return false;
	case SCENARIO_ESCORT_VIP:
		if ( player->m_iTeam == CT && player->m_bIsVIP )
			return true;
		return false;
	}

	return false;
}

unsigned int CCSBotManager::GetPlayerPriority( CBasePlayer *player ) const
{
	const unsigned int lowestPriority = 0xFFFFFFFF;
	if ( !player->IsPlayer() )
		return lowestPriority;
	if ( !player->IsBot() )
		return 0;

	CCSBot *bot = static_cast<CCSBot *>( player );
	switch ( m_gameScenario )
	{
	case SCENARIO_DEFUSE_BOMB:
		// Keep the carrier return on the taken branch used by the server.
		if ( bot->m_iTeam == TERRORIST && HLSDK_LIKELY( bot->m_bHasC4 ) )
			return 1;
		break;

	case SCENARIO_RESCUE_HOSTAGES:
		if ( bot->m_iTeam == CT && bot->GetHostageEscortCount() )
			return 1;
		break;

	case SCENARIO_ESCORT_VIP:
		if ( bot->m_iTeam == CT && bot->m_bIsVIP )
			return 1;
		break;
	}

	return bot->GetID() + 1;
}

float CCSBotManager::GetRadioMessageTimestamp( GameEventType event, int teamID ) const
{
	if ( event <= EVENT_START_RADIO_1 || event >= EVENT_END_RADIO )
		return 0;

	return m_radioMsgTimestamp[event - EVENT_START_RADIO_1][teamID - 1];
}

float CCSBotManager::GetRadioMessageInterval( GameEventType event, int teamID ) const
{
	if ( event <= EVENT_START_RADIO_1 || event >= EVENT_END_RADIO )
		return 1.0e8f;

	return gpGlobals->time - m_radioMsgTimestamp[event - EVENT_START_RADIO_1][teamID - 1];
}

void CCSBotManager::SetRadioMessageTimestamp( GameEventType event, int teamID )
{
	if ( event <= EVENT_START_RADIO_1 || event >= EVENT_END_RADIO )
		return;

	m_radioMsgTimestamp[event - EVENT_START_RADIO_1][teamID - 1] = gpGlobals->time;
}

void CCSBotManager::ResetRadioMessageTimestamps( void )
{
	for ( int t = 0; t < 2; ++t )
	{
		for ( int m = 0; m < EVENT_END_RADIO - EVENT_START_RADIO_1; ++m )
			m_radioMsgTimestamp[m][t] = 0;
	}
}
