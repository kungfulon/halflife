/***
*
*	Copyright (c) 1996-2001, Valve LLC. All rights reserved.
*
*	This product contains software technology licensed from Id
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/

#include <ctype.h>
#include "../../common/compiler.h"
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "gamerules.h"
#include "skill.h"
#include "game.h"
#include "debug.h"
#include "items.h"
#include "voice_gamemgr.h"
#include "hltv.h"
#include "shake.h"
#include "cdll_dll.h"
#include "trains.h"
#include "career_tasks.h"
#include "cs_bot.h"
#include "hostage.h"
#include "hostage_improv.h"
#include "tutor.h"
#include "pm_shared.h"

CHalfLifeMultiplay *g_pMPGameRules;
cvar_t *sv_clienttrace;

extern int gmsgSendAudio, gmsgCZCareer, gmsgTeamScore;
extern BOOL g_fGameOver;
extern void ShowVGUIMenu( CBasePlayer *pPlayer, int MenuType, int BitMask, char *szOldMenu );
extern BOOL HandleMenu_ChooseTeam( CBasePlayer *player, int slot );
extern void HandleMenu_ChooseAppearance( CBasePlayer *player, int slot );

extern void InstallHostageManager( void );
extern int g_iHostageNumber;

#define ITEM_RESPAWN_TIME 30
#define WEAPON_RESPAWN_TIME 20
#define AMMO_RESPAWN_TIME 20
#define ENTITY_INTOLERANCE 100

extern int gmsgGameMode;
extern "C" int EXPORT CountTeamPlayers( int iTeam );

extern unsigned short m_usResetDecals;

extern cvar_t cv_bot_defer_to_human;
#define DISPLAY_HISTORY_BOMB_RETRIEVED (1 << 12)

extern int gmsgBombPickup, gmsgShowTimer, gmsgHLTV;
extern float g_flResetTime, g_flTimeLimit;
extern void ClearBodyQue( void );

extern cvar_t cv_bot_nav_edit;

extern int gmsgScoreInfo, gmsgTeamInfo, gmsgLocation, gmsgDeathMsg;
#define TRAIN_NEW 0xc0
#define DISPLAY_HISTORY_TEAMKILL (1 << 10)
#define DISPLAY_HISTORY_ENEMYKILL (1 << 11)

extern int gmsgCZCareerHUD, gmsgForceCam, gmsgAllowSpec;
#define MAX_INTERMISSION_TIME 120

#define MAX_MOTD_CHUNK 60
#define MAX_MOTD_LENGTH 1536
extern int gmsgMOTD, gmsgServerName;

extern int gmsgViewMode, gmsgShadowIdx, gmsgRadar, gmsgHealthInfo, gmsgAccount, gmsgBombDrop;
extern unsigned short g_iShadowSprite;

enum
{
	WINSTATUS_NONE,
	WINSTATUS_CTS,
	WINSTATUS_TERRORISTS,
	WINSTATUS_DRAW
};

enum
{
	ROUND_TARGET_BOMBED = 1,
	ROUND_VIP_ESCAPED,
	ROUND_VIP_ASSASSINATED,
	ROUND_TERRORISTS_ESCAPED,
	ROUND_CTS_PREVENT_ESCAPE,
	ROUND_ESCAPING_TERRORISTS_NEUTRALIZED,
	ROUND_BOMB_DEFUSED,
	ROUND_CTS_WIN,
	ROUND_TERRORISTS_WIN,
	ROUND_END_DRAW,
	ROUND_ALL_HOSTAGES_RESCUED,
	ROUND_TARGET_SAVED,
	ROUND_HOSTAGES_NOT_RESCUED,
	ROUND_TERRORISTS_NOT_ESCAPED,
	ROUND_VIP_NOT_ESCAPED
};

static bool IsBotSpeaking( void )
{
	for ( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( i );
		if ( pPlayer && pPlayer->IsBot() )
		{
			CCSBot *pBot = (CCSBot *)pPlayer;
			if ( pBot->IsUsingVoice() )
				return true;
		}
	}
	return false;
}

void SV_Continue_f( void )
{
	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
	if ( mp->IsCareer() && mp->m_fTeamCount > 100000 )
	{
		mp->m_fTeamCount = gpGlobals->time;
		MESSAGE_BEGIN( MSG_ALL, gmsgCZCareer );
			WRITE_STRING( "GOGOGO" );
		MESSAGE_END();

		for ( int i = 1; i <= gpGlobals->maxClients; i++ )
		{
			CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( i );
			if ( pPlayer && !pPlayer->IsBot() )
				pPlayer->m_iHideHUD &= ~HIDEHUD_ALL;
		}
	}
}

void SV_Tutor_Toggle_f( void )
{
	CVAR_SET_FLOAT( "tutor_enable", !CVAR_GET_FLOAT( "tutor_enable" ) );
}

void SV_Career_Restart_f( void )
{
	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
	if ( mp->IsCareer() )
		mp->CareerRestart();
}

void SV_Career_EndRound_f( void )
{
	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
	if ( mp->IsCareer() && mp->IsInCareerRound() )
	{
		CBasePlayer *localPlayer = UTIL_GetLocalPlayer();
		if ( !localPlayer )
			return;

		SERVER_COMMAND( "kill\n" );
		for ( int i = 1; i <= gpGlobals->maxClients; ++i )
		{
			CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex( i );
			if ( player && !FNullEnt( player->pev ) && player->IsBot() && player->m_iTeam == localPlayer->m_iTeam )
				SERVER_COMMAND( UTIL_VarArgs( "bot_kill \"%s\"\n", STRING( player->pev->netname ) ) );
		}
	}
}

bool CHalfLifeMultiplay::IsInCareerRound( void )
{
	return !m_fTeamCount && !m_fCareerRoundMenuTime && !m_fCareerMatchMenuTime;
}

void SV_CareerAddTask_f( void )
{
	if ( CMD_ARGC() != 7 )
		return;

	const char *taskName = CMD_ARGV( 1 );
	const char *weaponName = CMD_ARGV( 2 );
	int reps = atoi( CMD_ARGV( 3 ) );
	bool mustLive = atoi( CMD_ARGV( 4 ) ) != 0;
	bool crossRounds = atoi( CMD_ARGV( 5 ) ) != 0;
	bool isComplete = atoi( CMD_ARGV( 6 ) ) != 0;

	TheCareerTasks->AddTask( taskName, weaponName, reps, mustLive, crossRounds, isComplete );
}

void SV_CareerMatchLimit_f( void )
{
	if ( CMD_ARGC() != 3 )
		return;

	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
	if ( mp->IsCareer() )
		mp->SetCareerMatchLimit( atoi( CMD_ARGV( 1 ) ), atoi( CMD_ARGV( 2 ) ) );
}

void CHalfLifeMultiplay::SetCareerMatchLimit( int minWins, int winDifference )
{
	if ( !IsCareer() || m_iCareerMatchWins )
		return;
	m_iCareerMatchWins = minWins;
	m_iRoundWinDifference = winDifference;
}

BOOL CHalfLifeMultiplay::IsCareer( void )
{
	return g_engfuncs.pfnIsCareerMatch();
}

void CHalfLifeMultiplay::ServerDeactivate( void )
{
	if ( IsCareer() )
	{
		CVAR_SET_FLOAT( "pausable", 0 );
		CVAR_SET_FLOAT( "mp_windifference", 1 );
		UTIL_LogPrintf( "Career End\n" );
	}
}

class CMapInfo : public CPointEntity
{
public:
	int m_iBuyingStatus;
	float m_flBombRadius;

	virtual void KeyValue( KeyValueData *pkvd )
	{
		if ( FStrEq( pkvd->szKeyName, "buying" ) )
		{
			m_iBuyingStatus = atoi( pkvd->szValue );
			pkvd->fHandled = TRUE;
		}
		else if ( FStrEq( pkvd->szKeyName, "bombradius" ) )
		{
			m_flBombRadius = atoi( pkvd->szValue );
			if ( m_flBombRadius > 2048 )
				m_flBombRadius = 2048;
			pkvd->fHandled = TRUE;
		}
	}

	virtual void Spawn( void )
	{
		pev->movetype = MOVETYPE_NONE;
		pev->solid = SOLID_NOT;
		pev->effects |= EF_NODRAW;
	}
};

LINK_ENTITY_TO_CLASS( info_map_parameters, CMapInfo );

class CCStrikeGameMgrHelper : public IVoiceGameMgrHelper
{
public:
	virtual bool CanPlayerHearPlayer( CBasePlayer *pListener, CBasePlayer *pSender )
	{
		if ( !pSender->IsPlayer() )
		{
			return false;
		}

		if ( pListener->m_iTeam == pSender->m_iTeam )
		{
			BOOL bListenerAlive = pListener->IsAlive();
			BOOL bSenderAlive = pSender->IsAlive();

			if ( pListener->IsObserver() )
				return true;
			if ( bListenerAlive && !bSenderAlive )
				return false;
			if ( !bListenerAlive && bSenderAlive )
				return true;
			return bListenerAlive == bSenderAlive;
		}

		return false;
	}
};

static CCStrikeGameMgrHelper g_GameMgrHelper;

void Broadcast( const char *sentence )
{
	char text[32];
	if ( !sentence )
		return;

	strcpy( text, "%!MRAD_" );
	strcat( text, UTIL_VarArgs( "%s", sentence ) );
	MESSAGE_BEGIN( MSG_BROADCAST, gmsgSendAudio );
		WRITE_BYTE( 0 );
		WRITE_STRING( text );
		WRITE_SHORT( PITCH_NORM );
	MESSAGE_END();
}

char *GetTeam( int teamNo )
{
	switch ( teamNo )
	{
	case TERRORIST: return "TERRORIST";
	case CT: return "CT";
	case SPECTATOR: return "SPECTATOR";
	default: return "";
	}
}

void EndRoundMessage( const char *sentence, int event )
{
	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
	char *team;
	const char *message = sentence + 1;
	int teamTriggered = 1;

	UTIL_ClientPrintAll( HUD_PRINTCENTER, sentence );

	switch ( event )
	{
	case ROUND_TARGET_BOMBED:
	case ROUND_VIP_ASSASSINATED:
	case ROUND_TERRORISTS_ESCAPED:
	case ROUND_TERRORISTS_WIN:
	case ROUND_HOSTAGES_NOT_RESCUED:
	case ROUND_VIP_NOT_ESCAPED:
		team = "TERRORIST";
		TheBots->OnEvent( EVENT_TERRORISTS_WIN );
		break;

	case ROUND_VIP_ESCAPED:
	case ROUND_CTS_PREVENT_ESCAPE:
	case ROUND_ESCAPING_TERRORISTS_NEUTRALIZED:
	case ROUND_BOMB_DEFUSED:
	case ROUND_CTS_WIN:
	case ROUND_ALL_HOSTAGES_RESCUED:
	case ROUND_TARGET_SAVED:
	case ROUND_TERRORISTS_NOT_ESCAPED:
		team = "CT";
		TheBots->OnEvent( EVENT_CTS_WIN );
		break;

	default:
		teamTriggered = 0;
		TheBots->OnEvent( EVENT_ROUND_DRAW );
		break;
	}

	if ( mp )
	{
		if ( teamTriggered == 1 )
			UTIL_LogPrintf( "Team \"%s\" triggered \"%s\" (CT \"%i\") (T \"%i\")\n", team, message, mp->m_iNumCTWins, mp->m_iNumTerroristWins );
		else
			UTIL_LogPrintf( "World triggered \"%s\" (CT \"%i\") (T \"%i\")\n", message, mp->m_iNumCTWins, mp->m_iNumTerroristWins );
	}

	UTIL_LogPrintf( "World triggered \"Round_End\"\n" );
}

static void ReadMultiplayCvars( CHalfLifeMultiplay *mp )
{
	mp->m_iRoundTime = CVAR_GET_FLOAT( "mp_roundtime" ) * 60;
	mp->m_iC4Timer = CVAR_GET_FLOAT( "mp_c4timer" );
	mp->m_iIntroRoundTime = CVAR_GET_FLOAT( "mp_freezetime" );
	mp->m_iLimitTeams = CVAR_GET_FLOAT( "mp_limitteams" );

	if ( mp->m_iRoundTime > 540 )
	{
		CVAR_SET_FLOAT( "mp_roundtime", 9 );
		mp->m_iRoundTime = 540;
	}
	else if ( mp->m_iRoundTime < 60 )
	{
		CVAR_SET_FLOAT( "mp_roundtime", 1 );
		mp->m_iRoundTime = 60;
	}

	if ( mp->m_iIntroRoundTime > 60 )
	{
		CVAR_SET_FLOAT( "mp_freezetime", 60 );
		mp->m_iIntroRoundTime = 60;
	}
	else if ( mp->m_iIntroRoundTime < 0 )
	{
		CVAR_SET_FLOAT( "mp_freezetime", 0 );
		mp->m_iIntroRoundTime = 0;
	}

	if ( mp->m_iC4Timer > 90 )
	{
		CVAR_SET_FLOAT( "mp_c4timer", 90 );
		mp->m_iC4Timer = 90;
	}
	else if ( mp->m_iC4Timer < 10 )
	{
		CVAR_SET_FLOAT( "mp_c4timer", 10 );
		mp->m_iC4Timer = 10;
	}

	if ( mp->m_iLimitTeams > 20 )
	{
		CVAR_SET_FLOAT( "mp_limitteams", 20 );
		mp->m_iLimitTeams = 20;
	}
	else if ( mp->m_iLimitTeams < 0 )
	{
		CVAR_SET_FLOAT( "mp_limitteams", 0 );
		mp->m_iLimitTeams = 0;
	}
}

CHalfLifeMultiplay::CHalfLifeMultiplay( void )
{
	m_VoiceGameMgr.Init( &g_GameMgrHelper, gpGlobals->maxClients );
	RefreshSkillData();
	m_flIntermissionEndTime = 0;
	m_flIntermissionStartTime = 0;
	m_fTeamCount = 0;
	m_iAccountTerrorist = m_iAccountCT = 0;
	m_iHostagesRescued = 0;
	m_iRoundWinStatus = 0;
	m_iNumCTWins = 0;
	m_iNumTerroristWins = 0;
	m_pVIP = NULL;
	m_iNumTerrorist = m_iNumCT = 0;
	m_iNumSpawnableTerrorist = m_iNumSpawnableCT = 0;
	m_bMapHasCameras = 2;
	g_fGameOver = FALSE;
	m_iLoserBonus = 1400;
	m_iNumConsecutiveCTLoses = 0;
	m_iNumConsecutiveTerroristLoses = 0;
	m_iC4Guy = 0;
	m_bTargetBombed = m_bBombDefused = false;
	m_bFreezePeriod = TRUE;
	m_bLevelInitialized = false;
	m_tmNextPeriodicThink = 0;
	m_bFirstConnected = false;
	m_bCompleteReset = false;
	m_flRequiredEscapeRatio = 0.5;
	m_iNumEscapers = 0;
	m_bCTCantBuy = false;
	m_bTCantBuy = false;
	m_flBombRadius = 500;
	m_iTotalGunCount = 0;
	m_iTotalGrenadeCount = 0;
	m_iTotalArmourCount = 0;
	m_iConsecutiveVIP = 0;
	m_iUnBalancedRounds = 0;
	m_iNumEscapeRounds = 0;
	m_bRoundTerminating = false;
	g_iHostageNumber = 0;
	m_bBombDropped = FALSE;

	m_iMaxRounds = CVAR_GET_FLOAT( "mp_maxrounds" );
	if ( m_iMaxRounds < 0 )
	{
		m_iMaxRounds = 0;
		CVAR_SET_FLOAT( "mp_maxrounds", 0 );
	}

	m_iTotalRoundsPlayed = 0;
	m_iMaxRoundsWon = CVAR_GET_FLOAT( "mp_winlimit" );
	if ( m_iMaxRoundsWon < 0 )
	{
		m_iMaxRoundsWon = 0;
		CVAR_SET_FLOAT( "mp_winlimit", 0 );
	}

	for ( int i = 0; i < ARRAYSIZE( m_iMapVotes ); i++ )
		m_iMapVotes[i] = 0;
	m_iLastPick = 1;

	m_bMapHasEscapeZone = false;
	m_iMapHasVIPSafetyZone = 0;
	m_bMapHasBombZone = false;
	m_bMapHasRescueZone = false;
	m_iStoredSpectValue = allow_spectators.value;
	VIPQueue[0] = VIPQueue[1] = VIPQueue[2] = VIPQueue[3] = VIPQueue[4] = NULL;

	CVAR_SET_FLOAT( "cl_himodels", 0 );
	ReadMultiplayCvars( this );
	m_iIntroRoundTime += 2;

	m_fMaxIdlePeriod = m_iRoundTime * 2;
	float flAutoKickIdle = CVAR_GET_FLOAT( "mp_autokick_timeout" );
	if ( flAutoKickIdle > 0 )
		m_fMaxIdlePeriod = flAutoKickIdle;

	m_iRoundTimeSecs = m_iIntroRoundTime;
	m_bInCareerGame = false;

	if ( IS_DEDICATED_SERVER() )
	{
		CVAR_SET_FLOAT( "pausable", 0 );
	}
	else if ( g_engfuncs.pfnIsCareerMatch() )
	{
		CVAR_SET_FLOAT( "pausable", 1 );
		CVAR_SET_FLOAT( "sv_aim", 0 );
		CVAR_SET_FLOAT( "sv_maxspeed", 322 );
		CVAR_SET_FLOAT( "sv_cheats", 0 );
		CVAR_SET_FLOAT( "mp_windifference", 2 );
		m_bInCareerGame = true;
		UTIL_LogPrintf( "Career Start\n" );
	}
	else
	{
		CVAR_SET_FLOAT( "pausable", 0 );
		char *lservercfgfile = (char *)CVAR_GET_STRING( "lservercfgfile" );
		if ( lservercfgfile && lservercfgfile[0] )
		{
			char szCommand[256];
			ALERT( at_console, "Executing listen server config file\n" );
			sprintf( szCommand, "exec %s\n", lservercfgfile );
			SERVER_COMMAND( szCommand );
		}
	}

	m_fRoundCount = 0;
	m_fIntroRoundCount = 0;
	InstallBotControl();
	InstallHostageManager();
	m_bSkipSpawn = m_bInCareerGame;

	static bool installedCommands = false;
	if ( !installedCommands )
	{
		if ( UTIL_IsGame( "czero" ) )
		{
			g_engfuncs.pfnAddServerCommand( "career_continue", SV_Continue_f );
			g_engfuncs.pfnAddServerCommand( "career_matchlimit", SV_CareerMatchLimit_f );
			g_engfuncs.pfnAddServerCommand( "career_add_task", SV_CareerAddTask_f );
			g_engfuncs.pfnAddServerCommand( "career_endround", SV_Career_EndRound_f );
			g_engfuncs.pfnAddServerCommand( "career_restart", SV_Career_Restart_f );
			g_engfuncs.pfnAddServerCommand( "tutor_toggle", SV_Tutor_Toggle_f );
		}

		extern void loopPerformance( void );
		g_engfuncs.pfnAddServerCommand( "perf_test", loopPerformance );
		extern void printEntities( void );
		g_engfuncs.pfnAddServerCommand( "print_ent", printEntities );
		installedCommands = true;
	}

	m_fCareerRoundMenuTime = 0;
	m_fCareerMatchMenuTime = 0;
	m_iCareerMatchWins = 0;
	m_iRoundWinDifference = CVAR_GET_FLOAT( "mp_windifference" );
	CCareerTaskManager::Create();

	if ( m_iRoundWinDifference < 1 )
	{
		m_iRoundWinDifference = 1;
		CVAR_SET_FLOAT( "mp_windifference", 1 );
	}

	sv_clienttrace = CVAR_GET_POINTER( "sv_clienttrace" );
	InstallTutor( CVAR_GET_FLOAT( "tutor_enable" ) > 0 );
	g_pMPGameRules = this;
}

void CHalfLifeMultiplay::RefreshSkillData( void )
{
	CGameRules::RefreshSkillData();
	gSkillData.suitchargerCapacity = 30;
	gSkillData.plrDmg9MM = 12;
	gSkillData.plrDmg357 = 40;
	gSkillData.plrDmgMP5 = 12;
	gSkillData.plrDmgM203Grenade = 100;
	gSkillData.plrDmgBuckshot = 20;
	gSkillData.plrDmgCrossbowClient = 20;
	gSkillData.plrDmgRPG = 120;

}

void CHalfLifeMultiplay::RemoveGuns( void )
{
	CBaseEntity *toremove;
	toremove = UTIL_FindEntityByClassname( NULL, "weaponbox" );
	while ( toremove )
	{
		((CWeaponBox *)toremove)->Kill();
		toremove = UTIL_FindEntityByClassname( toremove, "weaponbox" );
	}

	toremove = UTIL_FindEntityByClassname( NULL, "weapon_shield" );
	while ( toremove )
	{
		toremove->SetThink( &CBaseEntity::SUB_Remove );
		toremove->pev->nextthink = gpGlobals->time + 0.1f;
		toremove = UTIL_FindEntityByClassname( toremove, "weapon_shield" );
	}
}

void CHalfLifeMultiplay::UpdateTeamScores( void )
{
	MESSAGE_BEGIN( MSG_ALL, gmsgTeamScore );
		WRITE_STRING( "CT" );
		WRITE_SHORT( m_iNumCTWins );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_ALL, gmsgTeamScore );
		WRITE_STRING( "TERRORIST" );
		WRITE_SHORT( m_iNumTerroristWins );
	MESSAGE_END();
}

void CHalfLifeMultiplay::CleanUpMap( void )
{
	CBaseEntity *torestart;
	CBaseEntity *toremove;

	torestart = UTIL_FindEntityByClassname( NULL, "cycler_sprite" );
	while ( torestart )
	{
		torestart->Restart();
		torestart = UTIL_FindEntityByClassname( torestart, "cycler_sprite" );
	}

	torestart = UTIL_FindEntityByClassname( NULL, "light" );
	while ( torestart )
	{
		torestart->Restart();
		torestart = UTIL_FindEntityByClassname( torestart, "light" );
	}

	torestart = UTIL_FindEntityByClassname( NULL, "func_breakable" );
	while ( torestart )
	{
		torestart->Restart();
		torestart = UTIL_FindEntityByClassname( torestart, "func_breakable" );
	}

	torestart = UTIL_FindEntityByClassname( NULL, "func_door" );
	while ( torestart )
	{
		torestart->Restart();
		torestart = UTIL_FindEntityByClassname( torestart, "func_door" );
	}

	torestart = UTIL_FindEntityByClassname( NULL, "func_water" );
	while ( torestart )
	{
		torestart->Restart();
		torestart = UTIL_FindEntityByClassname( torestart, "func_water" );
	}

	torestart = UTIL_FindEntityByClassname( NULL, "func_door_rotating" );
	while ( torestart )
	{
		torestart->Restart();
		torestart = UTIL_FindEntityByClassname( torestart, "func_door_rotating" );
	}

	torestart = UTIL_FindEntityByClassname( NULL, "func_tracktrain" );
	while ( torestart )
	{
		torestart->Restart();
		torestart = UTIL_FindEntityByClassname( torestart, "func_tracktrain" );
	}

	torestart = UTIL_FindEntityByClassname( NULL, "func_vehicle" );
	while ( torestart )
	{
		torestart->Restart();
		torestart = UTIL_FindEntityByClassname( torestart, "func_vehicle" );
	}

	torestart = UTIL_FindEntityByClassname( NULL, "func_train" );
	while ( torestart )
	{
		torestart->Restart();
		torestart = UTIL_FindEntityByClassname( torestart, "func_train" );
	}

	torestart = UTIL_FindEntityByClassname( NULL, "armoury_entity" );
	while ( torestart )
	{
		torestart->Restart();
		torestart = UTIL_FindEntityByClassname( torestart, "armoury_entity" );
	}

	torestart = UTIL_FindEntityByClassname( NULL, "ambient_generic" );
	while ( torestart )
	{
		torestart->Restart();
		torestart = UTIL_FindEntityByClassname( torestart, "ambient_generic" );
	}

	torestart = UTIL_FindEntityByClassname( NULL, "env_sprite" );
	while ( torestart )
	{
		torestart->Restart();
		torestart = UTIL_FindEntityByClassname( torestart, "env_sprite" );
	}

	int icount = 0;
	toremove = UTIL_FindEntityByClassname( NULL, "grenade" );
	while ( toremove && icount < 20 )
	{
		++icount;
		UTIL_Remove( toremove );
		toremove = UTIL_FindEntityByClassname( toremove, "grenade" );
	}

	toremove = UTIL_FindEntityByClassname( NULL, "item_thighpack" );
	while ( toremove )
	{
		UTIL_Remove( toremove );
		toremove = UTIL_FindEntityByClassname( toremove, "item_thighpack" );
	}

	RemoveGuns();
	PLAYBACK_EVENT_FULL( FEV_RELIABLE | FEV_GLOBAL, NULL, m_usResetDecals, 0, (float *)&g_vecZero, (float *)&g_vecZero, 0, 0, 0, 0, 0, 0 );
}

void CHalfLifeMultiplay::GiveC4( void )
{
	int iTeamCount;
	int iTemp = 0;
	CBaseEntity *pPlayer;
	CBasePlayer *player;

	iTeamCount = m_iNumTerrorist;
	m_iC4Guy++;

	int humansPresent = 0;
	bool giveToHumans = false;
	if ( cv_bot_defer_to_human.value > 0 )
	{
		int i;
		for ( i = 1; i <= gpGlobals->maxClients; i++ )
		{
			player = (CBasePlayer *)UTIL_PlayerByIndex( i );
			if ( player && !FNullEnt( player->edict() ) && player->pev->deadflag == DEAD_NO &&
				player->m_iTeam == TERRORIST && !player->IsBot() )
				++humansPresent;
		}
		if ( humansPresent )
		{
			giveToHumans = true;
			iTeamCount = humansPresent;
		}
	}

	if ( m_iC4Guy > iTeamCount )
		m_iC4Guy = 1;

	pPlayer = UTIL_FindEntityByClassname( NULL, "player" );
	while ( pPlayer && !FNullEnt( pPlayer->edict() ) )
	{
		if ( pPlayer->IsPlayer() && pPlayer->pev->flags != FL_DORMANT )
		{
			player = GetClassPtr( (CBasePlayer *)pPlayer->pev );
			if ( player->pev->deadflag == DEAD_NO && player->m_iTeam == TERRORIST )
			{
				if ( !giveToHumans || !player->IsBot() )
				{
					iTemp++;
					if ( iTemp == m_iC4Guy )
					{
						player->m_bHasC4 = true;
						player->GiveNamedItem( "weapon_c4" );
						player->SetBombIcon( FALSE );
						player->pev->body = 1;
						player->m_flDisplayHistory |= DISPLAY_HISTORY_BOMB_RETRIEVED;
						player->HintMessage( "#Hint_you_have_the_bomb", FALSE, TRUE );
						UTIL_LogPrintf( "\"%s<%i><%s><TERRORIST>\" triggered \"Spawned_With_The_Bomb\"\n",
							STRING( player->pev->netname ), GETPLAYERUSERID( player->edict() ), GETPLAYERAUTHID( player->edict() ) );
						g_pGameRules->m_bBombDropped = FALSE;
					}
				}
			}
		}
		pPlayer = UTIL_FindEntityByClassname( pPlayer, "player" );
	}

	if ( !IsThereABomber() )
	{
		m_iC4Guy = 0;
		pPlayer = UTIL_FindEntityByClassname( NULL, "player" );
		while ( pPlayer && !FNullEnt( pPlayer->edict() ) )
		{
			if ( pPlayer->IsPlayer() && pPlayer->pev->flags != FL_DORMANT )
			{
				player = GetClassPtr( (CBasePlayer *)pPlayer->pev );
				if ( player->pev->deadflag == DEAD_NO && player->m_iTeam == TERRORIST )
				{
					player->m_bHasC4 = true;
					player->GiveNamedItem( "weapon_c4" );
					player->SetBombIcon( FALSE );
					player->pev->body = 1;
					player->m_flDisplayHistory |= DISPLAY_HISTORY_BOMB_RETRIEVED;
					player->HintMessage( "#Hint_you_have_the_bomb", FALSE, TRUE );
					UTIL_LogPrintf( "\"%s<%i><%s><TERRORIST>\" triggered \"Spawned_With_The_Bomb\"\n",
						STRING( player->pev->netname ), GETPLAYERUSERID( player->edict() ), GETPLAYERAUTHID( player->edict() ) );
					g_pGameRules->m_bBombDropped = FALSE;
					break;
				}
			}
			pPlayer = UTIL_FindEntityByClassname( pPlayer, "player" );
		}
	}
}

inline void TerminateRound( float tmDelay, int iWinStatus )
{
	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
	mp->m_iRoundWinStatus = iWinStatus;
	mp->m_fTeamCount = gpGlobals->time + tmDelay;
	mp->m_bRoundTerminating = true;

	if ( iWinStatus != WINSTATUS_DRAW && mp->IsCareer() )
		mp->QueueCareerRoundEndMenu( tmDelay, iWinStatus );
}

void CHalfLifeMultiplay::QueueCareerRoundEndMenu( float tmDelay, int iWinStatus )
{
	if ( !m_fCareerMatchMenuTime )
	{
		m_fCareerRoundMenuTime = gpGlobals->time + tmDelay;
		bool humansAreCTs = !strcmp( humans_join_team.string, "CT" );

		if ( humansAreCTs )
		{
			CBaseEntity *hostage = NULL;
			int numHostagesInMap = 0;
			int numHostagesFollowingHumans = 0;
			int numHostagesAlive = 0;

			hostage = UTIL_FindEntityByClassname( hostage, "hostage_entity" );
			while ( hostage )
			{
				++numHostagesInMap;
				CHostage *pHostage = (CHostage *)hostage;
				if ( pHostage )
				{
					CBasePlayer *pLeader = (CBasePlayer *)pHostage->GetLeader();
					if ( pHostage->IsFollowingSomeone() && pHostage->pev->takedamage == DAMAGE_YES && pLeader && !pLeader->IsBot() )
					{
						++numHostagesFollowingHumans;
						TheCareerTasks->HandleEvent( EVENT_HOSTAGE_RESCUED, pLeader );
					}
					else if ( pHostage->pev->takedamage == DAMAGE_YES )
						++numHostagesAlive;
				}

				hostage = UTIL_FindEntityByClassname( hostage, "hostage_entity" );
			}

			if ( !numHostagesAlive && m_iHostagesRescued + numHostagesFollowingHumans >= numHostagesInMap * 0.5 )
				TheCareerTasks->HandleEvent( EVENT_ALL_HOSTAGES_RESCUED );
		}

		switch ( iWinStatus )
		{
		case WINSTATUS_CTS:
			if ( humansAreCTs )
				TheCareerTasks->HandleEvent( EVENT_ROUND_WIN );
			else
				TheCareerTasks->HandleEvent( EVENT_ROUND_LOSS );
			break;
		case WINSTATUS_TERRORISTS:
			if ( humansAreCTs )
				TheCareerTasks->HandleEvent( EVENT_ROUND_LOSS );
			else
				TheCareerTasks->HandleEvent( EVENT_ROUND_WIN );
			break;
		default:
			TheCareerTasks->HandleEvent( EVENT_ROUND_DRAW );
			break;
		}

		if ( !m_fCareerMatchMenuTime && m_iCareerMatchWins )
		{
			bool canCTsWin = m_iNumCTWins >= m_iCareerMatchWins && m_iNumCTWins - m_iNumTerroristWins >= m_iRoundWinDifference;
			bool canTsWin = m_iNumTerroristWins >= m_iCareerMatchWins && m_iNumTerroristWins - m_iNumCTWins >= m_iRoundWinDifference;

			if ( !TheCareerTasks->AreAllTasksComplete() )
			{
				if ( humansAreCTs )
					canCTsWin = false;
				else
					canTsWin = false;
			}

			if ( canCTsWin || canTsWin )
			{
				m_fCareerMatchMenuTime = gpGlobals->time + 3;
				m_fCareerRoundMenuTime = 0;
			}
		}
	}
}

void CHalfLifeMultiplay::CheckWinConditions( void )
{
	CBaseEntity *pPlayer = NULL;
	CBasePlayer *player;
	int NumDeadCT, NumDeadTerrorist, NumAliveTerrorist, NumAliveCT;
	int NumSpawnableHumans = 0;
	int NumHumans = 0;
	BOOL bNeededPlayers = FALSE;

	if ( m_bFirstConnected && m_iRoundWinStatus )
		return;

	m_iNumTerrorist = m_iNumCT = m_iNumSpawnableTerrorist = m_iNumSpawnableCT = 0;
	m_iHaveEscaped = 0;
	NumDeadCT = NumDeadTerrorist = NumAliveCT = NumAliveTerrorist = 0;

	pPlayer = UTIL_FindEntityByClassname( NULL, "player" );
	while ( pPlayer && !FNullEnt( pPlayer->edict() ) )
	{
		player = GetClassPtr( (CBasePlayer *)pPlayer->pev );
		if ( pPlayer->pev->flags != FL_DORMANT && player->m_iTeam != SPECTATOR && player->m_iTeam != UNASSIGNED )
		{
			switch ( player->m_iTeam )
			{
			case CT:
				++m_iNumCT;
				if ( player->m_iMenu != Menu_ChooseAppearance )
				{
					++m_iNumSpawnableCT;
					if ( !player->IsBot() )
						++NumSpawnableHumans;
				}

				if ( !player->IsBot() )
					++NumHumans;

				if ( player->pev->deadflag != DEAD_NO )
					++NumDeadCT;
				else
					++NumAliveCT;
				break;

			case TERRORIST:
				++m_iNumTerrorist;
				if ( player->m_iMenu != Menu_ChooseAppearance )
				{
					++m_iNumSpawnableTerrorist;
					if ( !player->IsBot() )
						++NumSpawnableHumans;
				}

				if ( !player->IsBot() )
					++NumHumans;

				if ( player->pev->deadflag != DEAD_NO )
					++NumDeadTerrorist;
				else
					++NumAliveTerrorist;

				if ( player->m_bEscaped )
					++m_iHaveEscaped;
				break;
			}
		}
		pPlayer = UTIL_FindEntityByClassname( pPlayer, "player" );
	}

	if ( !m_iNumSpawnableTerrorist || !m_iNumSpawnableCT )
	{
		UTIL_ClientPrintAll( HUD_PRINTCONSOLE, "#Game_scoring" );
		bNeededPlayers = TRUE;
		m_bFirstConnected = false;
	}

	if ( !m_bFirstConnected && m_iNumSpawnableTerrorist && m_iNumSpawnableCT )
	{
		if ( IsCareer() )
		{
			CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex( gpGlobals->maxClients );
			if ( !player || !player->IsBot() )
				return;
		}

		UTIL_LogPrintf( "World triggered \"Game_Commencing\"\n" );
		m_bFreezePeriod = FALSE;
		m_bCompleteReset = true;
		EndRoundMessage( "#Game_Commencing", ROUND_END_DRAW );

		if ( IsCareer() )
			TerminateRound( 0, WINSTATUS_DRAW );
		else
			TerminateRound( 3, WINSTATUS_DRAW );

		m_bFirstConnected = true;
		TheBots->OnEvent( EVENT_GAME_COMMENCE );
		return;
	}

	if ( m_iMapHasVIPSafetyZone == 1 && m_pVIP )
	{
		if ( m_pVIP->m_bEscaped )
		{
			Broadcast( "ctwin" );
			m_iAccountCT += 3500;

			if ( !bNeededPlayers )
			{
				++m_iNumCTWins;
				UpdateTeamScores();
			}

			MESSAGE_BEGIN( MSG_SPEC, SVC_DIRECTOR );
				WRITE_BYTE( 9 );
				WRITE_BYTE( DRC_CMD_EVENT );
				WRITE_SHORT( ENTINDEX( m_pVIP->edict() ) );
				WRITE_SHORT( 0 );
				WRITE_LONG( 15 | DRC_FLAG_FINAL );
			MESSAGE_END();

			EndRoundMessage( "#VIP_Escaped", ROUND_VIP_ESCAPED );
			TheBots->OnEvent( EVENT_VIP_ESCAPED );
			TerminateRound( 5, WINSTATUS_CTS );
			return;
		}

		if ( m_pVIP->pev->deadflag != DEAD_NO )
		{
			Broadcast( "terwin" );
			m_iAccountTerrorist += 3250;

			if ( !bNeededPlayers )
			{
				++m_iNumTerroristWins;
				UpdateTeamScores();
			}

			EndRoundMessage( "#VIP_Assassinated", ROUND_VIP_ASSASSINATED );
			TheBots->OnEvent( EVENT_VIP_ASSASSINATED );
			TerminateRound( 5, WINSTATUS_TERRORISTS );
			return;
		}
	}

	if ( m_bMapHasEscapeZone )
	{
		float flEscapeRatio = (float)m_iHaveEscaped / m_iNumEscapers;

		if ( flEscapeRatio >= m_flRequiredEscapeRatio )
		{
			Broadcast( "terwin" );
			m_iAccountTerrorist += 3150;

			if ( !bNeededPlayers )
			{
				++m_iNumTerroristWins;
				UpdateTeamScores();
			}

			EndRoundMessage( "#Terrorists_Escaped", ROUND_TERRORISTS_ESCAPED );
			TerminateRound( 5, WINSTATUS_TERRORISTS );
			return;
		}

		if ( !NumAliveTerrorist && flEscapeRatio < m_flRequiredEscapeRatio )
		{
			Broadcast( "ctwin" );
			m_iAccountCT += (1.0f - flEscapeRatio) * 3500;

			if ( !bNeededPlayers )
			{
				++m_iNumCTWins;
				UpdateTeamScores();
			}

			EndRoundMessage( "#CTs_PreventEscape", ROUND_CTS_PREVENT_ESCAPE );
			TerminateRound( 5, WINSTATUS_CTS );
			return;
		}

		if ( !NumAliveTerrorist && NumDeadTerrorist && m_iNumSpawnableCT > 0 )
		{
			Broadcast( "ctwin" );
			m_iAccountCT += (1.0f - flEscapeRatio) * 3250;

			if ( !bNeededPlayers )
			{
				++m_iNumCTWins;
				UpdateTeamScores();
			}

			EndRoundMessage( "#Escaping_Terrorists_Neutralized", ROUND_ESCAPING_TERRORISTS_NEUTRALIZED );
			TerminateRound( 5, WINSTATUS_CTS );
			return;
		}
	}

	if ( m_bTargetBombed && m_bMapHasBombTarget )
	{
		Broadcast( "terwin" );
		m_iAccountTerrorist += 3500;

		if ( !bNeededPlayers )
		{
			++m_iNumTerroristWins;
			UpdateTeamScores();
		}

		EndRoundMessage( "#Target_Bombed", ROUND_TARGET_BOMBED );
		TerminateRound( 5, WINSTATUS_TERRORISTS );
		return;
	}

	if ( m_bBombDefused && m_bMapHasBombTarget )
	{
		Broadcast( "ctwin" );
		m_iAccountCT += 3250;
		m_iAccountTerrorist += 800;

		if ( !bNeededPlayers )
		{
			++m_iNumCTWins;
			UpdateTeamScores();
		}

		EndRoundMessage( "#Bomb_Defused", ROUND_BOMB_DEFUSED );
		TerminateRound( 5, WINSTATUS_CTS );
		return;
	}

	if ( m_iNumCT > 0 && m_iNumSpawnableCT > 0 && m_iNumTerrorist > 0 && m_iNumSpawnableTerrorist > 0 )
	{
		if ( !NumAliveTerrorist && NumDeadTerrorist && NumAliveCT > 0 )
		{
			CGrenade *C4;
			CBaseEntity *temp;
			BOOL nowin = FALSE;

			temp = UTIL_FindEntityByClassname( NULL, "grenade" );
			C4 = (CGrenade *)temp;
			while ( C4 )
			{
				if ( C4->m_bIsC4 && !C4->m_bJustBlew )
					nowin = TRUE;

				temp = UTIL_FindEntityByClassname( C4, "grenade" );
				C4 = (CGrenade *)temp;
			}

			if ( nowin )
				return;

			Broadcast( "ctwin" );
			if ( m_bMapHasBombTarget )
				m_iAccountCT += 3250;
			else
				m_iAccountCT += 3000;

			if ( !bNeededPlayers )
			{
				++m_iNumCTWins;
				UpdateTeamScores();
			}

			EndRoundMessage( "#CTs_Win", ROUND_CTS_WIN );
			TerminateRound( 5, WINSTATUS_CTS );
			return;
		}

		if ( !NumAliveCT && NumDeadCT && m_iNumTerrorist > 0 )
		{
			Broadcast( "terwin" );
			if ( m_bMapHasBombTarget )
				m_iAccountTerrorist += 3250;
			else
				m_iAccountTerrorist += 3000;

			if ( !bNeededPlayers )
			{
				++m_iNumTerroristWins;
				UpdateTeamScores();
			}

			EndRoundMessage( "#Terrorists_Win", ROUND_TERRORISTS_WIN );
			TerminateRound( 5, WINSTATUS_TERRORISTS );
			return;
		}
	}
	else if ( !NumAliveCT && !NumAliveTerrorist )
	{
		EndRoundMessage( "#Round_Draw", ROUND_END_DRAW );
		Broadcast( "rounddraw" );
		TerminateRound( 5, WINSTATUS_DRAW );
		return;
	}

	CBaseEntity *hostage;
	int iHostages = 0;
	bool bHostageAlive = false;

	hostage = UTIL_FindEntityByClassname( NULL, "hostage_entity" );
	while ( hostage )
	{
		iHostages++;
		if ( hostage->pev->takedamage == DAMAGE_YES )
			bHostageAlive = true;

		hostage = UTIL_FindEntityByClassname( hostage, "hostage_entity" );
	}

	if ( iHostages && !bHostageAlive )
	{
		if ( m_iHostagesRescued >= iHostages * 0.5 )
		{
			Broadcast( "ctwin" );
			m_iAccountCT += 2500;

			if ( !bNeededPlayers )
			{
				++m_iNumCTWins;
				UpdateTeamScores();
			}

			EndRoundMessage( "#All_Hostages_Rescued", ROUND_ALL_HOSTAGES_RESCUED );
			TheBots->OnEvent( EVENT_ALL_HOSTAGES_RESCUED );
			if ( HLSDK_UNLIKELY( IsCareer() != 0 ) )
				TheCareerTasks->HandleEvent( EVENT_ALL_HOSTAGES_RESCUED );
			TerminateRound( 5, WINSTATUS_CTS );
			return;
		}
	}
}

void CHalfLifeMultiplay::SwapAllPlayers( void )
{
	CBasePlayer *player;
	CBaseEntity *pPlayer = UTIL_FindEntityByClassname( NULL, "player" );

	while ( pPlayer && !FNullEnt( pPlayer->edict() ) )
	{
		if ( pPlayer->pev->flags != FL_DORMANT )
		{
			player = GetClassPtr( (CBasePlayer *)pPlayer->pev );
			player->SwitchTeam();
		}
		pPlayer = UTIL_FindEntityByClassname( pPlayer, "player" );
	}

	int iTemp = m_iNumCTWins;
	m_iNumCTWins = m_iNumTerroristWins;
	m_iNumTerroristWins = iTemp;
	UpdateTeamScores();
}

void CHalfLifeMultiplay::BalanceTeams( void )
{
	int iTeamToSwap;
	int iNumToSwap;

	if ( m_iMapHasVIPSafetyZone == 1 )
	{
		int iDesiredNumCT, iDesiredNumTerrorist;
		if ( (m_iNumCT + m_iNumTerrorist) % 2 )
			iDesiredNumCT = (int)((m_iNumCT + m_iNumTerrorist) * 0.55) + 1;
		else
			iDesiredNumCT = (m_iNumCT + m_iNumTerrorist) / 2;
		iDesiredNumTerrorist = m_iNumCT + m_iNumTerrorist - iDesiredNumCT;

		if ( m_iNumCT < iDesiredNumCT )
		{
			iTeamToSwap = TERRORIST;
			iNumToSwap = iDesiredNumCT - m_iNumCT;
		}
		else if ( m_iNumTerrorist < iDesiredNumTerrorist )
		{
			iTeamToSwap = CT;
			iNumToSwap = iDesiredNumTerrorist - m_iNumTerrorist;
		}
		else
			return;
	}
	else if ( m_iNumCT > m_iNumTerrorist )
	{
		iTeamToSwap = CT;
		iNumToSwap = (m_iNumCT - m_iNumTerrorist) / 2;
	}
	else if ( m_iNumCT < m_iNumTerrorist )
	{
		iTeamToSwap = TERRORIST;
		iNumToSwap = (m_iNumTerrorist - m_iNumCT) / 2;
	}
	else
		return;

	if ( iNumToSwap > 4 )
		iNumToSwap = 4;

	CBasePlayer *player;
	CBasePlayer *toSwap;
	CBaseEntity *pPlayer;
	int iHighestUserID;

	for ( int i = 1; i <= iNumToSwap; ++i )
	{
		toSwap = NULL;
		iHighestUserID = 0;
		pPlayer = UTIL_FindEntityByClassname( NULL, "player" );
		while ( pPlayer && !FNullEnt( pPlayer->edict() ) )
		{
			if ( pPlayer->pev->flags != FL_DORMANT )
			{
				player = GetClassPtr( (CBasePlayer *)pPlayer->pev );
				if ( player->m_iTeam == iTeamToSwap && GETPLAYERUSERID( player->edict() ) > iHighestUserID && player != m_pVIP )
				{
					toSwap = player;
					iHighestUserID = GETPLAYERUSERID( player->edict() );
				}
			}
			pPlayer = UTIL_FindEntityByClassname( pPlayer, "player" );
		}
		if ( toSwap )
			toSwap->SwitchTeam();
	}
}

void CHalfLifeMultiplay::CheckMapConditions( void )
{
	if ( UTIL_FindEntityByClassname( NULL, "func_bomb_target" ) )
	{
		m_bMapHasBombTarget = true;
		m_bMapHasBombZone = true;
	}
	else if ( UTIL_FindEntityByClassname( NULL, "info_bomb_target" ) )
	{
		m_bMapHasBombTarget = true;
		m_bMapHasBombZone = false;
	}
	else
	{
		m_bMapHasBombTarget = false;
		m_bMapHasBombZone = false;
	}

	m_bMapHasRescueZone = UTIL_FindEntityByClassname( NULL, "func_hostage_rescue" ) != NULL;
	m_bMapHasBuyZone = UTIL_FindEntityByClassname( NULL, "func_buyzone" ) != NULL;
	m_bMapHasEscapeZone = UTIL_FindEntityByClassname( NULL, "func_escapezone" ) != NULL;
	m_iMapHasVIPSafetyZone = UTIL_FindEntityByClassname( NULL, "func_vip_safetyzone" ) ? 1 : 2;
}

// Explicitly request the observed 16-byte function alignment. On Scout
// this also preserves the long forward jump in Think after the career menu.
#if defined( __GNUC__ )
__attribute__((aligned(16)))
#endif
void CHalfLifeMultiplay::RestartRound( void )
{
	TheBots->RestartRound();

	if ( g_pHostages )
		g_pHostages->RestartRound();

	++m_iTotalRoundsPlayed;
	ClearBodyQue();

	CVAR_SET_FLOAT( "sv_accelerate", 5 );
	CVAR_SET_FLOAT( "sv_friction", 4 );
	CVAR_SET_FLOAT( "sv_stopspeed", 75 );

	m_iNumCT = CountTeamPlayers( CT );
	m_iNumTerrorist = CountTeamPlayers( TERRORIST );

	if ( m_bMapHasBombTarget )
	{
		MESSAGE_BEGIN( MSG_ALL, gmsgBombPickup );
		MESSAGE_END();

		MESSAGE_BEGIN( MSG_ALL, gmsgShowTimer );
		MESSAGE_END();
	}

	g_pGameRules->m_bBombDropped = FALSE;

	MESSAGE_BEGIN( MSG_SPEC, gmsgHLTV );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 228 );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_SPEC, gmsgHLTV );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 0 );
	MESSAGE_END();

	if ( CVAR_GET_FLOAT( "mp_autoteambalance" ) && m_iUnBalancedRounds > 0 )
		BalanceTeams();

	if ( m_iNumCT - m_iNumTerrorist > 1 || m_iNumTerrorist - m_iNumCT > 1 )
		++m_iUnBalancedRounds;
	else
		m_iUnBalancedRounds = 0;

	if ( CVAR_GET_FLOAT( "mp_autoteambalance" ) && m_iUnBalancedRounds == 1 )
		UTIL_ClientPrintAll( HUD_PRINTCENTER, "#Auto_Team_Balance_Next_Round" );

	if ( m_bCompleteReset )
	{
		if ( timelimit.value < 0 )
			CVAR_SET_FLOAT( "mp_timelimit", 0 );

		g_flResetTime = gpGlobals->time;
		if ( timelimit.value )
			g_flTimeLimit = timelimit.value * 60 + gpGlobals->time;

		m_iTotalRoundsPlayed = 0;
		m_iMaxRounds = CVAR_GET_FLOAT( "mp_maxrounds" );
		if ( m_iMaxRounds < 0 )
		{
			m_iMaxRounds = 0;
			CVAR_SET_FLOAT( "mp_maxrounds", 0 );
		}

		m_iMaxRoundsWon = CVAR_GET_FLOAT( "mp_winlimit" );
		if ( m_iMaxRoundsWon < 0 )
		{
			m_iMaxRoundsWon = 0;
			CVAR_SET_FLOAT( "mp_winlimit", 0 );
		}

		m_iNumTerroristWins = 0;
		m_iNumCTWins = 0;
		m_iNumConsecutiveTerroristLoses = 0;
		m_iNumConsecutiveCTLoses = 0;
		UpdateTeamScores();

		for ( int i = 1; i <= gpGlobals->maxClients; i++ )
		{
			CBasePlayer *plr = (CBasePlayer *)UTIL_PlayerByIndex( i );
			// Spell out !FNullEnt here and in the player loop below. Both
			// OFFSET overloads keep Scout's original unwind record order.
			if ( plr && plr->pev && OFFSET( plr->pev ) )
				plr->Reset();
		}
		TheBots->OnEvent( EVENT_NEW_MATCH );
	}

	m_bFreezePeriod = TRUE;
	m_bRoundTerminating = false;
	ReadMultiplayCvars( this );

	m_fMaxIdlePeriod = m_iRoundTime * 2;
	float flAutoKickIdle = CVAR_GET_FLOAT( "mp_autokick_timeout" );
	if ( flAutoKickIdle > 0 )
		m_fMaxIdlePeriod = flAutoKickIdle;

	m_iRoundTimeSecs = m_iIntroRoundTime;

	CMapInfo *mi = (CMapInfo *)UTIL_FindEntityByClassname( NULL, "info_map_parameters" );
	if ( mi )
	{
		switch ( mi->m_iBuyingStatus )
		{
		case 0:
			m_bTCantBuy = m_bCTCantBuy = false;
			ALERT( at_console, "EVERYONE CAN BUY!\n" );
			break;
		case 1:
			m_bCTCantBuy = false;
			m_bTCantBuy = true;
			ALERT( at_console, "Only CT's can buy!!\n" );
			break;
		case 2:
			m_bCTCantBuy = true;
			m_bTCantBuy = false;
			ALERT( at_console, "Only T's can buy!!\n" );
			break;
		case 3:
			m_bTCantBuy = m_bCTCantBuy = true;
			ALERT( at_console, "No one can buy!!\n" );
			break;
		default:
			m_bTCantBuy = m_bCTCantBuy = false;
			break;
		}

		m_flBombRadius = mi->m_flBombRadius;
	}

	if ( UTIL_FindEntityByClassname( NULL, "func_bomb_target" ) )
	{
		m_bMapHasBombTarget = true;
		m_bMapHasBombZone = true;
	}
	else if ( UTIL_FindEntityByClassname( NULL, "info_bomb_target" ) )
	{
		m_bMapHasBombTarget = true;
		m_bMapHasBombZone = false;
	}
	else
	{
		m_bMapHasBombTarget = false;
		m_bMapHasBombZone = false;
	}

	m_bMapHasRescueZone = UTIL_FindEntityByClassname( NULL, "func_hostage_rescue" ) != NULL;
	m_bMapHasBuyZone = UTIL_FindEntityByClassname( NULL, "func_buyzone" ) != NULL;

	if ( UTIL_FindEntityByClassname( NULL, "func_escapezone" ) )
	{
		m_bMapHasEscapeZone = true;
		m_iHaveEscaped = 0;
		m_iNumEscapers = 0;

		if ( m_iNumEscapeRounds >= 3 )
		{
			SwapAllPlayers();
			m_iNumEscapeRounds = 0;
		}
		++m_iNumEscapeRounds;
	}
	else
		m_bMapHasEscapeZone = false;

	if ( UTIL_FindEntityByClassname( NULL, "func_vip_safetyzone" ) )
	{
		PickNextVIP();
		++m_iConsecutiveVIP;
		m_iMapHasVIPSafetyZone = 1;
	}
	else
		m_iMapHasVIPSafetyZone = 2;

	CBaseEntity *hostage = NULL;
	CHostage *temp;
	int acct_tmp = 0;
	hostage = UTIL_FindEntityByClassname( NULL, "hostage_entity" );
	while ( hostage && acct_tmp < 2000 )
	{
		temp = (CHostage *)hostage;
		if ( temp->pev->solid != SOLID_NOT )
		{
			acct_tmp += 150;
			if ( temp->pev->deadflag == DEAD_DEAD )
				temp->pev->deadflag = DEAD_RESPAWNABLE;
		}
		temp->RePosition();
		hostage = UTIL_FindEntityByClassname( hostage, "hostage_entity" );
	}

	if ( m_iRoundWinStatus == WINSTATUS_TERRORISTS )
	{
		if ( m_iNumConsecutiveTerroristLoses > 1 )
			m_iLoserBonus = 1500;
		m_iNumConsecutiveTerroristLoses = 0;
		++m_iNumConsecutiveCTLoses;
	}
	else if ( m_iRoundWinStatus == WINSTATUS_CTS )
	{
		if ( m_iNumConsecutiveCTLoses > 1 )
			m_iLoserBonus = 1500;
		m_iNumConsecutiveCTLoses = 0;
		++m_iNumConsecutiveTerroristLoses;
	}

	if ( m_iNumConsecutiveTerroristLoses > 1 && m_iLoserBonus < 3000 )
		m_iLoserBonus += 500;

	else if ( m_iNumConsecutiveCTLoses > 1 && m_iLoserBonus < 3000 )
		m_iLoserBonus += 500;

	if ( m_iRoundWinStatus == WINSTATUS_TERRORISTS )
	{
		m_iAccountTerrorist += acct_tmp;
		m_iAccountCT += m_iLoserBonus;
	}
	else if ( m_iRoundWinStatus == WINSTATUS_CTS )
	{
		m_iAccountCT += acct_tmp;
		if ( !m_bMapHasEscapeZone )
			m_iAccountTerrorist += m_iLoserBonus;
	}

	m_iAccountCT += m_iHostagesRescued * 750;
	m_fIntroRoundCount = m_fRoundCount = gpGlobals->time;

	if ( m_bCompleteReset )
	{
		m_iAccountTerrorist = m_iAccountCT = 0;
		m_iNumTerroristWins = 0;
		m_iNumCTWins = 0;
		m_iNumConsecutiveTerroristLoses = 0;
		m_iNumConsecutiveCTLoses = 0;
		m_iLoserBonus = 1400;
	}

	CBaseEntity *pPlayer = UTIL_FindEntityByClassname( NULL, "player" );
	CBasePlayer *player;
	while ( pPlayer && pPlayer->edict() && OFFSET( pPlayer->edict() ) )
	{
		if ( pPlayer->pev->flags != FL_DORMANT )
		{
			player = GetClassPtr( (CBasePlayer *)pPlayer->pev );
			player->m_iNumSpawns = 0;
			player->m_bTeamChanged = false;

			if ( !player->IsPlayer() )
				player->SyncRoundTimer();

			if ( player->m_iTeam == CT )
			{
				if ( !player->m_bReceivesNoMoneyNextRound )
					player->AddAccount( m_iAccountCT, true );
			}
			else if ( player->m_iTeam == TERRORIST )
			{
				++m_iNumEscapers;
				if ( !player->m_bReceivesNoMoneyNextRound )
					player->AddAccount( m_iAccountTerrorist, true );
				if ( m_bMapHasEscapeZone )
					player->m_bNotKilled = false;
			}

			if ( player->m_iTeam != UNASSIGNED && player->m_iTeam != SPECTATOR )
			{
				if ( player->m_bHasC4 )
					player->DropPlayerItem( "weapon_c4" );
				player->RoundRespawn();
			}
		}

		pPlayer = UTIL_FindEntityByClassname( pPlayer, "player" );
	}

	CleanUpMap();
	if ( m_bMapHasBombTarget )
		GiveC4();

	TheBots->OnEvent( EVENT_BUY_TIME_START );

	m_flIntermissionEndTime = 0;
	m_flIntermissionStartTime = 0;
	m_fTeamCount = 0;
	m_iAccountTerrorist = m_iAccountCT = 0;
	m_iHostagesRescued = 0;
	m_iHostagesTouched = 0;
	m_iRoundWinStatus = WINSTATUS_NONE;
	m_bTargetBombed = m_bBombDefused = false;
	m_bLevelInitialized = false;
	m_bCompleteReset = false;
}

BOOL CHalfLifeMultiplay::IsThereABomber( void )
{
	CBasePlayer *pPlayer = (CBasePlayer *)UTIL_FindEntityByClassname( NULL, "player" );
	while ( pPlayer && !FNullEnt( pPlayer->edict() ) )
	{
		if ( pPlayer->m_iTeam == CT )
		{
			pPlayer = (CBasePlayer *)UTIL_FindEntityByClassname( pPlayer, "player" );
			continue;
		}

		if ( pPlayer->IsBombGuy() )
			return TRUE;

		pPlayer = (CBasePlayer *)UTIL_FindEntityByClassname( pPlayer, "player" );
	}
	return FALSE;
}

BOOL CHalfLifeMultiplay::IsThereABomb( void )
{
	CGrenade *pC4 = NULL;
	CBaseEntity *pWeaponC4 = NULL;
	BOOL bFoundBomb;

	pC4 = (CGrenade *)UTIL_FindEntityByClassname( NULL, "grenade" );
	bFoundBomb = FALSE;
	while ( pC4 && !bFoundBomb )
	{
		if ( !pC4->m_bIsC4 )
		{
			pC4 = (CGrenade *)UTIL_FindEntityByClassname( pC4, "grenade" );
			continue;
		}

		bFoundBomb = TRUE;
	}

	if ( !bFoundBomb )
	{
		pWeaponC4 = UTIL_FindEntityByClassname( NULL, "weapon_c4" );
		if ( pWeaponC4 )
			bFoundBomb = TRUE;
	}

	return bFoundBomb;
}

BOOL CHalfLifeMultiplay::TeamFull( int team_id )
{
	switch ( team_id )
	{
	case TERRORIST:
		return ( m_iNumTerrorist >= m_iSpawnPointCount_Terrorist ) ? TRUE : FALSE;
	case CT:
		return ( m_iNumCT >= m_iSpawnPointCount_CT ) ? TRUE : FALSE;
	}
	return FALSE;
}

BOOL CHalfLifeMultiplay::TeamStacked( int newTeam_id, int curTeam_id )
{
	if ( newTeam_id == curTeam_id )
		return FALSE;
	if ( !m_iLimitTeams )
		return FALSE;

	switch ( newTeam_id )
	{
	case TERRORIST:
		if ( curTeam_id != UNASSIGNED && curTeam_id != SPECTATOR )
		{
			return ( m_iNumTerrorist + 1 > m_iNumCT + m_iLimitTeams - 1 ) ? TRUE : FALSE;
		}
		else
		{
			return ( m_iNumTerrorist + 1 > m_iNumCT + m_iLimitTeams ) ? TRUE : FALSE;
		}
	case CT:
		if ( curTeam_id != UNASSIGNED && curTeam_id != SPECTATOR )
		{
			return ( m_iNumCT + 1 > m_iNumTerrorist + m_iLimitTeams - 1 ) ? TRUE : FALSE;
		}
		else
		{
			return ( m_iNumCT + 1 > m_iNumTerrorist + m_iLimitTeams ) ? TRUE : FALSE;
		}
	}
	return FALSE;
}

void CHalfLifeMultiplay::StackVIPQueue( void )
{
	for ( int i = 3; i >= 1; --i )
	{
		if ( !VIPQueue[i - 1] )
		{
			VIPQueue[i - 1] = VIPQueue[i];
			VIPQueue[i] = VIPQueue[i + 1];
			VIPQueue[i + 1] = NULL;
		}
		else if ( !VIPQueue[i] )
		{
			VIPQueue[i] = VIPQueue[i + 1];
			VIPQueue[i + 1] = NULL;
		}
	}
}

bool CHalfLifeMultiplay::IsVIPQueueEmpty( void )
{
	CBasePlayer *toCheck;
	for ( int i = 0; i < 5; ++i )
	{
		toCheck = VIPQueue[i];
		if ( toCheck )
		{
			if ( toCheck->m_iTeam != CT )
				VIPQueue[i] = NULL;
		}
	}

	StackVIPQueue();
	if ( !VIPQueue[0] && !VIPQueue[1] && !VIPQueue[2] && !VIPQueue[3] && !VIPQueue[4] )
		return true;
	return false;
}

bool CHalfLifeMultiplay::AddToVIPQueue( CBasePlayer *toAdd )
{
	IsVIPQueueEmpty();
	if ( toAdd->m_iTeam != CT )
		return false;

	for ( int i = 0; i < 5; ++i )
	{
		if ( VIPQueue[i] == toAdd )
		{
			ClientPrint( toAdd->pev, HUD_PRINTCENTER, "#Game_in_position", UTIL_dtos1( i + 1 ) );
			return false;
		}
	}

	for ( int j = 0; j < 5; ++j )
	{
		if ( !VIPQueue[j] )
		{
			VIPQueue[j] = toAdd;
			StackVIPQueue();
			ClientPrint( toAdd->pev, HUD_PRINTCENTER, "#Game_added_position", UTIL_dtos1( j + 1 ) );
			return true;
		}
	}

	ClientPrint( toAdd->pev, HUD_PRINTCENTER, "#All_VIP_Slots_Full" );
	return false;
}

void CHalfLifeMultiplay::ResetCurrentVIP( void )
{
	char *infobuffer = g_engfuncs.pfnGetInfoKeyBuffer( m_pVIP->edict() );
	int numSkins = UTIL_IsGame( "czero" ) ? 5 : 4;
	switch ( RANDOM_LONG( 0, numSkins ) )
	{
	case 0:
		m_pVIP->m_iModelName = MODEL_URBAN;
		SET_CLIENT_KEY_VALUE( m_pVIP->entindex(), infobuffer, "model", "urban" );
		break;
	case 1:
		m_pVIP->m_iModelName = MODEL_GSG9;
		SET_CLIENT_KEY_VALUE( m_pVIP->entindex(), infobuffer, "model", "gsg9" );
		break;
	case 2:
		m_pVIP->m_iModelName = MODEL_SAS;
		SET_CLIENT_KEY_VALUE( m_pVIP->entindex(), infobuffer, "model", "sas" );
		break;
	case 3:
		m_pVIP->m_iModelName = MODEL_GIGN;
		SET_CLIENT_KEY_VALUE( m_pVIP->entindex(), infobuffer, "model", "gign" );
		break;
	case 4:
		if ( UTIL_IsGame( "czero" ) )
		{
			m_pVIP->m_iModelName = MODEL_SPETSNAZ;
			SET_CLIENT_KEY_VALUE( m_pVIP->entindex(), infobuffer, "model", "spetsnaz" );
			break;
		}
		// Fall through to the default skin.
	default:
		m_pVIP->m_iModelName = MODEL_URBAN;
		SET_CLIENT_KEY_VALUE( m_pVIP->entindex(), infobuffer, "model", "urban" );
		break;
	}
	m_pVIP->m_bIsVIP = false;
	m_pVIP->m_bNotKilled = false;
}

void CHalfLifeMultiplay::PickNextVIP( void )
{
	if ( !IsVIPQueueEmpty() )
	{
		if ( m_pVIP )
			ResetCurrentVIP();

		for ( int i = 0; i < 5; ++i )
		{
			if ( VIPQueue[i] )
			{
				m_pVIP = VIPQueue[i];
				m_pVIP->MakeVIP();
				VIPQueue[i] = NULL;
				StackVIPQueue();
				m_iConsecutiveVIP = 0;
				return;
			}
		}
	}
	else if ( m_iConsecutiveVIP >= 3 )
	{
		if ( ++m_iLastPick > m_iNumCT )
			m_iLastPick = 1;
		int iCount = 1;
		CBaseEntity *pPlayer;
		CBasePlayer *player;
		CBasePlayer *pLastPlayer = NULL;

		for ( pPlayer = UTIL_FindEntityByClassname( NULL, "player" );
			pPlayer && !FNullEnt( pPlayer->edict() );
			pPlayer = UTIL_FindEntityByClassname( pPlayer, "player" ) )
		{
			if ( pPlayer->pev->flags & FL_DORMANT )
				continue;
			player = GetClassPtr( (CBasePlayer *)pPlayer->pev );
			if ( player->m_iTeam == CT )
			{
				if ( m_iLastPick == iCount )
				{
					if ( player == m_pVIP && pLastPlayer )
						player = pLastPlayer;
					if ( m_pVIP )
						ResetCurrentVIP();
					player->MakeVIP();
					m_iConsecutiveVIP = 0;
					return;
				}
				++iCount;
			}
			if ( player->m_iTeam != SPECTATOR )
				pLastPlayer = player;
		}
	}
	else if ( !m_pVIP )
	{
		CBaseEntity *pPlayer;
		CBasePlayer *player;
		for ( pPlayer = UTIL_FindEntityByClassname( NULL, "player" );
			pPlayer && !FNullEnt( pPlayer->edict() );
			pPlayer = UTIL_FindEntityByClassname( pPlayer, "player" ) )
		{
			if ( pPlayer->pev->flags == FL_DORMANT )
				continue;
			player = GetClassPtr( (CBasePlayer *)pPlayer->pev );
			if ( player->m_iTeam == CT )
			{
				player->MakeVIP();
				m_iConsecutiveVIP = 0;
				return;
			}
		}
	}
}

void CHalfLifeMultiplay::Think( void )
{
	int time_remaining = 0;

	MonitorTutorStatus();
	m_VoiceGameMgr.Update( gpGlobals->frametime );

	if ( sv_clienttrace->value != 1 )
		CVAR_SET_FLOAT( "sv_clienttrace", 1 );

	if ( !m_fRoundCount )
		m_fIntroRoundCount = m_fRoundCount = gpGlobals->time;

	if ( m_flForceCameraValue != forcecamera.value || m_flForceChaseCamValue != forcechasecam.value ||
		m_flFadeToBlackValue != fadetoblack.value )
	{
		MESSAGE_BEGIN( MSG_ALL, gmsgForceCam );
			WRITE_BYTE( forcecamera.value != 0 );
			WRITE_BYTE( forcechasecam.value != 0 );
			WRITE_BYTE( fadetoblack.value != 0 );
		MESSAGE_END();

		m_flForceCameraValue = forcecamera.value;
		m_flForceChaseCamValue = forcechasecam.value;
		m_flFadeToBlackValue = fadetoblack.value;
	}

	if ( g_fGameOver )
	{
		int time = (int)CVAR_GET_FLOAT( "mp_chattime" );
		if ( time < 1 )
			CVAR_SET_STRING( "mp_chattime", "1" );
		else if ( time > MAX_INTERMISSION_TIME )
			CVAR_SET_STRING( "mp_chattime", UTIL_dtos1( MAX_INTERMISSION_TIME ) );

		m_flIntermissionEndTime = m_flIntermissionStartTime + mp_chattime.value;
		if ( gpGlobals->time > m_flIntermissionEndTime && !IsCareer() )
		{
			if ( !UTIL_HumansInGame() || m_iEndIntermissionButtonHit || gpGlobals->time > m_flIntermissionStartTime + MAX_INTERMISSION_TIME )
				ChangeLevel();
		}
		return;
	}

	float fTimeLimit = timelimit.value;
	if ( fTimeLimit < 0 )
	{
		CVAR_SET_FLOAT( "mp_timelimit", 0 );
		fTimeLimit = 0;
	}

	if ( IsCareer() )
	{
		if ( m_fCareerMatchMenuTime > 0 && gpGlobals->time > m_fCareerMatchMenuTime )
		{
			if ( gpGlobals->time < m_fCareerMatchMenuTime + 10 )
			{
				if ( IsBotSpeaking() )
				{
					return;
				}
			}

			UTIL_CareerDPrintf( "Ending career match...one team has won the specified number of rounds\n" );

			MESSAGE_BEGIN( MSG_ALL, gmsgCZCareer );
				WRITE_STRING( "MATCH" );
				WRITE_LONG( m_iNumCTWins );
				WRITE_LONG( m_iNumTerroristWins );
			MESSAGE_END();

			MESSAGE_BEGIN( MSG_ALL, gmsgCZCareerHUD );
				WRITE_STRING( "MATCH" );
				WRITE_LONG( m_iNumCTWins );
				WRITE_LONG( m_iNumTerroristWins );
				WRITE_BYTE( m_iCareerMatchWins );
				WRITE_BYTE( m_iRoundWinDifference );
				WRITE_BYTE( m_iRoundWinStatus );
			MESSAGE_END();

			UTIL_LogPrintf( "Career Match %d %d %d %d\n", m_iRoundWinStatus, m_iNumCTWins, m_iNumTerroristWins, TheCareerTasks->AreAllTasksComplete() );
			SERVER_COMMAND( "setpause\n" );
			return;
		}
	}
	else
	{
		if ( fTimeLimit )
		{
			g_flTimeLimit = fTimeLimit * 60 + g_flResetTime;
			if ( gpGlobals->time >= g_flTimeLimit )
			{
				ALERT( at_console, "Changing maps because time limit has been met\n" );
				GoToIntermission();
				return;
			}
		}

		if ( m_iMaxRounds && m_iTotalRoundsPlayed >= m_iMaxRounds )
		{
			ALERT( at_console, "Changing maps due to maximum rounds have been met\n" );
			GoToIntermission();
			return;
		}

		if ( m_iMaxRoundsWon && (m_iNumCTWins >= m_iMaxRoundsWon || m_iNumTerroristWins >= m_iMaxRoundsWon) &&
			abs( m_iNumCTWins - m_iNumTerroristWins ) >= m_iRoundWinDifference )
		{
			ALERT( at_console, "Changing maps...one team has won the specified number of rounds\n" );
			GoToIntermission();
			return;
		}
	}

	if ( m_iStoredSpectValue != allow_spectators.value )
	{
		m_iStoredSpectValue = allow_spectators.value;
		MESSAGE_BEGIN( MSG_ALL, gmsgAllowSpec );
			WRITE_BYTE( allow_spectators.value );
		MESSAGE_END();
	}

	if ( IsFreezePeriod() )
	{
		if ( TimeRemaining() <= 0 )
		{
			UTIL_LogPrintf( "World triggered \"Round_Start\"\n" );
			m_bFreezePeriod = FALSE;

			char CT_sentence[40];
			char T_sentence[40];
			switch ( RANDOM_LONG( 0, 3 ) )
			{
			case 0:
				strcpy( CT_sentence, "%!MRAD_MOVEOUT" );
				strcpy( T_sentence, "%!MRAD_MOVEOUT" );
				break;
			case 1:
				strcpy( CT_sentence, "%!MRAD_LETSGO" );
				strcpy( T_sentence, "%!MRAD_LETSGO" );
				break;
			case 2:
				strcpy( CT_sentence, "%!MRAD_LOCKNLOAD" );
				strcpy( T_sentence, "%!MRAD_LOCKNLOAD" );
				break;
			default:
				strcpy( CT_sentence, "%!MRAD_GO" );
				strcpy( T_sentence, "%!MRAD_GO" );
				break;
			}

			if ( m_bMapHasEscapeZone )
			{
				strcpy( CT_sentence, "%!MRAD_ELIM" );
				strcpy( T_sentence, "%!MRAD_GETOUT" );
			}
			else if ( m_iMapHasVIPSafetyZone == 1 )
			{
				strcpy( CT_sentence, "%!MRAD_VIP" );
				strcpy( T_sentence, "%!MRAD_LOCKNLOAD" );
			}

			m_fRoundCount = gpGlobals->time;
			m_iRoundTimeSecs = m_iRoundTime;
			TheCareerTasks->HandleEvent( EVENT_ROUND_START );

			bool bCTPlayed = false;
			bool bTPlayed = false;
			for ( int i = 1; i <= gpGlobals->maxClients; i++ )
			{
				CBasePlayer *plr = (CBasePlayer *)UTIL_PlayerByIndex( i );
				if ( !plr || plr->pev->flags == FL_DORMANT )
					continue;

				if ( plr->m_iJoiningState == JOINED )
				{
					if ( plr->m_iTeam == CT && !bCTPlayed )
					{
						plr->Radio( CT_sentence, NULL, PITCH_NORM, true );
						bCTPlayed = true;
					}
					else if ( plr->m_iTeam == TERRORIST && !bTPlayed )
					{
						plr->Radio( T_sentence, NULL, PITCH_NORM, true );
						bTPlayed = true;
					}

					if ( plr->m_iTeam != SPECTATOR )
					{
						plr->ResetMaxSpeed();
						plr->m_bCanShoot = true;
					}
				}
				plr->SyncRoundTimer();
			}

			TheBots->OnEvent( EVENT_ROUND_START );
			TheCareerTasks->HandleEvent( EVENT_ROUND_START );
		}
	}
	else if ( HasRoundTimeExpired() )
	{
		CGrenade *C4 = (CGrenade *)UTIL_FindEntityByClassname( NULL, "grenade" );
		float flEndRoundTime = 5;

		if ( m_bMapHasBombTarget )
		{
			Broadcast( "ctwin" );
			m_iAccountCT += 3250;
			++m_iNumCTWins;
			EndRoundMessage( "#Target_Saved", ROUND_TARGET_SAVED );
			TerminateRound( flEndRoundTime, WINSTATUS_CTS );
			UpdateTeamScores();
			MarkLivingPlayersOnTeamAsNotReceivingMoneyNextRound( TERRORIST );
		}
		else if ( UTIL_FindEntityByClassname( NULL, "hostage_entity" ) )
		{
			Broadcast( "terwin" );
			m_iAccountTerrorist += 3250;
			++m_iNumTerroristWins;
			EndRoundMessage( "#Hostages_Not_Rescued", ROUND_HOSTAGES_NOT_RESCUED );
			TerminateRound( flEndRoundTime, WINSTATUS_TERRORISTS );
			UpdateTeamScores();
			MarkLivingPlayersOnTeamAsNotReceivingMoneyNextRound( CT );
		}
		else if ( m_bMapHasEscapeZone )
		{
			Broadcast( "ctwin" );
			++m_iNumCTWins;
			EndRoundMessage( "#Terrorists_Not_Escaped", ROUND_TERRORISTS_NOT_ESCAPED );
			TerminateRound( flEndRoundTime, WINSTATUS_CTS );
			UpdateTeamScores();
		}
		else if ( m_iMapHasVIPSafetyZone == 1 )
		{
			Broadcast( "terwin" );
			m_iAccountTerrorist += 3250;
			++m_iNumTerroristWins;
			EndRoundMessage( "#VIP_Not_Escaped", ROUND_VIP_NOT_ESCAPED );
			TerminateRound( flEndRoundTime, WINSTATUS_TERRORISTS );
			UpdateTeamScores();
		}

		m_fRoundCount = gpGlobals->time + 60;
	}

	if ( m_fTeamCount && gpGlobals->time >= m_fTeamCount )
	{
		if ( IsCareer() && m_fCareerRoundMenuTime )
		{
			bool isBotSpeaking = false;
			if ( gpGlobals->time < m_fTeamCount + 10 )
				isBotSpeaking = IsBotSpeaking();

			if ( !isBotSpeaking )
			{
				if ( !m_fCareerMatchMenuTime && m_iCareerMatchWins )
				{
					bool canCTsWin = m_iNumCTWins >= m_iCareerMatchWins && m_iNumCTWins - m_iNumTerroristWins >= m_iRoundWinDifference;
					bool canTsWin = m_iNumTerroristWins >= m_iCareerMatchWins && m_iNumTerroristWins - m_iNumCTWins >= m_iRoundWinDifference;

					if ( !strcmp( humans_join_team.string, "CT" ) )
					{
						if ( !TheCareerTasks->AreAllTasksComplete() )
							canCTsWin = false;
						canTsWin = false;
					}
					else
					{
						if ( !TheCareerTasks->AreAllTasksComplete() )
							canTsWin = false;
						canCTsWin = false;
					}

					if ( canCTsWin || canTsWin )
					{
						m_fCareerMatchMenuTime = gpGlobals->time;
						m_fCareerRoundMenuTime = 0;
						return;
					}
				}

				m_bFreezePeriod = TRUE;
				for ( int i = 1; i <= gpGlobals->maxClients; ++i )
				{
					CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( i );
					if ( pPlayer && !pPlayer->IsBot() )
					{
						MESSAGE_BEGIN( MSG_ONE, gmsgCZCareerHUD, NULL, pPlayer->pev );
							WRITE_STRING( "ROUND" );
							WRITE_LONG( m_iNumCTWins );
							WRITE_LONG( m_iNumTerroristWins );
							WRITE_BYTE( m_iCareerMatchWins );
							WRITE_BYTE( m_iRoundWinDifference );
							WRITE_BYTE( m_iRoundWinStatus );
						MESSAGE_END();

						pPlayer->m_iHideHUD |= HIDEHUD_ALL;
						m_fTeamCount = gpGlobals->time + 100000;
						UTIL_LogPrintf( "Career Round %d %d %d %d\n", m_iRoundWinStatus, m_iNumCTWins, m_iNumTerroristWins, TheCareerTasks->AreAllTasksComplete() );
						break;
					}
				}
				m_fCareerRoundMenuTime = 0;
			}
		}
		else
			RestartRound();

		if ( TheTutor )
			TheTutor->PurgeMessages();
	}

	if ( !m_bLevelInitialized )
	{
		m_iSpawnPointCount_Terrorist = 0;
		m_iSpawnPointCount_CT = 0;

		CBaseEntity *ent = NULL;
		while ( (ent = UTIL_FindEntityByClassname( ent, "info_player_deathmatch" )) != NULL )
			++m_iSpawnPointCount_Terrorist;

		while ( (ent = UTIL_FindEntityByClassname( ent, "info_player_start" )) != NULL )
			++m_iSpawnPointCount_CT;

		m_bLevelInitialized = true;
	}

	if ( gpGlobals->time > m_tmNextPeriodicThink )
	{
		int iRestartDelay = (int)restartround.value;
		if ( !iRestartDelay )
			iRestartDelay = (int)sv_restart.value;

		if ( iRestartDelay > 0 )
		{
			if ( iRestartDelay > 60 )
				iRestartDelay = 60;

			UTIL_LogPrintf( "World triggered \"Restart_Round_(%i_%s)\"\n", iRestartDelay, iRestartDelay == 1 ? "second" : "seconds" );

			CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
			if ( mp )
			{
				UTIL_LogPrintf( "Team \"CT\" scored \"%i\" with \"%i\" players\n", mp->m_iNumCTWins, mp->m_iNumCT );
				UTIL_LogPrintf( "Team \"TERRORIST\" scored \"%i\" with \"%i\" players\n", mp->m_iNumTerroristWins, mp->m_iNumTerrorist );
			}

			UTIL_ClientPrintAll( HUD_PRINTCENTER, "#Game_will_restart_in", UTIL_dtos1( iRestartDelay ), iRestartDelay == 1 ? "SECOND" : "SECONDS" );
			UTIL_ClientPrintAll( HUD_PRINTCONSOLE, "#Game_will_restart_in_console", UTIL_dtos1( iRestartDelay ), iRestartDelay == 1 ? "SECOND" : "SECONDS" );

			m_fTeamCount = gpGlobals->time + iRestartDelay;
			m_bCompleteReset = true;
			CVAR_SET_FLOAT( "sv_restartround", 0 );
			CVAR_SET_FLOAT( "sv_restart", 0 );
			CareerRestart();
		}

		m_tmNextPeriodicThink = gpGlobals->time + 1;

		if ( g_psv_accelerate->value != 5 )
			CVAR_SET_FLOAT( "sv_accelerate", 5 );
		if ( g_psv_friction->value != 4 )
			CVAR_SET_FLOAT( "sv_friction", 4 );
		if ( g_psv_stopspeed->value != 75 )
			CVAR_SET_FLOAT( "sv_stopspeed", 75 );

		m_iMaxRounds = (int)maxrounds.value;
		if ( m_iMaxRounds < 0 )
		{
			m_iMaxRounds = 0;
			CVAR_SET_FLOAT( "mp_maxrounds", 0 );
		}

		m_iMaxRoundsWon = (int)winlimit.value;
		if ( m_iMaxRoundsWon < 0 )
		{
			m_iMaxRoundsWon = 0;
			CVAR_SET_FLOAT( "mp_winlimit", 0 );
		}
	}
}

bool CHalfLifeMultiplay::HasRoundTimeExpired( void )
{
	if ( !(TimeRemaining() <= 0) || m_iRoundWinStatus )
		return false;
	if ( IsBombPlanted() )
		return false;
	if ( cv_bot_nav_edit.value && !IS_DEDICATED_SERVER() && UTIL_HumansInGame() == 1 )
		return false;
	return true;
}

bool CHalfLifeMultiplay::IsBombPlanted( void )
{
	if ( m_bMapHasBombTarget )
	{
		CGrenade *bomb = (CGrenade *)UTIL_FindEntityByClassname( NULL, "grenade" );
		while ( bomb )
		{
			if ( bomb->m_bIsC4 )
				return true;
			bomb = (CGrenade *)UTIL_FindEntityByClassname( bomb, "grenade" );
		}
	}

	// DWARF retains these helpers, but the SDK disables zombie mode in CS.
	// The placement and behavior of this inactive fallback are inferred.
	if ( IsZombieGame() )
		return TheCSBots() && TheCSBots()->IsBombPlanted();

	return false;
}

void CHalfLifeMultiplay::MarkLivingPlayersOnTeamAsNotReceivingMoneyNextRound( int iTeam )
{
	for ( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex( i );
		if ( player && !FNullEnt( player->pev ) && player->m_iTeam == iTeam &&
			player->pev->health > 0 && player->pev->deadflag == DEAD_NO )
			player->m_bReceivesNoMoneyNextRound = true;
	}
}

void CHalfLifeMultiplay::CareerRestart( void )
{
	g_fGameOver = FALSE;
	if ( !m_fTeamCount )
		m_fTeamCount = gpGlobals->time + 1;
	m_bCompleteReset = true;
	m_fCareerRoundMenuTime = 0;
	m_fCareerMatchMenuTime = 0;
	TheCareerTasks->Reset( false );
	m_bSkipSpawn = false;

	for ( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex( i );
		if ( player && !FNullEnt( player->pev ) && !player->IsBot() )
			player->ForceClientDllUpdate();
	}
}

BOOL CHalfLifeMultiplay::IsMultiplayer( void )
{
	return TRUE;
}

BOOL CHalfLifeMultiplay::IsDeathmatch( void )
{
	return TRUE;
}

BOOL CHalfLifeMultiplay::IsCoOp( void )
{
	return gpGlobals->coop;
}

BOOL CHalfLifeMultiplay::FShouldSwitchWeapon( CBasePlayer *pPlayer, CBasePlayerItem *pWeapon )
{
	if ( !pWeapon->CanDeploy() )
		return FALSE;

	if ( !pPlayer->m_pActiveItem )
		return TRUE;

	if ( !pPlayer->m_iAutoWepSwitch )
		return FALSE;

	if ( pPlayer->m_iAutoWepSwitch == 2 && (pPlayer->m_afButtonLast & (IN_ATTACK | IN_ATTACK2)) )
		return FALSE;

	if ( !pPlayer->m_pActiveItem->CanHolster() )
		return FALSE;

	return ( pWeapon->iWeight() > pPlayer->m_pActiveItem->iWeight() ) ? TRUE : FALSE;
}

BOOL CHalfLifeMultiplay::GetNextBestWeapon( CBasePlayer *pPlayer, CBasePlayerItem *pCurrentWeapon )
{
	CBasePlayerItem *pCheck;
	CBasePlayerItem *pBest = NULL;
	int iBestWeight = -1;
	int i;

	if ( !pCurrentWeapon->CanHolster() )
		return FALSE;

	for ( i = 0; i < MAX_ITEM_TYPES; i++ )
	{
		pCheck = pPlayer->m_rgpPlayerItems[i];

		while ( pCheck )
		{
			if ( pCheck->iWeight() > iBestWeight && pCheck != pCurrentWeapon )
			{
				if ( pCheck->CanDeploy() )
				{
					pBest = pCheck;
					iBestWeight = pCheck->iWeight();
				}
			}
			pCheck = pCheck->m_pNext;
		}
	}

	if ( !pBest )
		return FALSE;

	pPlayer->SwitchWeapon( pBest );
	return TRUE;
}

BOOL CHalfLifeMultiplay::ClientCommand_DeadOrAlive( CBasePlayer *pPlayer, const char *pcmd )
{
	if ( m_VoiceGameMgr.ClientCommand( pPlayer, pcmd ) )
		return TRUE;

	return CGameRules::ClientCommand_DeadOrAlive( pPlayer, pcmd );
}

BOOL CHalfLifeMultiplay::ClientCommand( CBasePlayer *pPlayer, const char *pcmd )
{
	return CGameRules::ClientCommand( pPlayer, pcmd );
}

BOOL CHalfLifeMultiplay::ClientConnected( edict_t *pEntity, const char *pszName, const char *pszAddress, char szRejectReason[ 128 ] )
{
	m_VoiceGameMgr.ClientConnected( pEntity );
	return TRUE;
}

void CHalfLifeMultiplay::UpdateGameMode( CBasePlayer *pPlayer )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgGameMode, NULL, pPlayer->edict() );
		WRITE_BYTE( 1 );
	MESSAGE_END();
}

void CHalfLifeMultiplay::InitHUD( CBasePlayer *pl )
{
	UTIL_LogPrintf( "\"%s<%i><%s><>\" entered the game\n", STRING( pl->pev->netname ),
		GETPLAYERUSERID( pl->edict() ), GETPLAYERAUTHID( pl->edict() ) );

	UpdateGameMode( pl );

	if ( !CVAR_GET_FLOAT( "sv_cheats" ) )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgViewMode, NULL, pl->edict() );
		MESSAGE_END();
	}

	MESSAGE_BEGIN( MSG_ONE, gmsgScoreInfo, NULL, pl->edict() );
		WRITE_BYTE( ENTINDEX( pl->edict() ) );
		WRITE_SHORT( 0 );
		WRITE_SHORT( 0 );
		WRITE_SHORT( 0 );
		WRITE_SHORT( pl->m_iTeam );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_ONE, gmsgShadowIdx, NULL, pl->edict() );
		WRITE_LONG( g_iShadowSprite );
	MESSAGE_END();

	if ( IsCareer() )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgCZCareer, NULL, pl->edict() );
			WRITE_STRING( "START" );
			WRITE_SHORT( m_iRoundTime );
		MESSAGE_END();
	}
	else
		SendMOTDToClient( pl->edict() );

	int i;
	for ( i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBasePlayer *plr = (CBasePlayer *)UTIL_PlayerByIndex( i );
		if ( !plr )
			continue;

		MESSAGE_BEGIN( MSG_ONE, gmsgScoreInfo, NULL, pl->edict() );
			WRITE_BYTE( i );
			WRITE_SHORT( plr->pev->frags );
			WRITE_SHORT( plr->m_iDeaths );
			WRITE_SHORT( 0 );
			WRITE_SHORT( plr->m_iTeam );
		MESSAGE_END();
	}

	MESSAGE_BEGIN( MSG_ONE, gmsgTeamScore, NULL, pl->edict() );
		WRITE_STRING( "TERRORIST" );
		WRITE_SHORT( m_iNumTerroristWins );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_ONE, gmsgTeamScore, NULL, pl->edict() );
		WRITE_STRING( "CT" );
		WRITE_SHORT( m_iNumCTWins );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_ONE, gmsgAllowSpec, NULL, pl->edict() );
		WRITE_BYTE( allow_spectators.value );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_ONE, gmsgForceCam, NULL, pl->edict() );
		WRITE_BYTE( forcecamera.value != 0 );
		WRITE_BYTE( forcechasecam.value != 0 );
		WRITE_BYTE( fadetoblack.value != 0 );
	MESSAGE_END();

	if ( g_fGameOver )
	{
		MESSAGE_BEGIN( MSG_ONE, SVC_INTERMISSION, NULL, pl->edict() );
		MESSAGE_END();
	}

	for ( i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBasePlayer *plr = (CBasePlayer *)UTIL_PlayerByIndex( i );
		if ( !plr )
			continue;

		MESSAGE_BEGIN( MSG_ONE, gmsgTeamInfo, NULL, pl->edict() );
			WRITE_BYTE( plr->entindex() );
			if ( plr->m_iTeam == CT )
				WRITE_STRING( "CT" );
			else if ( plr->m_iTeam == TERRORIST )
				WRITE_STRING( "TERRORIST" );
			else if ( plr->m_iTeam == SPECTATOR )
				WRITE_STRING( "SPECTATOR" );
			else
				WRITE_STRING( "UNASSIGNED" );
		MESSAGE_END();

		plr->SetScoreboardAttributes( pl );

		if ( i != pl->entindex() )
		{
			if ( plr->pev->flags != FL_DORMANT && plr->pev->deadflag == DEAD_NO && plr->m_iTeam == pl->m_iTeam )
			{
				MESSAGE_BEGIN( MSG_ONE, gmsgRadar, NULL, pl->edict() );
					WRITE_BYTE( plr->entindex() );
					WRITE_COORD( plr->pev->origin.x );
					WRITE_COORD( plr->pev->origin.y );
					WRITE_COORD( plr->pev->origin.z );
				MESSAGE_END();
			}
		}

		int iShowHealth = (int)scoreboard_showhealth.value;
		int iShowAccount = (int)scoreboard_showmoney.value;
		bool bSendHealth = iShowHealth == plr->m_iTeam ||
			(iShowHealth == 3 && pl->m_iTeam == plr->m_iTeam) ||
			iShowHealth == 4 ||
			(iShowHealth == 5 && (pl->m_iTeam == plr->m_iTeam || pl->m_iTeam == SPECTATOR));
		bool bSendAccount = iShowAccount == plr->m_iTeam ||
			(iShowAccount == 3 && pl->m_iTeam == plr->m_iTeam) ||
			iShowAccount == 4 ||
			(iShowAccount == 5 && (pl->m_iTeam == plr->m_iTeam || pl->m_iTeam == SPECTATOR));

		MESSAGE_BEGIN( MSG_ONE, gmsgHealthInfo, NULL, pl->edict() );
			WRITE_BYTE( plr->entindex() );
			WRITE_LONG( bSendHealth ? plr->m_iClientHealth : -1 );
		MESSAGE_END();

		MESSAGE_BEGIN( MSG_ONE, gmsgAccount, NULL, pl->edict() );
			WRITE_BYTE( plr->entindex() );
			WRITE_LONG( bSendAccount ? plr->m_iAccount : -1 );
		MESSAGE_END();
	}

	if ( g_pGameRules->m_bBombDropped )
	{
		CBaseEntity *pWeaponC4 = UTIL_FindEntityByClassname( NULL, "weapon_c4" );
		if ( pWeaponC4 )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgBombDrop, NULL, pl->edict() );
				WRITE_COORD( pWeaponC4->pev->origin.x );
				WRITE_COORD( pWeaponC4->pev->origin.y );
				WRITE_COORD( pWeaponC4->pev->origin.z );
				WRITE_BYTE( 0 );
			MESSAGE_END();
		}
	}
}

void CHalfLifeMultiplay::ClientDisconnected( edict_t *pClient )
{
	if ( pClient )
	{
		CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( pClient );
		if ( pPlayer )
	{
			pPlayer->has_disconnected = true;
			pPlayer->pev->deadflag = DEAD_DEAD;
			pPlayer->SetScoreboardAttributes( NULL );
			if ( pPlayer->m_bHasC4 )
				pPlayer->DropPlayerItem( "weapon_c4" );
			if ( pPlayer->m_bHasDefuser )
				pPlayer->DropPlayerItem( "item_thighpack" );
			if ( pPlayer->m_bIsVIP )
				m_pVIP = NULL;

			pPlayer->m_iCurrentKickVote = 0;
			if ( pPlayer->m_iMapVote )
			{
				--m_iMapVotes[pPlayer->m_iMapVote - 1];
				if ( m_iMapVotes[pPlayer->m_iMapVote - 1] < 0 )
					m_iMapVotes[pPlayer->m_iMapVote - 1] = 0;
			}

			MESSAGE_BEGIN( MSG_ALL, gmsgScoreInfo );
				WRITE_BYTE( ENTINDEX( pClient ) );
				WRITE_SHORT( 0 );
				WRITE_SHORT( 0 );
				WRITE_SHORT( 0 );
				WRITE_SHORT( 0 );
			MESSAGE_END();

			MESSAGE_BEGIN( MSG_ALL, gmsgTeamInfo );
				WRITE_BYTE( ENTINDEX( pClient ) );
				WRITE_STRING( "UNASSIGNED" );
			MESSAGE_END();

			MESSAGE_BEGIN( MSG_ALL, gmsgLocation );
				WRITE_BYTE( ENTINDEX( pClient ) );
				WRITE_STRING( "" );
			MESSAGE_END();

			FireTargets( "game_playerleave", pPlayer, pPlayer, USE_TOGGLE, 0 );
			char *team = GetTeam( pPlayer->m_iTeam );
			UTIL_LogPrintf( "\"%s<%i><%s><%s>\" disconnected\n", STRING( pPlayer->pev->netname ),
				GETPLAYERUSERID( pPlayer->edict() ), GETPLAYERAUTHID( pPlayer->edict() ), team );

			pPlayer->RemoveAllItems( TRUE );
			if ( pPlayer->m_pObserver )
				pPlayer->m_pObserver->SUB_Remove();

			CBasePlayer *client = NULL;
			while ( (client = (CBasePlayer *)UTIL_FindEntityByClassname( client, "player" )) != NULL && !FNullEnt( client->edict() ) )
			{
				if ( client->pev && client != pPlayer && client->m_hObserverTarget == pPlayer )
				{
					int iMode = client->pev->iuser1;
					client->pev->iuser1 = 0;
					client->Observer_SetMode( iMode );
				}
			}
		}
	}

	CheckWinConditions();
}

float CHalfLifeMultiplay::FlPlayerFallDamage( CBasePlayer *pPlayer )
{
	pPlayer->m_flFallVelocity -= PLAYER_MAX_SAFE_FALL_SPEED;
	return pPlayer->m_flFallVelocity * DAMAGE_FOR_FALL_SPEED * 1.25;
}

BOOL CHalfLifeMultiplay::FPlayerCanTakeDamage( CBasePlayer *pPlayer, CBaseEntity *pAttacker )
{
	if ( pAttacker && PlayerRelationship( pPlayer, pAttacker ) == GR_TEAMMATE )
	{
		if ( CVAR_GET_FLOAT( "mp_friendlyfire" ) == 0 && pAttacker != pPlayer )
			return FALSE;
	}
	return TRUE;
}

void CHalfLifeMultiplay::PlayerThink( CBasePlayer *pPlayer )
{
	if ( g_fGameOver )
	{
		if ( !IsCareer() && (pPlayer->m_afButtonPressed & (IN_DUCK | IN_ATTACK | IN_ATTACK2 | IN_USE | IN_JUMP)) )
			m_iEndIntermissionButtonHit = TRUE;

		pPlayer->m_afButtonPressed = 0;
		pPlayer->pev->button = 0;
		pPlayer->m_afButtonReleased = 0;
	}

	if ( !pPlayer->m_bCanShoot )
	{
		if ( !IsFreezePeriod() )
			pPlayer->m_bCanShoot = true;
	}

	if ( pPlayer->m_pActiveItem && pPlayer->m_pActiveItem->IsWeapon() )
	{
		CBasePlayerWeapon *pWeapon = (CBasePlayerWeapon *)pPlayer->m_pActiveItem->GetWeaponPtr();
		if ( pWeapon->m_iWeaponState & WPNSTATE_SHIELD_DRAWN )
			pPlayer->m_bCanShoot = false;
	}

	if ( pPlayer->m_iMenu != Menu_ChooseTeam && pPlayer->m_iJoiningState == SHOWTEAMSELECT )
	{
		int team = -1;
		if ( !stricmp( humans_join_team.string, "T" ) )
			team = TERRORIST;
		else if ( !stricmp( humans_join_team.string, "CT" ) )
			team = CT;

		if ( team < 0 )
		{
			if ( allow_spectators.value )
				ShowVGUIMenu( pPlayer, 2, 51, "#Team_Select_Spect" );
			else
				ShowVGUIMenu( pPlayer, 2, 19, "#Team_Select" );
		}

		pPlayer->m_iMenu = Menu_ChooseTeam;
		pPlayer->m_iJoiningState = PICKINGTEAM;

		if ( team > 0 && !pPlayer->IsBot() )
		{
			HandleMenu_ChooseTeam( pPlayer, team );
			// Career auto-selection assumes the requested team admitted the player.
			if ( IsCareer() && (team == TERRORIST || team == CT) )
				HandleMenu_ChooseAppearance( pPlayer, 6 );
		}
	}
}

void CHalfLifeMultiplay::PlayerSpawn( CBasePlayer *pPlayer )
{
	BOOL addDefault;
	CBaseEntity *pWeaponEntity = NULL;

	if ( pPlayer->m_bJustConnected )
		return;

	int iAutoWepSwitch = pPlayer->m_iAutoWepSwitch;
	pPlayer->m_iAutoWepSwitch = 1;
	pPlayer->pev->weapons |= (1 << WEAPON_SUIT);

	addDefault = TRUE;
	while ( (pWeaponEntity = UTIL_FindEntityByClassname( pWeaponEntity, "game_player_equip" )) != NULL )
	{
		pWeaponEntity->Touch( pPlayer );
		addDefault = FALSE;
	}

	if ( (!pPlayer->m_bNotKilled && addDefault > 0) || pPlayer->m_bIsVIP )
		pPlayer->GiveDefaultItems();

	pPlayer->SetPlayerModel( false );
	pPlayer->m_iAutoWepSwitch = iAutoWepSwitch;
}

BOOL CHalfLifeMultiplay::FPlayerCanRespawn( CBasePlayer *pPlayer )
{
	if ( pPlayer->m_iNumSpawns > 0 )
		return FALSE;

	m_iNumCT = CountTeamPlayers( CT );
	m_iNumTerrorist = CountTeamPlayers( TERRORIST );
	if ( m_iNumTerrorist > 0 && m_iNumCT > 0 && gpGlobals->time > m_fRoundCount + 20 )
	{
		if ( fadetoblack.value )
			UTIL_ScreenFade( pPlayer, Vector( 0, 0, 0 ), 3, 3, 255, FFADE_OUT | FFADE_STAYOUT );
		return FALSE;
	}

	return pPlayer->m_iMenu != Menu_ChooseAppearance;
}

float CHalfLifeMultiplay::FlPlayerSpawnTime( CBasePlayer *pPlayer )
{
	return gpGlobals->time;
}

BOOL CHalfLifeMultiplay::AllowAutoTargetCrosshair( void )
{
	return FALSE;
}

int CHalfLifeMultiplay::IPointsForKill( CBasePlayer *pAttacker, CBasePlayer *pKilled )
{
	return 1;
}

void CHalfLifeMultiplay::PlayerKilled( CBasePlayer *pVictim, entvars_t *pKiller, entvars_t *pInflictor )
{
	DeathNotice( pVictim, pKiller, pInflictor );

	pVictim->m_iDeaths++;
	pVictim->m_bNotKilled = false;
	pVictim->m_bEscaped = false;
	pVictim->m_afPhysicsFlags &= ~PFLAG_ONTRAIN;
	pVictim->m_iTrain = TRAIN_NEW;
	SET_VIEW( pVictim->edict(), pVictim->edict() );

	CBasePlayer *peKiller = NULL;
	CBaseEntity* ktmp = CBaseEntity::Instance( pKiller );
	if ( ktmp && ( ktmp->Classify() == CLASS_PLAYER ) )
		peKiller = (CBasePlayer*)ktmp;
	else if ( ktmp && ( ktmp->Classify() == CLASS_VEHICLE ) )
	{
		CBasePlayer* pDriver = ( (CFuncVehicle*)ktmp )->m_pDriver;
		if ( pDriver != NULL )
		{
			peKiller = pDriver;
			ktmp = pDriver;
			pKiller = pDriver->pev;
		}
	}

	FireTargets( "game_playerdie", pVictim, pVictim, USE_TOGGLE, 0 );

	if ( pVictim->pev == pKiller )
	{
		pKiller->frags -= 1;
	}
	else if ( ktmp && ktmp->IsPlayer() )
	{
		CBasePlayer *killer = GetClassPtr( (CBasePlayer *)pKiller );

		if ( killer->m_iTeam == pVictim->m_iTeam )
		{
			pKiller->frags -= IPointsForKill( peKiller, pVictim );
			killer->AddAccount( -3300, true );
			killer->m_iTeamKills++;
			killer->m_bJustKilledTeammate = true;

			ClientPrint( killer->pev, HUD_PRINTCENTER, "#Killed_Teammate" );
			ClientPrint( killer->pev, HUD_PRINTCONSOLE, "#Game_teammate_kills", UTIL_dtos1( killer->m_iTeamKills ) );

			if ( killer->m_iTeamKills == 3 && CVAR_GET_FLOAT( "mp_autokick" ) )
			{
				ClientPrint( killer->pev, HUD_PRINTCONSOLE, "#Banned_For_Killing_Teamates" );
				int iUserID = GETPLAYERUSERID( killer->edict() );
				if ( iUserID != -1 )
					SERVER_COMMAND( UTIL_VarArgs( "kick # %d\n", iUserID ) );
			}

			if ( !(killer->m_flDisplayHistory & DISPLAY_HISTORY_TEAMKILL) )
			{
				killer->m_flDisplayHistory |= DISPLAY_HISTORY_TEAMKILL;
				killer->HintMessage( "#Hint_careful_around_teammates", FALSE, FALSE );
			}
		}
		else
		{
			pKiller->frags += IPointsForKill( peKiller, pVictim );

			if ( pVictim->m_bIsVIP )
			{
				killer->HintMessage( "#Hint_reward_for_killing_vip", TRUE, FALSE );
				killer->AddAccount( 2500, true );

				MESSAGE_BEGIN( MSG_SPEC, SVC_DIRECTOR );
					WRITE_BYTE( 9 );
					WRITE_BYTE( DRC_CMD_EVENT );
					WRITE_SHORT( ENTINDEX( pVictim->edict() ) );
					WRITE_SHORT( ENTINDEX( ENT(pInflictor) ) );
					WRITE_LONG( 15 | DRC_FLAG_DRAMATIC | DRC_FLAG_FINAL );
				MESSAGE_END();

				UTIL_LogPrintf( "\"%s<%i><%s><TERRORIST>\" triggered \"Assassinated_The_VIP\"\n",
					STRING( killer->pev->netname ), GETPLAYERUSERID( killer->edict() ), GETPLAYERAUTHID( killer->edict() ) );
			}
			else
				killer->AddAccount( 300, true );

			if ( !(killer->m_flDisplayHistory & DISPLAY_HISTORY_ENEMYKILL) )
			{
				killer->m_flDisplayHistory |= DISPLAY_HISTORY_ENEMYKILL;
				killer->HintMessage( "#Hint_win_round_by_killing_enemy", FALSE, FALSE );
			}
		}

		FireTargets( "game_playerkill", ktmp, ktmp, USE_TOGGLE, 0 );
	}
	else
	{
		pKiller->frags -= 1;
	}

	MESSAGE_BEGIN( MSG_BROADCAST, gmsgScoreInfo );
		WRITE_BYTE( ENTINDEX(pVictim->edict()) );
		WRITE_SHORT( pVictim->pev->frags );
		WRITE_SHORT( pVictim->m_iDeaths );
		WRITE_SHORT( 0 );
		WRITE_SHORT( pVictim->m_iTeam );
	MESSAGE_END();

	CBaseEntity *ep = CBaseEntity::Instance( pKiller );
	if ( ep && ep->Classify() == CLASS_PLAYER )
	{
		CBasePlayer *PK = (CBasePlayer*)ep;

		MESSAGE_BEGIN( MSG_ALL, gmsgScoreInfo );
			WRITE_BYTE( ENTINDEX(PK->edict()) );
			WRITE_SHORT( PK->pev->frags );
			WRITE_SHORT( PK->m_iDeaths );
			WRITE_SHORT( 0 );
			WRITE_SHORT( PK->m_iTeam );
		MESSAGE_END();

		PK->m_flNextDecalTime = gpGlobals->time;
	}
}

void CHalfLifeMultiplay::DeathNotice( CBasePlayer *pVictim, entvars_t *pKiller, entvars_t *pevInflictor )
{
	CBaseEntity *Killer = CBaseEntity::Instance( pKiller );

	const char *killer_weapon_name = "world";
	int killer_index = 0;

	char *tau = "tau_cannon";
	char *gluon = "gluon gun";

	if ( pKiller->flags & FL_CLIENT )
	{
		killer_index = ENTINDEX(ENT(pKiller));

		if ( pevInflictor )
		{
			if ( pevInflictor == pKiller )
			{
				CBasePlayer *pPlayer = dynamic_cast<CBasePlayer *>( CBaseEntity::Instance( pKiller ) );

				if ( pPlayer && pPlayer->m_pActiveItem )
				{
					killer_weapon_name = pPlayer->m_pActiveItem->pszName();
				}
			}
			else
			{
				killer_weapon_name = STRING( pevInflictor->classname );
			}
		}
	}
	else
	{
		killer_weapon_name = STRING( pevInflictor->classname );
	}

	if ( strncmp( killer_weapon_name, "weapon_", 7 ) == 0 )
		killer_weapon_name += 7;
	else if ( strncmp( killer_weapon_name, "monster_", 8 ) == 0 )
		killer_weapon_name += 8;
	else if ( strncmp( killer_weapon_name, "func_", 5 ) == 0 )
		killer_weapon_name += 5;

	int iGotHeadshot = pVictim->m_bHeadshotKilled;

	if ( !TheTutor )
	{
		MESSAGE_BEGIN( MSG_ALL, gmsgDeathMsg );
			WRITE_BYTE( killer_index );
			WRITE_BYTE( ENTINDEX( pVictim->edict() ) );
			WRITE_BYTE( iGotHeadshot );
			WRITE_STRING( killer_weapon_name );
		MESSAGE_END();
	}

	if ( !strcmp( killer_weapon_name, "egon" ) )
		killer_weapon_name = gluon;
	else if ( !strcmp( killer_weapon_name, "gauss" ) )
		killer_weapon_name = tau;

	if ( pVictim->pev == pKiller )
	{
		char *team = GetTeam( pVictim->m_iTeam );
		UTIL_LogPrintf( "\"%s<%i><%s><%s>\" committed suicide with \"%s\"\n",
			STRING( pVictim->pev->netname ), GETPLAYERUSERID( pVictim->edict() ),
			GETPLAYERAUTHID( ENT(pKiller) ), team, killer_weapon_name );
	}
	else if ( pKiller->flags & FL_CLIENT )
	{
		CBasePlayer *pPlayer = dynamic_cast<CBasePlayer *>( CBaseEntity::Instance( pKiller ) );
		char *VictimTeam = GetTeam( pVictim->m_iTeam );
		char *KillerTeam = pPlayer ? GetTeam( pPlayer->m_iTeam ) : "";
		UTIL_LogPrintf( "\"%s<%i><%s><%s>\" killed \"%s<%i><%s><%s>\" with \"%s\"\n",
			STRING( pKiller->netname ), GETPLAYERUSERID( ENT(pKiller) ), GETPLAYERAUTHID( ENT(pKiller) ), KillerTeam,
			STRING( pVictim->pev->netname ), GETPLAYERUSERID( pVictim->edict() ), GETPLAYERAUTHID( pVictim->edict() ),
			VictimTeam, killer_weapon_name );
	}
	else
	{
		char *team = GetTeam( pVictim->m_iTeam );
		UTIL_LogPrintf( "\"%s<%i><%s><%s>\" committed suicide with \"%s\" (world)\n",
			STRING( pVictim->pev->netname ), GETPLAYERUSERID( pVictim->edict() ),
			GETPLAYERAUTHID( pVictim->edict() ), team, killer_weapon_name );
	}

	CheckWinConditions();

	MESSAGE_BEGIN( MSG_SPEC, SVC_DIRECTOR );
		WRITE_BYTE( 9 );
		WRITE_BYTE( DRC_CMD_EVENT );
		WRITE_SHORT( ENTINDEX( pVictim->edict() ) );
		if ( pevInflictor )
			WRITE_SHORT( ENTINDEX( ENT(pevInflictor) ) );
		else
			WRITE_SHORT( ENTINDEX( ENT(pKiller) ) );

		if ( iGotHeadshot )
			WRITE_LONG( 9 | DRC_FLAG_DRAMATIC | DRC_FLAG_SLOWMOTION );
		else
			WRITE_LONG( 7 | DRC_FLAG_DRAMATIC );
	MESSAGE_END();
}

void CHalfLifeMultiplay::PlayerGotWeapon( CBasePlayer *pPlayer, CBasePlayerItem *pWeapon )
{
}

float CHalfLifeMultiplay::FlWeaponRespawnTime( CBasePlayerItem *pWeapon )
{
	return gpGlobals->time + WEAPON_RESPAWN_TIME;
}

float CHalfLifeMultiplay::FlWeaponTryRespawn( CBasePlayerItem *pWeapon )
{
	if ( pWeapon && pWeapon->m_iId && (pWeapon->iFlags() & ITEM_FLAG_LIMITINWORLD) )
	{
		if ( NUMBER_OF_ENTITIES() < (gpGlobals->maxEntities - ENTITY_INTOLERANCE) )
			return 0;

		return FlWeaponRespawnTime( pWeapon );
	}

	return 0;
}

Vector CHalfLifeMultiplay::VecWeaponRespawnSpot( CBasePlayerItem *pWeapon )
{
	return pWeapon->pev->origin;
}

int CHalfLifeMultiplay::WeaponShouldRespawn( CBasePlayerItem *pWeapon )
{
	if ( pWeapon->pev->spawnflags & SF_NORESPAWN )
	{
		return GR_WEAPON_RESPAWN_NO;
	}

	return GR_WEAPON_RESPAWN_YES;
}

BOOL CHalfLifeMultiplay::CanHavePlayerItem( CBasePlayer *pPlayer, CBasePlayerItem *pItem )
{
	return CGameRules::CanHavePlayerItem( pPlayer, pItem );
}

BOOL CHalfLifeMultiplay::CanHaveItem( CBasePlayer *pPlayer, CItem *pItem )
{
	return TRUE;
}

void CHalfLifeMultiplay::PlayerGotItem( CBasePlayer *pPlayer, CItem *pItem )
{
}

int CHalfLifeMultiplay::ItemShouldRespawn( CItem *pItem )
{
	if ( pItem->pev->spawnflags & SF_NORESPAWN )
	{
		return GR_ITEM_RESPAWN_NO;
	}

	return GR_ITEM_RESPAWN_YES;
}

float CHalfLifeMultiplay::FlItemRespawnTime( CItem *pItem )
{
	return gpGlobals->time + ITEM_RESPAWN_TIME;
}

Vector CHalfLifeMultiplay::VecItemRespawnSpot( CItem *pItem )
{
	return pItem->pev->origin;
}

void CHalfLifeMultiplay::PlayerGotAmmo( CBasePlayer *pPlayer, char *szName, int iCount )
{
}

BOOL CHalfLifeMultiplay::IsAllowedToSpawn( CBaseEntity *pEntity )
{
	return TRUE;
}

int CHalfLifeMultiplay::AmmoShouldRespawn( CBasePlayerAmmo *pAmmo )
{
	if ( pAmmo->pev->spawnflags & SF_NORESPAWN )
	{
		return GR_AMMO_RESPAWN_NO;
	}

	return GR_AMMO_RESPAWN_YES;
}

float CHalfLifeMultiplay::FlAmmoRespawnTime( CBasePlayerAmmo *pAmmo )
{
	return gpGlobals->time + AMMO_RESPAWN_TIME;
}

Vector CHalfLifeMultiplay::VecAmmoRespawnSpot( CBasePlayerAmmo *pAmmo )
{
	return pAmmo->pev->origin;
}

float CHalfLifeMultiplay::FlHealthChargerRechargeTime( void )
{
	return 60;
}

float CHalfLifeMultiplay::FlHEVChargerRechargeTime( void )
{
	return 30;
}

int CHalfLifeMultiplay::DeadPlayerWeapons( CBasePlayer *pPlayer )
{
	return GR_PLR_DROP_GUN_ACTIVE;
}

int CHalfLifeMultiplay::DeadPlayerAmmo( CBasePlayer *pPlayer )
{
	return GR_PLR_DROP_AMMO_ACTIVE;
}

edict_t *CHalfLifeMultiplay::GetPlayerSpawnSpot( CBasePlayer *pPlayer )
{
	edict_t *pentSpawnSpot = CGameRules::GetPlayerSpawnSpot( pPlayer );
	if ( IsMultiplayer() && pentSpawnSpot->v.target )
	{
		FireTargets( STRING(pentSpawnSpot->v.target), pPlayer, pPlayer, USE_TOGGLE, 0 );
	}

	return pentSpawnSpot;
}

int CHalfLifeMultiplay::PlayerRelationship( CBasePlayer *pPlayer, CBaseEntity *pTarget )
{
	if ( !pPlayer || !pTarget || !pTarget->IsPlayer() )
		return GR_NOTTEAMMATE;

	CBasePlayer *player = GetClassPtr( (CBasePlayer *)pPlayer->pev );
	CBasePlayer *target = GetClassPtr( (CBasePlayer *)pTarget->pev );

	if ( player->m_iTeam == target->m_iTeam )
		return GR_TEAMMATE;
	return GR_NOTTEAMMATE;
}

BOOL CHalfLifeMultiplay::FAllowFlashlight( void )
{
	static cvar_t *mp_flashlight = NULL;
	if ( !mp_flashlight )
		mp_flashlight = CVAR_GET_POINTER( "mp_flashlight" );

	if ( !mp_flashlight )
		return FALSE;
	return ( mp_flashlight->value != 0 ) ? TRUE : FALSE;
}

BOOL CHalfLifeMultiplay::FAllowMonsters( void )
{
	return ( CVAR_GET_FLOAT( "mp_allowmonsters" ) != 0 ) ? TRUE : FALSE;
}

void CHalfLifeMultiplay::GoToIntermission( void )
{
	if ( g_fGameOver )
		return;

	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
	if ( mp )
	{
		UTIL_LogPrintf( "Team \"CT\" scored \"%i\" with \"%i\" players\n", mp->m_iNumCTWins, mp->m_iNumCT );
		UTIL_LogPrintf( "Team \"TERRORIST\" scored \"%i\" with \"%i\" players\n", mp->m_iNumTerroristWins, mp->m_iNumTerrorist );
	}

	if ( IsCareer() )
	{
		MESSAGE_BEGIN( MSG_ALL, gmsgCZCareer );
			WRITE_STRING( "MATCH" );
			WRITE_LONG( m_iNumCTWins );
			WRITE_LONG( m_iNumTerroristWins );
		MESSAGE_END();

		MESSAGE_BEGIN( MSG_ALL, gmsgCZCareerHUD );
			WRITE_STRING( "MATCH" );
			WRITE_LONG( m_iNumCTWins );
			WRITE_LONG( m_iNumTerroristWins );
			WRITE_BYTE( m_iCareerMatchWins );
			WRITE_BYTE( m_iRoundWinDifference );
			WRITE_BYTE( m_iRoundWinStatus );
		MESSAGE_END();

		UTIL_LogPrintf( "Career Match %d %d %d %d\n", m_iRoundWinStatus, m_iNumCTWins, m_iNumTerroristWins, TheCareerTasks->AreAllTasksComplete() );
	}

	MESSAGE_BEGIN( MSG_ALL, SVC_INTERMISSION );
	MESSAGE_END();

	if ( IsCareer() )
		SERVER_COMMAND( "setpause\n" );

	int time = (int)CVAR_GET_FLOAT( "mp_chattime" );
	if ( time < 1 )
		CVAR_SET_STRING( "mp_chattime", "1" );
	else if ( time > MAX_INTERMISSION_TIME )
		CVAR_SET_STRING( "mp_chattime", UTIL_dtos1( MAX_INTERMISSION_TIME ) );

	m_flIntermissionEndTime = gpGlobals->time + (int)mp_chattime.value;
	m_flIntermissionStartTime = gpGlobals->time;

	g_fGameOver = TRUE;
	m_iEndIntermissionButtonHit = FALSE;

	m_iSpawnPointCount_Terrorist = 0;
	m_iSpawnPointCount_CT = 0;
	m_bLevelInitialized = false;
}

#define MAX_RULE_BUFFER 1024

typedef struct mapcycle_item_s
{
	struct mapcycle_item_s *next;

	char mapname[ 32 ];
	int  minplayers, maxplayers;
	char rulebuffer[ MAX_RULE_BUFFER ];
} mapcycle_item_t;

typedef struct mapcycle_s
{
	struct mapcycle_item_s *items;
	struct mapcycle_item_s *next_item;
} mapcycle_t;

void DestroyMapCycle( mapcycle_t *cycle )
{
	mapcycle_item_t *p, *n, *start;
	p = cycle->items;
	if ( p )
	{
		start = p;
		p = p->next;
		while ( p != start )
		{
			n = p->next;
			delete p;
			p = n;
		}

		delete cycle->items;
	}
	cycle->items = NULL;
	cycle->next_item = NULL;
}

static char mp_com_token[1500];

char *MP_COM_GetToken( void )
{
	return mp_com_token;
}

char *MP_COM_Parse (char *data)
{
	int             c;
	int             len;

	len = 0;
	mp_com_token[0] = 0;

	if (!data)
		return NULL;

// skip whitespace
skipwhite:
	while ( (c = *data) <= ' ')
	{
		if (c == 0)
			return NULL;                    // end of file;
		data++;
	}

// skip // comments
	if (c=='/' && data[1] == '/')
	{
		while (*data && *data != '\n')
			data++;
		goto skipwhite;
	}

// handle quoted strings specially
	if (c == '\"')
	{
		data++;
		while (1)
		{
			c = *data++;
			if (c=='\"' || !c)
			{
				mp_com_token[len] = 0;
				return data;
			}
			mp_com_token[len] = c;
			len++;
		}
	}

// parse single characters
	if (c=='{' || c=='}'|| c==')'|| c=='(' || c=='\'' || c == ',' )
	{
		mp_com_token[len] = c;
		len++;
		mp_com_token[len] = 0;
		return data+1;
	}

// parse a regular word
	do
	{
		mp_com_token[len] = c;
		data++;
		len++;
		c = *data;
		if (c=='{' || c=='}'|| c==')'|| c=='(' || c=='\'' || c == ',' )
			break;
	} while (c>32);

	mp_com_token[len] = 0;
	return data;
}

int MP_COM_TokenWaiting( char *buffer )
{
	char *p;

	p = buffer;
	while ( *p && *p!='\n')
	{
		if ( !isspace( *p ) || isalnum( *p ) )
			return 1;

		p++;
	}

	return 0;
}

int ReloadMapCycleFile( char *filename, mapcycle_t *cycle )
{
	char szBuffer[ MAX_RULE_BUFFER ];
	char szMap[ 32 ];
	int length;
	char *pFileList;
	char *aFileList = pFileList = (char*)LOAD_FILE_FOR_ME( filename, &length );
	int hasbuffer;
	mapcycle_item_s *item, *newlist = NULL, *next;

	if ( pFileList && length )
	{
		while ( 1 )
		{
			hasbuffer = 0;
			memset( szBuffer, 0, MAX_RULE_BUFFER );

			pFileList = MP_COM_Parse( pFileList );
			if ( strlen( mp_com_token ) <= 0 )
				break;

			strncpy( szMap, mp_com_token, sizeof( szMap ) );
			szMap[ sizeof( szMap ) - 1 ] = '\0';

			if ( MP_COM_TokenWaiting( pFileList ) )
			{
				pFileList = MP_COM_Parse( pFileList );
				if ( strlen( mp_com_token ) > 0 )
				{
					hasbuffer = 1;
					strncpy( szBuffer, mp_com_token, sizeof( szBuffer ) );
					szBuffer[ sizeof( szBuffer ) - 1 ] = '\0';
				}
			}

			if ( IS_MAP_VALID( szMap ) )
			{
				char *s;

				item = new mapcycle_item_s;

				strcpy( item->mapname, szMap );

				item->minplayers = 0;
				item->maxplayers = 0;

				memset( item->rulebuffer, 0, MAX_RULE_BUFFER );

				if ( hasbuffer )
				{
					s = g_engfuncs.pfnInfoKeyValue( szBuffer, "minplayers" );
					if ( s && s[0] )
					{
						item->minplayers = atoi( s );
						item->minplayers = max( item->minplayers, 0 );
						item->minplayers = min( item->minplayers, gpGlobals->maxClients );
					}
					s = g_engfuncs.pfnInfoKeyValue( szBuffer, "maxplayers" );
					if ( s && s[0] )
					{
						item->maxplayers = atoi( s );
						item->maxplayers = max( item->maxplayers, 0 );
						item->maxplayers = min( item->maxplayers, gpGlobals->maxClients );
					}

					g_engfuncs.pfnInfo_RemoveKey( szBuffer, "minplayers" );
					g_engfuncs.pfnInfo_RemoveKey( szBuffer, "maxplayers" );

					strcpy( item->rulebuffer, szBuffer );
				}

				item->next = cycle->items;
				cycle->items = item;
			}
			else
			{
				ALERT( at_console, "Skipping %s from mapcycle, not a valid map\n", szMap );
			}

		}

		FREE_FILE( aFileList );
	}

	item = cycle->items;

	while ( item )
	{
		next = item->next;
		item->next = newlist;
		newlist = item;
		item = next;
	}
	cycle->items = newlist;
	item = cycle->items;

	if ( !item )
	{
		return 0;
	}

	while ( item->next )
	{
		item = item->next;
	}
	item->next = cycle->items;

	cycle->next_item = item->next;

	return 1;
}

int CountPlayers( void )
{
	int	num = 0;

	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBaseEntity *pEnt = UTIL_PlayerByIndex( i );

		if ( pEnt )
		{
			num = num + 1;
		}
	}

	return num;
}

void ExtractCommandString( char *s, char *szCommand )
{
	char	pkey[512];
	char	value[512];

	char	*o;

	if ( *s == '\\' )
		s++;

	while (1)
	{
		o = pkey;
		while ( *s != '\\' )
		{
			if ( !*s )
				return;
			*o++ = *s++;
		}
		*o = 0;
		s++;

		o = value;

		while (*s != '\\' && *s)
		{
			if (!*s)
				return;
			*o++ = *s++;
		}
		*o = 0;

		strcat( szCommand, pkey );
		if ( strlen( value ) > 0 )
		{
			strcat( szCommand, " " );
			strcat( szCommand, value );
		}
		strcat( szCommand, "\n" );

		if (!*s)
			return;
		s++;
	}
}

void CHalfLifeMultiplay::ResetAllMapVotes( void )
{
	int j = 0;
	CBaseEntity *pTempEntity;
	CBasePlayer *pTempPlayer;

	pTempEntity = UTIL_FindEntityByClassname( NULL, "player" );
	while ( pTempEntity && !FNullEnt( pTempEntity->edict() ) )
	{
		pTempPlayer = GetClassPtr( (CBasePlayer *)pTempEntity->pev );
		if ( pTempPlayer->m_iTeam != UNASSIGNED )
			pTempPlayer->m_iMapVote = 0;

		pTempEntity = UTIL_FindEntityByClassname( pTempEntity, "player" );
	}

	for ( ; j < ARRAYSIZE( m_iMapVotes ); ++j )
		m_iMapVotes[j] = 0;
}

int GetMapCount( void )
{
	static mapcycle_t mapcycle2;
	char *mapcfile = (char *)CVAR_GET_STRING( "mapcyclefile" );
	mapcycle_item_s *item;
	int iCount = 0, iDone = 0;

	DestroyMapCycle( &mapcycle2 );
	ReloadMapCycleFile( mapcfile, &mapcycle2 );

	for ( item = mapcycle2.next_item; item && !iDone; item = item->next )
	{
		if ( item->next == mapcycle2.next_item )
			iDone = 1;
		++iCount;
	}
	return iCount;
}

void CHalfLifeMultiplay::DisplayMaps( CBasePlayer *player, int iVote )
{
	static mapcycle_t mapcycle2;
	char *mapcfile = (char *)CVAR_GET_STRING( "mapcyclefile" );
	mapcycle_item_s *item;
	int iCount = 0;
	char *pszNewMap = NULL;

	DestroyMapCycle( &mapcycle2 );
	ReloadMapCycleFile( mapcfile, &mapcycle2 );

	int done = 0;
	for ( item = mapcycle2.next_item; item && !done; item = item->next )
	{
		if ( item->next == mapcycle2.next_item )
			done = 1;
		++iCount;
		if ( player )
		{
			if ( m_iMapVotes[iCount - 1] == 1 )
				ClientPrint( player->pev, HUD_PRINTCONSOLE, "#Vote", UTIL_dtos1( iCount ), item->mapname, UTIL_dtos2( m_iMapVotes[iCount - 1] ) );
			else
				ClientPrint( player->pev, HUD_PRINTCONSOLE, "#Votes", UTIL_dtos1( iCount ), item->mapname, UTIL_dtos2( m_iMapVotes[iCount - 1] ) );
		}
		if ( iVote == iCount )
			pszNewMap = item->mapname;
	}

	if ( pszNewMap && iVote )
	{
		if ( !strcmp( pszNewMap, STRING( gpGlobals->mapname ) ) )
		{
			if ( timelimit.value )
			{
				timelimit.value += 30;
				UTIL_ClientPrintAll( HUD_PRINTCENTER, "#Map_Vote_Extend" );
			}
			ResetAllMapVotes();
		}
		else
			CHANGE_LEVEL( pszNewMap, NULL );
	}
}

void CHalfLifeMultiplay::ProcessMapVote( CBasePlayer *player, int iVote )
{
	CBaseEntity *pTempEntity;
	CBasePlayer *pTempPlayer;
	int iValidVotes = 0;
	int iRequiredVotes;
	int iNumPlayers = 0;

	pTempEntity = UTIL_FindEntityByClassname( NULL, "player" );
	while ( pTempEntity && !FNullEnt( pTempEntity->edict() ) )
	{
		pTempPlayer = GetClassPtr( (CBasePlayer *)pTempEntity->pev );
		if ( pTempPlayer->m_iTeam != UNASSIGNED )
		{
			++iNumPlayers;
			if ( pTempPlayer->m_iMapVote == iVote )
				++iValidVotes;
		}
		pTempEntity = UTIL_FindEntityByClassname( pTempEntity, "player" );
	}

	m_iMapVotes[iVote - 1] = iValidVotes;
	float ratio = mapvoteratio.value;
	if ( ratio > 1.0 )
	{
		CVAR_SET_STRING( "mp_mapvoteratio", "1.0" );
		ratio = 1.0;
	}
	else if ( ratio < 0.35 )
	{
		CVAR_SET_STRING( "mp_mapvoteratio", "0.35" );
		ratio = 0.35;
	}

	if ( iNumPlayers > 2 )
		iRequiredVotes = (int)(iNumPlayers * ratio + 0.5);
	else
		iRequiredVotes = 2;

	if ( iValidVotes >= iRequiredVotes )
		DisplayMaps( NULL, iVote );
	else
	{
		DisplayMaps( player, 0 );
		ClientPrint( player->pev, HUD_PRINTCONSOLE, "#Game_required_votes", UTIL_dtos1( iRequiredVotes ) );
	}
}

void CHalfLifeMultiplay::ChangeLevel( void )
{
	static char szPreviousMapCycleFile[ 256 ];
	static mapcycle_t mapcycle;

	char szNextMap[32];
	char szFirstMapInList[32];
	char szCommands[ 1500 ];
	char szRules[ 1500 ];
	int minplayers = 0, maxplayers = 0;
	strcpy( szFirstMapInList, "hldm1" );

	int	curplayers;
	BOOL do_cycle = TRUE;

	char *mapcfile = (char*)CVAR_GET_STRING( "mapcyclefile" );
	ASSERT( mapcfile != NULL );

	szCommands[ 0 ] = '\0';
	szRules[ 0 ] = '\0';

	curplayers = CountPlayers();

	if ( stricmp( mapcfile, szPreviousMapCycleFile ) )
	{
		strcpy( szPreviousMapCycleFile, mapcfile );

		DestroyMapCycle( &mapcycle );

		if ( !ReloadMapCycleFile( mapcfile, &mapcycle ) || ( !mapcycle.items ) )
		{
			ALERT( at_console, "Unable to load map cycle file %s\n", mapcfile );
			do_cycle = FALSE;
		}
	}

	if ( do_cycle && mapcycle.items )
	{
		BOOL keeplooking = FALSE;
		BOOL found = FALSE;
		mapcycle_item_s *item;

		strcpy( szNextMap, STRING(gpGlobals->mapname) );
		strcpy( szFirstMapInList, STRING(gpGlobals->mapname) );

		for ( item = mapcycle.next_item; item->next != mapcycle.next_item; item = item->next )
		{
			keeplooking = FALSE;

			ASSERT( item != NULL );

			if ( item->minplayers != 0 )
			{
				if ( curplayers >= item->minplayers )
				{
					found = TRUE;
					minplayers = item->minplayers;
				}
				else
				{
					keeplooking = TRUE;
				}
			}

			if ( item->maxplayers != 0 )
			{
				if ( curplayers <= item->maxplayers )
				{
					found = TRUE;
					maxplayers = item->maxplayers;
				}
				else
				{
					keeplooking = TRUE;
				}
			}

			if ( keeplooking )
				continue;

			found = TRUE;
			break;
		}

		if ( !found )
		{
			item = mapcycle.next_item;
		}

		mapcycle.next_item = item->next;

		strcpy( szNextMap, item->mapname );

		ExtractCommandString( item->rulebuffer, szCommands );
		strcpy( szRules, item->rulebuffer );
	}

	if ( !IS_MAP_VALID(szNextMap) )
	{
		strcpy( szNextMap, szFirstMapInList );
	}

	g_fGameOver = TRUE;

	ALERT( at_console, "CHANGE LEVEL: %s\n", szNextMap );
	if ( minplayers || maxplayers )
	{
		ALERT( at_console, "PLAYER COUNT:  min %i max %i current %i\n", minplayers, maxplayers, curplayers );
	}
	if ( strlen( szRules ) > 0 )
	{
		ALERT( at_console, "RULES:  %s\n", szRules );
	}

	CHANGE_LEVEL( szNextMap, NULL );
	if ( strlen( szCommands ) > 0 )
	{
		SERVER_COMMAND( szCommands );
	}
}

void CHalfLifeMultiplay::SendMOTDToClient( edict_t *client )
{
	int length, char_count = 0;
	char *pFileList;
	char *aFileList = pFileList = (char*)LOAD_FILE_FOR_ME( (char *)CVAR_GET_STRING( "motdfile" ), &length );

	MESSAGE_BEGIN( MSG_ONE, gmsgServerName, NULL, client );
		WRITE_STRING( CVAR_GET_STRING("hostname") );
	MESSAGE_END();

	while ( pFileList && *pFileList && char_count < MAX_MOTD_LENGTH )
	{
		char chunk[MAX_MOTD_CHUNK+1];

		if ( strlen( pFileList ) < MAX_MOTD_CHUNK )
		{
			strcpy( chunk, pFileList );
		}
		else
		{
			strncpy( chunk, pFileList, MAX_MOTD_CHUNK );
			chunk[MAX_MOTD_CHUNK] = 0;
		}

		char_count += strlen( chunk );
		if ( char_count < MAX_MOTD_LENGTH )
			pFileList = aFileList + char_count;
		else
			*pFileList = 0;

		MESSAGE_BEGIN( MSG_ONE, gmsgMOTD, NULL, client );
			WRITE_BYTE( *pFileList ? FALSE : TRUE );
			WRITE_STRING( chunk );
		MESSAGE_END();
	}

	FREE_FILE( aFileList );
}

void CHalfLifeMultiplay::ClientUserInfoChanged( CBasePlayer *pPlayer, char *infobuffer )
{
	pPlayer->SetPlayerModel( pPlayer->m_bHasC4 );
	pPlayer->SetPrefsFromUserinfo( infobuffer );
}
