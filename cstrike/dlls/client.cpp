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

#include "extdll.h"
#include "../../common/compiler.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "monsters.h"
#include "saverestore.h"
#include "spectator.h"
#include "client.h"
#include "soundent.h"
#include "gamerules.h"
#include "game.h"
#include "debug.h"
#include "customentity.h"
#include "weaponinfo.h"
#include "usercmd.h"
#include "netadr.h"
#include "pm_shared.h"
#include "voice_gamemgr.h"
#include "entity_state.h"
#include "cs_bot.h"
#include "tutor.h"
#include "hostage.h"
#include "hostage_localnav.h"
#include "career_tasks.h"
#include "hltv.h"
#include "unicode_strtools.h"

#include <ctype.h>

extern const char *BotArgs[4];
extern bool UseBotArgs;

#undef CMD_ARGC
#undef CMD_ARGV

static int CMD_ARGC( void )
{
	if ( UseBotArgs )
	{
		int i;
		for ( i = 0; i < 4; ++i )
		{
			if ( !BotArgs[i] )
				break;
		}
		return i;
	}
	return g_engfuncs.pfnCmd_Argc();
}

// All callers use nonnegative argument indices.
static const char *CMD_ARGV( int i )
{
	if ( UseBotArgs )
	{
		if ( i >= 4 )
			return NULL;
		return BotArgs[i];
	}
	return g_engfuncs.pfnCmd_Argv( i );
}

extern DLL_GLOBAL BOOL g_fGameOver;
extern DLL_GLOBAL int g_iSkillLevel;
extern DLL_GLOBAL ULONG g_ulFrameCount;
extern cvar_t timelimit;
extern int giPrecacheGrunt;
extern int gmsgSayText;
extern int gmsgBlinkAcct;
extern int gmsgTeamInfo;
extern int gmsgStatusIcon;
extern int gmsgNVGToggle;
extern int gmsgVGUIMenu;
extern int gmsgScoreInfo;
extern int gmsgMoney;
extern int gmsgBuyClose;
extern cvar_t allow_spectators;

float g_flTimeLimit;
float g_flResetTime;
unsigned short m_usResetDecals;
unsigned short g_iShadowSprite;
bool g_bClientPrintEnable = true;

extern char g_szMapBriefingText[512];
extern void SendItemStatus( CBasePlayer *pPlayer );
extern void LinkUserMessages( void );

char *sPlayerModelFiles[] =
{
	"models/player.mdl",
	"models/player/leet/leet.mdl",
	"models/player/gign/gign.mdl",
	"models/player/vip/vip.mdl",
	"models/player/gsg9/gsg9.mdl",
	"models/player/guerilla/guerilla.mdl",
	"models/player/arctic/arctic.mdl",
	"models/player/sas/sas.mdl",
	"models/player/terror/terror.mdl",
	"models/player/urban/urban.mdl",
	"models/player/spetsnaz/spetsnaz.mdl",
	"models/player/militia/militia.mdl",
};

void set_suicide_frame(entvars_t* pev)
{
	if (!FStrEq(STRING(pev->model), "models/player.mdl"))
		return;

	pev->solid		= SOLID_NOT;
	pev->movetype	= MOVETYPE_TOSS;
	pev->deadflag	= DEAD_DEAD;
	pev->nextthink	= -1;
}

inline void TeamChangeUpdate( CBasePlayer *player, int team_id )
{
	TheBots->OnEvent( EVENT_PLAYER_CHANGED_TEAM, player, NULL );
	int t = team_id ? team_id : player->m_iTeam;
	MESSAGE_BEGIN( MSG_ALL, gmsgTeamInfo );
		WRITE_BYTE( player->entindex() );
		if ( t == CT )
			WRITE_STRING( "CT" );
		else if ( t == TERRORIST )
			WRITE_STRING( "TERRORIST" );
		else if ( t == SPECTATOR )
			WRITE_STRING( "SPECTATOR" );
		else
			WRITE_STRING( "UNASSIGNED" );
	MESSAGE_END();
	if ( t != UNASSIGNED )
		player->SetScoreboardAttributes( NULL );
}

inline void BlinkAccount( CBasePlayer *player, int numBlinks )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgBlinkAcct, NULL, player->pev );
		WRITE_BYTE( numBlinks );
	MESSAGE_END();
}

BOOL ClientConnect( edict_t *pEntity, const char *pszName, const char *pszAddress, char szRejectReason[ 128 ]  )
{
	return g_pGameRules->ClientConnected( pEntity, pszName, pszAddress, szRejectReason );

}

bool g_skipCareerInitialSpawn;

void ClientDisconnect( edict_t *pEntity )
{
	CBasePlayer *pPlayer = dynamic_cast<CBasePlayer *>( CBaseEntity::Instance( pEntity ) );
	if ( g_fGameOver )
	{
		if ( pPlayer && pPlayer->IsBot() )
			TheBots->ClientDisconnect( pPlayer );
		return;
	}

	if ( pEntity->v.netname )
		UTIL_ClientPrintAll( HUD_PRINTNOTIFY, "#Game_disconnected", STRING( pEntity->v.netname ) );

	CSound *pSound = CSoundEnt::SoundPointerForIndex( CSoundEnt::ClientSoundIndex( pEntity ) );
	if ( pSound )
		pSound->Reset();

	pEntity->v.takedamage = DAMAGE_NO;
	pEntity->v.solid = SOLID_NOT;
	pEntity->v.flags = FL_DORMANT;
	if ( pPlayer )
		pPlayer->SetThink( NULL );
	UTIL_SetOrigin( &pEntity->v, pEntity->v.origin );
	g_pGameRules->ClientDisconnected( pEntity );

	if ( pPlayer && pPlayer->IsBot() )
		TheBots->ClientDisconnect( pPlayer );
}

void respawn( entvars_t *pev, BOOL fCopyCorpse )
{
	if ( gpGlobals->coop || gpGlobals->deathmatch )
	{
		CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
		if ( mp->m_iTotalRoundsPlayed > 0 )
			mp->MarkSpawnSkipped();

		CBasePlayer *pPlayer = GetClassPtr( (CBasePlayer *)pev );
		if ( mp && mp->IsCareer() && mp->ShouldSkipSpawn() && pPlayer->IsAlive() )
			g_skipCareerInitialSpawn = true;

		pPlayer->Spawn();
		g_skipCareerInitialSpawn = false;
	}
	else if ( pev->deadflag > DEAD_NO )
	{
		SERVER_COMMAND( "reload\n" );
	}
}

extern int gmsgShowMenu;

void ClientKill( edict_t *pEntity )
{
	entvars_t *pev = &pEntity->v;
	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
	CBasePlayer *pl = (CBasePlayer *)CBasePlayer::Instance( pev );
	// Preserve the cold rejection path in the server build.
	if ( pl->IsObserver() || HLSDK_UNLIKELY( pl->m_iJoiningState != JOINED ) )
		return;
	if ( pl->m_fNextSuicideTime > gpGlobals->time )
		return;

	pl->m_fNextSuicideTime = gpGlobals->time + 1.0;
	pl->m_LastHitGroup = HITGROUP_GENERIC;
	pev->health = 0;
	pl->Killed( pev, GIB_NEVER );
	if ( mp->m_pVIP == pl )
		mp->m_iConsecutiveVIP = 10;
}

void ShowMenu( CBasePlayer *pPlayer, int bitsValidSlots, int nDisplayTime, BOOL fNeedMore, char *pszText )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgShowMenu, NULL, pPlayer->pev );
		WRITE_SHORT( bitsValidSlots );
		WRITE_CHAR( nDisplayTime );
		WRITE_BYTE( fNeedMore );
		WRITE_STRING( pszText );
	MESSAGE_END();
}

void ShowVGUIMenu( CBasePlayer *pPlayer, int MenuType, int BitMask, char *szOldMenu )
{
	if ( pPlayer->m_bVGUIMenus || MenuType > 34 )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgVGUIMenu, NULL, pPlayer->pev );
			WRITE_BYTE( MenuType );
			WRITE_SHORT( BitMask );
			WRITE_CHAR( -1 );
			WRITE_BYTE( 0 );
			WRITE_STRING( " " );
		MESSAGE_END();
	}
	else
	{
		ShowMenu( pPlayer, BitMask, -1, FALSE, szOldMenu );
	}
}

extern "C" int EXPORT CountTeams( void )
{
	int iNumCT = 0, iNumTerrorist = 0;
	CBaseEntity *pPlayer = NULL;
	CBasePlayer *player;
	for ( pPlayer = UTIL_FindEntityByClassname( pPlayer, "player" );
		pPlayer && !FNullEnt( pPlayer->edict() );
		pPlayer = UTIL_FindEntityByClassname( pPlayer, "player" ) )
	{
		player = GetClassPtr( (CBasePlayer *)pPlayer->pev );
		if ( player->m_iTeam != UNASSIGNED && !(pPlayer->pev->flags & FL_DORMANT) && player->m_iTeam != SPECTATOR )
		{
			if ( player->m_iTeam == CT )
				++iNumCT;
			else if ( player->m_iTeam == TERRORIST )
				++iNumTerrorist;
		}
	}
	return iNumCT - iNumTerrorist;
}

void ListPlayers( CBasePlayer *current )
{
	CBaseEntity *pPlayer = NULL;
	CBasePlayer *player;
	char message[120];
	char cNumber[12];
	int iUserID;

	message[0] = '\0';
	for ( pPlayer = UTIL_FindEntityByClassname( pPlayer, "player" );
		pPlayer && !FNullEnt( pPlayer->edict() );
		pPlayer = UTIL_FindEntityByClassname( pPlayer, "player" ) )
	{
		if ( pPlayer->pev->flags & FL_DORMANT )
			continue;
		player = GetClassPtr( (CBasePlayer *)pPlayer->pev );
		iUserID = GETPLAYERUSERID( player->edict() );
		sprintf( cNumber, "%d", iUserID );
		strcpy( message, "\n" );
		strcat( message, cNumber );
		strcat( message, " : " );
		strcat( message, STRING( player->pev->netname ) );
		ClientPrint( current->pev, HUD_PRINTCONSOLE, message );
	}
	ClientPrint( current->pev, HUD_PRINTCONSOLE, "\n" );
}

extern "C" int EXPORT CountTeamPlayers( int iTeam )
{
	CBaseEntity *pPlayer = NULL;
	int i = 0;
	for ( pPlayer = UTIL_FindEntityByClassname( pPlayer, "player" );
		pPlayer && !FNullEnt( pPlayer->edict() );
		pPlayer = UTIL_FindEntityByClassname( pPlayer, "player" ) )
	{
		if ( pPlayer->pev->flags & FL_DORMANT )
			continue;
		if ( GetClassPtr( (CBasePlayer *)pPlayer->pev )->m_iTeam == iTeam )
			++i;
	}
	return i;
}

void ProcessKickVote( CBasePlayer *pVotingPlayer, CBasePlayer *pKickPlayer )
{
	if ( !pVotingPlayer || !pKickPlayer )
		return;

	CBaseEntity *pTempEntity = NULL;
	CBasePlayer *pTempPlayer;
	int iValidVotes = 0;
	int iVoteID = pVotingPlayer->m_iCurrentKickVote;
	int iVotesNeeded;
	float fKickPercent;
	int iTeamCount = CountTeamPlayers( pVotingPlayer->m_iTeam );
	if ( iTeamCount < 3 )
		return;

	for ( pTempEntity = UTIL_FindEntityByClassname( pTempEntity, "player" );
		pTempEntity && !FNullEnt( pTempEntity->edict() );
		pTempEntity = UTIL_FindEntityByClassname( pTempEntity, "player" ) )
	{
		pTempPlayer = GetClassPtr( (CBasePlayer *)pTempEntity->pev );
		if ( pTempPlayer && pTempPlayer->m_iTeam != UNASSIGNED && pTempPlayer->m_iTeam == pVotingPlayer->m_iTeam
			&& iVoteID == pTempPlayer->m_iCurrentKickVote )
			++iValidVotes;
	}

	fKickPercent = kick_percent.value;
	if ( fKickPercent < 0 )
	{
		CVAR_SET_STRING( "mp_kickpercent", "0.0" );
		fKickPercent = 0;
	}
	else if ( fKickPercent > 1 )
	{
		CVAR_SET_STRING( "mp_kickpercent", "1.0" );
		fKickPercent = 1;
	}
	iVotesNeeded = (int)( fKickPercent * iTeamCount + 0.5 );
	if ( iValidVotes >= iVotesNeeded )
	{
		UTIL_ClientPrintAll( HUD_PRINTCENTER, "#Game_kicked", STRING( pKickPlayer->pev->netname ) );
		SERVER_COMMAND( UTIL_VarArgs( "kick # %d\n", iVoteID ) );
		for ( pTempEntity = UTIL_FindEntityByClassname( pTempEntity, "player" );
			pTempEntity && !FNullEnt( pTempEntity->edict() );
			pTempEntity = UTIL_FindEntityByClassname( pTempEntity, "player" ) )
		{
			pTempPlayer = GetClassPtr( (CBasePlayer *)pTempEntity->pev );
			if ( pTempPlayer && pTempPlayer->m_iTeam != UNASSIGNED && pTempPlayer->m_iTeam == pVotingPlayer->m_iTeam
				&& iVoteID == pTempPlayer->m_iCurrentKickVote )
				pTempPlayer->m_iCurrentKickVote = 0;
		}
	}
}

char *GetTeam( int teamNo );

TeamName SelectDefaultTeam( void )
{
	TeamName team;
	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
	if ( mp->m_iNumTerrorist < mp->m_iNumCT )
		team = TERRORIST;
	else if ( mp->m_iNumTerrorist > mp->m_iNumCT )
		team = CT;
	else if ( mp->m_iNumTerroristWins < mp->m_iNumCTWins )
		team = TERRORIST;
	else if ( mp->m_iNumTerroristWins > mp->m_iNumCTWins )
		team = CT;
	else if ( !RANDOM_LONG( 0, 1 ) )
		team = CT;
	else
		team = TERRORIST;

	if ( mp->TeamFull( team ) )
	{
		team = team == TERRORIST ? CT : TERRORIST;
		if ( mp->TeamFull( team ) )
			return UNASSIGNED;
	}
	return team;
}

void CheckStartMoney( void )
{
	int money = (int)startmoney.value;
	if ( money > 16000 )
		CVAR_SET_FLOAT( "mp_startmoney", 16000 );
	else if ( money < 800 )
		CVAR_SET_FLOAT( "mp_startmoney", 800 );
}

void ClientPutInServer( edict_t *pEntity )
{
	CBasePlayer *pPlayer;
	CBaseEntity *Target;
	Vector CamAngles;
	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
	entvars_t *pev = &pEntity->v;

	pPlayer = GetClassPtr( (CBasePlayer *)pev );
	pPlayer->SetCustomDecalFrames( -1 );
	pPlayer->SetPrefsFromUserinfo( g_engfuncs.pfnGetInfoKeyBuffer( pEntity ) );

	if ( !g_pGameRules->IsMultiplayer() )
	{
		pPlayer->Spawn();
		return;
	}

	pPlayer->m_bNotKilled = true;
	pPlayer->m_iIgnoreGlobalChat = 0;
	pPlayer->m_iTeamKills = 0;
	pPlayer->m_bJustConnected = true;
	pPlayer->Spawn();

	pPlayer->m_iNumSpawns = 0;
	pPlayer->m_bTeamChanged = false;
	CheckStartMoney();
	pPlayer->m_iAccount = (int)startmoney.value;
	pPlayer->m_fGameHUDInitialized = FALSE;
	pPlayer->m_flDisplayHistory &= ~2;

	pPlayer->pev->flags |= FL_SPECTATOR;
	pPlayer->pev->solid = SOLID_NOT;
	pPlayer->pev->movetype = MOVETYPE_NOCLIP;
	pPlayer->pev->effects = EF_NODRAW;
	pPlayer->pev->effects |= EF_NOINTERP;
	pPlayer->pev->takedamage = DAMAGE_NO;
	pPlayer->pev->deadflag = DEAD_DEAD;
	pPlayer->pev->velocity = g_vecZero;
	pPlayer->pev->punchangle = g_vecZero;
	pPlayer->m_iJoiningState = READINGLTEXT;
	pPlayer->m_iTeam = UNASSIGNED;
	pPlayer->pev->fixangle = TRUE;
	pPlayer->m_iModelName = MODEL_URBAN;
	pPlayer->m_bContextHelp = true;
	pPlayer->m_bHasNightVision = false;
	pPlayer->m_iHostagesKilled = 0;
	pPlayer->m_iMapVote = 0;
	pPlayer->m_iCurrentKickVote = 0;
	pPlayer->m_fDeadTime = 0;
	pPlayer->has_disconnected = false;
	pPlayer->m_iMenu = Menu_OFF;
	pPlayer->ClearAutoBuyData();
	pPlayer->m_rebuyString = NULL;

	g_engfuncs.pfnSetClientMaxspeed( pPlayer->edict(), 1 );
	SET_MODEL( pPlayer->edict(), "models/player.mdl" );
	pPlayer->SetThink( NULL );

	pPlayer->m_pIntroCamera = UTIL_FindEntityByClassname( NULL, "trigger_camera" );
	if ( mp && mp->m_bMapHasCameras == 2 )
	{
		if ( pPlayer->m_pIntroCamera )
			mp->m_bMapHasCameras = TRUE;
		else
			mp->m_bMapHasCameras = FALSE;
	}

	if ( pPlayer->m_pIntroCamera )
		Target = UTIL_FindEntityByTargetname( NULL, STRING( pPlayer->m_pIntroCamera->pev->target ) );

	if ( !pPlayer->m_pIntroCamera || !Target )
	{
		pPlayer->m_iTeam = CT;
		if ( mp )
			mp->GetPlayerSpawnSpot( pPlayer );
		pPlayer->m_iTeam = UNASSIGNED;
		pPlayer->pev->v_angle = g_vecZero;
		pPlayer->pev->angles = gpGlobals->v_forward;
	}
	else
	{
		CamAngles = Target->pev->origin - pPlayer->m_pIntroCamera->pev->origin;
		CamAngles = CamAngles.Normalize();
		CamAngles = UTIL_VecToAngles( CamAngles );
		CamAngles.x = -CamAngles.x;
		UTIL_SetOrigin( pPlayer->pev, pPlayer->m_pIntroCamera->pev->origin );
		pPlayer->pev->angles = CamAngles;
		pPlayer->pev->v_angle = pPlayer->pev->angles;
		pPlayer->m_fIntroCamTime = gpGlobals->time + 6;
		pev->view_ofs = g_vecZero;
	}

	TheBots->OnEvent( EVENT_PLAYER_CHANGED_TEAM, pPlayer );
	pPlayer->m_iJoiningState = SHOWLTEXT;

	static char sName[128];
	strcpy( sName, STRING( pPlayer->pev->netname ) );
	for ( char *pApersand = sName; pApersand && *pApersand; ++pApersand )
	{
		if ( *pApersand == '%' )
			*pApersand = ' ';
	}
	UTIL_ClientPrintAll( HUD_PRINTNOTIFY, "#Game_connected", sName[0] ? sName : "<unconnected>" );
}

int Q_strlen( const char *str )
{
	int count = 0;
	if ( str )
	{
		while ( *str++ )
			++count;
	}
	return count;
}

void Host_Say( edict_t *pEntity, int teamonly )
{
	CBasePlayer *client;
	int j;
	char *p;
	char text[128];
	char szTemp[256];
	const char *cpSay = "say";
	const char *cpSayTeam = "say_team";
	const char *pcmd = CMD_ARGV(0);
	bool bSenderDead = false;

	entvars_t *pev = &pEntity->v;
	CBasePlayer *player = GetClassPtr( (CBasePlayer *)pev );
	if ( player->m_flLastTalk != 0 && gpGlobals->time - player->m_flLastTalk < 0.66 )
		return;

	player->m_flLastTalk = gpGlobals->time;

	if ( player->pev->deadflag != DEAD_NO )
		bSenderDead = true;

	if ( CMD_ARGC() == 0 )
		return;

	if ( !stricmp( pcmd, cpSay) || !stricmp( pcmd, cpSayTeam ) )
	{
		if ( CMD_ARGC() >= 2 )
		{
			p = (char *)CMD_ARGS();
		}
		else
		{
			return;
		}
	}
	else
	{
		if ( CMD_ARGC() >= 2 )
		{
			sprintf( szTemp, "%s %s", ( char * )pcmd, (char *)CMD_ARGS() );
		}
		else
		{
			sprintf( szTemp, "%s", ( char * )pcmd );
		}
		p = szTemp;
	}

	if (*p == '"')
	{
		p++;
		p[strlen(p)-1] = 0;
	}

	if ( !p || !p[0] || !Q_UnicodeValidate ( p ) )
		return;

	Q_StripUnprintableAndSpace( p );
	if ( !Q_strlen( p ) )
		return;

	const char *placeName = NULL;
	if ( teamonly == 1 && (player->m_iTeam == CT || player->m_iTeam == TERRORIST) )
	{
		Place playerPlace = TheNavAreaGrid.GetPlace( &player->pev->origin );
		const BotPhraseList *placeList = TheBotPhrases->GetPlaceList();
		int i = 0;
		if ( placeList )
		{
			for ( BotPhraseList::const_iterator iter = placeList->begin(); iter != placeList->end(); ++iter, ++i )
			{
				if ( playerPlace == (*iter)->GetID() )
				{
					placeName = (*iter)->GetName();
					break;
				}
			}
		}
	}

	char *pszFormat;
	char *pszConsoleFormat;
	bool consoleUsesPlaceName = false;
	if ( teamonly == 1 )
	{
		if ( player->m_iTeam == CT )
		{
			if ( !bSenderDead )
			{
				if ( placeName )
				{
					pszFormat = "#Cstrike_Chat_CT_Loc";
					pszConsoleFormat = "(Counter-Terrorist) %s @ %s : %s";
					consoleUsesPlaceName = true;
				}
				else
				{
					pszFormat = "#Cstrike_Chat_CT";
					pszConsoleFormat = "(Counter-Terrorist) %s : %s";
				}
			}
			else
			{
				pszFormat = "#Cstrike_Chat_CT_Dead";
				pszConsoleFormat = "*DEAD*(Counter-Terrorist) %s : %s";
			}
		}
		else if ( player->m_iTeam == TERRORIST )
		{
			if ( !bSenderDead )
			{
				if ( placeName )
				{
					pszFormat = "#Cstrike_Chat_T_Loc";
					pszConsoleFormat = "(Terrorist) %s @ %s : %s";
					consoleUsesPlaceName = true;
				}
				else
				{
					pszFormat = "#Cstrike_Chat_T";
					pszConsoleFormat = "(Terrorist) %s : %s";
				}
			}
			else
			{
				pszFormat = "#Cstrike_Chat_T_Dead";
				pszConsoleFormat = "*DEAD*(Terrorist) %s : %s";
			}
		}
		else
		{
			pszFormat = "#Cstrike_Chat_Spec";
			pszConsoleFormat = "(Spectator) %s : %s";
		}
	}
	else
	{
		if ( !bSenderDead )
		{
			pszFormat = "#Cstrike_Chat_All";
			pszConsoleFormat = "%s : %s";
		}
		else
		{
			if ( player->m_iTeam != SPECTATOR )
			{
				pszFormat = "#Cstrike_Chat_AllDead";
				pszConsoleFormat = "*DEAD* %s : %s";
			}
			else
			{
				pszFormat = "#Cstrike_Chat_AllSpec";
				pszConsoleFormat = "*SPEC* %s : %s";
			}
		}
	}

	text[0] = 0;
	j = sizeof(text) - 2 - strlen( text );
	j -= strlen( pszFormat ) + 1;
	if ( placeName )
		j -= strlen( placeName ) + 1;
	if ( (int)strlen( p ) > j )
		p[j] = 0;

	for ( char *pAmpersand = p; pAmpersand && *pAmpersand; ++pAmpersand )
	{
		if ( *pAmpersand == '%' && pAmpersand[1] && pAmpersand[1] != ' ' && pAmpersand[1] != 'l' )
			*pAmpersand = ' ';
	}

	strcat( text, p );
	strcat( text, "\n" );

	client = NULL;
	while ( (client = (CBasePlayer *)UTIL_FindEntityByClassname( client, "player" )) != NULL && !FNullEnt( client->edict() ) )
	{
		if ( !client->pev || client->edict() == pEntity || !client->IsNetClient() )
			continue;
		if ( gpGlobals->deathmatch && ((CHalfLifeMultiplay *)g_pGameRules)->m_VoiceGameMgr.PlayerHasBlockedPlayer( client, player ) )
			continue;
		if ( teamonly && client->m_iTeam != player->m_iTeam )
			continue;
		if ( ((client->pev->deadflag == DEAD_NO && bSenderDead) ||
			 (client->pev->deadflag != DEAD_NO && !bSenderDead)) &&
			 !(player->pev->flags & FL_PROXY) )
			continue;

		if ( client->m_iIgnoreGlobalChat == 1 && client->m_iTeam == player->m_iTeam )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgSayText, NULL, client->pev );
				WRITE_BYTE( ENTINDEX( pEntity ) );
				WRITE_STRING( pszFormat );
				WRITE_STRING( "" );
				WRITE_STRING( text );
				if ( placeName )
				{
					WRITE_STRING( placeName );
				}
			MESSAGE_END();
		}
		else if ( client->m_iIgnoreGlobalChat == 0 )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgSayText, NULL, client->pev );
				WRITE_BYTE( ENTINDEX( pEntity ) );
				WRITE_STRING( pszFormat );
				WRITE_STRING( "" );
				WRITE_STRING( text );
				if ( placeName )
				{
					WRITE_STRING( placeName );
				}
			MESSAGE_END();
		}
	}

	MESSAGE_BEGIN( MSG_ONE, gmsgSayText, NULL, &pEntity->v );
		WRITE_BYTE( ENTINDEX( pEntity ) );
		WRITE_STRING( pszFormat );
		WRITE_STRING( "" );
		WRITE_STRING( text );
		if ( placeName )
			WRITE_STRING( placeName );
	MESSAGE_END();

	{
		char *fullText;
		if ( consoleUsesPlaceName && placeName )
			fullText = UTIL_VarArgs( pszConsoleFormat, STRING( player->pev->netname ), placeName, text );
		else
			fullText = UTIL_VarArgs( pszConsoleFormat, STRING( player->pev->netname ), text );
		g_engfuncs.pfnServerPrint( fullText );
	}

	if ( CVAR_GET_FLOAT( "mp_logmessages" ) )
	{
		char *temp;
		char *szTeam;
		char *deadText = "";

		if ( teamonly == 1 )
			temp = "say_team";
		else
			temp = "say";

		szTeam = GetTeam( player->m_iTeam );
		if ( player->m_iTeam != SPECTATOR && bSenderDead )
			deadText = " (dead)";

		UTIL_LogPrintf( "\"%s<%i><%s><%s>\" %s \"%s\"%s\n", STRING( player->pev->netname ),
			GETPLAYERUSERID( player->edict() ), GETPLAYERAUTHID( player->edict() ), szTeam, temp, p, deadText );
	}
}

inline void DropSecondary( CBasePlayer *pPlayer )
{
	if ( pPlayer->HasShield() )
	{
		CBasePlayerWeapon *pWeapon = (CBasePlayerWeapon *)pPlayer->m_pActiveItem;
		if ( pPlayer->IsProtectedByShield() )
		{
			if ( pWeapon )
				pWeapon->SecondaryAttack();
		}
		pPlayer->m_bShieldDrawn = false;
	}

	if ( pPlayer->m_rgpPlayerItems[PISTOL_SLOT] )
		pPlayer->DropPlayerItem( STRING( pPlayer->m_rgpPlayerItems[PISTOL_SLOT]->pev->classname ) );
}

void DropPrimary( CBasePlayer *pPlayer )
{
	if ( pPlayer->HasShield() )
		pPlayer->DropShield( true );
	else if ( pPlayer->m_rgpPlayerItems[PRIMARY_WEAPON_SLOT] )
		pPlayer->DropPlayerItem( STRING( pPlayer->m_rgpPlayerItems[PRIMARY_WEAPON_SLOT]->pev->classname ) );
}

bool CanBuyThis( CBasePlayer *pPlayer, int iWeapon )
{
	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;

	if ( pPlayer->HasShield() && iWeapon == WEAPON_ELITE )
		return false;

	if ( pPlayer->HasShield() && iWeapon == WEAPON_SHIELDGUN )
		return false;

	if ( pPlayer->m_rgpPlayerItems[PISTOL_SLOT] && pPlayer->m_rgpPlayerItems[PISTOL_SLOT]->m_iId == WEAPON_ELITE && iWeapon == WEAPON_SHIELDGUN )
		return false;

	if ( pPlayer->m_rgpPlayerItems[PRIMARY_WEAPON_SLOT] && pPlayer->m_rgpPlayerItems[PRIMARY_WEAPON_SLOT]->m_iId == iWeapon )
	{
		if ( g_bClientPrintEnable )
			ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Cstrike_Already_Own_Weapon" );
		return false;
	}

	if ( pPlayer->m_rgpPlayerItems[PISTOL_SLOT] && pPlayer->m_rgpPlayerItems[PISTOL_SLOT]->m_iId == iWeapon )
	{
		if ( g_bClientPrintEnable )
			ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Cstrike_Already_Own_Weapon" );
		return false;
	}

	if ( !CanBuyWeaponByMaptype( pPlayer->m_iTeam, (WeaponIdType)iWeapon, mp->m_iMapHasVIPSafetyZone == 1 ) )
	{
		if ( g_bClientPrintEnable )
			ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Cannot_Buy_This" );
		return false;
	}
	return true;
}

void BuyPistol( CBasePlayer *pPlayer, int iSlot )
{
	int iWeapon = 0;
	int iWeaponPrice = 0;
	const char *pszWeapon = NULL;

	if ( !pPlayer->CanPlayerBuy( true ) || iSlot < 1 || iSlot > 5 )
	{
		return;
	}

	switch ( iSlot )
	{
	case 1:
		iWeapon = WEAPON_GLOCK18;
		iWeaponPrice = GLOCK18_PRICE;
		pszWeapon = "weapon_glock18";
		break;
	case 2:
		iWeapon = WEAPON_USP;
		iWeaponPrice = USP_PRICE;
		pszWeapon = "weapon_usp";
		break;
	case 3:
		iWeapon = WEAPON_P228;
		iWeaponPrice = P228_PRICE;
		pszWeapon = "weapon_p228";
		break;
	case 4:
		iWeapon = WEAPON_DEAGLE;
		iWeaponPrice = DEAGLE_PRICE;
		pszWeapon = "weapon_deagle";
		break;
	case 5:
		if ( pPlayer->m_iTeam == CT )
		{
			iWeapon = WEAPON_FIVESEVEN;
			iWeaponPrice = FIVESEVEN_PRICE;
			pszWeapon = "weapon_fiveseven";
		}
		else
		{
			iWeapon = WEAPON_ELITE;
			iWeaponPrice = ELITE_PRICE;
			pszWeapon = "weapon_elite";
		}
		break;
	}

	if ( !CanBuyThis( pPlayer, iWeapon ) )
		return;

	if ( pPlayer->m_iAccount >= iWeaponPrice )
	{
		DropSecondary( pPlayer );
		pPlayer->GiveNamedItem( pszWeapon );
		pPlayer->AddAccount( -iWeaponPrice, true );
		if ( TheTutor )
			TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, pPlayer, NULL );
	}
	else if ( g_bClientPrintEnable )
	{
		ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Not_Enough_Money" );
		BlinkAccount( pPlayer, 2 );
	}
}

void BuyShotgun( CBasePlayer *pPlayer, int iSlot )
{
	int iWeapon = 0;
	int iWeaponPrice = 0;
	const char *pszWeapon = NULL;

	if ( !pPlayer->CanPlayerBuy( true ) || iSlot < 1 || iSlot > 2 )
	{
		return;
	}

	switch ( iSlot )
	{
	case 1:
		iWeapon = WEAPON_M3;
		iWeaponPrice = M3_PRICE;
		pszWeapon = "weapon_m3";
		break;
	case 2:
		iWeapon = WEAPON_XM1014;
		iWeaponPrice = XM1014_PRICE;
		pszWeapon = "weapon_xm1014";
		break;
	}

	if ( !CanBuyThis( pPlayer, iWeapon ) )
		return;

	if ( pPlayer->m_iAccount >= iWeaponPrice )
	{
		DropPrimary( pPlayer );
		pPlayer->GiveNamedItem( pszWeapon );
		pPlayer->AddAccount( -iWeaponPrice, true );
		if ( TheTutor )
			TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, pPlayer, NULL );
	}
	else if ( g_bClientPrintEnable )
	{
		ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Not_Enough_Money" );
		BlinkAccount( pPlayer, 2 );
	}
}

void BuySubMachineGun( CBasePlayer *pPlayer, int iSlot )
{
	int iWeapon = 0;
	int iWeaponPrice = 0;
	const char *pszWeapon = NULL;

	if ( !pPlayer->CanPlayerBuy( true ) || iSlot < 1 || iSlot > 4 )
	{
		return;
	}

	switch ( iSlot )
	{
	case 1:
		if ( pPlayer->m_iTeam == CT )
		{
			iWeapon = WEAPON_TMP;
			iWeaponPrice = TMP_PRICE;
			pszWeapon = "weapon_tmp";
		}
		else
		{
			iWeapon = WEAPON_MAC10;
			iWeaponPrice = MAC10_PRICE;
			pszWeapon = "weapon_mac10";
		}
		break;
	case 2:
		iWeapon = WEAPON_MP5N;
		iWeaponPrice = MP5NAVY_PRICE;
		pszWeapon = "weapon_mp5navy";
		break;
	case 3:
		iWeapon = WEAPON_UMP45;
		iWeaponPrice = UMP45_PRICE;
		pszWeapon = "weapon_ump45";
		break;
	case 4:
		iWeapon = WEAPON_P90;
		iWeaponPrice = P90_PRICE;
		pszWeapon = "weapon_p90";
		break;
	}

	if ( !CanBuyThis( pPlayer, iWeapon ) )
		return;

	if ( pPlayer->m_iAccount >= iWeaponPrice )
	{
		DropPrimary( pPlayer );
		pPlayer->GiveNamedItem( pszWeapon );
		pPlayer->AddAccount( -iWeaponPrice, true );
		if ( TheTutor )
			TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, pPlayer, NULL );
	}
	else if ( g_bClientPrintEnable )
	{
		ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Not_Enough_Money" );
		BlinkAccount( pPlayer, 2 );
	}
}

void BuyWeaponByWeaponID( CBasePlayer *pPlayer, WeaponIdType weaponID )
{
	if ( !pPlayer->CanPlayerBuy( true ) )
		return;
	if ( !CanBuyThis( pPlayer, weaponID ) )
		return;

	const WeaponInfoStruct *info = GetWeaponInfo( weaponID );
	if ( !info || !info->entityName )
		return;

	if ( pPlayer->m_iAccount >= info->cost )
	{
		if ( IsPrimaryWeapon( weaponID ) )
			DropPrimary( pPlayer );
		else
			DropSecondary( pPlayer );

		pPlayer->GiveNamedItem( info->entityName );
		pPlayer->AddAccount( -info->cost, true );
		if ( TheTutor )
			TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, pPlayer, NULL );
	}
	else if ( g_bClientPrintEnable )
	{
		ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Not_Enough_Money" );
		BlinkAccount( pPlayer, 2 );
	}
}

void BuyRifle( CBasePlayer *pPlayer, int iSlot )
{
	int iWeapon = 0;
	int iWeaponPrice = 0;
	bool bIsCT = false;
	const char *pszWeapon = NULL;

	if ( !pPlayer->CanPlayerBuy( true ) || iSlot < 1 || iSlot > 6 )
	{
		return;
	}

	bIsCT = ( pPlayer->m_iTeam == CT );

	switch ( iSlot )
	{
	default:
	case 1:
		if ( bIsCT )
		{
			iWeapon = WEAPON_FAMAS;
			iWeaponPrice = FAMAS_PRICE;
			pszWeapon = "weapon_famas";
		}
		else
		{
			iWeapon = WEAPON_GALIL;
			iWeaponPrice = GALIL_PRICE;
			pszWeapon = "weapon_galil";
		}
		break;
	case 2:
		if ( bIsCT )
		{
			iWeapon = WEAPON_SCOUT;
			iWeaponPrice = SCOUT_PRICE;
			pszWeapon = "weapon_scout";
		}
		else
		{
			iWeapon = WEAPON_AK47;
			iWeaponPrice = AK47_PRICE;
			pszWeapon = "weapon_ak47";
		}
		break;
	case 3:
		if ( bIsCT )
		{
			iWeapon = WEAPON_M4A1;
			iWeaponPrice = M4A1_PRICE;
			pszWeapon = "weapon_m4a1";
		}
		else
		{
			iWeapon = WEAPON_SCOUT;
			iWeaponPrice = SCOUT_PRICE;
			pszWeapon = "weapon_scout";
		}
		break;
	case 4:
		if ( bIsCT )
		{
			iWeapon = WEAPON_AUG;
			iWeaponPrice = AUG_PRICE;
			pszWeapon = "weapon_aug";
		}
		else
		{
			iWeapon = WEAPON_SG552;
			iWeaponPrice = SG552_PRICE;
			pszWeapon = "weapon_sg552";
		}
		break;
	case 5:
		if ( bIsCT )
		{
			iWeapon = WEAPON_SG550;
			iWeaponPrice = SG550_PRICE;
			pszWeapon = "weapon_sg550";
		}
		else
		{
			iWeapon = WEAPON_AWP;
			iWeaponPrice = AWP_PRICE;
			pszWeapon = "weapon_awp";
		}
		break;
	case 6:
		if ( bIsCT )
		{
			iWeapon = WEAPON_AWP;
			iWeaponPrice = AWP_PRICE;
			pszWeapon = "weapon_awp";
		}
		else
		{
			iWeapon = WEAPON_G3SG1;
			iWeaponPrice = G3SG1_PRICE;
			pszWeapon = "weapon_g3sg1";
		}
		break;
	}

	if ( !CanBuyThis( pPlayer, iWeapon ) )
		return;

	if ( pPlayer->m_iAccount >= iWeaponPrice )
	{
		DropPrimary( pPlayer );
		pPlayer->GiveNamedItem( pszWeapon );
		pPlayer->AddAccount( -iWeaponPrice, true );
		if ( TheTutor )
			TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, pPlayer, NULL );
	}
	else if ( g_bClientPrintEnable )
	{
		ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Not_Enough_Money" );
		BlinkAccount( pPlayer, 2 );
	}
}

void CheckStartMoney( void );

extern int gmsgSpectator;

void BuyMachineGun( CBasePlayer *pPlayer, int iSlot )
{
	int iWeapon = 0;
	int iWeaponPrice = 0;
	const char *pszWeapon = NULL;

	if ( !pPlayer->CanPlayerBuy( true ) || iSlot < 1 || iSlot > 1 )
	{
		return;
	}

	switch ( iSlot )
	{
	case 1:
		iWeapon = WEAPON_M249;
		iWeaponPrice = M249_PRICE;
		pszWeapon = "weapon_m249";
		break;
	}

	if ( !CanBuyThis( pPlayer, iWeapon ) )
		return;

	if ( pPlayer->m_iAccount >= iWeaponPrice )
	{
		DropPrimary( pPlayer );
		pPlayer->GiveNamedItem( pszWeapon );
		pPlayer->AddAccount( -iWeaponPrice, true );
		if ( TheTutor )
			TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, pPlayer, NULL );
	}
	else if ( g_bClientPrintEnable )
	{
		ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Not_Enough_Money" );
		BlinkAccount( pPlayer, 2 );
	}
}

void BuyItem( CBasePlayer *pPlayer, int iSlot )
{
	int iItem = 0;
	int iItemPrice = 0;
	const char *pszItem = NULL;

	if ( !pPlayer->CanPlayerBuy( true ) )
		return;

	if ( pPlayer->m_iTeam == CT )
	{
		if ( iSlot < 1 || iSlot > 8 )
			return;
	}
	else if ( iSlot < 1 || iSlot > 6 )
	{
		return;
	}

	switch ( iSlot )
	{
	case 1:
		if ( pPlayer->pev->armorvalue >= 100 )
		{
			if ( g_bClientPrintEnable )
				ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Already_Have_Kevlar" );
			return;
		}
		if ( pPlayer->m_iAccount < KEVLAR_PRICE )
		{
			if ( g_bClientPrintEnable )
			{
				ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Not_Enough_Money" );
				BlinkAccount( pPlayer, 2 );
			}
			return;
		}
		if ( pPlayer->m_iKevlar == 2 )
		{
			if ( g_bClientPrintEnable )
				ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Already_Have_Helmet_Bought_Kevlar" );
		}
		pPlayer->GiveNamedItem( "item_kevlar" );
		pPlayer->AddAccount( -KEVLAR_PRICE, true );

		if ( TheTutor )
			TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, pPlayer, NULL );

		break;

	case 2:
	{
		int fullArmor = (pPlayer->pev->armorvalue >= 100) ? TRUE : FALSE;
		int helmet = (pPlayer->m_iKevlar == 2) ? TRUE : FALSE;
		int price = 0, enoughMoney = FALSE;

		if ( fullArmor && helmet )
		{
			if ( g_bClientPrintEnable )
				ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Already_Have_Kevlar_Helmet" );
			return;
		}
		else if ( fullArmor && !helmet && pPlayer->m_iAccount >= HELMET_PRICE )
		{
			price = HELMET_PRICE;
			enoughMoney = TRUE;

			if ( g_bClientPrintEnable )
			{
				ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Already_Have_Kevlar_Bought_Helmet" );
			}
		}
		else if ( helmet && pPlayer->m_iAccount >= KEVLAR_PRICE )
		{
			price = KEVLAR_PRICE;
			enoughMoney = TRUE;

			if ( g_bClientPrintEnable )
			{
				ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Already_Have_Helmet_Bought_Kevlar" );
			}
		}
		else if ( pPlayer->m_iAccount >= ASSAULTSUIT_PRICE )
		{
			price = ASSAULTSUIT_PRICE;
			enoughMoney = TRUE;
		}

		if ( !enoughMoney )
		{
			if ( g_bClientPrintEnable )
			{
				ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Not_Enough_Money" );
				BlinkAccount( pPlayer, 2 );
			}
			return;
		}
		pPlayer->GiveNamedItem( "item_assaultsuit" );
		pPlayer->AddAccount( -price, true );

		if ( TheTutor )
			TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, pPlayer, NULL );

		break;
	}

	case 3:
		if ( pPlayer->AmmoInventory( pPlayer->GetAmmoIndex( "Flashbang" ) ) >= 2 )
		{
			if ( !g_bClientPrintEnable )
				return;

			// Flashbangs and HE grenades share the inventory warning.
grenadeLimit:
			ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Cannot_Carry_Anymore" );
			return;
		}
		if ( pPlayer->m_iAccount < FLASHBANG_PRICE )
		{
			if ( g_bClientPrintEnable )
			{
				ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Not_Enough_Money" );
				BlinkAccount( pPlayer, 2 );
			}
			return;
		}
		pPlayer->GiveNamedItem( "weapon_flashbang" );
		pPlayer->AddAccount( -FLASHBANG_PRICE, true );

		if ( TheTutor )
			TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, pPlayer, NULL );

		break;

	case 4:
		if ( pPlayer->AmmoInventory( pPlayer->GetAmmoIndex( "HEGrenade" ) ) >= 1 )
		{
			if ( g_bClientPrintEnable )
				goto grenadeLimit;
			return;
		}
		if ( pPlayer->m_iAccount < HEGRENADE_PRICE )
		{
			if ( g_bClientPrintEnable )
			{
				ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Not_Enough_Money" );
				BlinkAccount( pPlayer, 2 );
			}
			return;
		}
		pPlayer->GiveNamedItem( "weapon_hegrenade" );
		pPlayer->AddAccount( -HEGRENADE_PRICE, true );

		if ( TheTutor )
			TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, pPlayer, NULL );

		break;

	case 5:
		if ( pPlayer->AmmoInventory( pPlayer->GetAmmoIndex( "SmokeGrenade" ) ) >= 1 )
		{
			if ( g_bClientPrintEnable )
				ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Cannot_Carry_Anymore" );
			return;
		}
		if ( pPlayer->m_iAccount < SMOKEGRENADE_PRICE )
		{
			if ( g_bClientPrintEnable )
			{
				ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Not_Enough_Money" );
				BlinkAccount( pPlayer, 2 );
			}
			return;
		}
		pPlayer->GiveNamedItem( "weapon_smokegrenade" );
		pPlayer->AddAccount( -SMOKEGRENADE_PRICE, true );

		if ( TheTutor )
			TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, pPlayer, NULL );

		break;

	case 6:
		if ( pPlayer->m_bHasNightVision )
		{
			if ( !g_bClientPrintEnable )
				return;

			// The defuse kit uses the same message as night vision.
alreadyEquipped:
			ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Already_Have_One" );
			return;
		}
		if ( pPlayer->m_iAccount < NVG_PRICE )
		{
			// Match the cold, out-of-line warning path for night vision.
			if ( HLSDK_UNLIKELY( g_bClientPrintEnable != 0 ) )
			{
				ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Not_Enough_Money" );
				BlinkAccount( pPlayer, 2 );
			}
			return;
		}
		if ( !(pPlayer->m_flDisplayHistory & (1 << 20)) )
		{
			pPlayer->HintMessage( "#Hint_use_nightvision", FALSE, FALSE );
			pPlayer->m_flDisplayHistory |= (1 << 20);
		}
		EMIT_SOUND( pPlayer->edict(), CHAN_ITEM, "items/equip_nvg.wav", 1, ATTN_NORM );
		pPlayer->m_bHasNightVision = true;
		pPlayer->AddAccount( -NVG_PRICE, true );
		SendItemStatus( pPlayer );

		if ( TheTutor )
			TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, pPlayer, NULL );

		break;

	case 7:
		if ( pPlayer->m_iTeam != CT || !((CHalfLifeMultiplay *)g_pGameRules)->m_bMapHasBombTarget )
			return;
		if ( pPlayer->m_bHasDefuser )
		{
			if ( g_bClientPrintEnable )
				goto alreadyEquipped;
			return;
		}
		if ( pPlayer->m_iAccount < DEFUSEKIT_PRICE )
		{
			if ( g_bClientPrintEnable )
			{
				ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Not_Enough_Money" );
				BlinkAccount( pPlayer, 2 );
			}
			return;
		}
		pPlayer->m_bHasDefuser = true;
		MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pPlayer->pev );
			WRITE_BYTE( 1 );
			WRITE_STRING( "defuser" );
			WRITE_BYTE( 0 );
			WRITE_BYTE( 160 );
			WRITE_BYTE( 0 );
		MESSAGE_END();
		pPlayer->pev->body = 1;
		pPlayer->AddAccount( -DEFUSEKIT_PRICE, true );
		EMIT_SOUND( pPlayer->edict(), CHAN_ITEM, "items/kevlar.wav", 1, ATTN_NORM );
		SendItemStatus( pPlayer );
		pPlayer->SetScoreboardAttributes( NULL );

		if ( TheTutor )
			TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, pPlayer, NULL );

		break;

	case 8:
		if ( !CanBuyThis( pPlayer, WEAPON_SHIELDGUN ) )
			return;
		if ( pPlayer->m_iAccount < SHIELDGUN_PRICE )
		{
			if ( g_bClientPrintEnable )
			{
				ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Not_Enough_Money" );
				BlinkAccount( pPlayer, 2 );
			}
			return;
		}
		DropPrimary( pPlayer );
		pPlayer->GiveShield( true );
		pPlayer->AddAccount( -SHIELDGUN_PRICE, true );
		EMIT_SOUND( pPlayer->edict(), CHAN_ITEM, "items/gunpickup2.wav", 1, ATTN_NORM );

		if ( TheTutor )
			TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, pPlayer, NULL );

		break;
	}
}

void HandleMenu_ChooseAppearance( CBasePlayer *player, int slot )
{
	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
	struct
	{
		ModelName model_id;
		char *model_name;
		int model_name_index;
	} appearance;

	int numSkins = 4;
	if ( UTIL_IsGame( "czero" ) )
		numSkins = 5;

	switch ( player->m_iTeam )
	{
	case TERRORIST:
	{
		if ( slot > numSkins || slot < 1 )
		{
			if ( !TheBotProfiles->GetCustomSkin( slot ) || !player->IsBot() )
				slot = RANDOM_LONG( 1, numSkins );
		}

		switch ( slot )
		{
		case 1:
			appearance.model_id = MODEL_TERROR;
			appearance.model_name = "terror";
			appearance.model_name_index = 8;
			break;
		case 2:
			appearance.model_id = MODEL_LEET;
			appearance.model_name = "leet";
			appearance.model_name_index = 8;
			break;
		case 3:
			appearance.model_id = MODEL_ARCTIC;
			appearance.model_name = "arctic";
			appearance.model_name_index = 8;
			break;
		case 4:
			appearance.model_id = MODEL_GUERILLA;
			appearance.model_name = "guerilla";
			appearance.model_name_index = 8;
			break;
		case 5:
			if ( UTIL_IsGame( "czero" ) )
			{
				appearance.model_id = MODEL_MILITIA;
				appearance.model_name = "militia";
				appearance.model_name_index = 8;
				break;
			}
			// Fall through for custom skins.
		default:
			if ( !TheBotProfiles->GetCustomSkinModelname( slot ) || !player->IsBot() )
			{
				appearance.model_id = MODEL_TERROR;
				appearance.model_name = "terror";
				appearance.model_name_index = 8;
			}
			else
			{
				appearance.model_id = (ModelName)slot;
				appearance.model_name = (char *)TheBotProfiles->GetCustomSkinModelname( slot );
				appearance.model_name_index = 8;
			}
			break;
		}
		break;
	}

	case CT:
	{
		if ( slot > numSkins || slot < 1 )
		{
			if ( !TheBotProfiles->GetCustomSkin( slot ) || !player->IsBot() )
				slot = RANDOM_LONG( 1, numSkins );
		}

		switch ( slot )
		{
		case 1:
			appearance.model_id = MODEL_URBAN;
			appearance.model_name = "urban";
			appearance.model_name_index = 9;
			break;
		case 2:
			appearance.model_id = MODEL_GSG9;
			appearance.model_name = "gsg9";
			appearance.model_name_index = 9;
			break;
		case 3:
			appearance.model_id = MODEL_SAS;
			appearance.model_name = "sas";
			appearance.model_name_index = 9;
			break;
		case 4:
			appearance.model_id = MODEL_GIGN;
			appearance.model_name = "gign";
			appearance.model_name_index = 9;
			break;
		case 5:
			if ( UTIL_IsGame( "czero" ) )
			{
				appearance.model_id = MODEL_SPETSNAZ;
				appearance.model_name = "spetsnaz";
				appearance.model_name_index = 9;
				break;
			}
			// Fall through for custom skins.
		default:
			if ( !TheBotProfiles->GetCustomSkinModelname( slot ) || !player->IsBot() )
			{
				appearance.model_id = MODEL_URBAN;
				appearance.model_name = "urban";
				appearance.model_name_index = 9;
			}
			else
			{
				appearance.model_id = (ModelName)slot;
				appearance.model_name = (char *)TheBotProfiles->GetCustomSkinModelname( slot );
				appearance.model_name_index = 9;
			}
			break;
		}
		break;
	}
	}

	player->m_iMenu = Menu_OFF;
	switch ( player->m_iJoiningState )
	{
	case JOINED:
		mp->CheckWinConditions();
		break;
	case PICKINGTEAM:
		player->m_iJoiningState = GETINTOGAME;
		if ( mp->IsCareer() && !player->IsBot() )
			mp->CheckWinConditions();
		break;
	}

	player->pev->body = 0;
	player->m_iModelName = appearance.model_id;
	g_engfuncs.pfnSetClientKeyValue( player->entindex(), g_engfuncs.pfnGetInfoKeyBuffer( player->edict() ), "model", appearance.model_name );
	player->SetNewPlayerModel( sPlayerModelFiles[appearance.model_name_index] );

	if ( !mp->m_iMapHasVIPSafetyZone )
	{
		if ( UTIL_FindEntityByClassname( NULL, "func_vip_safetyzone" ) )
			mp->m_iMapHasVIPSafetyZone = 1;
		else
			mp->m_iMapHasVIPSafetyZone = 2;
	}

	if ( mp->m_iMapHasVIPSafetyZone != 1 || mp->m_pVIP || player->m_iTeam != CT )
		return;

	player->MakeVIP();
}

BOOL HandleMenu_ChooseTeam( CBasePlayer *player, int slot )
{
	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
	TeamName team = UNASSIGNED;
	edict_t *pentSpawnSpot;

	if ( player->m_bIsVIP )
	{
		if ( player->pev->deadflag == DEAD_NO )
		{
			ClientPrint( player->pev, HUD_PRINTCENTER, "#Cannot_Switch_From_VIP" );
			CLIENT_COMMAND( player->edict(), "slot10\n" );
			return TRUE;
		}
		if ( mp->IsVIPQueueEmpty() )
		{
			ClientPrint( player->pev, HUD_PRINTCENTER, "#Cannot_Switch_From_VIP" );
			CLIENT_COMMAND( player->edict(), "slot10\n" );
			return TRUE;
		}
	}

	switch ( slot )
	{
	case 1:
		team = TERRORIST;
		break;
	case 2:
		team = CT;
		break;
	case 3:
		if ( mp->m_iMapHasVIPSafetyZone == 1 && player->m_iTeam == CT )
		{
			mp->AddToVIPQueue( player );
			CLIENT_COMMAND( player->edict(), "slot10\n" );
			return TRUE;
		}
		return FALSE;
	case 5:
		team = SelectDefaultTeam();
		if ( team == UNASSIGNED )
		{
			if ( cv_bot_auto_vacate.value > 0 && !player->IsBot() )
			{
				team = (RANDOM_LONG( 0, 1 ) == 0) ? TERRORIST : CT;
				if ( !UTIL_KickBotFromTeam( team ) )
				{
					team = team == CT ? TERRORIST : CT;
					if ( !UTIL_KickBotFromTeam( team ) )
						team = UNASSIGNED;
				}
			}
			if ( team == UNASSIGNED )
			{
				ClientPrint( player->pev, HUD_PRINTCENTER, "#All_Teams_Full" );
				return FALSE;
			}
		}
		break;
	case 6:
		if ( allow_spectators.value || (player->pev->flags & FL_PROXY) )
		{
			if ( player->m_iTeam == SPECTATOR )
				return TRUE;
			if ( g_pGameRules->IsFreezePeriod() || player->pev->deadflag != DEAD_NO )
			{
				if ( player->m_iTeam != UNASSIGNED && player->pev->deadflag == DEAD_NO )
				{
					ClientKill( player->edict() );
					player->pev->frags++;
				}
				player->RemoveAllItems( TRUE );
				player->m_bHasC4 = false;
				UTIL_LogPrintf( "\"%s<%i><%s><%s>\" joined team \"SPECTATOR\"\n", STRING( player->pev->netname ),
					GETPLAYERUSERID( player->edict() ), GETPLAYERAUTHID( player->edict() ), GetTeam( player->m_iTeam ) );

				player->m_iTeam = SPECTATOR;
				player->m_iJoiningState = JOINED;
				player->m_iAccount = 0;
				MESSAGE_BEGIN( MSG_ONE, gmsgMoney, NULL, player->pev );
					WRITE_LONG( player->m_iAccount );
					WRITE_BYTE( 0 );
				MESSAGE_END();
				MESSAGE_BEGIN( MSG_BROADCAST, gmsgScoreInfo );
					WRITE_BYTE( ENTINDEX( player->edict() ) );
					WRITE_SHORT( player->pev->frags );
					WRITE_SHORT( player->m_iDeaths );
					WRITE_SHORT( 0 );
					WRITE_SHORT( 0 );
				MESSAGE_END();

				player->m_pIntroCamera = NULL;
				player->m_bTeamChanged = true;
				TeamChangeUpdate( player, UNASSIGNED );
				pentSpawnSpot = g_pGameRules->GetPlayerSpawnSpot( player );
				player->StartObserver( VARS( pentSpawnSpot )->origin, VARS( pentSpawnSpot )->angles );

				MESSAGE_BEGIN( MSG_ALL, gmsgSpectator );
					WRITE_BYTE( ENTINDEX( player->edict() ) );
					WRITE_BYTE( 1 );
				MESSAGE_END();

				if ( fadetoblack.value )
					UTIL_ScreenFade( player, Vector( 0, 0, 0 ), 0.001, 0, 0, 0 );
				return TRUE;
			}
			else
			{
				ClientPrint( player->pev, HUD_PRINTCENTER, "#Cannot_Be_Spectator" );
				CLIENT_COMMAND( player->edict(), "slot10\n" );
				return FALSE;
			}
		}
		else
		{
			ClientPrint( player->pev, HUD_PRINTCENTER, "#Cannot_Be_Spectator" );
			CLIENT_COMMAND( player->edict(), "slot10\n" );
			return FALSE;
		}
	default:
		return FALSE;
	}

	if ( mp->TeamFull( team ) )
	{
		bool madeRoom = false;
		if ( cv_bot_auto_vacate.value > 0 && !player->IsBot() )
			madeRoom = UTIL_KickBotFromTeam( team );
		if ( !madeRoom )
		{
			ClientPrint( player->pev, HUD_PRINTCENTER, team == TERRORIST ? "#Terrorists_Full" : "#CTs_Full" );
			return FALSE;
		}
	}
	if ( mp->TeamStacked( team, player->m_iTeam ) )
	{
		ClientPrint( player->pev, HUD_PRINTCENTER, team == TERRORIST ? "#Too_Many_Terrorists" : "#Too_Many_CTs" );
		return FALSE;
	}

	if ( !player->IsBot() && team != SPECTATOR )
	{
		extern cvar_t humans_join_team;
		int humanTeam = team;
		if ( !stricmp( humans_join_team.string, "CT" ) )
			humanTeam = CT;
		else if ( !stricmp( humans_join_team.string, "T" ) )
			humanTeam = TERRORIST;
		if ( humanTeam != team )
		{
			ClientPrint( player->pev, HUD_PRINTCENTER, team == TERRORIST ? "#Humans_Join_Team_CT" : "#Humans_Join_Team_T" );
			return FALSE;
		}
	}

	if ( player->m_bTeamChanged && player->pev->deadflag != DEAD_NO )
	{
		ClientPrint( player->pev, HUD_PRINTCENTER, "#Only_1_Team_Change" );
		return FALSE;
	}

	if ( player->m_iTeam == SPECTATOR && team != SPECTATOR )
	{
		player->m_iIgnoreGlobalChat = 0;
		player->m_iTeamKills = 0;
		player->m_bNotKilled = true;
		CheckStartMoney();
		player->m_iAccount = (int)startmoney.value;
		player->pev->solid = SOLID_NOT;
		player->pev->movetype = MOVETYPE_NOCLIP;
		player->pev->effects = EF_NODRAW;
		player->pev->effects |= EF_NOINTERP;
		player->pev->takedamage = DAMAGE_NO;
		player->pev->deadflag = DEAD_DEAD;
		player->pev->velocity = g_vecZero;
		player->pev->punchangle = g_vecZero;
		player->m_bHasNightVision = false;
		player->m_iHostagesKilled = 0;
		player->m_fDeadTime = 0;
		player->has_disconnected = false;
		player->m_iJoiningState = GETINTOGAME;
		SendItemStatus( player );
		g_engfuncs.pfnSetClientMaxspeed( player->edict(), 1 );
		SET_MODEL( player->edict(), "models/player.mdl" );
	}

	if ( !mp->IsCareer() )
	{
		bool isCZero = UTIL_IsGame( "czero" );
		switch ( team )
		{
		case TERRORIST:
			if ( isCZero )
				ShowVGUIMenu( player, 26, 63, "#Terrorist_Select" );
			else
				ShowVGUIMenu( player, 26, 31, "#Terrorist_Select" );
			break;

		case CT:
			if ( isCZero )
				ShowVGUIMenu( player, 27, 63, "#CT_Select" );
			else
				ShowVGUIMenu( player, 27, 31, "#CT_Select" );
			break;
		}
	}
	player->m_iMenu = Menu_ChooseAppearance;
	if ( player->pev->deadflag == DEAD_NO )
		ClientKill( player->edict() );

	player->m_bTeamChanged = true;

	int oldTeam = player->m_iTeam;
	player->m_iTeam = team;
	TeamChangeUpdate( player, UNASSIGNED );

	UTIL_ClientPrintAll( HUD_PRINTNOTIFY, team == TERRORIST ? "#Game_join_terrorist" : "#Game_join_ct",
		player->pev->netname && STRING( player->pev->netname )[0] ? STRING( player->pev->netname ) : "<unconnected>" );

	char *szOldTeam = GetTeam( oldTeam );
	char *szNewTeam = GetTeam( team );
	UTIL_LogPrintf( "\"%s<%i><%s><%s>\" joined team \"%s\"\n", STRING( player->pev->netname ),
		GETPLAYERUSERID( player->pev->pContainingEntity ), GETPLAYERAUTHID( player->pev->pContainingEntity ),
		szOldTeam, szNewTeam );
	return TRUE;
}

void Radio1( CBasePlayer *player, int slot )
{
	if ( gpGlobals->time > player->m_flRadioTime && player->m_iRadioMessages > 0 )
	{
		--player->m_iRadioMessages;
		player->m_flRadioTime = gpGlobals->time + 1.5;

		switch ( slot )
		{
		case 1:
			player->Radio( "%!MRAD_COVERME", "#Cover_me", PITCH_NORM, true );
			break;
		case 2:
			player->Radio( "%!MRAD_TAKEPOINT", "#You_take_the_point", PITCH_NORM, true );
			break;
		case 3:
			player->Radio( "%!MRAD_POSITION", "#Hold_this_position", PITCH_NORM, true );
			break;
		case 4:
			player->Radio( "%!MRAD_REGROUP", "#Regroup_team", PITCH_NORM, true );
			break;
		case 5:
			player->Radio( "%!MRAD_FOLLOWME", "#Follow_me", PITCH_NORM, true );
			break;
		case 6:
			player->Radio( "%!MRAD_HITASSIST", "#Taking_fire", PITCH_NORM, true );
			break;
		}

		TheBots->OnEvent( (GameEventType)(EVENT_START_RADIO_1 + slot), player, NULL );
	}
}

void Radio2( CBasePlayer *player, int slot )
{
	if ( gpGlobals->time > player->m_flRadioTime && player->m_iRadioMessages > 0 )
	{
		--player->m_iRadioMessages;
		player->m_flRadioTime = gpGlobals->time + 1.5;

		switch ( slot )
		{
		case 1:
			player->Radio( "%!MRAD_GO", "#Go_go_go", PITCH_NORM, true );
			break;
		case 2:
			player->Radio( "%!MRAD_FALLBACK", "#Team_fall_back", PITCH_NORM, true );
			break;
		case 3:
			player->Radio( "%!MRAD_STICKTOG", "#Stick_together_team", PITCH_NORM, true );
			break;
		case 4:
			player->Radio( "%!MRAD_GETINPOS", "#Get_in_position_and_wait", PITCH_NORM, true );
			break;
		case 5:
			player->Radio( "%!MRAD_STORMFRONT", "#Storm_the_front", PITCH_NORM, true );
			break;
		case 6:
			player->Radio( "%!MRAD_REPORTIN", "#Report_in_team", PITCH_NORM, true );
			break;
		}

		TheBots->OnEvent( (GameEventType)(EVENT_START_RADIO_2 + slot), player, NULL );
	}
}

void Radio3( CBasePlayer *player, int slot )
{
	if ( gpGlobals->time > player->m_flRadioTime && player->m_iRadioMessages > 0 )
	{
		--player->m_iRadioMessages;
		player->m_flRadioTime = gpGlobals->time + 1.5;

		switch ( slot )
		{
		case 1:
			if ( RANDOM_LONG( 0, 1 ) )
				player->Radio( "%!MRAD_AFFIRM", "#Affirmative", PITCH_NORM, true );
			else
				player->Radio( "%!MRAD_ROGER", "#Roger_that", PITCH_NORM, true );
			break;
		case 2:
			player->Radio( "%!MRAD_ENEMYSPOT", "#Enemy_spotted", PITCH_NORM, true );
			break;
		case 3:
			player->Radio( "%!MRAD_BACKUP", "#Need_backup", PITCH_NORM, true );
			break;
		case 4:
			player->Radio( "%!MRAD_CLEAR", "#Sector_clear", PITCH_NORM, true );
			break;
		case 5:
			player->Radio( "%!MRAD_INPOS", "#In_position", PITCH_NORM, true );
			break;
		case 6:
			player->Radio( "%!MRAD_REPRTINGIN", "#Reporting_in", PITCH_NORM, true );
			break;
		case 7:
			player->Radio( "%!MRAD_BLOW", "#Get_out_of_there", PITCH_NORM, true );
			break;
		case 8:
			player->Radio( "%!MRAD_NEGATIVE", "#Negative", PITCH_NORM, true );
			break;
		case 9:
			player->Radio( "%!MRAD_ENEMYDOWN", "#Enemy_down", PITCH_NORM, true );
			break;
		}

		TheBots->OnEvent( (GameEventType)(EVENT_START_RADIO_3 + slot), player, NULL );
	}
}

bool BuyGunAmmo( CBasePlayer &player, CBasePlayerItem &weapon, bool bBlinkMoney )
{
	if ( !player.CanPlayerBuy( true ) )
		return false;

	int nAmmo = weapon.PrimaryAmmoIndex();
	if ( nAmmo == -1 )
		return false;
	if ( player.m_rgAmmo[nAmmo] >= weapon.iMaxAmmo1() )
		return false;

	int cost;
	const char *classname;

	// Separate cases preserve the jump tables and ammo strings in both copies.
	switch ( weapon.m_iId )
	{
	case WEAPON_AWP:
		cost = AMMO_338MAG_PRICE;
		classname = "ammo_338magnum";
		break;
	case WEAPON_G3SG1:
		cost = AMMO_762MM_PRICE;
		classname = "ammo_762nato";
		break;
	case WEAPON_SG550:
		cost = AMMO_556MM_PRICE;
		classname = "ammo_556nato";
		break;
	case WEAPON_AK47:
		cost = AMMO_762MM_PRICE;
		classname = "ammo_762nato";
		break;
	case WEAPON_AUG:
		cost = AMMO_556MM_PRICE;
		classname = "ammo_556nato";
		break;
	case WEAPON_SCOUT:
		cost = AMMO_762MM_PRICE;
		classname = "ammo_762nato";
		break;
	case WEAPON_SG552:
		cost = AMMO_556MM_PRICE;
		classname = "ammo_556nato";
		break;
	case WEAPON_M3:
		cost = AMMO_BUCKSHOT_PRICE;
		classname = "ammo_buckshot";
		break;
	case WEAPON_MP5N:
		cost = AMMO_9MM_PRICE;
		classname = "ammo_9mm";
		break;
	case WEAPON_UMP45:
		cost = AMMO_45ACP_PRICE;
		classname = "ammo_45acp";
		break;
	case WEAPON_P90:
		cost = AMMO_57MM_PRICE;
		classname = "ammo_57mm";
		break;
	case WEAPON_TMP:
		cost = AMMO_9MM_PRICE;
		classname = "ammo_9mm";
		break;
	case WEAPON_MAC10:
		cost = AMMO_45ACP_PRICE;
		classname = "ammo_45acp";
		break;
	case WEAPON_ELITE:
		cost = AMMO_9MM_PRICE;
		classname = "ammo_9mm";
		break;
	case WEAPON_M249:
		cost = AMMO_556MM_PRICE;
		classname = "ammo_556natobox";
		break;
	case WEAPON_DEAGLE:
		cost = AMMO_50AE_PRICE;
		classname = "ammo_50ae";
		break;
	case WEAPON_P228:
		cost = AMMO_357SIG_PRICE;
		classname = "ammo_357sig";
		break;
	case WEAPON_USP:
		cost = AMMO_45ACP_PRICE;
		classname = "ammo_45acp";
		break;
	case WEAPON_FIVESEVEN:
		cost = AMMO_57MM_PRICE;
		classname = "ammo_57mm";
		break;
	case WEAPON_GLOCK18:
		cost = AMMO_9MM_PRICE;
		classname = "ammo_9mm";
		break;
	case WEAPON_XM1014:
		cost = AMMO_BUCKSHOT_PRICE;
		classname = "ammo_buckshot";
		break;
	case WEAPON_M4A1:
		cost = AMMO_556MM_PRICE;
		classname = "ammo_556nato";
		break;
	case WEAPON_GALIL:
		cost = AMMO_556MM_PRICE;
		classname = "ammo_556nato";
		break;
	case WEAPON_FAMAS:
		cost = AMMO_556MM_PRICE;
		classname = "ammo_556nato";
		break;
	default:
		ALERT( at_console, "Tried to buy ammo for an unrecognized gun\n" );
		return false;
	}

	// Reconstructed guards. Every recognized weapon has a name and positive
	// price. Scout folds both balance checks into the single comparison at
	// 0x7664f and keeps the same code in the inlined BuyAmmo path.
	if ( player.m_iAccount >= cost && classname )
	{
		if ( player.m_iAccount >= cost && cost > 0 )
		{
			player.GiveNamedItem( classname );
			player.AddAccount( -cost, true );
			return true;
		}
	}

	if ( bBlinkMoney )
	{
		if ( g_bClientPrintEnable )
		{
			ClientPrint( player.pev, HUD_PRINTCENTER, "#Not_Enough_Money" );
			BlinkAccount( &player, 2 );
		}
	}
	return false;
}

bool BuyAmmo( CBasePlayer *player, int nSlot, bool bBlinkMoney )
{
	if ( !player->CanPlayerBuy( true ) )
		return false;
	if ( nSlot < PRIMARY_WEAPON_SLOT || nSlot > PISTOL_SLOT )
		return false;

	CBasePlayerItem *pItem = player->m_rgpPlayerItems[nSlot];
	if ( player->HasShield() && player->m_rgpPlayerItems[PISTOL_SLOT] )
		pItem = player->m_rgpPlayerItems[PISTOL_SLOT];

	if ( !pItem )
		return false;

	while ( pItem )
	{
		if ( !BuyGunAmmo( *player, *pItem, bBlinkMoney ) )
			return false;

		pItem = pItem->m_pNext;
	}
	return true;
}

CBaseEntity *EntityFromUserID( int userID )
{
	CBaseEntity *pTempEntity = NULL;
	CBasePlayer *pTempPlayer;
	for ( pTempEntity = UTIL_FindEntityByClassname( pTempEntity, "player" );
		pTempEntity && !FNullEnt( pTempEntity->edict() );
		pTempEntity = UTIL_FindEntityByClassname( pTempEntity, "player" ) )
	{
		pTempPlayer = GetClassPtr( (CBasePlayer *)pTempEntity->pev );
		if ( pTempPlayer->m_iTeam != UNASSIGNED )
		{
			if ( GETPLAYERUSERID( pTempEntity->edict() ) == userID )
				return pTempEntity;
		}
	}
	return NULL;
}

int CountPlayersInServer( void )
{
	int count = 0;
	CBaseEntity *pTempEntity = NULL;
	CBasePlayer *pTempPlayer;
	for ( pTempEntity = UTIL_FindEntityByClassname( pTempEntity, "player" );
		pTempEntity && !FNullEnt( pTempEntity->edict() );
		pTempEntity = UTIL_FindEntityByClassname( pTempEntity, "player" ) )
	{
		pTempPlayer = GetClassPtr( (CBasePlayer *)pTempEntity->pev );
		if ( pTempPlayer->m_iTeam != UNASSIGNED )
			++count;
	}
	return count;
}

BOOL HandleBuyAliasCommands( CBasePlayer *pPlayer, const char *pszCommand )
{
	BOOL bRetVal = FALSE;
	char *pszFailItem = NULL;
	WeaponIdType weaponID = WEAPON_NONE;
	const char *weaponFailName = BuyAliasToWeaponID( pszCommand, weaponID );
	if ( weaponID != WEAPON_NONE )
	{
		bRetVal = TRUE;

		CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
		if ( CanBuyWeaponByMaptype( pPlayer->m_iTeam, weaponID, mp->m_iMapHasVIPSafetyZone == 1 ) )
			BuyWeaponByWeaponID( pPlayer, weaponID );
		else if ( weaponFailName )
			pszFailItem = (char *)weaponFailName;
		else if ( g_bClientPrintEnable )
			ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Cannot_Buy_This" );
	}
	else if ( FStrEq( pszCommand, "primammo" ) )
	{
		bRetVal = TRUE;
		if ( BuyAmmo( pPlayer, PRIMARY_WEAPON_SLOT, true ) )
		{
			while ( BuyAmmo( pPlayer, PRIMARY_WEAPON_SLOT, false ) )
				;

			if ( TheTutor )
				TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, pPlayer, NULL );
		}
	}
	else if ( FStrEq( pszCommand, "secammo" ) )
	{
		bRetVal = TRUE;
		if ( BuyAmmo( pPlayer, PISTOL_SLOT, true ) )
		{
			while ( BuyAmmo( pPlayer, PISTOL_SLOT, false ) )
				;

			if ( TheTutor )
				TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, pPlayer, NULL );
		}
	}
	else if ( FStrEq( pszCommand, "vest" ) )
	{
		bRetVal = TRUE;
		BuyItem( pPlayer, 1 );
	}
	else if ( FStrEq( pszCommand, "vesthelm" ) )
	{
		bRetVal = TRUE;
		BuyItem( pPlayer, 2 );
	}
	else if ( FStrEq( pszCommand, "flash" ) )
	{
		bRetVal = TRUE;
		BuyItem( pPlayer, 3 );
	}
	else if ( FStrEq( pszCommand, "hegren" ) )
	{
		bRetVal = TRUE;
		BuyItem( pPlayer, 4 );
	}
	else if ( FStrEq( pszCommand, "sgren" ) )
	{
		bRetVal = TRUE;
		BuyItem( pPlayer, 5 );
	}
	else if ( FStrEq( pszCommand, "nvgs" ) )
	{
		bRetVal = TRUE;
		BuyItem( pPlayer, 6 );
	}
	else if ( FStrEq( pszCommand, "defuser" ) )
	{
		bRetVal = TRUE;
		if ( pPlayer->m_iTeam == CT )
			BuyItem( pPlayer, 7 );
		else
			pszFailItem = "#Bomb_Defusal_Kit";
	}
	else if ( FStrEq( pszCommand, "shield" ) )
	{
		bRetVal = TRUE;
		if ( pPlayer->m_iTeam == CT )
			BuyItem( pPlayer, 8 );
		else
			pszFailItem = "#TactShield_Desc";
	}

	if ( pszFailItem && g_bClientPrintEnable )
		ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Alias_Not_Avail", pszFailItem );

	pPlayer->BuildRebuyStruct();
	return bRetVal;
}

BOOL HandleRadioAliasCommands( CBasePlayer *pPlayer, const char *pszCommand )
{
	BOOL bRetVal = FALSE;

	if ( FStrEq( pszCommand, "coverme" ) )
	{
		bRetVal = TRUE;
		Radio1( pPlayer, 1 );
	}
	else if ( FStrEq( pszCommand, "takepoint" ) )
	{
		bRetVal = TRUE;
		Radio1( pPlayer, 2 );
	}
	else if ( FStrEq( pszCommand, "holdpos" ) )
	{
		bRetVal = TRUE;
		Radio1( pPlayer, 3 );
	}
	else if ( FStrEq( pszCommand, "regroup" ) )
	{
		bRetVal = TRUE;
		Radio1( pPlayer, 4 );
	}
	else if ( FStrEq( pszCommand, "followme" ) )
	{
		bRetVal = TRUE;
		Radio1( pPlayer, 5 );
	}
	else if ( FStrEq( pszCommand, "takingfire" ) )
	{
		bRetVal = TRUE;
		Radio1( pPlayer, 6 );
	}
	else if ( FStrEq( pszCommand, "go" ) )
	{
		bRetVal = TRUE;
		Radio2( pPlayer, 1 );
	}

	else if ( FStrEq( pszCommand, "fallback" ) )
	{
		bRetVal = TRUE;
		Radio2( pPlayer, 2 );
	}
	else if ( FStrEq( pszCommand, "sticktog" ) )
	{
		bRetVal = TRUE;
		Radio2( pPlayer, 3 );
	}
	else if ( FStrEq( pszCommand, "getinpos" ) )
	{
		bRetVal = TRUE;
		Radio2( pPlayer, 4 );
	}
	else if ( FStrEq( pszCommand, "stormfront" ) )
	{
		bRetVal = TRUE;
		Radio2( pPlayer, 5 );
	}
	else if ( FStrEq( pszCommand, "report" ) )
	{
		bRetVal = TRUE;
		Radio2( pPlayer, 6 );
	}

	else if ( FStrEq( pszCommand, "roger" ) )
	{
		bRetVal = TRUE;
		Radio3( pPlayer, 1 );
	}
	else if ( FStrEq( pszCommand, "enemyspot" ) )
	{
		bRetVal = TRUE;
		Radio3( pPlayer, 2 );
	}
	else if ( FStrEq( pszCommand, "needbackup" ) )
	{
		bRetVal = TRUE;
		Radio3( pPlayer, 3 );
	}
	else if ( FStrEq( pszCommand, "sectorclear" ) )
	{
		bRetVal = TRUE;
		Radio3( pPlayer, 4 );
	}
	else if ( FStrEq( pszCommand, "inposition" ) )
	{
		bRetVal = TRUE;
		Radio3( pPlayer, 5 );
	}
	else if ( FStrEq( pszCommand, "reportingin" ) )
	{
		bRetVal = TRUE;
		Radio3( pPlayer, 6 );
	}
	else if ( FStrEq( pszCommand, "getout" ) )
	{
		bRetVal = TRUE;
		Radio3( pPlayer, 7 );
	}
	else if ( FStrEq( pszCommand, "negative" ) )
	{
		bRetVal = TRUE;
		Radio3( pPlayer, 8 );
	}
	else if ( FStrEq( pszCommand, "enemydown" ) )
	{
		bRetVal = TRUE;
		Radio3( pPlayer, 9 );
	}
	return bRetVal;
}

float PosX, PosY, PosZ;
float r, g, b;
int alpha;
bool nvg;

int GetMapCount( void );

void ClientCommand( edict_t *pEntity )
{
	const char *pcmd = CMD_ARGV( 0 );
	const char *pstr;
	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
	if ( !pEntity->pvPrivateData )
		return;

	entvars_t *pev = &pEntity->v;
	CBasePlayer *player = GetClassPtr( (CBasePlayer *)pev );

	if ( FStrEq( pcmd, "say" ) )
	{
		if ( player->m_flLastCommandTime[CMD_SAY] > gpGlobals->time )
			return;
		player->m_flLastCommandTime[CMD_SAY] = gpGlobals->time + 0.3;
		Host_Say( pEntity, 0 );
	}
	else if ( FStrEq( pcmd, "say_team" ) )
	{
		if ( player->m_flLastCommandTime[CMD_SAYTEAM] > gpGlobals->time )
			return;
		player->m_flLastCommandTime[CMD_SAYTEAM] = gpGlobals->time + 0.3;
		Host_Say( pEntity, 1 );
	}
	else if ( FStrEq( pcmd, "fullupdate" ) )
	{
		if ( player->m_flLastCommandTime[CMD_FULLUPDATE] > gpGlobals->time )
			return;
		player->m_flLastCommandTime[CMD_FULLUPDATE] = gpGlobals->time + 0.6;
		player->ForceClientDllUpdate();
	}
	else if ( FStrEq( pcmd, "vote" ) )
	{
		if ( player->m_flLastCommandTime[CMD_VOTE] > gpGlobals->time )
			return;
		player->m_flLastCommandTime[CMD_VOTE] = gpGlobals->time + 0.3;
		if ( player->m_flNextVoteTime > gpGlobals->time )
		{
			ClientPrint( player->pev, HUD_PRINTCONSOLE, "#Wait_3_Seconds" );
			return;
		}
		player->m_flNextVoteTime = gpGlobals->time + 3;
		if ( player->m_iTeam == UNASSIGNED )
			return;

		int iVoteID = 0;
		int iVoteFail = 0;
		int iNumArgs = CMD_ARGC();
		const char *pszArg1 = CMD_ARGV( 1 );
		int iVoteLength = strlen( pszArg1 );
		if ( iVoteLength < 1 || iNumArgs != 2 || iVoteLength > 6 )
			iVoteFail = 1;
		else
		{
			iVoteID = atoi( pszArg1 );
			if ( iVoteID <= 0 )
				iVoteFail = 1;
		}

		if ( iVoteFail )
		{
			ListPlayers( player );
			ClientPrint( player->pev, HUD_PRINTCONSOLE, "#Game_vote_usage" );
			return;
		}
		if ( CountTeamPlayers( player->m_iTeam ) < 3 )
		{
			ClientPrint( player->pev, HUD_PRINTCONSOLE, "#Cannot_Vote_With_Less_Than_Three" );
			return;
		}

		CBaseEntity *pKickEntity = EntityFromUserID( iVoteID );
		if ( !pKickEntity )
		{
			ListPlayers( player );
			ClientPrint( player->pev, HUD_PRINTCONSOLE, "#Game_vote_player_not_found", UTIL_dtos1( iVoteID ) );
			return;
		}
		CBasePlayer *pKickPlayer = GetClassPtr( (CBasePlayer *)pKickEntity->pev );
		if ( pKickPlayer->m_iTeam != player->m_iTeam )
		{
			ClientPrint( player->pev, HUD_PRINTCONSOLE, "#Game_vote_players_on_your_team" );
			return;
		}
		if ( pKickPlayer == player )
		{
			ClientPrint( player->pev, HUD_PRINTCONSOLE, "#Game_vote_not_yourself" );
			return;
		}
		ClientPrint( player->pev, HUD_PRINTCONSOLE, "#Game_vote_cast", UTIL_dtos1( iVoteID ) );
		player->m_iCurrentKickVote = iVoteID;
		ProcessKickVote( player, pKickPlayer );
	}
	else if ( FStrEq( pcmd, "listmaps" ) )
	{
		if ( player->m_flLastCommandTime[CMD_LISTMAPS] > gpGlobals->time )
			return;
		player->m_flLastCommandTime[CMD_LISTMAPS] = gpGlobals->time + 0.3;
		mp->DisplayMaps( player, 0 );
	}
	else if ( FStrEq( pcmd, "votemap" ) )
	{
		if ( player->m_flLastCommandTime[CMD_VOTEMAP] > gpGlobals->time )
			return;
		player->m_flLastCommandTime[CMD_VOTEMAP] = gpGlobals->time + 0.3;
		int iFailed = 0;
		if ( player->m_flNextVoteTime > gpGlobals->time )
		{
			ClientPrint( player->pev, HUD_PRINTCONSOLE, "#Wait_3_Seconds" );
			return;
		}

		player->m_flNextVoteTime = gpGlobals->time + 3;
		if ( player->m_iTeam == UNASSIGNED )
			return;
		if ( gpGlobals->time < 180 )
		{
			ClientPrint( player->pev, HUD_PRINTCONSOLE, "#Cannot_Vote_Map" );
			return;
		}

		if ( CMD_ARGC() != 2 || strlen( CMD_ARGV( 1 ) ) > 5 )
			iFailed = 1;
		int iVote = atoi( CMD_ARGV( 1 ) );
		if ( iVote < 1 || iVote > 100 )
			iFailed = 1;
		if ( iVote > GetMapCount() )
			iFailed = 1;
		if ( iFailed )
		{
			mp->DisplayMaps( player, 0 );
			ClientPrint( player->pev, HUD_PRINTCONSOLE, "#Game_votemap_usage" );
			return;
		}
		if ( CountPlayersInServer() < 2 )
		{
			ClientPrint( player->pev, HUD_PRINTCONSOLE, "#Cannot_Vote_Need_More_People" );
			return;
		}
		if ( player->m_iMapVote )
		{
			mp->m_iMapVotes[player->m_iMapVote - 1]--;
			if ( mp->m_iMapVotes[player->m_iMapVote - 1] < 0 )
				mp->m_iMapVotes[player->m_iMapVote - 1] = 0;
		}
		ClientPrint( player->pev, HUD_PRINTCONSOLE, "#Game_voted_for_map", UTIL_dtos1( iVote ) );
		player->m_iMapVote = iVote;
		mp->ProcessMapVote( player, iVote );
	}
	else if ( FStrEq( pcmd, "timeleft" ) )
	{
		if ( gpGlobals->time > player->m_iTimeCheckAllowed )
		{
			if ( timelimit.value )
			{
				int iTimeRemaining = (int)(g_flTimeLimit - gpGlobals->time);
				if ( iTimeRemaining < 0 )
					iTimeRemaining = 0;
				int iMinutes = iTimeRemaining / 60, iSeconds = iTimeRemaining % 60;
				char secs[5];
				char *temp = UTIL_dtos2( iSeconds );
				if ( iSeconds < 10 )
				{
					secs[0] = '0';
					secs[1] = temp[0];
					secs[2] = 0;
				}
				else
				{
					secs[0] = temp[0];
					secs[1] = temp[1];
					secs[2] = 0;
				}
				ClientPrint( player->pev, HUD_PRINTTALK, "#Game_timelimit", UTIL_dtos1( iMinutes ), secs );
			}
			else
				ClientPrint( player->pev, HUD_PRINTTALK, "#Game_no_timelimit" );
			player->m_iTimeCheckAllowed = (int)(gpGlobals->time + 1);
		}
	}
	else if ( FStrEq( pcmd, "listplayers" ) )
	{
		if ( player->m_flLastCommandTime[CMD_LISTPLAYERS] > gpGlobals->time )
			return;
		player->m_flLastCommandTime[CMD_LISTPLAYERS] = gpGlobals->time + 0.3;
		ListPlayers( player );
	}
	else if ( FStrEq( pcmd, "client_buy_open" ) )
	{
		if ( player->m_iMenu == Menu_OFF )
			player->m_iMenu = Menu_ClientBuy;
		if ( !(player->m_signals.GetState() & SIGNAL_BUY) )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgBuyClose, NULL, player->pev );
			MESSAGE_END();
			return;
		}
		if ( TheTutor )
			TheTutor->OnEvent( EVENT_TUTOR_BUY_MENU_OPENNED, NULL, NULL );
	}
	else if ( FStrEq( pcmd, "client_buy_close" ) )
	{
		if ( player->m_iMenu == Menu_ClientBuy )
			player->m_iMenu = Menu_OFF;
	}
	else if ( FStrEq( pcmd, "menuselect" ) )
	{
		int slot = atoi( CMD_ARGV( 1 ) );
		if ( (player->m_iJoiningState == JOINED ||
			(player->m_iMenu != Menu_ChooseTeam && player->m_iMenu != Menu_ChooseAppearance)) &&
			slot == 10 )
		{
			player->m_iMenu = Menu_OFF;
		}

		switch ( player->m_iMenu )
		{
		case Menu_OFF:
			return;
		case Menu_ChooseTeam:
			if ( !player->m_bVGUIMenus && !HandleMenu_ChooseTeam( player, slot ) )
			{
				if ( player->m_iJoiningState != JOINED )
					ShowVGUIMenu( player, 2, 19, "#Team_Select" );
				else
					ShowVGUIMenu( player, 2, 531, "#IG_Team_Select" );
				player->m_iMenu = Menu_ChooseTeam;
			}
			break;
		case Menu_IGChooseTeam:
			if ( !player->m_bVGUIMenus )
				HandleMenu_ChooseTeam( player, slot );
			break;
		case Menu_ChooseAppearance:
			if ( !player->m_bVGUIMenus )
				HandleMenu_ChooseAppearance( player, slot );
			break;
		case Menu_Buy:
			if ( !player->m_bVGUIMenus )
			{
				switch ( slot )
				{
				case 1:
					if ( player->m_iTeam == CT )
						ShowVGUIMenu( player, 29, 543, "#CT_BuyPistol" );
					else
						ShowVGUIMenu( player, 29, 543, "#T_BuyPistol" );
					player->m_iMenu = Menu_BuyPistol;
					break;
				case 2:
					if ( mp->m_iMapHasVIPSafetyZone == 1 && player->m_iTeam == TERRORIST )
						ShowVGUIMenu( player, 30, 512, "#AS_BuyShotgun" );
					else
						ShowVGUIMenu( player, 30, 515, "#BuyShotgun" );
					player->m_iMenu = Menu_BuyShotgun;
					break;
				case 3:
					if ( mp->m_iMapHasVIPSafetyZone == 1 )
					{
						if ( player->m_iTeam == CT )
							ShowVGUIMenu( player, 32, 527, "#AS_CT_BuySubMachineGun" );
						else
							ShowVGUIMenu( player, 32, 517, "#AS_T_BuySubMachineGun" );
					}
					else if ( player->m_iTeam == CT )
						ShowVGUIMenu( player, 32, 527, "#CT_BuySubMachineGun" );
					else
						ShowVGUIMenu( player, 32, 527, "#T_BuySubMachineGun" );
					player->m_iMenu = Menu_BuySubMachineGun;
					break;
				case 4:
					if ( mp->m_iMapHasVIPSafetyZone == 1 )
					{
						if ( player->m_iTeam == CT )
							ShowVGUIMenu( player, 31, 541, "#AS_CT_BuyRifle" );
						else
							ShowVGUIMenu( player, 31, 531, "#AS_T_BuyRifle" );
					}
					else if ( player->m_iTeam == CT )
						ShowVGUIMenu( player, 31, 575, "#CT_BuyRifle" );
					else
						ShowVGUIMenu( player, 31, 575, "#T_BuyRifle" );
					player->m_iMenu = Menu_BuyRifle;
					break;
				case 5:
					if ( mp->m_iMapHasVIPSafetyZone == 1 && player->m_iTeam == TERRORIST )
						ShowVGUIMenu( player, 33, 512, "#AS_T_BuyMachineGun" );
					else
						ShowVGUIMenu( player, 33, 513, "#BuyMachineGun" );
					player->m_iMenu = Menu_BuyMachineGun;
					break;
				case 6:
					if ( player->m_signals.GetState() & SIGNAL_BUY )
					{
						if ( BuyAmmo( player, PRIMARY_WEAPON_SLOT, true ) )
						{
							while ( BuyAmmo( player, PRIMARY_WEAPON_SLOT, false ) )
								;
							if ( TheTutor )
								TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, player, NULL );
						}
						player->BuildRebuyStruct();
					}
					break;
				case 7:
					if ( player->m_signals.GetState() & SIGNAL_BUY )
					{
						if ( BuyAmmo( player, PISTOL_SLOT, true ) )
						{
							while ( BuyAmmo( player, PISTOL_SLOT, false ) )
								;
							if ( TheTutor )
								TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, player, NULL );
						}
						player->BuildRebuyStruct();
					}
					break;
				case 8:
					if ( player->m_signals.GetState() & SIGNAL_BUY )
					{
						if ( mp->m_bMapHasBombTarget )
						{
							if ( player->m_iTeam == CT )
								ShowVGUIMenu( player, 34, 767, "#DCT_BuyItem" );
							else
								ShowVGUIMenu( player, 34, 575, "#DT_BuyItem" );
						}
						else if ( player->m_iTeam == CT )
							ShowVGUIMenu( player, 34, 703, "#CT_BuyItem" );
						else
							ShowVGUIMenu( player, 34, 575, "#T_BuyItem" );

						player->m_iMenu = Menu_BuyItem;
					}
					break;
				default:
					return;
				}
			}
			break;
		case Menu_BuyPistol:
			if ( !player->m_bVGUIMenus )
				BuyPistol( player, slot );
			break;
		case Menu_BuyShotgun:
			if ( !player->m_bVGUIMenus )
				BuyShotgun( player, slot );
			break;
		case Menu_BuySubMachineGun:
			if ( !player->m_bVGUIMenus )
				BuySubMachineGun( player, slot );
			break;
		case Menu_BuyRifle:
			if ( !player->m_bVGUIMenus )
				BuyRifle( player, slot );
			break;
		case Menu_BuyMachineGun:
			if ( !player->m_bVGUIMenus )
				BuyMachineGun( player, slot );
			break;
		case Menu_BuyItem:
			if ( !player->m_bVGUIMenus )
				BuyItem( player, slot );
			break;
		case Menu_Radio1:
			Radio1( player, slot );
			break;
		case Menu_Radio2:
			Radio2( player, slot );
			break;
		case Menu_Radio3:
			Radio3( player, slot );
			break;
		default:
			ALERT( at_console, "ClientCommand(): Invalid menu selected\n" );
			break;
		}
	}
	else if ( FStrEq( pcmd, "chooseteam" ) )
	{
		if ( player->m_iMenu == Menu_ChooseAppearance )
			return;
		if ( player->m_bTeamChanged && player->pev->deadflag != DEAD_NO )
		{
			ClientPrint( player->pev, HUD_PRINTCENTER, "#Only_1_Team_Change" );
			return;
		}
		if ( mp->IsCareer() )
			return;
		if ( mp->m_iMapHasVIPSafetyZone == 1 && player->m_iJoiningState == JOINED && player->m_iTeam == CT )
		{
			if ( g_pGameRules->IsFreezePeriod() || player->pev->deadflag != DEAD_NO )
				ShowVGUIMenu( player, 2, 567, "#IG_VIP_Team_Select_Spect" );
			else
				ShowVGUIMenu( player, 2, 535, "#IG_VIP_Team_Select" );
			player->m_iMenu = Menu_ChooseTeam;
		}
		else
		{
			if ( g_pGameRules->IsFreezePeriod() || player->pev->deadflag != DEAD_NO )
				ShowVGUIMenu( player, 2, 563, "#IG_Team_Select_Spect" );
			else
				ShowVGUIMenu( player, 2, 531, "#IG_Team_Select" );
			player->m_iMenu = Menu_ChooseTeam;
		}
	}
	else if ( FStrEq( pcmd, "showbriefing" ) )
	{
		if ( player->m_iMenu == Menu_OFF && g_szMapBriefingText[0] && player->m_iTeam != UNASSIGNED
			&& !(player->m_afPhysicsFlags & PFLAG_OBSERVER) )
		{
			player->MenuPrint( player, g_szMapBriefingText );
			player->m_bMissionBriefing = true;
		}
	}
	else if ( FStrEq( pcmd, "ignoremsg" ) )
	{
		if ( !player->m_iIgnoreGlobalChat )
		{
			player->m_iIgnoreGlobalChat = 1;
			ClientPrint( player->pev, HUD_PRINTCENTER, "#Ignore_Broadcast_Messages" );
		}
		else if ( player->m_iIgnoreGlobalChat == 1 )
		{
			player->m_iIgnoreGlobalChat = 2;
			ClientPrint( player->pev, HUD_PRINTCENTER, "#Ignore_Broadcast_Team_Messages" );
		}
		else
		{
			player->m_iIgnoreGlobalChat = 0;
			ClientPrint( player->pev, HUD_PRINTCENTER, "#Accept_All_Messages" );
		}
	}
	else if ( FStrEq( pcmd, "ignorerad" ) )
	{
		if ( !player->m_bIgnoreRadio )
		{
			player->m_bIgnoreRadio = true;
			ClientPrint( player->pev, HUD_PRINTCENTER, "#Ignore_Radio" );
		}
		else
		{
			player->m_bIgnoreRadio = false;
			ClientPrint( player->pev, HUD_PRINTCENTER, "#Accept_Radio" );
		}
	}
	else if ( FStrEq( pcmd, "become_vip" ) )
	{
		if ( player->m_iJoiningState == JOINED && player->m_iTeam == CT )
			mp->AddToVIPQueue( player );
		else
			ClientPrint( player->pev, HUD_PRINTCENTER, "#Command_Not_Available" );
	}
	else if ( FStrEq( pcmd, "spectate" ) && (player->pev->flags & FL_PROXY) )
	{
		HandleMenu_ChooseTeam( player, 6 );
	}
	else if ( FStrEq( pcmd, "specmode" ) )
	{
		int mode = atoi( CMD_ARGV( 1 ) );
		if ( player->IsObserver() && player->CanSwitchObserverModes() )
			player->Observer_SetMode( mode );
		else
			player->m_iObserverLastMode = mode;

		if ( mode == OBS_CHASE_FREE )
		{
			extern int gmsgADStop;
			MESSAGE_BEGIN( MSG_ONE, gmsgADStop, NULL, player->pev );
			MESSAGE_END();
		}
	}
	else if ( FStrEq( pcmd, "spec_set_ad" ) )
	{
		float val = atof( CMD_ARGV( 1 ) );
		player->SetObserverAutoDirector( val > 0 );
	}
	else if ( FStrEq( pcmd, "follownext" ) )
	{
		if ( player->IsObserver() && player->CanSwitchObserverModes() )
			player->Observer_FindNextPlayer( atoi( CMD_ARGV( 1 ) ) != 0, NULL );
	}
	else if ( FStrEq( pcmd, "follow" ) )
	{
		if ( player->IsObserver() && player->CanSwitchObserverModes() )
			player->Observer_FindNextPlayer( false, CMD_ARGV( 1 ) );
	}
	else if ( g_pGameRules->ClientCommand_DeadOrAlive( GetClassPtr( (CBasePlayer *)pev ), pcmd ) )
		return;
	else if ( TheBots->ClientCommand( GetClassPtr( (CBasePlayer *)pev ), pcmd ) )
		return;
	else if ( FStrEq( pcmd, "mp_debug" ) )
	{
		UTIL_SetDprintfFlags( CMD_ARGV( 1 ) );
	}
	else if ( FStrEq( pcmd, "jointeam" ) )
	{
		if ( player->m_iMenu == Menu_ChooseAppearance )
		{
			ClientPrint( player->pev, HUD_PRINTCENTER, "#Command_Not_Available" );
			return;
		}
		int slot = atoi( CMD_ARGV( 1 ) );
		if ( !HandleMenu_ChooseTeam( player, slot ) )
		{
			if ( player->m_iJoiningState != JOINED )
				ShowVGUIMenu( player, 2, 19, "#Team_Select" );
			else
				ShowVGUIMenu( player, 2, 531, "#IG_Team_Select" );
			player->m_iMenu = Menu_ChooseTeam;
		}
		else
		{
			if ( slot != 6 && slot != 3 && !player->m_bIsVIP )
				player->m_iMenu = Menu_ChooseAppearance;
			else
				player->m_iMenu = Menu_OFF;
		}
	}
	else if ( FStrEq( pcmd, "joinclass" ) )
	{
		int slot = atoi( CMD_ARGV( 1 ) );
		if ( player->m_iMenu == Menu_ChooseAppearance )
			HandleMenu_ChooseAppearance( player, slot );
		else
			ClientPrint( player->pev, HUD_PRINTCENTER, "#Command_Not_Available" );
	}
	else if ( player->pev->deadflag != DEAD_NO )
		return;
	else if ( FStrEq( pcmd, "nightvision" ) )
	{
		if ( player->m_flLastCommandTime[CMD_NIGHTVISION] > gpGlobals->time )
			return;
		player->m_flLastCommandTime[CMD_NIGHTVISION] = gpGlobals->time + 0.3;
		if ( player->m_bHasNightVision )
		{
			if ( !player->m_bNightVisionOn )
			{
				EMIT_SOUND( player->edict(), CHAN_ITEM, "items/nvg_on.wav", RANDOM_FLOAT( 0.92, 1.0 ), ATTN_NORM );
				MESSAGE_BEGIN( MSG_ONE, gmsgNVGToggle, NULL, player->pev );
					WRITE_BYTE( 1 );
				MESSAGE_END();
				player->m_bNightVisionOn = true;
				for ( int i = 1; i <= gpGlobals->maxClients; ++i )
				{
					CBasePlayer *pObserver = (CBasePlayer *)UTIL_PlayerByIndex( i );
					if ( pObserver && pObserver->IsObservingPlayer( player ) )
					{
						EMIT_SOUND( pObserver->edict(), CHAN_ITEM, "items/nvg_on.wav", RANDOM_FLOAT( 0.92, 1.0 ), ATTN_NORM );
						MESSAGE_BEGIN( MSG_ONE, gmsgNVGToggle, NULL, pObserver->pev );
							WRITE_BYTE( 1 );
						MESSAGE_END();
						pObserver->m_bNightVisionOn = true;
					}
				}
			}
			else
			{
				EMIT_SOUND( player->edict(), CHAN_ITEM, "items/nvg_off.wav", RANDOM_FLOAT( 0.92, 1.0 ), ATTN_NORM );
				MESSAGE_BEGIN( MSG_ONE, gmsgNVGToggle, NULL, player->pev );
					WRITE_BYTE( 0 );
				MESSAGE_END();
				player->m_bNightVisionOn = false;
				for ( int i = 1; i <= gpGlobals->maxClients; ++i )
				{
					CBasePlayer *pObserver = (CBasePlayer *)UTIL_PlayerByIndex( i );
					if ( pObserver && pObserver->IsObservingPlayer( player ) )
					{
						EMIT_SOUND( pObserver->edict(), CHAN_ITEM, "items/nvg_off.wav", RANDOM_FLOAT( 0.92, 1.0 ), ATTN_NORM );
						MESSAGE_BEGIN( MSG_ONE, gmsgNVGToggle, NULL, pObserver->pev );
							WRITE_BYTE( 0 );
						MESSAGE_END();
						pObserver->m_bNightVisionOn = false;
					}
				}
			}
		}
	}
	else if ( FStrEq( pcmd, "radio1" ) )
	{
		ShowMenu( player, 575, -1, FALSE, "#RadioA" );
		player->m_iMenu = Menu_Radio1;
	}
	else if ( FStrEq( pcmd, "radio2" ) )
	{
		ShowMenu( player, 575, -1, FALSE, "#RadioB" );
		player->m_iMenu = Menu_Radio2;
	}
	else if ( FStrEq( pcmd, "radio3" ) )
	{
		ShowMenu( player, 1023, -1, FALSE, "#RadioC" );
		player->m_iMenu = Menu_Radio3;
	}
	else if ( FStrEq( pcmd, "drop" ) )
	{
		if ( player->HasShield() )
		{
			if ( player->m_pActiveItem && player->m_pActiveItem->m_iId == WEAPON_C4 )
				player->DropPlayerItem( "weapon_c4" );
			else
				player->DropShield( true );
		}
		else
			player->DropPlayerItem( CMD_ARGV( 1 ) );
	}
	else if ( FStrEq( pcmd, "fov" ) )
		return;
	else if ( FStrEq( pcmd, "use" ) )
		GetClassPtr( (CBasePlayer *)pev )->SelectItem( CMD_ARGV( 1 ) );
	else if ( (pstr = strstr( pcmd, "weapon_" )) != NULL && pstr == pcmd )
		GetClassPtr( (CBasePlayer *)pev )->SelectItem( pcmd );
	else if ( FStrEq( pcmd, "lastinv" ) )
		GetClassPtr( (CBasePlayer *)pev )->SelectLastItem();
	else if ( FStrEq( pcmd, "buyammo1" ) )
	{
		if ( player->m_signals.GetState() & SIGNAL_BUY )
		{
			BuyAmmo( player, PRIMARY_WEAPON_SLOT, true );
			player->BuildRebuyStruct();
			if ( TheTutor )
				TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, player, NULL );
		}
	}
	else if ( FStrEq( pcmd, "buyammo2" ) )
	{
		if ( player->m_signals.GetState() & SIGNAL_BUY )
		{
			BuyAmmo( player, PISTOL_SLOT, true );
			player->BuildRebuyStruct();
			if ( TheTutor )
				TheTutor->OnEvent( EVENT_PLAYER_BOUGHT_SOMETHING, player, NULL );
		}
	}
	else if ( FStrEq( pcmd, "buyequip" ) )
	{
		if ( player->m_signals.GetState() & SIGNAL_BUY )
		{
			if ( mp->m_bMapHasBombTarget )
			{
				if ( player->m_iTeam == CT )
					ShowVGUIMenu( player, 34, 767, "#DCT_BuyItem" );
				else
					ShowVGUIMenu( player, 34, 575, "#DT_BuyItem" );
			}
			else if ( player->m_iTeam == CT )
				ShowVGUIMenu( player, 34, 703, "#CT_BuyItem" );
			else
				ShowVGUIMenu( player, 34, 575, "#T_BuyItem" );

			player->m_iMenu = Menu_BuyItem;
		}
	}
	else if ( FStrEq( pcmd, "buy" ) )
	{
		if ( player->m_signals.GetState() & SIGNAL_BUY )
		{
			ShowVGUIMenu( player, 28, 767, "#Buy" );
			player->m_iMenu = Menu_Buy;
			if ( TheBots )
				TheBots->OnEvent( EVENT_TUTOR_BUY_MENU_OPENNED, NULL, NULL );
		}
	}
	else if ( FStrEq( pcmd, "cl_setautobuy" ) )
	{
		player->ClearAutoBuyData();
		for ( int arg = 1; arg < CMD_ARGC(); ++arg )
			player->AddAutoBuyData( CMD_ARGV( arg ) );

		bool oldval = g_bClientPrintEnable;
		g_bClientPrintEnable = false;
		player->AutoBuy();
		g_bClientPrintEnable = oldval;
	}
	else if ( FStrEq( pcmd, "cl_setrebuy" ) )
	{
		if ( CMD_ARGC() == 2 )
		{
			player->InitRebuyData( CMD_ARGV( 1 ) );
			bool oldval = g_bClientPrintEnable;
			g_bClientPrintEnable = false;
			player->Rebuy();
			g_bClientPrintEnable = oldval;
		}
	}
	else if ( FStrEq( pcmd, "cl_autobuy" ) )
	{
		if ( player->m_signals.GetState() & SIGNAL_BUY )
		{
			bool oldval = g_bClientPrintEnable;
			g_bClientPrintEnable = false;
			player->AutoBuy();
			g_bClientPrintEnable = oldval;
		}
	}
	else if ( FStrEq( pcmd, "cl_rebuy" ) )
	{
		if ( player->m_signals.GetState() & SIGNAL_BUY )
		{
			bool oldval = g_bClientPrintEnable;
			g_bClientPrintEnable = false;
			player->Rebuy();
			g_bClientPrintEnable = oldval;
		}
	}
	else if ( FStrEq( pcmd, "smartradio" ) )
		player->SmartRadio();
	else if ( HandleBuyAliasCommands( player, pcmd ) )
	{
		return;
	}
	else if ( HandleRadioAliasCommands( player, pcmd ) )
	{
		return;
	}
	else if ( !g_pGameRules->ClientCommand( GetClassPtr( (CBasePlayer *)pev ), pcmd ) )
	{
		char command[128];
		strncpy( command, pcmd, sizeof(command) - 1 );
		command[sizeof(command) - 1] = 0;
		ClientPrint( pev, HUD_PRINTCONSOLE, "#Game_unknown_command", command );
	}
}

void ClientUserInfoChanged( edict_t *pEntity, char *infobuffer )
{
	if ( !pEntity->pvPrivateData )
		return;

	CBasePlayer *pPlayer = (CBasePlayer *)GET_PRIVATE( pEntity );
	const char *szBufferName = g_engfuncs.pfnInfoKeyValue( infobuffer, "name" );
	int iClientIndex = pPlayer->entindex();

	if ( pEntity->v.netname && STRING( pEntity->v.netname )[0] && !FStrEq( STRING( pEntity->v.netname ), szBufferName ) )
	{
		char szName[32];
		snprintf( szName, sizeof(szName), "%s", szBufferName );
		for ( char *pPct = szName; pPct && *pPct; ++pPct )
		{
			if ( *pPct == '%' || *pPct == '&' )
				*pPct = ' ';
		}
		if ( szName[0] == '#' )
			szName[0] = '*';

		if ( pPlayer->pev->deadflag != DEAD_NO )
		{
			pPlayer->m_bHasChangedName = true;
			snprintf( pPlayer->m_szNewName, sizeof(pPlayer->m_szNewName), "%s", szName );
			ClientPrint( pPlayer->pev, HUD_PRINTTALK, "#Name_change_at_respawn" );
			g_engfuncs.pfnSetClientKeyValue( iClientIndex, infobuffer, "name", (char *)STRING( pEntity->v.netname ) );
		}
		else
		{
			g_engfuncs.pfnSetClientKeyValue( iClientIndex, infobuffer, "name", szName );
			MESSAGE_BEGIN( MSG_BROADCAST, gmsgSayText );
				WRITE_BYTE( iClientIndex );
				WRITE_STRING( "#Cstrike_Name_Change" );
				WRITE_STRING( STRING( pEntity->v.netname ) );
				WRITE_STRING( szName );
			MESSAGE_END();

			UTIL_LogPrintf( "\"%s<%i><%s><%s>\" changed name to \"%s\"\n", STRING( pEntity->v.netname ),
				GETPLAYERUSERID( pEntity ), GETPLAYERAUTHID( pEntity ), GetTeam( pPlayer->m_iTeam ), szName );
		}
	}

	g_pGameRules->ClientUserInfoChanged( GetClassPtr( (CBasePlayer *)&pEntity->v ), infobuffer );
}

static int g_serveractive;

void ServerDeactivate( void )
{
	if ( g_serveractive != 1 )
		return;

	g_serveractive = 0;
	g_pGameRules->ServerDeactivate();
	CLocalNav::Reset();
	TheBots->ServerDeactivate();
	if ( g_pHostages )
		g_pHostages->ServerDeactivate();
}

extern void WriteSigonMessages( void );

void ServerActivate( edict_t *pEdictList, int edictCount, int clientMax )
{
	int				i;
	CBaseEntity		*pClass;

	g_serveractive = 1;
	EmptyEntityHashTable();

	for ( i = 0; i < edictCount; i++ )
	{
		if ( pEdictList[i].free )
			continue;

		if ( i < clientMax || !pEdictList[i].pvPrivateData )
			continue;

		pClass = CBaseEntity::Instance( &pEdictList[i] );

		if ( pClass && !(pClass->pev->flags & FL_DORMANT) )
		{
			AddEntityHashValue( &pEdictList[i].v, STRING( pEdictList[i].v.classname ), CLASSNAME );
			pClass->Activate();
		}
		else
		{
			ALERT( at_console, "Can't instance %s\n", STRING(pEdictList[i].v.classname) );
		}
	}

	LinkUserMessages();
	WriteSigonMessages();
	if ( g_pGameRules )
		g_pGameRules->CheckMapConditions();
	TheBots->ServerActivate();
	if ( g_pHostages )
		g_pHostages->ServerActivate();
}

void PlayerPreThink( edict_t *pEntity )
{
	entvars_t *pev = &pEntity->v;
	CBasePlayer *pPlayer = (CBasePlayer *)GET_PRIVATE(pEntity);

	if (pPlayer)
		pPlayer->PreThink( );
}

/*
================
PlayerPostThink

Called every frame after physics are run
================
*/
void PlayerPostThink( edict_t *pEntity )
{
	entvars_t *pev = &pEntity->v;
	CBasePlayer *pPlayer = (CBasePlayer *)GET_PRIVATE(pEntity);

	if (pPlayer)
		pPlayer->PostThink( );
}

void ParmsNewLevel( void )
{
}

void ParmsChangeLevel( void )
{
	// retrieve the pointer to the save data
	SAVERESTOREDATA *pSaveData = (SAVERESTOREDATA *)gpGlobals->pSaveData;

	if ( pSaveData )
		pSaveData->connectionCount = BuildChangeList( pSaveData->levelList, MAX_LEVEL_CONNECTIONS );
}

//
// GLOBALS ASSUMED SET:  g_ulFrameCount
//
void StartFrame( void )
{
	if ( g_pGameRules )
		g_pGameRules->Think();
	if ( g_fGameOver )
		return;

	CLocalNav::Think();
	static cvar_t *skill = NULL;
	if ( !skill )
		skill = CVAR_GET_POINTER( "skill" );
	gpGlobals->teamplay = TRUE;
	g_iSkillLevel = skill ? (int)skill->value : 0;
	TheBots->StartFrame();
	if ( TheTutor )
		TheTutor->StartFrame( gpGlobals->time );
	++g_ulFrameCount;
}

void ClientPrecache( void )
{
	int i;

	PRECACHE_SOUND( "weapons/dryfire_pistol.wav" );
	PRECACHE_SOUND( "weapons/dryfire_rifle.wav" );
	PRECACHE_SOUND( "player/pl_shot1.wav" );
	PRECACHE_SOUND( "player/pl_die1.wav" );
	PRECACHE_SOUND( "player/headshot1.wav" );
	PRECACHE_SOUND( "player/headshot2.wav" );
	PRECACHE_SOUND( "player/headshot3.wav" );
	PRECACHE_SOUND( "player/bhit_flesh-1.wav" );
	PRECACHE_SOUND( "player/bhit_flesh-2.wav" );
	PRECACHE_SOUND( "player/bhit_flesh-3.wav" );
	PRECACHE_SOUND( "player/bhit_kevlar-1.wav" );
	PRECACHE_SOUND( "player/bhit_helmet-1.wav" );
	PRECACHE_SOUND( "player/die1.wav" );
	PRECACHE_SOUND( "player/die2.wav" );
	PRECACHE_SOUND( "player/die3.wav" );
	PRECACHE_SOUND( "player/death6.wav" );
	PRECACHE_SOUND( "radio/locknload.wav" );
	PRECACHE_SOUND( "radio/letsgo.wav" );
	PRECACHE_SOUND( "radio/moveout.wav" );
	PRECACHE_SOUND( "radio/com_go.wav" );
	PRECACHE_SOUND( "radio/rescued.wav" );
	PRECACHE_SOUND( "radio/rounddraw.wav" );
	PRECACHE_SOUND( "items/kevlar.wav" );
	PRECACHE_SOUND( "items/ammopickup2.wav" );
	PRECACHE_SOUND( "items/nvg_on.wav" );
	PRECACHE_SOUND( "items/nvg_off.wav" );
	PRECACHE_SOUND( "items/equip_nvg.wav" );
	PRECACHE_SOUND( "weapons/c4_beep1.wav" );
	PRECACHE_SOUND( "weapons/c4_beep2.wav" );
	PRECACHE_SOUND( "weapons/c4_beep3.wav" );
	PRECACHE_SOUND( "weapons/c4_beep4.wav" );
	PRECACHE_SOUND( "weapons/c4_beep5.wav" );
	PRECACHE_SOUND( "weapons/c4_explode1.wav" );
	PRECACHE_SOUND( "weapons/c4_plant.wav" );
	PRECACHE_SOUND( "weapons/c4_disarm.wav" );
	PRECACHE_SOUND( "weapons/c4_disarmed.wav" );
	PRECACHE_SOUND( "weapons/explode3.wav" );
	PRECACHE_SOUND( "weapons/explode4.wav" );
	PRECACHE_SOUND( "weapons/explode5.wav" );
	PRECACHE_SOUND( "player/sprayer.wav" );
	PRECACHE_SOUND( "player/pl_fallpain2.wav" );
	PRECACHE_SOUND( "player/pl_fallpain3.wav" );
	PRECACHE_SOUND( "player/pl_snow1.wav" );
	PRECACHE_SOUND( "player/pl_snow2.wav" );
	PRECACHE_SOUND( "player/pl_snow3.wav" );
	PRECACHE_SOUND( "player/pl_snow4.wav" );
	PRECACHE_SOUND( "player/pl_snow5.wav" );
	PRECACHE_SOUND( "player/pl_snow6.wav" );
	PRECACHE_SOUND( "player/pl_step1.wav" );
	PRECACHE_SOUND( "player/pl_step2.wav" );
	PRECACHE_SOUND( "player/pl_step3.wav" );
	PRECACHE_SOUND( "player/pl_step4.wav" );
	PRECACHE_SOUND( "common/npc_step1.wav" );
	PRECACHE_SOUND( "common/npc_step2.wav" );
	PRECACHE_SOUND( "common/npc_step3.wav" );
	PRECACHE_SOUND( "common/npc_step4.wav" );
	PRECACHE_SOUND( "player/pl_metal1.wav" );
	PRECACHE_SOUND( "player/pl_metal2.wav" );
	PRECACHE_SOUND( "player/pl_metal3.wav" );
	PRECACHE_SOUND( "player/pl_metal4.wav" );
	PRECACHE_SOUND( "player/pl_dirt1.wav" );
	PRECACHE_SOUND( "player/pl_dirt2.wav" );
	PRECACHE_SOUND( "player/pl_dirt3.wav" );
	PRECACHE_SOUND( "player/pl_dirt4.wav" );
	PRECACHE_SOUND( "player/pl_duct1.wav" );
	PRECACHE_SOUND( "player/pl_duct2.wav" );
	PRECACHE_SOUND( "player/pl_duct3.wav" );
	PRECACHE_SOUND( "player/pl_duct4.wav" );
	PRECACHE_SOUND( "player/pl_grate1.wav" );
	PRECACHE_SOUND( "player/pl_grate2.wav" );
	PRECACHE_SOUND( "player/pl_grate3.wav" );
	PRECACHE_SOUND( "player/pl_grate4.wav" );
	PRECACHE_SOUND( "player/pl_slosh1.wav" );
	PRECACHE_SOUND( "player/pl_slosh2.wav" );
	PRECACHE_SOUND( "player/pl_slosh3.wav" );
	PRECACHE_SOUND( "player/pl_slosh4.wav" );
	PRECACHE_SOUND( "player/pl_tile1.wav" );
	PRECACHE_SOUND( "player/pl_tile2.wav" );
	PRECACHE_SOUND( "player/pl_tile3.wav" );
	PRECACHE_SOUND( "player/pl_tile4.wav" );
	PRECACHE_SOUND( "player/pl_tile5.wav" );
	PRECACHE_SOUND( "player/pl_swim1.wav" );
	PRECACHE_SOUND( "player/pl_swim2.wav" );
	PRECACHE_SOUND( "player/pl_swim3.wav" );
	PRECACHE_SOUND( "player/pl_swim4.wav" );
	PRECACHE_SOUND( "player/pl_ladder1.wav" );
	PRECACHE_SOUND( "player/pl_ladder2.wav" );
	PRECACHE_SOUND( "player/pl_ladder3.wav" );
	PRECACHE_SOUND( "player/pl_ladder4.wav" );
	PRECACHE_SOUND( "player/pl_wade1.wav" );
	PRECACHE_SOUND( "player/pl_wade2.wav" );
	PRECACHE_SOUND( "player/pl_wade3.wav" );
	PRECACHE_SOUND( "player/pl_wade4.wav" );
	PRECACHE_SOUND( "debris/wood1.wav" );
	PRECACHE_SOUND( "debris/wood2.wav" );
	PRECACHE_SOUND( "debris/wood3.wav" );
	PRECACHE_SOUND( "plats/train_use1.wav" );
	PRECACHE_SOUND( "plats/vehicle_ignition.wav" );
	PRECACHE_SOUND( "buttons/spark5.wav" );
	PRECACHE_SOUND( "buttons/spark6.wav" );
	PRECACHE_SOUND( "debris/glass1.wav" );
	PRECACHE_SOUND( "debris/glass2.wav" );
	PRECACHE_SOUND( "debris/glass3.wav" );
	PRECACHE_SOUND( "items/flashlight1.wav" );
	PRECACHE_SOUND( "items/flashlight1.wav" );
	PRECACHE_SOUND( "common/bodysplat.wav" );
	PRECACHE_SOUND( "player/pl_pain2.wav" );
	PRECACHE_SOUND( "player/pl_pain4.wav" );
	PRECACHE_SOUND( "player/pl_pain5.wav" );
	PRECACHE_SOUND( "player/pl_pain6.wav" );
	PRECACHE_SOUND( "player/pl_pain7.wav" );

	int numPlayerModels = UTIL_IsGame( "czero" ) ? 12 : 10;
	for ( i = 0; i < numPlayerModels; ++i )
		PRECACHE_MODEL( sPlayerModelFiles[i] );

	for ( i = FirstCustomSkin; i <= LastCustomSkin; ++i )
	{
		const char *fname = TheBotProfiles->GetCustomSkinFname( i );
		if ( !fname )
			break;
		PRECACHE_MODEL( (char *)fname );
	}

	PRECACHE_MODEL( "models/p_ak47.mdl" );
	PRECACHE_MODEL( "models/p_aug.mdl" );
	PRECACHE_MODEL( "models/p_awp.mdl" );
	PRECACHE_MODEL( "models/p_c4.mdl" );
	PRECACHE_MODEL( "models/w_c4.mdl" );
	PRECACHE_MODEL( "models/p_deagle.mdl" );
	PRECACHE_MODEL( "models/shield/p_shield_deagle.mdl" );
	PRECACHE_MODEL( "models/p_flashbang.mdl" );
	PRECACHE_MODEL( "models/shield/p_shield_flashbang.mdl" );
	PRECACHE_MODEL( "models/p_hegrenade.mdl" );
	PRECACHE_MODEL( "models/shield/p_shield_hegrenade.mdl" );
	PRECACHE_MODEL( "models/p_glock18.mdl" );
	PRECACHE_MODEL( "models/shield/p_shield_glock18.mdl" );
	PRECACHE_MODEL( "models/p_p228.mdl" );
	PRECACHE_MODEL( "models/shield/p_shield_p228.mdl" );
	PRECACHE_MODEL( "models/p_smokegrenade.mdl" );
	PRECACHE_MODEL( "models/shield/p_shield_smokegrenade.mdl" );
	PRECACHE_MODEL( "models/p_usp.mdl" );
	PRECACHE_MODEL( "models/shield/p_shield_usp.mdl" );
	PRECACHE_MODEL( "models/p_fiveseven.mdl" );
	PRECACHE_MODEL( "models/shield/p_shield_fiveseven.mdl" );
	PRECACHE_MODEL( "models/p_knife.mdl" );
	PRECACHE_MODEL( "models/shield/p_shield_knife.mdl" );
	PRECACHE_MODEL( "models/w_flashbang.mdl" );
	PRECACHE_MODEL( "models/w_hegrenade.mdl" );
	PRECACHE_MODEL( "models/p_sg550.mdl" );
	PRECACHE_MODEL( "models/p_g3sg1.mdl" );
	PRECACHE_MODEL( "models/p_m249.mdl" );
	PRECACHE_MODEL( "models/p_m3.mdl" );
	PRECACHE_MODEL( "models/p_m4a1.mdl" );
	PRECACHE_MODEL( "models/p_mac10.mdl" );
	PRECACHE_MODEL( "models/p_mp5.mdl" );
	PRECACHE_MODEL( "models/p_ump45.mdl" );
	PRECACHE_MODEL( "models/p_p90.mdl" );
	PRECACHE_MODEL( "models/p_scout.mdl" );
	PRECACHE_MODEL( "models/p_sg552.mdl" );
	PRECACHE_MODEL( "models/w_smokegrenade.mdl" );
	PRECACHE_MODEL( "models/p_tmp.mdl" );
	PRECACHE_MODEL( "models/p_elite.mdl" );
	PRECACHE_MODEL( "models/p_xm1014.mdl" );
	PRECACHE_MODEL( "models/p_galil.mdl" );
	PRECACHE_MODEL( "models/p_famas.mdl" );
	PRECACHE_MODEL( "models/p_shield.mdl" );
	PRECACHE_MODEL( "models/w_shield.mdl" );

	Vector temp = g_vecZero;
	Vector vMin( -38, -24, -41 );
	Vector vMax( 38, 24, 41 );

	for ( i = 0; i < numPlayerModels; ++i )
		ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, sPlayerModelFiles[i] );

	for ( i = FirstCustomSkin; i <= LastCustomSkin; ++i )
	{
		const char *fname = TheBotProfiles->GetCustomSkinFname( i );
		if ( !fname )
			break;
		ENGINE_FORCE_UNMODIFIED( force_model_specifybounds_if_avail, vMin, vMax, fname );
	}

	ENGINE_FORCE_UNMODIFIED( force_exactfile, temp, temp, "sprites/black_smoke1.spr" );
	ENGINE_FORCE_UNMODIFIED( force_exactfile, temp, temp, "sprites/black_smoke2.spr" );
	ENGINE_FORCE_UNMODIFIED( force_exactfile, temp, temp, "sprites/black_smoke3.spr" );
	ENGINE_FORCE_UNMODIFIED( force_exactfile, temp, temp, "sprites/black_smoke4.spr" );
	ENGINE_FORCE_UNMODIFIED( force_exactfile, temp, temp, "sprites/fast_wallpuff1.spr" );
	ENGINE_FORCE_UNMODIFIED( force_exactfile, temp, temp, "sprites/smokepuff.spr" );
	ENGINE_FORCE_UNMODIFIED( force_exactfile, temp, temp, "sprites/gas_puff_01.spr" );
	ENGINE_FORCE_UNMODIFIED( force_exactfile, temp, temp, "sprites/scope_arc.tga" );
	ENGINE_FORCE_UNMODIFIED( force_exactfile, temp, temp, "sprites/scope_arc_nw.tga" );
	ENGINE_FORCE_UNMODIFIED( force_exactfile, temp, temp, "sprites/scope_arc_ne.tga" );
	ENGINE_FORCE_UNMODIFIED( force_exactfile, temp, temp, "sprites/scope_arc_sw.tga" );

	bool isCZero = UTIL_IsGame( "czero" );

	vMin = Vector( -12, -6, -22 );
	vMax = Vector( 12, 6, 22 );
	if ( isCZero )
	{
		vMin.x = -13;
		vMax.x = 13;
	}

	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_deagle.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_p228.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_elite.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_usp.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_fiveseven.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_glock18.mdl" );

	vMin = Vector( -25, -19, -21 );
	vMax = Vector( 25, 23, 21 );
	if ( isCZero )
	{
		vMin.x = -26;
		vMax.x = 26;
	}

	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_xm1014.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_m3.mdl" );

	vMin = Vector( -23, -8, -20 );
	vMax = Vector( 23, 8, 20 );
	if ( isCZero )
	{
		vMin.y = -9;
		vMax.y = 17;
	}

	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_mac10.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_mp5.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_ump45.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_tmp.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_p90.mdl" );

	vMin = Vector( -31, -8, -21 );
	vMax = Vector( 31, 12, 31 );
	if ( isCZero )
	{
		vMin = Vector( -38, -33, -22 );
		vMax = Vector( 38, 15, 35 );
	}

	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_ak47.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_aug.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_awp.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_g3sg1.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_sg550.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_m4a1.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_scout.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_sg552.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_famas.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_galil.mdl" );

	vMin = Vector( -24, -10, -20 );
	vMax = Vector( 25, 10, 20 );
	if ( isCZero )
	{
		vMin.x = -30;
		vMax.x = 30;
		vMax.y = 11;
	}

	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_m249.mdl" );

	vMin = Vector( -7, -7, -15 );
	vMax = Vector( 7, 7, 15 );

	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_c4.mdl" );

	vMin = Vector( -4, -8, -3 );
	vMax = Vector( 3, 7, 3 );
	if ( isCZero )
	{
		vMin.x = -17;
		vMax.x = 17;
	}

	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/w_c4.mdl" );

	vMin = Vector( -7, -2, -18 );
	if ( isCZero )
	{
		vMin.y = -3;
	}
	vMax = Vector( 7, 2, 18 );

	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_flashbang.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_hegrenade.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_smokegrenade.mdl" );

	vMin = Vector( -5, -5, -5 );
	if ( isCZero )
	{
		vMin.z = -7;
	}
	vMax = Vector( 5, 5, 14 );

	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/w_flashbang.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/w_hegrenade.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/w_smokegrenade.mdl" );

	vMin = Vector( -7, -11, -18 );
	vMax = Vector( 7, 6, 18 );

	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/p_knife.mdl" );

	vMin = Vector( -16, -8, -54 );
	vMax = Vector( 16, 6, 24 );
	if ( isCZero )
	{
		vMin.x = -21;
		vMin.y = -25;
		vMax.x = 21;
		vMax.y = 23;
	}

	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/shield/p_shield_deagle.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/shield/p_shield_fiveseven.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/shield/p_shield_flashbang.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/shield/p_shield_glock18.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/shield/p_shield_hegrenade.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/shield/p_shield_knife.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/shield/p_shield_p228.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/shield/p_shield_smokegrenade.mdl" );
	ENGINE_FORCE_UNMODIFIED( force_model_specifybounds, vMin, vMax, "models/shield/p_shield_usp.mdl" );

	PRECACHE_SOUND( "common/wpn_hudoff.wav" );
	PRECACHE_SOUND( "common/wpn_hudon.wav" );
	PRECACHE_SOUND( "common/wpn_moveselect.wav" );
	PRECACHE_SOUND( "common/wpn_select.wav" );
	PRECACHE_SOUND( "common/wpn_denyselect.wav" );
	PRECACHE_SOUND( "player/geiger6.wav" );
	PRECACHE_SOUND( "player/geiger5.wav" );
	PRECACHE_SOUND( "player/geiger4.wav" );
	PRECACHE_SOUND( "player/geiger3.wav" );
	PRECACHE_SOUND( "player/geiger2.wav" );
	PRECACHE_SOUND( "player/geiger1.wav" );

	if ( giPrecacheGrunt )
		UTIL_PrecacheOther( "enemy_terrorist" );

	g_iShadowSprite = PRECACHE_MODEL( "sprites/shadow_circle.spr" );
	PRECACHE_MODEL( "sprites/wall_puff1.spr" );
	PRECACHE_MODEL( "sprites/wall_puff2.spr" );
	PRECACHE_MODEL( "sprites/wall_puff3.spr" );
	PRECACHE_MODEL( "sprites/wall_puff4.spr" );
	PRECACHE_MODEL( "sprites/black_smoke1.spr" );
	PRECACHE_MODEL( "sprites/black_smoke2.spr" );
	PRECACHE_MODEL( "sprites/black_smoke3.spr" );
	PRECACHE_MODEL( "sprites/black_smoke4.spr" );
	PRECACHE_MODEL( "sprites/fast_wallpuff1.spr" );
	PRECACHE_MODEL( "sprites/pistol_smoke1.spr" );
	PRECACHE_MODEL( "sprites/pistol_smoke2.spr" );
	PRECACHE_MODEL( "sprites/rifle_smoke1.spr" );
	PRECACHE_MODEL( "sprites/rifle_smoke2.spr" );
	PRECACHE_MODEL( "sprites/rifle_smoke3.spr" );

	PRECACHE_GENERIC( "sprites/scope_arc.tga" );
	PRECACHE_GENERIC( "sprites/scope_arc_nw.tga" );
	PRECACHE_GENERIC( "sprites/scope_arc_ne.tga" );
	PRECACHE_GENERIC( "sprites/scope_arc_sw.tga" );

	m_usResetDecals = PRECACHE_EVENT( 1, "events/decal_reset.sc" );
}

const char *GetGameDescription()
{
	if ( UTIL_IsGame( "czero" ) )
		return "Condition Zero";
	return "Counter-Strike";
}

/*
================
Sys_Error

Engine is going to shut down, allows setting a breakpoint in game .dll to catch that occasion
================
*/
void Sys_Error( const char *error_string )
{
	// Default case, do nothing.  MOD AUTHORS:  Add code ( e.g., _asm { int 3 }; here to cause a breakpoint for debugging your game .dlls
}

/*
================
PlayerCustomization

A new player customization has been registered on the server
UNDONE:  This only sets the # of frames of the spray can logo
animation right now.
================
*/
void PlayerCustomization( edict_t *pEntity, customization_t *pCust )
{
	entvars_t *pev = &pEntity->v;
	CBasePlayer *pPlayer = (CBasePlayer *)GET_PRIVATE(pEntity);

	if (!pPlayer)
	{
		ALERT(at_console, "PlayerCustomization:  Couldn't get player!\n");
		return;
	}

	if (!pCust)
	{
		ALERT(at_console, "PlayerCustomization:  NULL customization!\n");
		return;
	}

	switch (pCust->resource.type)
	{
	case t_decal:
		pPlayer->SetCustomDecalFrames(pCust->nUserData2); // Second int is max # of frames.
		break;
	case t_sound:
	case t_skin:
	case t_model:
		// Ignore for now.
		break;
	default:
		ALERT(at_console, "PlayerCustomization:  Unknown customization type!\n");
		break;
	}
}

/*
================
SpectatorConnect

A spectator has joined the game
================
*/
void SpectatorConnect( edict_t *pEntity )
{
	entvars_t *pev = &pEntity->v;
	CBaseSpectator *pPlayer = (CBaseSpectator *)GET_PRIVATE(pEntity);

	if (pPlayer)
		pPlayer->SpectatorConnect( );
}

/*
================
SpectatorConnect

A spectator has left the game
================
*/
void SpectatorDisconnect( edict_t *pEntity )
{
	entvars_t *pev = &pEntity->v;
	CBaseSpectator *pPlayer = (CBaseSpectator *)GET_PRIVATE(pEntity);

	if (pPlayer)
		pPlayer->SpectatorDisconnect( );
}

/*
================
SpectatorConnect

A spectator has sent a usercmd
================
*/
void SpectatorThink( edict_t *pEntity )
{
	entvars_t *pev = &pEntity->v;
	CBaseSpectator *pPlayer = (CBaseSpectator *)GET_PRIVATE(pEntity);

	if (pPlayer)
		pPlayer->SpectatorThink( );
}

////////////////////////////////////////////////////////
// PAS and PVS routines for client messaging

void SetupVisibility( edict_t *pViewEntity, edict_t *pClient, unsigned char **pvs, unsigned char **pas )
{
	Vector org;
	edict_t *pView = pClient;

	if ( pViewEntity )
	{
		pView = pViewEntity;
	}

	if ( pClient->v.flags & FL_PROXY )
	{
		*pvs = NULL;
		*pas = NULL;
		return;
	}

	CBasePlayer *pPlayer = dynamic_cast<CBasePlayer *>( CBaseEntity::Instance( pClient ) );
	if ( pPlayer && pPlayer->pev->iuser2 && pPlayer->m_hObserverTarget && (pPlayer->m_afPhysicsFlags & PFLAG_OBSERVER) )
	{
		pView = pPlayer->m_hObserverTarget->edict();
		UTIL_SetOrigin( pPlayer->pev, pPlayer->m_hObserverTarget->pev->origin );
	}

	org = pView->v.origin + pView->v.view_ofs;
	if ( pView->v.flags & FL_DUCKING )
	{
		org = org + ( VEC_HULL_MIN - VEC_DUCK_HULL_MIN );
	}

	*pvs = ENGINE_SET_PVS ( (float *)&org );
	*pas = ENGINE_SET_PAS ( (float *)&org );
}

typedef struct
{
	float m_fTimeEnteredPVS;
} ENTITYPVSSTATUS;

typedef struct
{
	ENTITYPVSSTATUS m_Status[1380];
	int headnode;
	int num_leafs;
	short leafnums[48];
} PLAYERPVSSTATUS;

static PLAYERPVSSTATUS g_PVSStatus[32];

void ResetPlayerPVS( edict_t *client, int clientnum )
{
	PLAYERPVSSTATUS *pvs = &g_PVSStatus[clientnum];
	memset( pvs, 0, sizeof(PLAYERPVSSTATUS) );
	pvs->headnode = client->headnode;
	pvs->num_leafs = client->num_leafs;
	memcpy( pvs->leafnums, client->leafnums, sizeof(pvs->leafnums) );
}

bool CheckPlayerPVSLeafChanged( edict_t *client, int clientnum )
{
	PLAYERPVSSTATUS *pvs = &g_PVSStatus[clientnum];
	if ( pvs->headnode != client->headnode ||
		pvs->num_leafs != client->num_leafs )
		return true;

	if ( client->num_leafs > 0 )
	{
		for ( int i = 0; i < client->num_leafs; ++i )
		{
			if ( client->leafnums[i] != pvs->leafnums[i] )
				return true;
		}
	}

	return false;
}

void MarkEntityInPVS( int clientnum, int entitynum, float time, bool inpvs )
{
	PLAYERPVSSTATUS *pvs = &g_PVSStatus[clientnum];
	ENTITYPVSSTATUS *es = &pvs->m_Status[entitynum];
	es->m_fTimeEnteredPVS = inpvs ? time : 0;
}

bool CheckEntityRecentlyInPVS( int clientnum, int entitynum, float currenttime )
{
	PLAYERPVSSTATUS *pvs = &g_PVSStatus[clientnum];
	ENTITYPVSSTATUS *es = &pvs->m_Status[entitynum];
	if ( !es->m_fTimeEnteredPVS )
		return false;
	if ( es->m_fTimeEnteredPVS + 1.0f < currenttime )
		return false;
	return true;
}

int AddToFullPack( struct entity_state_s *state, int e, edict_t *ent, edict_t *host, int hostflags, int player, unsigned char *pSet )
{
	int					i;

	if ( ( ent->v.effects & EF_NODRAW ) &&
		 ( ent != host ) )
		return 0;

	if ( !ent->v.modelindex || !STRING( ent->v.model ) )
		return 0;

	if ( ( ent->v.flags & FL_SPECTATOR ) && ( ent != host ) )
	{
		return 0;
	}

	int hostnum = ENTINDEX( host ) - 1;
	if ( CheckPlayerPVSLeafChanged( host, hostnum ) )
		ResetPlayerPVS( host, hostnum );

	if ( ent != host )
	{
		if ( !CheckEntityRecentlyInPVS( hostnum, e, gpGlobals->time ) )
		{
			if ( !ENGINE_CHECK_VISIBILITY( (const struct edict_s *)ent, pSet ) )
			{
				MarkEntityInPVS( hostnum, e, gpGlobals->time, false );
				return 0;
			}
			MarkEntityInPVS( hostnum, e, gpGlobals->time, true );
		}
	}

	if ( ent->v.flags & FL_SKIPLOCALHOST )
	{
		if ( ( hostflags & 1 ) && ( ent->v.owner == host ) )
			return 0;
	}

	if ( host->v.groupinfo )
	{
		UTIL_SetGroupTrace( host->v.groupinfo, GROUP_OP_AND );

		if ( ent->v.groupinfo )
		{
			if ( g_groupop == GROUP_OP_AND )
			{
				if ( !(ent->v.groupinfo & host->v.groupinfo ) )
					return 0;
			}
			else if ( g_groupop == GROUP_OP_NAND )
			{
				if ( ent->v.groupinfo & host->v.groupinfo )
					return 0;
			}
		}

		UTIL_UnsetGroupTrace();
	}

	memset( state, 0, sizeof( *state ) );

	state->number	  = e;
	state->entityType = ENTITY_NORMAL;

	if ( ent->v.flags & FL_CUSTOMENTITY )
	{
		state->entityType = ENTITY_BEAM;
	}

	state->animtime   = (int)(1000.0 * ent->v.animtime ) / 1000.0;

	memcpy( state->origin, ent->v.origin, 3 * sizeof( float ) );
	memcpy( state->angles, ent->v.angles, 3 * sizeof( float ) );
	memcpy( state->mins, ent->v.mins, 3 * sizeof( float ) );
	memcpy( state->maxs, ent->v.maxs, 3 * sizeof( float ) );

	memcpy( state->startpos, ent->v.startpos, 3 * sizeof( float ) );
	memcpy( state->endpos, ent->v.endpos, 3 * sizeof( float ) );

	state->impacttime = ent->v.impacttime;
	state->starttime = ent->v.starttime;

	state->modelindex = ent->v.modelindex;

	state->frame      = ent->v.frame;

	state->skin       = ent->v.skin;
	state->effects    = ent->v.effects;

	if ( !player &&
		 ent->v.animtime &&
		 ent->v.velocity[ 0 ] == 0 &&
		 ent->v.velocity[ 1 ] == 0 &&
		 ent->v.velocity[ 2 ] == 0 )
	{
		state->eflags |= EFLAG_SLERP;
	}

	state->scale	  = ent->v.scale;
	state->solid	  = ent->v.solid;
	state->colormap   = ent->v.colormap;

	state->movetype   = ent->v.movetype;
	state->sequence   = ent->v.sequence;
	state->framerate  = ent->v.framerate;
	state->body       = ent->v.body;

	for (i = 0; i < 4; i++)
	{
		state->controller[i] = ent->v.controller[i];
	}

	for (i = 0; i < 2; i++)
	{
		state->blending[i]   = ent->v.blending[i];
	}

	state->rendermode    = ent->v.rendermode;
	state->renderamt     = ent->v.renderamt;
	state->renderfx      = ent->v.renderfx;
	state->rendercolor.r = ent->v.rendercolor.x;
	state->rendercolor.g = ent->v.rendercolor.y;
	state->rendercolor.b = ent->v.rendercolor.z;

	state->aiment = 0;
	if ( ent->v.aiment )
	{
		state->aiment = ENTINDEX( ent->v.aiment );
	}

	state->owner = 0;
	if ( ent->v.owner )
	{
		int owner = ENTINDEX( ent->v.owner );

		if ( owner >= 1 && owner <= gpGlobals->maxClients )
		{
			state->owner = owner;
		}
	}

	if ( !player )
	{
		state->playerclass  = ent->v.playerclass;
	}

	if ( player )
	{
		memcpy( state->basevelocity, ent->v.basevelocity, 3 * sizeof( float ) );

		state->weaponmodel  = MODEL_INDEX( STRING( ent->v.weaponmodel ) );
		state->gaitsequence = ent->v.gaitsequence;
		state->spectator = ent->v.flags & FL_SPECTATOR;
		state->friction     = ent->v.friction;

		state->gravity      = ent->v.gravity;

		state->usehull      = ( ent->v.flags & FL_DUCKING ) ? 1 : 0;
		state->health		= ent->v.health;
	}

	state->iuser4 = ent->v.iuser4;

	CBaseEntity	*pEntity = static_cast<CBaseEntity*>( GET_PRIVATE( ent ) );
	if ( pEntity && pEntity->Classify() != CLASS_NONE && pEntity->Classify() != CLASS_MACHINE )
		state->eflags |= EFLAG_FLESH_SOUND;
	else
		state->eflags &= ~EFLAG_FLESH_SOUND;

	return 1;
}

// defaults for clientinfo messages
#define	DEFAULT_VIEWHEIGHT	28

/*
===================
CreateBaseline

Creates baselines used for network encoding, especially for player data since players are not spawned until connect time.
===================
*/
void CreateBaseline( int player, int eindex, struct entity_state_s *baseline, struct edict_s *entity, int playermodelindex, vec3_t player_mins, vec3_t player_maxs )
{
	baseline->origin		= entity->v.origin;
	baseline->angles		= entity->v.angles;
	baseline->frame			= entity->v.frame;
	baseline->skin			= (short)entity->v.skin;

	// render information
	baseline->rendermode	= (byte)entity->v.rendermode;
	baseline->renderamt		= (byte)entity->v.renderamt;
	baseline->rendercolor.r	= (byte)entity->v.rendercolor.x;
	baseline->rendercolor.g	= (byte)entity->v.rendercolor.y;
	baseline->rendercolor.b	= (byte)entity->v.rendercolor.z;
	baseline->renderfx		= (byte)entity->v.renderfx;

	if ( player )
	{
		baseline->mins			= player_mins;
		baseline->maxs			= player_maxs;

		baseline->colormap		= eindex;
		baseline->modelindex	= playermodelindex;
		baseline->friction		= 1.0;
		baseline->movetype		= MOVETYPE_WALK;

		baseline->scale			= entity->v.scale;
		baseline->solid			= SOLID_SLIDEBOX;
		baseline->framerate		= 1.0;
		baseline->gravity		= 1.0;

	}
	else
	{
		baseline->mins			= entity->v.mins;
		baseline->maxs			= entity->v.maxs;

		baseline->colormap		= 0;
		baseline->modelindex	= entity->v.modelindex;//SV_ModelIndex(pr_strings + entity->v.model);
		baseline->movetype		= entity->v.movetype;

		baseline->scale			= entity->v.scale;
		baseline->solid			= entity->v.solid;
		baseline->framerate		= entity->v.framerate;
		baseline->gravity		= entity->v.gravity;
	}
}

typedef struct
{
	char name[32];
	int	 field;
} entity_field_alias_t;

#define FIELD_ORIGIN0			0
#define FIELD_ORIGIN1			1
#define FIELD_ORIGIN2			2
#define FIELD_ANGLES0			3
#define FIELD_ANGLES1			4
#define FIELD_ANGLES2			5

static entity_field_alias_t entity_field_alias[]=
{
	{ "origin[0]",			0 },
	{ "origin[1]",			0 },
	{ "origin[2]",			0 },
	{ "angles[0]",			0 },
	{ "angles[1]",			0 },
	{ "angles[2]",			0 },
};

void Entity_FieldInit( struct delta_s *pFields )
{
	entity_field_alias[ FIELD_ORIGIN0 ].field		= DELTA_FINDFIELD( pFields, entity_field_alias[ FIELD_ORIGIN0 ].name );
	entity_field_alias[ FIELD_ORIGIN1 ].field		= DELTA_FINDFIELD( pFields, entity_field_alias[ FIELD_ORIGIN1 ].name );
	entity_field_alias[ FIELD_ORIGIN2 ].field		= DELTA_FINDFIELD( pFields, entity_field_alias[ FIELD_ORIGIN2 ].name );
	entity_field_alias[ FIELD_ANGLES0 ].field		= DELTA_FINDFIELD( pFields, entity_field_alias[ FIELD_ANGLES0 ].name );
	entity_field_alias[ FIELD_ANGLES1 ].field		= DELTA_FINDFIELD( pFields, entity_field_alias[ FIELD_ANGLES1 ].name );
	entity_field_alias[ FIELD_ANGLES2 ].field		= DELTA_FINDFIELD( pFields, entity_field_alias[ FIELD_ANGLES2 ].name );
}

/*
==================
Entity_Encode

Callback for sending entity_state_t info over network.
FIXME:  Move to script
==================
*/
void Entity_Encode( struct delta_s *pFields, const unsigned char *from, const unsigned char *to )
{
	entity_state_t *f, *t;
	int localplayer = 0;
	static int initialized = 0;

	if ( !initialized )
	{
		Entity_FieldInit( pFields );
		initialized = 1;
	}

	f = (entity_state_t *)from;
	t = (entity_state_t *)to;

	// Never send origin to local player, it's sent with more resolution in clientdata_t structure
	localplayer =  ( t->number - 1 ) == ENGINE_CURRENT_PLAYER();
	if ( localplayer )
	{
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN0 ].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN1 ].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN2 ].field );
	}

	if ( ( t->impacttime != 0 ) && ( t->starttime != 0 ) )
	{
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN0 ].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN1 ].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN2 ].field );

		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ANGLES0 ].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ANGLES1 ].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ANGLES2 ].field );
	}

	if ( ( t->movetype == MOVETYPE_FOLLOW ) &&
		 ( t->aiment != 0 ) )
	{
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN0 ].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN1 ].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN2 ].field );
	}
	else if ( t->aiment != f->aiment )
	{
		DELTA_SETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN0 ].field );
		DELTA_SETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN1 ].field );
		DELTA_SETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN2 ].field );
	}
}

static entity_field_alias_t player_field_alias[]=
{
	{ "origin[0]",			0 },
	{ "origin[1]",			0 },
	{ "origin[2]",			0 },
};

void Player_FieldInit( struct delta_s *pFields )
{
	player_field_alias[ FIELD_ORIGIN0 ].field		= DELTA_FINDFIELD( pFields, player_field_alias[ FIELD_ORIGIN0 ].name );
	player_field_alias[ FIELD_ORIGIN1 ].field		= DELTA_FINDFIELD( pFields, player_field_alias[ FIELD_ORIGIN1 ].name );
	player_field_alias[ FIELD_ORIGIN2 ].field		= DELTA_FINDFIELD( pFields, player_field_alias[ FIELD_ORIGIN2 ].name );
}

/*
==================
Player_Encode

Callback for sending entity_state_t for players info over network.
==================
*/
void Player_Encode( struct delta_s *pFields, const unsigned char *from, const unsigned char *to )
{
	entity_state_t *f, *t;
	int localplayer = 0;
	static int initialized = 0;

	if ( !initialized )
	{
		Player_FieldInit( pFields );
		initialized = 1;
	}

	f = (entity_state_t *)from;
	t = (entity_state_t *)to;

	// Never send origin to local player, it's sent with more resolution in clientdata_t structure
	localplayer =  ( t->number - 1 ) == ENGINE_CURRENT_PLAYER();
	if ( localplayer )
	{
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN0 ].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN1 ].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN2 ].field );
	}

	if ( ( t->movetype == MOVETYPE_FOLLOW ) &&
		 ( t->aiment != 0 ) )
	{
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN0 ].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN1 ].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN2 ].field );
	}
	else if ( t->aiment != f->aiment )
	{
		DELTA_SETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN0 ].field );
		DELTA_SETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN1 ].field );
		DELTA_SETBYINDEX( pFields, entity_field_alias[ FIELD_ORIGIN2 ].field );
	}
}

#define CUSTOMFIELD_ORIGIN0			0
#define CUSTOMFIELD_ORIGIN1			1
#define CUSTOMFIELD_ORIGIN2			2
#define CUSTOMFIELD_ANGLES0			3
#define CUSTOMFIELD_ANGLES1			4
#define CUSTOMFIELD_ANGLES2			5
#define CUSTOMFIELD_SKIN			6
#define CUSTOMFIELD_SEQUENCE		7
#define CUSTOMFIELD_ANIMTIME		8

entity_field_alias_t custom_entity_field_alias[]=
{
	{ "origin[0]",			0 },
	{ "origin[1]",			0 },
	{ "origin[2]",			0 },
	{ "angles[0]",			0 },
	{ "angles[1]",			0 },
	{ "angles[2]",			0 },
	{ "skin",				0 },
	{ "sequence",			0 },
	{ "animtime",			0 },
};

void Custom_Entity_FieldInit( struct delta_s *pFields )
{
	custom_entity_field_alias[ CUSTOMFIELD_ORIGIN0 ].field	= DELTA_FINDFIELD( pFields, custom_entity_field_alias[ CUSTOMFIELD_ORIGIN0 ].name );
	custom_entity_field_alias[ CUSTOMFIELD_ORIGIN1 ].field	= DELTA_FINDFIELD( pFields, custom_entity_field_alias[ CUSTOMFIELD_ORIGIN1 ].name );
	custom_entity_field_alias[ CUSTOMFIELD_ORIGIN2 ].field	= DELTA_FINDFIELD( pFields, custom_entity_field_alias[ CUSTOMFIELD_ORIGIN2 ].name );
	custom_entity_field_alias[ CUSTOMFIELD_ANGLES0 ].field	= DELTA_FINDFIELD( pFields, custom_entity_field_alias[ CUSTOMFIELD_ANGLES0 ].name );
	custom_entity_field_alias[ CUSTOMFIELD_ANGLES1 ].field	= DELTA_FINDFIELD( pFields, custom_entity_field_alias[ CUSTOMFIELD_ANGLES1 ].name );
	custom_entity_field_alias[ CUSTOMFIELD_ANGLES2 ].field	= DELTA_FINDFIELD( pFields, custom_entity_field_alias[ CUSTOMFIELD_ANGLES2 ].name );
	custom_entity_field_alias[ CUSTOMFIELD_SKIN ].field	= DELTA_FINDFIELD( pFields, custom_entity_field_alias[ CUSTOMFIELD_SKIN ].name );
	custom_entity_field_alias[ CUSTOMFIELD_SEQUENCE ].field= DELTA_FINDFIELD( pFields, custom_entity_field_alias[ CUSTOMFIELD_SEQUENCE ].name );
	custom_entity_field_alias[ CUSTOMFIELD_ANIMTIME ].field= DELTA_FINDFIELD( pFields, custom_entity_field_alias[ CUSTOMFIELD_ANIMTIME ].name );
}

/*
==================
Custom_Encode

Callback for sending entity_state_t info ( for custom entities ) over network.
FIXME:  Move to script
==================
*/
void Custom_Encode( struct delta_s *pFields, const unsigned char *from, const unsigned char *to )
{
	entity_state_t *f, *t;
	int beamType;
	static int initialized = 0;

	if ( !initialized )
	{
		Custom_Entity_FieldInit( pFields );
		initialized = 1;
	}

	f = (entity_state_t *)from;
	t = (entity_state_t *)to;

	beamType = t->rendermode & 0x0f;

	if ( beamType != BEAM_POINTS && beamType != BEAM_ENTPOINT )
	{
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[ CUSTOMFIELD_ORIGIN0 ].field );
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[ CUSTOMFIELD_ORIGIN1 ].field );
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[ CUSTOMFIELD_ORIGIN2 ].field );
	}

	if ( beamType != BEAM_POINTS )
	{
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[ CUSTOMFIELD_ANGLES0 ].field );
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[ CUSTOMFIELD_ANGLES1 ].field );
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[ CUSTOMFIELD_ANGLES2 ].field );
	}

	if ( beamType != BEAM_ENTS && beamType != BEAM_ENTPOINT )
	{
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[ CUSTOMFIELD_SKIN ].field );
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[ CUSTOMFIELD_SEQUENCE ].field );
	}

	// animtime is compared by rounding first
	// see if we really shouldn't actually send it
	if ( (int)f->animtime == (int)t->animtime )
	{
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[ CUSTOMFIELD_ANIMTIME ].field );
	}
}

/*
=================
RegisterEncoders

Allows game .dll to override network encoding of certain types of entities and tweak values, etc.
=================
*/
void RegisterEncoders( void )
{
	DELTA_ADDENCODER( "Entity_Encode", Entity_Encode );
	DELTA_ADDENCODER( "Custom_Encode", Custom_Encode );
	DELTA_ADDENCODER( "Player_Encode", Player_Encode );
}

int GetWeaponData( struct edict_s *player, struct weapon_data_s *info )
{
#if defined( CLIENT_WEAPONS )
	int i;
	weapon_data_t *item;
	entvars_t *pev = &player->v;
	CBasePlayer *pl = dynamic_cast< CBasePlayer *>( CBasePlayer::Instance( pev ) );
	CBasePlayerWeapon *gun;

	ItemInfo II;

	memset( info, 0, 32 * sizeof( weapon_data_t ) );

	if ( !pl )
		return 1;

	for ( i = 0 ; i < MAX_ITEM_TYPES ; i++ )
	{
		if ( pl->m_rgpPlayerItems[ i ] )
		{
			CBasePlayerItem *pPlayerItem = pl->m_rgpPlayerItems[ i ];

			while ( pPlayerItem )
			{
				gun = dynamic_cast<CBasePlayerWeapon *>( pPlayerItem->GetWeaponPtr() );
				if ( gun && gun->UseDecrement() )
				{
					memset( &II, 0, sizeof( II ) );
					gun->GetItemInfo( &II );

					if ( II.iId >= 0 && II.iId < 32 )
					{
						item = &info[ II.iId ];

						item->m_iId						= II.iId;
						item->m_iClip					= gun->m_iClip;

						item->m_flTimeWeaponIdle		= std::max( gun->m_flTimeWeaponIdle, -0.001f );
						item->m_flNextPrimaryAttack		= std::max( gun->m_flNextPrimaryAttack, -0.001f );
						item->m_flNextSecondaryAttack	= std::max( gun->m_flNextSecondaryAttack, -0.001f );
						item->m_flNextReload = std::max( gun->m_flNextReload, -0.001f );
						item->m_fInReload = gun->m_fInReload;
						item->m_fInSpecialReload = gun->m_fInSpecialReload;
						item->m_fInZoom = gun->m_iShotsFired;
						item->m_fAimedDamage = gun->m_flLastFire;
						item->m_iWeaponState = gun->m_iWeaponState;
						item->fuser2 = gun->m_flStartThrow;
						item->fuser3 = gun->m_flReleaseThrow;
						item->iuser1 = gun->m_iSwing;
					}
				}
				pPlayerItem = pPlayerItem->m_pNext;
			}
		}
	}
#else
	memset( info, 0, 32 * sizeof( weapon_data_t ) );
#endif
	return 1;
}

void UpdateClientData ( const struct edict_s *ent, int sendweapons, struct clientdata_s *cd )
{
	if ( !ent || !ent->pvPrivateData )
		return;
	entvars_t *		pev	= (entvars_t *)&ent->v;
	CBasePlayer *	pl	= dynamic_cast< CBasePlayer *>(CBasePlayer::Instance( pev ));
	entvars_t *		pevOrg = NULL;

	// The server expects the client edict to resolve to a player here.
	if ( pl->pev->iuser1 == OBS_IN_EYE )
	{
		if ( pl->m_hObserverTarget )
		{
			pevOrg = pev;
			pev = pl->m_hObserverTarget->pev;
			pl = dynamic_cast< CBasePlayer *>(CBasePlayer::Instance( pev ) );
		}
	}

	cd->flags			= pev->flags;
	cd->health			= pev->health;

	cd->viewmodel		= MODEL_INDEX( STRING( pev->viewmodel ) );

	cd->waterlevel		= pev->waterlevel;
	cd->watertype		= pev->watertype;
	cd->weapons			= pev->weapons;

	cd->origin			= pev->origin;
	cd->velocity		= pev->velocity;
	cd->view_ofs		= pev->view_ofs;
	cd->punchangle		= pev->punchangle;

	cd->bInDuck			= pev->bInDuck;
	cd->flTimeStepSound = pev->flTimeStepSound;
	cd->flDuckTime		= pev->flDuckTime;
	cd->flSwimTime		= pev->flSwimTime;
	cd->waterjumptime	= pev->teleport_time;

	strcpy( cd->physinfo, ENGINE_GETPHYSINFO( ent ) );

	cd->maxspeed		= pev->maxspeed;
	cd->fov				= pev->fov;
	cd->weaponanim		= pev->weaponanim;

	cd->pushmsec		= pev->pushmsec;

	if ( pevOrg != NULL )
	{
		cd->iuser1			= pevOrg->iuser1;
		cd->iuser2			= pevOrg->iuser2;
		cd->iuser3 = pevOrg->iuser3;
	}
	else
	{
		cd->iuser1			= pev->iuser1;
		cd->iuser2			= pev->iuser2;
		cd->iuser3 = pev->iuser3;
	}

	cd->fuser1 = pev->fuser1;
	cd->fuser3 = pev->fuser3;
	cd->fuser2 = pev->fuser2;

#if defined( CLIENT_WEAPONS )
	if ( sendweapons && pl )
	{
		cd->ammo_shells = pl->ammo_buckshot;
		cd->ammo_nails = pl->ammo_9mm;
		cd->ammo_cells = pl->ammo_556nato;
		cd->ammo_rockets = pl->ammo_556natobox;
		cd->vuser2[0] = pl->ammo_762nato;
		cd->vuser2[1] = pl->ammo_45acp;
		cd->vuser2[2] = pl->ammo_50ae;
		cd->vuser3[0] = pl->ammo_338mag;
		cd->vuser3[1] = pl->ammo_57mm;
		cd->vuser3[2] = pl->ammo_357sig;
		cd->m_flNextAttack = pl->m_flNextAttack;

		int iUser3 = 0;
		if ( pl->m_bCanShoot && !pl->m_bIsDefusing )
			iUser3 |= 1;
		else
			iUser3 &= ~1;
		if ( g_pGameRules->IsFreezePeriod() )
			iUser3 |= 2;
		else
			iUser3 &= ~2;
		if ( pl->m_signals.GetState() & SIGNAL_BOMB )
			iUser3 |= 4;
		else
			iUser3 &= ~4;
		if ( pl->HasShield() )
			iUser3 |= 8;
		else
			iUser3 &= ~8;

		if ( !pl->IsObserver() && !pevOrg )
			cd->iuser3 = iUser3;

		if ( pl->m_pActiveItem )
		{
			CBasePlayerWeapon *gun = dynamic_cast<CBasePlayerWeapon *>( pl->m_pActiveItem->GetWeaponPtr() );
			if ( gun && gun->UseDecrement() )
			{
				ItemInfo II;
				memset( &II, 0, sizeof(II) );
				gun->GetItemInfo( &II );
				cd->m_iId = II.iId;
				if ( gun->m_iPrimaryAmmoType >= 0 && gun->m_iPrimaryAmmoType < MAX_AMMO_SLOTS )
				{
					cd->vuser4[0] = gun->m_iPrimaryAmmoType;
					cd->vuser4[1] = pl->m_rgAmmo[gun->m_iPrimaryAmmoType];
				}
				else
				{
					cd->vuser4[0] = -1;
					cd->vuser4[1] = 0;
				}
			}
			else
			{
				cd->vuser4[0] = -1;
				cd->vuser4[1] = 0;
			}
		}
	}
#endif
}

void CmdStart( const edict_t *player, const struct usercmd_s *cmd, unsigned int random_seed )
{
	entvars_t *pev = (entvars_t *)&player->v;
	CBasePlayer *pl = dynamic_cast< CBasePlayer *>( CBasePlayer::Instance( pev ) );

	if( !pl )
		return;

	if ( pl->pev->groupinfo != 0 )
	{
		UTIL_SetGroupTrace( pl->pev->groupinfo, GROUP_OP_AND );
	}

	pl->random_seed = random_seed;
}

/*
=================
CmdEnd

Each cmdstart is exactly matched with a cmd end, clean up any group trace flags, etc. here
=================
*/
void CmdEnd ( const edict_t *player )
{
	entvars_t *pev = (entvars_t *)&player->v;
	CBasePlayer *pl = dynamic_cast< CBasePlayer *>( CBasePlayer::Instance( pev ) );

	if( !pl )
		return;
	if ( pl->pev->groupinfo != 0 )
	{
		UTIL_UnsetGroupTrace();
	}
	if ( pl->pev->flags & FL_DUCKING )
		UTIL_SetSize( pl->pev, VEC_DUCK_HULL_MIN, Vector( 16, 16, 32 ) );
}

/*
================================
ConnectionlessPacket

 Return 1 if the packet is valid.  Set response_buffer_size if you want to send a response packet.  Incoming, it holds the max
  size of the response_buffer, so you must zero it out if you choose not to respond.
================================
*/
int	ConnectionlessPacket( const struct netadr_s *net_from, const char *args, char *response_buffer, int *response_buffer_size )
{
	// Parse stuff from args
	int max_buffer_size = *response_buffer_size;

	// Zero it out since we aren't going to respond.
	// If we wanted to response, we'd write data into response_buffer
	*response_buffer_size = 0;

	// Since we don't listen for anything here, just respond that it's a bogus message
	// If we didn't reject the message, we'd return 1 for success instead.
	return 0;
}

/*
================================
GetHullBounds

  Engine calls this to enumerate player collision hulls, for prediction.  Return 0 if the hullnumber doesn't exist.
================================
*/
int GetHullBounds( int hullnumber, float *mins, float *maxs )
{
	int iret = 0;

	switch ( hullnumber )
	{
	case 0:				// Normal player
		mins = VEC_HULL_MIN;
		maxs = VEC_HULL_MAX;
		iret = 1;
		break;
	case 1:				// Crouched player
		mins = VEC_DUCK_HULL_MIN;
		maxs = VEC_DUCK_HULL_MAX;
		iret = 1;
		break;
	case 2:				// Point based hull
		mins = Vector( 0, 0, 0 );
		maxs = Vector( 0, 0, 0 );
		iret = 1;
		break;
	}

	return iret;
}

/*
================================
CreateInstancedBaselines

Create pseudo-baselines for items that aren't placed in the map at spawn time, but which are likely
to be created during play ( e.g., grenades, ammo packs, projectiles, corpses, etc. )
================================
*/
void CreateInstancedBaselines ( void )
{
	int iret = 0;
	entity_state_t state;

	memset( &state, 0, sizeof( state ) );

	// Create any additional baselines here for things like grendates, etc.
	// iret = ENGINE_INSTANCE_BASELINE( pc->pev->classname, &state );

	// Destroy objects.
	//UTIL_Remove( pc );
}

/*
================================
InconsistentFile

One of the ENGINE_FORCE_UNMODIFIED files failed the consistency check for the specified player
 Return 0 to allow the client to continue, 1 to force immediate disconnection ( with an optional disconnect message of up to 256 characters )
================================
*/
int	InconsistentFile( const edict_t *player, const char *filename, char *disconnect_message )
{
	// Server doesn't care?
	if ( CVAR_GET_FLOAT( "mp_consistency" ) != 1 )
		return 0;

	// Default behavior is to kick the player
	sprintf( disconnect_message, "Server is enforcing file consistency for %s\n", filename );

	// Kick now with specified disconnect message.
	return 1;
}

/*
================================
AllowLagCompensation

 The game .dll should return 1 if lag compensation should be allowed ( could also just set
  the sv_unlag cvar.
 Most games right now should return 0, until client-side weapon prediction code is written
  and tested for them ( note you can predict weapons, but not do lag compensation, too,
  if you want.
================================
*/
int AllowLagCompensation( void )
{
	return 1;
}
