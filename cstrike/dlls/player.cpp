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
#include "effects.h"
#include "game.h"
#include "gamerules.h"
#include "cdll_dll.h"
#include "cs_bot.h"
#include "hostage.h"
#include "tutor.h"
#include "career_tasks.h"
#include "nodes.h"
#include "skill.h"
#include "trains.h"
#include "soundent.h"
#include "monsters.h"
#include "shake.h"
#include "decals.h"
#include "hltv.h"
#include "studio.h"
#include "com_model.h"
#include "pm_shared.h"
#include "shared_util.h"
#include <vector>

extern bool g_skipCareerInitialSpawn;
extern CBaseEntity *g_pSelectedZombieSpawn;
extern void respawn( entvars_t *pev, BOOL fCopyCorpse );

edict_t *EntSelectSpawnPoint( CBaseEntity *pPlayer );

#define SOUND_FLASHLIGHT_ON "items/flashlight1.wav"
#define SOUND_FLASHLIGHT_OFF "items/flashlight1.wav"
#define SUIT_REPEAT_OK 0
#define CSUITPLAYLIST 4
extern DLL_GLOBAL BOOL g_fGameOver;
extern DLL_GLOBAL int gDisplayTitle;
#define AIRTIME 12
#define PLAYER_FALL_PUNCH_THRESHHOLD 250

#define PARALYZE_DURATION	2		// number of 2 second intervals to take damage
#define PARALYZE_DAMAGE		1.0		// damage to take each 2 second interval

#define NERVEGAS_DURATION	2
#define NERVEGAS_DAMAGE		5.0

#define POISON_DURATION		5
#define POISON_DAMAGE		2.0

#define RADIATION_DURATION	2
#define RADIATION_DAMAGE	1.0

#define ACID_DURATION		2
#define ACID_DAMAGE			5.0

#define SLOWBURN_DURATION	2
#define SLOWBURN_DAMAGE		1.0

#define SLOWFREEZE_DURATION	2
#define SLOWFREEZE_DAMAGE	1.0

#define	itbd_Paralyze		0
#define	itbd_NerveGas		1
#define	itbd_Poison			2
#define	itbd_Radiation		3
#define	itbd_DrownRecover	4
#define	itbd_Acid			5
#define	itbd_SlowBurn		6
#define	itbd_SlowFreeze		7
#define CDMG_TIMEBASED		8

#define TRAIN_ACTIVE	0x80
#define TRAIN_NEW		0xc0
#define TRAIN_OFF		0x00
#define TRAIN_NEUTRAL	0x01
#define TRAIN_SLOW		0x02
#define TRAIN_MEDIUM	0x03
#define TRAIN_FAST		0x04
#define TRAIN_BACK		0x05

#define	FLASH_DRAIN_TIME	 1.2 //100 units/3 minutes
#define	FLASH_CHARGE_TIME	 0.2 // 100 units/20 seconds  (seconds per unit)
#define HIDEHUD_TIMER (1<<4)
#define HIDEHUD_MONEY (1<<5)

int gEvilImpulse101;
BOOL gInitHUD = TRUE;
char g_szMapBriefingText[512];

int giPrecacheGrunt;
int gmsgShake;
int gmsgFade;
int gmsgFlashlight;
int gmsgFlashBattery;
int gmsgResetHUD;
int gmsgInitHUD;
int gmsgViewMode;
int gmsgShowGameTitle;
int gmsgCurWeapon;
int gmsgHealth;
int gmsgDamage;
int gmsgBattery;
int gmsgTrain;
int gmsgLogo;
int gmsgWeaponList;
int gmsgAmmoX;
int gmsgHudText;
int gmsgHudTextArgs;
int gmsgDeathMsg;
int gmsgScoreAttrib;
int gmsgScoreInfo;
int gmsgTeamInfo;
int gmsgTeamScore;
int gmsgGameMode;
int gmsgMOTD;
int gmsgServerName;
int gmsgAmmoPickup;
int gmsgWeapPickup;
int gmsgItemPickup;
int gmsgHideWeapon;
int gmsgSayText;
int gmsgTextMsg;
int gmsgSetFOV;
int gmsgShowMenu;
int gmsgSendAudio;
int gmsgRoundTime;
int gmsgMoney;
int gmsgBlinkAcct;
int gmsgArmorType;
int gmsgStatusValue;
int gmsgStatusText;
int gmsgStatusIcon;
int gmsgBarTime;
int gmsgReloadSound;
int gmsgCrosshair;
int gmsgNVGToggle;
int gmsgRadar;
int gmsgAccount;
int gmsgHealthInfo;
int gmsgSpectator;
int gmsgVGUIMenu;
int gmsgCZCareer;
int gmsgCZCareerHUD;
int gmsgTaskTime;
int gmsgTutorText;
int gmsgTutorLine;
int gmsgShadowIdx;
int gmsgTutorState;
int gmsgTutorClose;
int gmsgAllowSpec;
int gmsgBombDrop;
int gmsgBombPickup;
int gmsgHostagePos;
int gmsgHostageK;
int gmsgGeigerRange;
int gmsgSendCorpse;
int gmsgHLTV;
int gmsgSpecHealth;
int gmsgForceCam;
int gmsgADStop;
int gmsgReceiveW;
int gmsgScenarioIcon;
int gmsgBotVoice;
int gmsgBuyClose;
int gmsgItemStatus;
int gmsgLocation;
int gmsgSpecHealth2;
int gmsgBarTime2;
int gmsgBotProgress;
int gmsgBrass;
int gmsgFog;
int gmsgShowTimer;

static cvar_t *sv_aim;

TYPEDESCRIPTION CBasePlayer::m_playerSaveData[] =
{
	DEFINE_FIELD( CBasePlayer, m_flFlashLightTime, FIELD_TIME ),
	DEFINE_FIELD( CBasePlayer, m_iFlashBattery, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_afButtonLast, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_afButtonPressed, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_afButtonReleased, FIELD_INTEGER ),
	DEFINE_ARRAY( CBasePlayer, m_rgItems, FIELD_INTEGER, 4 ),
	DEFINE_FIELD( CBasePlayer, m_afPhysicsFlags, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_flTimeStepSound, FIELD_TIME ),
	DEFINE_FIELD( CBasePlayer, m_flTimeWeaponIdle, FIELD_TIME ),
	DEFINE_FIELD( CBasePlayer, m_flSwimTime, FIELD_TIME ),
	DEFINE_FIELD( CBasePlayer, m_flDuckTime, FIELD_TIME ),
	DEFINE_FIELD( CBasePlayer, m_flWallJumpTime, FIELD_TIME ),
	DEFINE_FIELD( CBasePlayer, m_flSuitUpdate, FIELD_TIME ),
	DEFINE_ARRAY( CBasePlayer, m_rgSuitPlayList, FIELD_INTEGER, 4 ),
	DEFINE_FIELD( CBasePlayer, m_iSuitPlayNext, FIELD_INTEGER ),
	DEFINE_ARRAY( CBasePlayer, m_rgiSuitNoRepeat, FIELD_INTEGER, 32 ),
	DEFINE_ARRAY( CBasePlayer, m_rgflSuitNoRepeatTime, FIELD_TIME, 32 ),
	DEFINE_FIELD( CBasePlayer, m_lastDamageAmount, FIELD_INTEGER ),
	DEFINE_ARRAY( CBasePlayer, m_rgpPlayerItems, FIELD_CLASSPTR, 6 ),
	DEFINE_FIELD( CBasePlayer, m_pActiveItem, FIELD_CLASSPTR ),
	DEFINE_FIELD( CBasePlayer, m_pLastItem, FIELD_CLASSPTR ),
	DEFINE_ARRAY( CBasePlayer, m_rgAmmo, FIELD_INTEGER, 32 ),
	DEFINE_FIELD( CBasePlayer, m_idrowndmg, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_idrownrestored, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_tSneaking, FIELD_TIME ),
	DEFINE_FIELD( CBasePlayer, m_iTrain, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_bitsHUDDamage, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_flFallVelocity, FIELD_FLOAT ),
	DEFINE_FIELD( CBasePlayer, m_iTargetVolume, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_iWeaponVolume, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_iExtraSoundTypes, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_iWeaponFlash, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_fLongJump, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_fInitHUD, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_tbdPrev, FIELD_TIME ),
	DEFINE_FIELD( CBasePlayer, m_pTank, FIELD_EHANDLE ),
	DEFINE_FIELD( CBasePlayer, m_iHideHUD, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_iFOV, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_flDisplayHistory, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_iJoiningState, FIELD_INTEGER ),
};

#define HIDEHUD_CROSSHAIR ( 1 << 6 )

#define GEIGERDELAY 0.25
#define SUITUPDATETIME 3.5
#define SUITFIRSTUPDATETIME 0.1

#define HITGROUP_SHIELD 8

void SpawnBlood( Vector, int, float );

#define DMG_GRENADE (1 << 24)
#define ARMOR_RATIO 0.5
#define ARMOR_BONUS 0.5

char *GetTeam( int teamNo );

extern void CheckStartMoney( void );

extern const char *BotArgs[4];
extern bool UseBotArgs;
void ClientCommand( edict_t *pEntity );

#define HUD_PRINTRADIO 5

void LinkUserMessages( void )
{
	if ( gmsgCurWeapon )
		return;

	gmsgCurWeapon = REG_USER_MSG( "CurWeapon", 3 );
	gmsgGeigerRange = REG_USER_MSG( "Geiger", 1 );
	gmsgFlashlight = REG_USER_MSG( "Flashlight", 2 );
	gmsgFlashBattery = REG_USER_MSG( "FlashBat", 1 );
	gmsgHealth = REG_USER_MSG( "Health", 1 );
	gmsgDamage = REG_USER_MSG( "Damage", 12 );
	gmsgBattery = REG_USER_MSG( "Battery", 2 );
	gmsgTrain = REG_USER_MSG( "Train", 1 );
	gmsgHudText = REG_USER_MSG( "HudTextPro", -1 );
	REG_USER_MSG( "HudText", -1 );
	gmsgSayText = REG_USER_MSG( "SayText", -1 );
	gmsgTextMsg = REG_USER_MSG( "TextMsg", -1 );
	gmsgWeaponList = REG_USER_MSG( "WeaponList", -1 );
	gmsgResetHUD = REG_USER_MSG( "ResetHUD", 0 );
	gmsgInitHUD = REG_USER_MSG( "InitHUD", 0 );
	gmsgViewMode = REG_USER_MSG( "ViewMode", 0 );
	gmsgShowGameTitle = REG_USER_MSG( "GameTitle", 1 );
	gmsgDeathMsg = REG_USER_MSG( "DeathMsg", -1 );
	gmsgScoreAttrib = REG_USER_MSG( "ScoreAttrib", 2 );
	gmsgScoreInfo = REG_USER_MSG( "ScoreInfo", 9 );
	gmsgTeamInfo = REG_USER_MSG( "TeamInfo", -1 );
	gmsgTeamScore = REG_USER_MSG( "TeamScore", -1 );
	gmsgGameMode = REG_USER_MSG( "GameMode", 1 );
	gmsgMOTD = REG_USER_MSG( "MOTD", -1 );
	gmsgServerName = REG_USER_MSG( "ServerName", -1 );
	gmsgAmmoPickup = REG_USER_MSG( "AmmoPickup", 2 );
	gmsgWeapPickup = REG_USER_MSG( "WeapPickup", 1 );
	gmsgItemPickup = REG_USER_MSG( "ItemPickup", -1 );
	gmsgHideWeapon = REG_USER_MSG( "HideWeapon", 1 );
	gmsgSetFOV = REG_USER_MSG( "SetFOV", 1 );
	gmsgShowMenu = REG_USER_MSG( "ShowMenu", -1 );
	gmsgShake = REG_USER_MSG( "ScreenShake", 6 );
	gmsgFade = REG_USER_MSG( "ScreenFade", 10 );
	gmsgAmmoX = REG_USER_MSG( "AmmoX", 2 );
	gmsgSendAudio = REG_USER_MSG( "SendAudio", -1 );
	gmsgRoundTime = REG_USER_MSG( "RoundTime", 2 );
	gmsgMoney = REG_USER_MSG( "Money", 5 );
	gmsgArmorType = REG_USER_MSG( "ArmorType", 1 );
	gmsgBlinkAcct = REG_USER_MSG( "BlinkAcct", 1 );
	gmsgStatusValue = REG_USER_MSG( "StatusValue", -1 );
	gmsgStatusText = REG_USER_MSG( "StatusText", -1 );
	gmsgStatusIcon = REG_USER_MSG( "StatusIcon", -1 );
	gmsgBarTime = REG_USER_MSG( "BarTime", 2 );
	gmsgReloadSound = REG_USER_MSG( "ReloadSound", 2 );
	gmsgCrosshair = REG_USER_MSG( "Crosshair", 1 );
	gmsgNVGToggle = REG_USER_MSG( "NVGToggle", 1 );
	gmsgRadar = REG_USER_MSG( "Radar", 7 );
	gmsgSpectator = REG_USER_MSG( "Spectator", 2 );
	gmsgVGUIMenu = REG_USER_MSG( "VGUIMenu", -1 );
	gmsgTutorText = REG_USER_MSG( "TutorText", -1 );
	gmsgTutorLine = REG_USER_MSG( "TutorLine", -1 );
	gmsgTutorState = REG_USER_MSG( "TutorState", -1 );
	gmsgTutorClose = REG_USER_MSG( "TutorClose", -1 );
	gmsgAllowSpec = REG_USER_MSG( "AllowSpec", 1 );
	gmsgBombDrop = REG_USER_MSG( "BombDrop", 7 );
	gmsgBombPickup = REG_USER_MSG( "BombPickup", 0 );
	gmsgSendCorpse = REG_USER_MSG( "ClCorpse", -1 );
	gmsgHostagePos = REG_USER_MSG( "HostagePos", 8 );
	gmsgHostageK = REG_USER_MSG( "HostageK", 1 );
	gmsgHLTV = REG_USER_MSG( "HLTV", 2 );
	gmsgSpecHealth = REG_USER_MSG( "SpecHealth", 1 );
	gmsgForceCam = REG_USER_MSG( "ForceCam", 3 );
	gmsgADStop = REG_USER_MSG( "ADStop", 0 );
	gmsgReceiveW = REG_USER_MSG( "ReceiveW", 1 );
	gmsgCZCareer = REG_USER_MSG( "CZCareer", -1 );
	gmsgCZCareerHUD = REG_USER_MSG( "CZCareerHUD", -1 );
	gmsgShadowIdx = REG_USER_MSG( "ShadowIdx", 4 );
	gmsgTaskTime = REG_USER_MSG( "TaskTime", 4 );
	gmsgScenarioIcon = REG_USER_MSG( "Scenario", -1 );
	gmsgBotVoice = REG_USER_MSG( "BotVoice", 2 );
	gmsgBuyClose = REG_USER_MSG( "BuyClose", 0 );
	gmsgSpecHealth2 = REG_USER_MSG( "SpecHealth2", 2 );
	gmsgBarTime2 = REG_USER_MSG( "BarTime2", 4 );
	gmsgItemStatus = REG_USER_MSG( "ItemStatus", 1 );
	gmsgLocation = REG_USER_MSG( "Location", -1 );
	gmsgBotProgress = REG_USER_MSG( "BotProgress", -1 );
	gmsgBrass = REG_USER_MSG( "Brass", -1 );
	gmsgFog = REG_USER_MSG( "Fog", 7 );
	gmsgShowTimer = REG_USER_MSG( "ShowTimer", 0 );
	gmsgHudTextArgs = REG_USER_MSG( "HudTextArgs", -1 );
	gmsgAccount = REG_USER_MSG( "Account", 5 );
	gmsgHealthInfo = REG_USER_MSG( "HealthInfo", 5 );
}

void WriteSigonMessages( void )
{
	for ( int i = 0; i < MAX_WEAPONS; ++i )
	{
		ItemInfo &II = CBasePlayerItem::ItemInfoArray[i];
		if ( !II.iId )
			continue;

		const char *pszName = II.pszName;
		if ( !pszName )
			pszName = "Empty";

		MESSAGE_BEGIN( MSG_INIT, gmsgWeaponList );
			WRITE_STRING( pszName );
			WRITE_BYTE( CBasePlayer::GetAmmoIndex( II.pszAmmo1 ) );
			WRITE_BYTE( II.iMaxAmmo1 );
			WRITE_BYTE( CBasePlayer::GetAmmoIndex( II.pszAmmo2 ) );
			WRITE_BYTE( II.iMaxAmmo2 );
			WRITE_BYTE( II.iSlot );
			WRITE_BYTE( II.iPosition );
			WRITE_BYTE( II.iId );
			WRITE_BYTE( II.iFlags );
		MESSAGE_END();
	}
}

LINK_ENTITY_TO_CLASS( player, CBasePlayer );

void SendItemStatus( CBasePlayer *pPlayer )
{
	int itemStatus = pPlayer->m_bHasNightVision;
	itemStatus |= pPlayer->m_bHasDefuser << 1;
	MESSAGE_BEGIN( MSG_ONE, gmsgItemStatus, NULL, pPlayer->pev );
		WRITE_BYTE( itemStatus );
	MESSAGE_END();
}

static const char *GetCSModelName( int item_id )
{
	const char *modelName;
	switch ( item_id )
	{
	case WEAPON_AK47: modelName = "models/w_ak47.mdl"; break;
	case WEAPON_GALIL: modelName = "models/w_galil.mdl"; break;
	case WEAPON_FAMAS: modelName = "models/w_famas.mdl"; break;
	case WEAPON_AWP: modelName = "models/w_awp.mdl"; break;
	case WEAPON_DEAGLE: modelName = "models/w_deagle.mdl"; break;
	case WEAPON_G3SG1: modelName = "models/w_g3sg1.mdl"; break;
	case WEAPON_SG550: modelName = "models/w_sg550.mdl"; break;
	case WEAPON_GLOCK18: modelName = "models/w_glock18.mdl"; break;
	case WEAPON_M249: modelName = "models/w_m249.mdl"; break;
	case WEAPON_M3: modelName = "models/w_m3.mdl"; break;
	case WEAPON_M4A1: modelName = "models/w_m4a1.mdl"; break;
	case WEAPON_MP5N: modelName = "models/w_mp5.mdl"; break;
	case WEAPON_SG552: modelName = "models/w_sg552.mdl"; break;
	case WEAPON_AUG: modelName = "models/w_aug.mdl"; break;
	case WEAPON_TMP: modelName = "models/w_tmp.mdl"; break;
	case WEAPON_USP: modelName = "models/w_usp.mdl"; break;
	case WEAPON_ELITE: modelName = "models/w_elite.mdl"; break;
	case WEAPON_FIVESEVEN: modelName = "models/w_fiveseven.mdl"; break;
	case WEAPON_P90: modelName = "models/w_p90.mdl"; break;
	case WEAPON_UMP45: modelName = "models/w_ump45.mdl"; break;
	case WEAPON_MAC10: modelName = "models/w_mac10.mdl"; break;
	case WEAPON_P228: modelName = "models/w_p228.mdl"; break;
	case WEAPON_SCOUT: modelName = "models/w_scout.mdl"; break;
	case WEAPON_KNIFE: modelName = "models/w_knife.mdl"; break;
	case WEAPON_FLASHBANG: modelName = "models/w_flashbang.mdl"; break;
	case WEAPON_HEGRENADE: modelName = "models/w_hegrenade.mdl"; break;
	case WEAPON_SMOKEGRENADE: modelName = "models/w_smokegrenade.mdl"; break;
	case WEAPON_XM1014: modelName = "models/w_xm1014.mdl"; break;
	case WEAPON_C4: modelName = "models/w_backpack.mdl"; break;
	case WEAPON_SHIELDGUN: modelName = "models/w_shield.mdl"; break;
	default:
		modelName = NULL;
		ALERT( at_console, "CBasePlayer::PackDeadPlayerItems(): Unhandled item- not creating weaponbox\n" );
		break;
	}
	return modelName;
}

void CBasePlayer::SetPlayerModel( BOOL HasC4 )
{
	char *infobuffer = g_engfuncs.pfnGetInfoKeyBuffer( edict() );
	char *model = "urban";

	if ( m_iTeam == CT )
	{
		switch ( m_iModelName )
		{
		case MODEL_URBAN: model = "urban"; break;
		case MODEL_GSG9: model = "gsg9"; break;
		case MODEL_SAS: model = "sas"; break;
		case MODEL_GIGN: model = "gign"; break;
		case MODEL_VIP: model = "vip"; break;
		case MODEL_SPETSNAZ:
			if ( UTIL_IsGame( "czero" ) )
			{
				model = "spetsnaz";
				break;
			}
			// Fall through to the custom skin check on other games.
		default:
			if ( IsBot() && TheBotProfiles->GetCustomSkinModelname( m_iModelName ) )
				model = (char *)TheBotProfiles->GetCustomSkinModelname( m_iModelName );
			else
				model = "urban";
			break;
		}
	}
	else if ( m_iTeam == TERRORIST )
	{
		switch ( m_iModelName )
		{
		case MODEL_TERROR: model = "terror"; break;
		case MODEL_LEET: model = "leet"; break;
		case MODEL_ARCTIC: model = "arctic"; break;
		case MODEL_GUERILLA: model = "guerilla"; break;
		case MODEL_MILITIA:
			if ( UTIL_IsGame( "czero" ) )
			{
				model = "militia";
				break;
			}
			// Fall through to the custom skin check on other games.
		default:
			if ( IsBot() && TheBotProfiles->GetCustomSkinModelname( m_iModelName ) )
				model = (char *)TheBotProfiles->GetCustomSkinModelname( m_iModelName );
			else
				model = "terror";
			break;
		}
	}

	if ( strcmp( g_engfuncs.pfnInfoKeyValue( infobuffer, "model" ), model ) )
		SET_CLIENT_KEY_VALUE( entindex(), infobuffer, "model", model );
}

CBasePlayer *CBasePlayer::GetNextRadioRecipient( CBasePlayer *pStartPlayer )
{
	for ( CBaseEntity *pEntity = UTIL_FindEntityByClassname( pStartPlayer, "player" );
		pEntity && !FNullEnt( pEntity->edict() );
		pEntity = UTIL_FindEntityByClassname( pEntity, "player" ) )
	{
		BOOL bSend = FALSE;
		CBasePlayer *pPlayer = GetClassPtr( (CBasePlayer *)pEntity->pev );
		if ( pEntity->IsPlayer() )
		{
			if ( pEntity->pev->flags != FL_DORMANT && pPlayer && pPlayer->m_iTeam == m_iTeam )
				bSend = TRUE;
		}
		else if ( pPlayer && (pPlayer->pev->iuser1 == OBS_CHASE_LOCKED || pPlayer->pev->iuser1 == OBS_CHASE_FREE
			|| pPlayer->pev->iuser1 == OBS_IN_EYE) && pPlayer->m_hObserverTarget )
		{
			CBasePlayer *pTarget = (CBasePlayer *)CBaseEntity::Instance( pPlayer->m_hObserverTarget->pev );
			if ( pTarget && pTarget->m_iTeam == m_iTeam )
				bSend = TRUE;
		}

		if ( bSend )
			return pPlayer;
	}
	return NULL;
}

void CBasePlayer::Radio( const char *msg_id, const char *msg_verbose, short pitch, bool showIcon )
{
	if ( !IsPlayer() )
		return;
	if ( pev->deadflag != DEAD_NO && !IsBot() )
		return;

	CBaseEntity *pEntity = UTIL_FindEntityByClassname( NULL, "player" );
	while ( pEntity && !FNullEnt( pEntity->edict() ) )
	{
		BOOL bSend = FALSE;
		CBasePlayer *pPlayer = GetClassPtr( (CBasePlayer *)pEntity->pev );
		if ( pEntity->IsPlayer() )
		{
			if ( pEntity->pev->flags != FL_DORMANT && pPlayer && pPlayer->m_iTeam == m_iTeam )
				bSend = TRUE;
		}
		else if ( pPlayer )
		{
			if ( pPlayer->pev->iuser1 == OBS_CHASE_LOCKED || pPlayer->pev->iuser1 == OBS_CHASE_FREE
				|| pPlayer->pev->iuser1 == OBS_IN_EYE )
			{
				if ( pPlayer->m_hObserverTarget )
				{
					CBasePlayer *pTarget = (CBasePlayer *)CBaseEntity::Instance( pPlayer->m_hObserverTarget->pev );
					if ( pTarget && pTarget->m_iTeam == m_iTeam )
						bSend = TRUE;
				}
			}
		}

		if ( bSend && !pPlayer->m_bIgnoreRadio )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgSendAudio, NULL, pEntity->pev );
				WRITE_BYTE( ENTINDEX( edict() ) );
				WRITE_STRING( msg_id );
				WRITE_SHORT( pitch );
			MESSAGE_END();

			if ( msg_verbose )
			{
				const char *placeName = NULL;
				Place playerPlace = TheNavAreaGrid.GetPlace( &pev->origin );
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
				if ( placeName )
					ClientPrint( pEntity->pev, HUD_PRINTRADIO, NumAsString( entindex() ), "#Game_radio_location", STRING( pev->netname ), placeName, msg_verbose );
				else
					ClientPrint( pEntity->pev, HUD_PRINTRADIO, NumAsString( entindex() ), "#Game_radio", STRING( pev->netname ), msg_verbose );
			}

			if ( showIcon )
			{
				MESSAGE_BEGIN( MSG_ONE, SVC_TEMPENTITY, NULL, pEntity->pev );
					WRITE_BYTE( TE_PLAYERATTACHMENT );
					WRITE_BYTE( ENTINDEX( edict() ) );
					WRITE_COORD( 35 );
					WRITE_SHORT( g_sModelIndexRadio );
					WRITE_SHORT( 15 );
				MESSAGE_END();
			}
		}

		pEntity = UTIL_FindEntityByClassname( pEntity, "player" );
	}
}

void CBasePlayer::SmartRadio( void )
{
}

void CBasePlayer::Pain( int m_LastHitGroup, bool HasArmour )
{
	int temp = RANDOM_LONG( 0, 2 );

	switch ( m_LastHitGroup )
	{
	case HITGROUP_HEAD:
		if ( m_iKevlar == 2 )
			EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/bhit_helmet-1.wav", 1, ATTN_NORM );
		else if ( temp == 0 )
			EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/headshot1.wav", 1, ATTN_NORM );
		else if ( temp == 1 )
			EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/headshot2.wav", 1, ATTN_NORM );
		else
			EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/headshot3.wav", 1, ATTN_NORM );
		break;
	case HITGROUP_LEFTLEG:
		if ( temp == 0 )
			EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/bhit_flesh-1.wav", 1, ATTN_NORM );
		else if ( temp == 1 )
			EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/bhit_flesh-2.wav", 1, ATTN_NORM );
		else
			EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/bhit_flesh-3.wav", 1, ATTN_NORM );
		break;
	case HITGROUP_RIGHTLEG:
		if ( temp == 0 )
			EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/bhit_flesh-1.wav", 1, ATTN_NORM );
		else if ( temp == 1 )
			EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/bhit_flesh-2.wav", 1, ATTN_NORM );
		else
			EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/bhit_flesh-3.wav", 1, ATTN_NORM );
		break;
	default:
		if ( !HasArmour )
		{
			if ( temp == 0 )
				EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/bhit_flesh-1.wav", 1, ATTN_NORM );
			else if ( temp == 1 )
				EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/bhit_flesh-2.wav", 1, ATTN_NORM );
			else
				EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/bhit_flesh-3.wav", 1, ATTN_NORM );
		}
		else
			EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/bhit_kevlar-1.wav", 1, ATTN_NORM );
		break;
	}
}

Vector VecVelocityForDamage(float flDamage)
{
	Vector vec(RANDOM_FLOAT(-100,100), RANDOM_FLOAT(-100,100), RANDOM_FLOAT(200,300));

	if (flDamage > -50)
		vec = vec * 0.7;
	else if (flDamage > -200)
		vec = vec * 2;
	else
		vec = vec * 10;

	return vec;
}

int TrainSpeed(int iSpeed, int iMax)
{
	float fSpeed, fMax;
	int iRet = 0;

	fMax = (float)iMax;
	fSpeed = iSpeed;

	fSpeed = fSpeed/fMax;

	if (iSpeed < 0)
		iRet = TRAIN_BACK;
	else if (iSpeed == 0)
		iRet = TRAIN_NEUTRAL;
	else if (fSpeed < 0.33)
		iRet = TRAIN_SLOW;
	else if (fSpeed < 0.66)
		iRet = TRAIN_MEDIUM;
	else
		iRet = TRAIN_FAST;

	return iRet;
}

void CBasePlayer::DeathSound( void )
{
	switch ( RANDOM_LONG( 1, 4 ) )
	{
	case 1:
		EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/die1.wav", 1, ATTN_NORM );
		break;
	case 2:
		EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/die2.wav", 1, ATTN_NORM );
		break;
	case 3:
		EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/die3.wav", 1, ATTN_NORM );
		break;
	case 4:
		EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/death6.wav", 1, ATTN_NORM );
		break;
	}
}

int CBasePlayer::TakeHealth( float flHealth, int bitsDamageType )
{
	return CBaseMonster::TakeHealth (flHealth, bitsDamageType);

}

// Placed here for Scout code order. The original defines this after AddPoints.
void CBasePlayer::AddPointsToTeam( int score, BOOL bAllowNegativeScore )
{
	int index = entindex();

	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBaseEntity *pPlayer = UTIL_PlayerByIndex( i );

		if ( pPlayer && i != index )
		{
			if ( g_pGameRules->PlayerRelationship( this, pPlayer ) == GR_TEAMMATE )
			{
				pPlayer->AddPoints( score, bAllowNegativeScore );
			}
		}
	}
}

Vector CBasePlayer::GetGunPosition( )
{
//	UTIL_MakeVectors(pev->v_angle);
//	m_HackedGunPos = pev->view_ofs;
	Vector origin;

	origin = pev->origin + pev->view_ofs;

	return origin;
}

bool CBasePlayer::IsHittingShield( const Vector &vecDirection, TraceResult *ptr )
{
	if ( m_pActiveItem && m_pActiveItem->m_iId == WEAPON_C4 )
		return false;

	if ( !HasShield() )
		return false;
	if ( ptr->iHitgroup == HITGROUP_SHIELD )
		return true;

	if ( !m_bShieldDrawn )
		return false;

	// The original computes this direction but accepts only shield hitgroups.
	Vector2D vec2LOS;
	UTIL_MakeVectors( pev->angles );
	vec2LOS = vecDirection.Make2D().Normalize();
	return false;
}

void CBasePlayer::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
	bool bShouldBleed = true;
	bool bShouldSpark = false;
	bool bHitShield = IsHittingShield( vecDir, ptr );

	CBasePlayer *pAttacker = (CBasePlayer *)CBaseEntity::Instance( pevAttacker );
	if ( m_iTeam == pAttacker->m_iTeam && !CVAR_GET_FLOAT( "mp_friendlyfire" ) )
		bShouldBleed = false;

	if ( pev->takedamage )
	{
		m_LastHitGroup = ptr->iHitgroup;

		if ( bHitShield )
		{
			flDamage = 0;
			bShouldBleed = false;
			if ( RANDOM_LONG( 0, 1 ) )
				EMIT_SOUND( ENT(pev), CHAN_VOICE, "weapons/ric_metal-1.wav", 1, ATTN_NORM );
			else
				EMIT_SOUND( ENT(pev), CHAN_VOICE, "weapons/ric_metal-2.wav", 1, ATTN_NORM );

			UTIL_Sparks( ptr->vecEndPos );

			pev->punchangle.x = flDamage * RANDOM_FLOAT( -0.15, 0.15 );
			pev->punchangle.z = flDamage * RANDOM_FLOAT( -0.15, 0.15 );

			if ( pev->punchangle.x < 4 )
				pev->punchangle.x = -4;
			if ( pev->punchangle.z < -5 )
				pev->punchangle.z = -5;
			else if ( pev->punchangle.z > 5 )
				pev->punchangle.z = 5;
		}
		else
		{
			switch ( ptr->iHitgroup )
			{
			case HITGROUP_GENERIC:
				break;

			case HITGROUP_HEAD:
				if ( m_iKevlar == 2 )
				{
					bShouldBleed = false;
					bShouldSpark = true;
				}

				flDamage *= 4;
				if ( bShouldBleed )
				{
					pev->punchangle.x = flDamage * -0.5;
					if ( pev->punchangle.x < -12 )
						pev->punchangle.x = -12;

					pev->punchangle.z = flDamage * RANDOM_FLOAT( -1, 1 );
					if ( pev->punchangle.z < -9 )
						pev->punchangle.z = -9;
					else if ( pev->punchangle.z > 9 )
						pev->punchangle.z = 9;
				}
				break;

			case HITGROUP_CHEST:
				if ( m_iKevlar )
					bShouldBleed = false;
				if ( bShouldBleed )
				{
					pev->punchangle.x = flDamage * -0.1;
					if ( pev->punchangle.x < -4 )
						pev->punchangle.x = -4;
				}
				break;

			case HITGROUP_STOMACH:
				if ( m_iKevlar )
					bShouldBleed = false;
				flDamage *= 1.25;
				if ( bShouldBleed )
				{
					pev->punchangle.x = flDamage * -0.1;
					if ( pev->punchangle.x < -4 )
						pev->punchangle.x = -4;
				}
				break;

			case HITGROUP_LEFTARM:
				if ( m_iKevlar )
					bShouldBleed = false;
				break;
			case HITGROUP_RIGHTARM:
				if ( m_iKevlar )
					bShouldBleed = false;
				break;

			case HITGROUP_LEFTLEG:
				flDamage *= 0.75;
				break;
			case HITGROUP_RIGHTLEG:
				flDamage *= 0.75;
				break;
			}
		}

		if ( bShouldBleed )
		{
			BloodSplat( ptr->vecEndPos, vecDir, ptr->iHitgroup, flDamage * 5 );
			SpawnBlood( ptr->vecEndPos, BloodColor(), flDamage );
			TraceBleed( flDamage, vecDir, ptr, bitsDamageType );
		}
		else if ( ptr->iHitgroup == HITGROUP_HEAD && bShouldSpark )
		{
			Vector dir = ptr->vecPlaneNormal;

			MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, ptr->vecEndPos );
				WRITE_BYTE( TE_STREAK_SPLASH );
				WRITE_COORD( ptr->vecEndPos.x );
				WRITE_COORD( ptr->vecEndPos.y );
				WRITE_COORD( ptr->vecEndPos.z );
				WRITE_COORD( dir.x );
				WRITE_COORD( dir.y );
				WRITE_COORD( dir.z );
				WRITE_BYTE( 5 );
				WRITE_SHORT( 22 );
				WRITE_SHORT( 25 );
				WRITE_SHORT( 65 );
			MESSAGE_END();
		}

		AddMultiDamage( pevAttacker, this, flDamage, bitsDamageType );
	}
}

const char *GetWeaponName( entvars_t *pevInflictor, entvars_t *pKiller )
{
	int killer_index = 0;
	const char *killer_weapon_name = "world";

	if ( pKiller->flags & FL_CLIENT )
	{
		killer_index = ENTINDEX( ENT(pKiller) );

		if ( pevInflictor )
		{
			if ( pevInflictor == pKiller )
			{
				CBasePlayer *pPlayer = dynamic_cast<CBasePlayer *>( CBaseEntity::Instance( pKiller ) );
				if ( pPlayer && pPlayer->m_pActiveItem )
					killer_weapon_name = pPlayer->m_pActiveItem->pszName();
			}
			else
				killer_weapon_name = STRING( pevInflictor->classname );
		}
	}
	else
		killer_weapon_name = STRING( pevInflictor->classname );

	if ( !strncmp( killer_weapon_name, "weapon_", 7 ) )
		killer_weapon_name += 7;
	else if ( !strncmp( killer_weapon_name, "monster_", 8 ) )
		killer_weapon_name += 8;
	else if ( !strncmp( killer_weapon_name, "func_", 5 ) )
		killer_weapon_name += 5;

	return killer_weapon_name;
}

void LogAttack( CBasePlayer *pAttacker, CBasePlayer *pVictim, int teamAttack, int healthHit, int armorHit,
	int newHealth, int newArmor, const char *killer_weapon_name )
{
	int detail = (int)logdetail.value;

	if ( !detail || !pAttacker || !pVictim )
		return;

	if ( (teamAttack && (detail & 2)) || (!teamAttack && (detail & 1)) )
	{
		UTIL_LogPrintf( "\"%s<%i><%s><%s>\" attacked \"%s<%i><%s><%s>\" with \"%s\" (damage \"%d\") (damage_armor \"%d\") (health \"%d\") (armor \"%d\")\n",
			STRING( pAttacker->pev->netname ), GETPLAYERUSERID( pAttacker->edict() ),
			GETPLAYERAUTHID( pAttacker->edict() ), GetTeam( pAttacker->m_iTeam ),
			STRING( pVictim->pev->netname ), GETPLAYERUSERID( pVictim->edict() ),
			GETPLAYERAUTHID( pVictim->edict() ), GetTeam( pVictim->m_iTeam ),
			killer_weapon_name, healthHit, armorHit, newHealth, newArmor );
	}
}

int CBasePlayer::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	int fTookDamage;
	float flRatio = ARMOR_RATIO;
	float flBonus = ARMOR_BONUS;
	float flHealthPrev = pev->health;
	// The original only assigns the gun ID when the attacker has an active item.
	int iGunType;
	float flShieldRatio = 0;
	int teamAttack = 0, armorHit = 0;
	CBasePlayer *pAttack = NULL;

	if ( bitsDamageType & (DMG_BLAST | DMG_GRENADE | DMG_FALL) )
		m_LastHitGroup = HITGROUP_GENERIC;

	if ( m_LastHitGroup == HITGROUP_SHIELD && ( bitsDamageType & DMG_BULLET ) )
		return 0;

	if ( HasShield() )
		flShieldRatio = 0.2f;
	if ( m_bIsVIP )
		flRatio *= 0.5;

	if ( bitsDamageType & (DMG_BLAST | DMG_GRENADE) )
	{
		if ( !IsAlive() )
			return 0;

		if ( bitsDamageType & DMG_GRENADE )
		{
			CGrenade *pGrenade;
			CBaseEntity *temp = GetClassPtr( (CBaseEntity *)pevInflictor );

			if ( !strcmp( STRING( temp->pev->classname ), "grenade" ) )
			{
				pGrenade = GetClassPtr( (CGrenade *)pevInflictor );

				if ( !CVAR_GET_FLOAT( "mp_friendlyfire" ) )
				{
					if ( pGrenade->m_iTeam == m_iTeam && pevAttacker != &edict()->v )
						return 0;
				}
				else
				{
					if ( pGrenade->m_iTeam == m_iTeam )
						teamAttack = 1;

					pAttack = dynamic_cast<CBasePlayer *>( CBaseEntity::Instance( pevAttacker ) );
				}
			}
		}

		if ( !FNullEnt( ENT( pevInflictor ) ) )
			m_vBlastVector = pev->origin - pevInflictor->origin;

		if ( pev->armorvalue && IsArmored( m_LastHitGroup ) )
		{
			float flNew = flDamage * flRatio;
			float flArmor = (flDamage - flNew) * flBonus;

			if ( flArmor > pev->armorvalue )
			{
				armorHit = (int)flArmor;
				flArmor = pev->armorvalue;
				flNew = flDamage - flArmor;
				pev->armorvalue = 0;
			}
			else
			{
				int oldValue = (int)pev->armorvalue;

				if ( flArmor < 0 )
					flArmor = 1;
				pev->armorvalue -= flArmor;
				armorHit = oldValue - (int)pev->armorvalue;
			}

			flDamage = flNew;
			if ( pev->armorvalue <= 0 )
				m_iKevlar = 0;

			Pain( m_LastHitGroup, true );
		}
		else
			Pain( m_LastHitGroup, false );

		m_lastDamageAmount = (int)flDamage;

		if ( (int)flDamage >= pev->health )
		{
			if ( bitsDamageType & DMG_BLAST )
				m_bKilledByBomb = true;
			else if ( bitsDamageType & DMG_GRENADE )
				m_bKilledByGrenade = true;
		}
		else
		{
			SetAnimation( PLAYER_FLINCH );
			Pain( m_LastHitGroup, false );
		}

		LogAttack( pAttack, this, teamAttack, (int)flDamage, armorHit, (int)pev->health - (int)flDamage,
			(int)pev->armorvalue, GetWeaponName( pevInflictor, pevAttacker ) );

		float fTookDamage = CBaseMonster::TakeDamage( pevInflictor, pevAttacker, (int)flDamage, bitsDamageType );

		if ( fTookDamage > 0 )
		{
			if ( TheBots )
				TheBots->OnEvent( EVENT_PLAYER_TOOK_DAMAGE, this, pAttack );

			CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
			if ( mp->IsCareer() )
			{
				for ( int i = 1; i <= gpGlobals->maxClients; ++i )
				{
					CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( i );
					if ( pPlayer && !pPlayer->IsBot() )
					{
						bool killedByHumanPlayer = pevAttacker == pPlayer->pev;
						if ( killedByHumanPlayer && m_iTeam != pPlayer->m_iTeam )
							TheCareerTasks->HandleEnemyInjury( GetWeaponName( pevInflictor, pevAttacker ), pPlayer->HasShield(), pPlayer );
					}
				}
			}
		}

		for ( int i = 0; i < CDMG_TIMEBASED; ++i )
		{
			if ( bitsDamageType & (DMG_PARALYZE << i) )
				m_rgbTimeBasedDamage[i] = 0;
		}

		MESSAGE_BEGIN( MSG_SPEC, SVC_DIRECTOR );
			WRITE_BYTE( 9 );
			WRITE_BYTE( DRC_CMD_EVENT );
			WRITE_SHORT( ENTINDEX( edict() ) );
			WRITE_SHORT( ENTINDEX( ENT( pevInflictor ) ) );
			WRITE_LONG( 5 );
		MESSAGE_END();

		MESSAGE_BEGIN( MSG_SPEC, gmsgHLTV );
			WRITE_BYTE( ENTINDEX( edict() ) );
			WRITE_BYTE( (pev->health > 0 ? (int)pev->health : 0) | 0x80 );
		MESSAGE_END();

		for ( int i = 1; i <= gpGlobals->maxClients; ++i )
		{
			CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( i );
			if ( pPlayer && pPlayer->m_hObserverTarget == this )
			{
				MESSAGE_BEGIN( MSG_ONE, gmsgSpecHealth, NULL, pPlayer->edict() );
					WRITE_BYTE( pev->health > 0 ? (int)pev->health : 0 );
				MESSAGE_END();
			}
		}

		return fTookDamage;
	}

	CBaseEntity *pAttacker = CBaseEntity::Instance( pevAttacker );
	if ( !g_pGameRules->FPlayerCanTakeDamage( this, pAttacker ) )
	{
		if ( strcmp( "grenade", STRING(pevInflictor->classname) ) )
			return 0;
	}

	if ( (bitsDamageType & DMG_BLAST) && g_pGameRules->IsMultiplayer() )
		flBonus *= 2;

	if ( !IsAlive() )
		return 0;

	CBaseEntity *attacker = GetClassPtr( (CBaseEntity *)pevAttacker );
	if ( attacker && attacker->IsPlayer() )
	{
		CBasePlayer *player = GetClassPtr( (CBasePlayer *)pevAttacker );
		pAttack = player;

		if ( player != this && player->m_iTeam == m_iTeam )
		{
			if ( !(m_flDisplayHistory & 0x200) )
			{
				m_flDisplayHistory |= 0x200;
				player->HintMessage( "#Hint_try_not_to_injure_teammates", FALSE, FALSE );
			}

			teamAttack = 1;

			if ( player->m_flLastAttackedTeammate + 0.6 < gpGlobals->time )
			{
				player->m_flLastAttackedTeammate = gpGlobals->time;

				CBaseEntity *pBasePlayer = UTIL_FindEntityByClassname( NULL, "player" );
				CBasePlayer *basePlayer;
				while ( pBasePlayer && !FNullEnt( pBasePlayer->edict() ) )
				{
					basePlayer = GetClassPtr( (CBasePlayer *)pBasePlayer->pev );
					if ( basePlayer->m_iTeam == m_iTeam )
						ClientPrint( basePlayer->pev, HUD_PRINTTALK, "#Game_teammate_attack", STRING(player->pev->netname) );

					pBasePlayer = UTIL_FindEntityByClassname( pBasePlayer, "player" );
				}
			}
		}

		if ( player->m_iTeam == m_iTeam )
			flDamage *= 0.35;

		if ( player->m_pActiveItem )
		{
			iGunType = player->m_pActiveItem->m_iId;
			flRatio += flShieldRatio;

			switch ( iGunType )
			{
			case WEAPON_AUG: flRatio *= 1.4; break;
			case WEAPON_M4A1: flRatio *= 1.4; break;
			case WEAPON_AWP: flRatio *= 1.95; break;
			case WEAPON_SG552: flRatio *= 1.4; break;
			case WEAPON_G3SG1: flRatio *= 1.65; break;
			case WEAPON_SG550: flRatio *= 1.45; break;
			case WEAPON_M249: flRatio *= 1.5; break;
			case WEAPON_DEAGLE: flRatio *= 1.5; break;
			case WEAPON_ELITE: flRatio *= 1.05; break;
			case WEAPON_GLOCK18: flRatio *= 1.05; break;
			case WEAPON_P90: flRatio *= 1.5; break;
			case WEAPON_UMP45: break;
			case WEAPON_FIVESEVEN: flRatio *= 1.5; break;
			case WEAPON_MAC10: flRatio *= 0.95; break;
			case WEAPON_AK47: flRatio *= 1.55; break;
			case WEAPON_KNIFE: flRatio *= 1.7; break;
			case WEAPON_P228: flRatio *= 1.25; break;
			case WEAPON_SCOUT: flRatio *= 1.7; break;
			case WEAPON_FAMAS: flRatio *= 1.4; break;
			case WEAPON_GALIL: flRatio *= 1.55; break;
			}
		}

		if ( ShouldDoLargeFlinch( m_LastHitGroup, iGunType ) )
		{
			if ( pev->velocity.Length() < 300 )
			{
				Vector attack_velocity;

				attack_velocity = pev->origin - player->pev->origin;
				attack_velocity = attack_velocity.Normalize();
				attack_velocity = attack_velocity * 170;
				m_flVelocityModifier = 0.65;
				pev->velocity = pev->velocity + attack_velocity;
			}

			SetAnimation( PLAYER_LARGE_FLINCH );
		}
		else
		{
			m_flVelocityModifier = 0.5;
			if ( ( m_LastHitGroup == HITGROUP_HEAD && flDamage > 60 ) || ( m_LastHitGroup != HITGROUP_HEAD && flDamage > 20 ) )
				m_bHighDamage = true;
			else
				m_bHighDamage = false;
			SetAnimation( PLAYER_FLINCH );
		}
	}

	m_lastDamageAmount = (int)flDamage;

	if ( pev->armorvalue && !(bitsDamageType & (DMG_FALL | DMG_DROWN)) && IsArmored( m_LastHitGroup ) )
	{
		float flNew = flDamage * flRatio;
		float flArmor = (flDamage - flNew) * flBonus;

		if ( flArmor > pev->armorvalue )
		{
			armorHit = (int)flArmor;
			flArmor = pev->armorvalue * (1 / flBonus);
			flNew = flDamage - flArmor;
			pev->armorvalue = 0;
		}
		else
		{
			int oldValue = (int)pev->armorvalue;

			if ( flArmor < 0 )
				flArmor = 1;
			pev->armorvalue -= flArmor;
			armorHit = oldValue - (int)pev->armorvalue;
		}

		flDamage = flNew;
		if ( pev->armorvalue <= 0 )
			m_iKevlar = 0;

		Pain( m_LastHitGroup, true );
	}
	else
		Pain( m_LastHitGroup, false );

	LogAttack( pAttack, this, teamAttack, (int)flDamage, armorHit, (int)pev->health - (int)flDamage,
		(int)pev->armorvalue, GetWeaponName( pevInflictor, pevAttacker ) );

	fTookDamage = CBaseMonster::TakeDamage( pevInflictor, pevAttacker, (int)flDamage, bitsDamageType );

	if ( fTookDamage > 0 )
	{
		if ( TheBots )
			TheBots->OnEvent( EVENT_PLAYER_TOOK_DAMAGE, this, pAttack );

		CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
		if ( mp->IsCareer() )
		{
			for ( int i = 1; i <= gpGlobals->maxClients; ++i )
			{
				CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( i );
				if ( pPlayer && !pPlayer->IsBot() )
				{
					bool killedByHumanPlayer = pevAttacker == pPlayer->pev;
					if ( killedByHumanPlayer && m_iTeam != pPlayer->m_iTeam )
						TheCareerTasks->HandleEnemyInjury( GetWeaponName( pevInflictor, pevAttacker ), pPlayer->HasShield(), pPlayer );
				}
			}
		}
	}

	int i;
	for ( i = 0; i < CDMG_TIMEBASED; ++i )
	{
		if ( bitsDamageType & (DMG_PARALYZE << i) )
			m_rgbTimeBasedDamage[i] = 0;
	}

	MESSAGE_BEGIN( MSG_SPEC, SVC_DIRECTOR );
		WRITE_BYTE( 9 );
		WRITE_BYTE( DRC_CMD_EVENT );
		WRITE_SHORT( ENTINDEX( edict() ) );
		WRITE_SHORT( ENTINDEX( ENT( pevInflictor ) ) );
		WRITE_LONG( 5 );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_SPEC, gmsgHLTV );
		WRITE_BYTE( ENTINDEX( edict() ) );
		WRITE_BYTE( (pev->health > 0 ? (int)pev->health : 0) | 0x80 );
	MESSAGE_END();

	for ( i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( i );
		if ( pPlayer && pPlayer->m_hObserverTarget == this )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgSpecHealth, NULL, pPlayer->edict() );
				WRITE_BYTE( pev->health > 0 ? (int)pev->health : 0 );
			MESSAGE_END();
		}
	}

	m_bitsDamageType |= bitsDamageType;
	m_bitsHUDDamage = -1;
	return fTookDamage;
}

static void packPlayerItem( CBasePlayer *pPlayer, CBasePlayerItem *pItem, bool packAmmo )
{
	const char *modelName = NULL;

	if ( pItem )
		modelName = GetCSModelName( pItem->m_iId );

	if ( !modelName )
		return;

	CWeaponBox *pWeaponBox = (CWeaponBox *)CBaseEntity::Create( "weaponbox", pPlayer->pev->origin,
		pPlayer->pev->angles, pPlayer->edict() );
	pWeaponBox->pev->angles.x = 0;
	pWeaponBox->pev->angles.z = 0;
	pWeaponBox->pev->velocity = pPlayer->pev->velocity * 0.75;

	pWeaponBox->SetThink( &CWeaponBox::Kill );
	pWeaponBox->pev->nextthink = gpGlobals->time + 300;

	pWeaponBox->PackWeapon( pItem );
	if ( packAmmo )
		pWeaponBox->PackAmmo( MAKE_STRING( pItem->pszAmmo1() ), pPlayer->m_rgAmmo[pItem->PrimaryAmmoIndex()] );

	SET_MODEL( pWeaponBox->edict(), modelName );
}

void CBasePlayer::PackDeadPlayerItems( void )
{
	bool bPackGun = g_pGameRules->DeadPlayerWeapons( this ) != GR_PLR_DROP_GUN_NO;
	bool bPackAmmo = g_pGameRules->DeadPlayerAmmo( this ) != GR_PLR_DROP_AMMO_NO;
	int n;

	if ( bPackGun )
	{
		int nBestWeight = 0;
		CBasePlayerItem *pBestItem = NULL;
		bool bShieldDropped = false;

		if ( HasShield() )
		{
			DropShield( true );
			bShieldDropped = true;
		}

		for ( n = 0; n < MAX_ITEM_TYPES; ++n )
		{
			CBasePlayerItem *pPlayerItem = m_rgpPlayerItems[n];
			while ( pPlayerItem )
			{
				if ( pPlayerItem->iItemSlot() <= PISTOL_SLOT && !bShieldDropped )
				{
					ItemInfo info;
					if ( pPlayerItem->GetItemInfo( &info ) && info.iWeight > nBestWeight )
					{
						nBestWeight = info.iWeight;
						pBestItem = pPlayerItem;
					}
				}
				else if ( pPlayerItem->iItemSlot() == GRENADE_SLOT && UTIL_IsGame( "czero" ) )
					packPlayerItem( this, pPlayerItem, true );

				pPlayerItem = pPlayerItem->m_pNext;
			}
		}

		packPlayerItem( this, pBestItem, bPackAmmo );
	}

	RemoveAllItems( TRUE );
}

void CBasePlayer::GiveDefaultItems( void )
{
	RemoveAllItems( FALSE );
	m_bHasPrimary = false;

	if ( m_iTeam == CT )
	{
		GiveNamedItem( "weapon_knife" );
		GiveNamedItem( "weapon_usp" );
		if ( !m_bIsVIP )
			GiveAmmo( 24, "45acp", 100 );
		else
			GiveAmmo( 12, "45acp", 100 );
	}
	else if ( m_iTeam == TERRORIST )
	{
		GiveNamedItem( "weapon_knife" );
		GiveNamedItem( "weapon_glock18" );
		GiveAmmo( 40, "9mm", 120 );
	}
}

void CBasePlayer::RemoveAllItems( BOOL removeSuit )
{
	BOOL bKillProgBar = FALSE;
	if ( m_bHasDefuser )
	{
		m_bHasDefuser = false;
		pev->body = 0;

		MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pev );
			WRITE_BYTE( 0 );
			WRITE_STRING( "defuser" );
		MESSAGE_END();
		SendItemStatus( this );
		bKillProgBar = TRUE;
	}

	if ( m_bHasC4 )
	{
		m_bHasC4 = false;
		pev->body = 0;

		MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pev );
			WRITE_BYTE( 0 );
			WRITE_STRING( "c4" );
		MESSAGE_END();
		bKillProgBar = TRUE;
	}

	if ( HasShield() )
		RemoveShield();

	if ( bKillProgBar )
		SetProgressBarTime( 0 );

	if ( m_pActiveItem )
	{
		ResetAutoaim();
		m_pActiveItem->Holster();
	}
	m_pLastItem = NULL;

	int i;
	CBasePlayerItem *pPendingItem;

	for ( i = 0; i < MAX_ITEM_TYPES; ++i )
	{
		m_pActiveItem = m_rgpPlayerItems[i];
		while ( m_pActiveItem )
		{
			pPendingItem = m_pActiveItem->m_pNext;
			m_pActiveItem->Drop();
			m_pActiveItem = pPendingItem;
		}
		m_rgpPlayerItems[i] = NULL;
	}
	m_pActiveItem = NULL;
	m_bHasPrimary = false;
	pev->viewmodel = 0;
	pev->weaponmodel = 0;

	if ( removeSuit )
		pev->weapons = 0;
	else
		pev->weapons &= (1 << WEAPON_SUIT);

	for ( i = 0; i < MAX_AMMO_SLOTS; ++i )
		m_rgAmmo[i] = 0;
	UpdateClientData();

	MESSAGE_BEGIN( MSG_ONE, gmsgCurWeapon, NULL, pev );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 0 );
	MESSAGE_END();
}

void CBasePlayer::SetBombIcon( BOOL bFlash )
{
	if ( m_bHasC4 )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pev );
			WRITE_BYTE( bFlash ? 2 : 1 );
			WRITE_STRING( "c4" );
			WRITE_BYTE( 0 );
			WRITE_BYTE( 160 );
			WRITE_BYTE( 0 );
		MESSAGE_END();
	}
	else
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pev );
			WRITE_BYTE( 0 );
			WRITE_STRING( "c4" );
		MESSAGE_END();
	}
	SetScoreboardAttributes( NULL );
}

void CBasePlayer::SetProgressBarTime( int time )
{
	if ( time )
	{
		m_progressStart = gpGlobals->time;
		m_progressEnd = gpGlobals->time + time;
	}
	else
	{
		m_progressStart = 0;
		m_progressEnd = 0;
	}

	MESSAGE_BEGIN( MSG_ONE, gmsgBarTime, NULL, pev );
		WRITE_SHORT( time );
	MESSAGE_END();

	CBaseEntity *pPlayer = UTIL_FindEntityByClassname( NULL, "player" );
	int myIndex = entindex();

	while ( pPlayer && !FNullEnt( pPlayer->edict() ) )
	{
		CBasePlayer *player = GetClassPtr( (CBasePlayer *)pPlayer->pev );

		if ( player->pev->iuser1 == OBS_IN_EYE && player->pev->iuser2 == myIndex )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgBarTime, NULL, player->pev );
				WRITE_SHORT( time );
			MESSAGE_END();
		}

		pPlayer = UTIL_FindEntityByClassname( pPlayer, "player" );
	}
}

void CBasePlayer::SetProgressBarTime2( int time, float timeElapsed )
{
	if ( time )
	{
		m_progressStart = gpGlobals->time - timeElapsed;
		m_progressEnd = gpGlobals->time + time - timeElapsed;
	}
	else
	{
		m_progressStart = 0;
		m_progressEnd = 0;
		timeElapsed = 0;
	}

	short iTimeElapsed = timeElapsed * 100 / ( m_progressEnd - m_progressStart );

	MESSAGE_BEGIN( MSG_ONE, gmsgBarTime2, NULL, pev );
		WRITE_SHORT( time );
		WRITE_SHORT( iTimeElapsed );
	MESSAGE_END();

	CBaseEntity *pPlayer = UTIL_FindEntityByClassname( NULL, "player" );
	int myIndex = entindex();

	while ( pPlayer && !FNullEnt( pPlayer->edict() ) )
	{
		CBasePlayer *player = GetClassPtr( (CBasePlayer *)pPlayer->pev );

		if ( player->pev->iuser1 == OBS_IN_EYE && player->pev->iuser2 == myIndex )
		{
	MESSAGE_BEGIN( MSG_ONE, gmsgBarTime2, NULL, player->pev );
				WRITE_SHORT( time );
				WRITE_SHORT( iTimeElapsed );
			MESSAGE_END();
		}

		pPlayer = UTIL_FindEntityByClassname( pPlayer, "player" );
	}
}

inline void BuyZoneIcon_Set( CBasePlayer *player )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, player->pev );
		WRITE_BYTE( 1 );
		WRITE_STRING( "buyzone" );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 160 );
		WRITE_BYTE( 0 );
	MESSAGE_END();
}

inline void BuyZoneIcon_Clear( CBasePlayer *player )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, player->pev );
		WRITE_BYTE( 0 );
		WRITE_STRING( "buyzone" );
	MESSAGE_END();

	switch ( player->m_iMenu )
	{
	case Menu_ClientBuy:
		MESSAGE_BEGIN( MSG_ONE, gmsgBuyClose, NULL, player->pev );
		MESSAGE_END();
		break;
	case Menu_Buy:
	case Menu_BuyPistol:
	case Menu_BuyRifle:
	case Menu_BuyMachineGun:
	case Menu_BuyShotgun:
	case Menu_BuySubMachineGun:
	case Menu_BuyItem:
		CLIENT_COMMAND( player->edict(), "slot10\n" );
		break;
	}
}

inline void BombTargetFlash_Set( CBasePlayer *player )
{
	if ( player->m_bHasC4 && !(player->m_flDisplayHistory & 0x10000) )
	{
		player->m_flDisplayHistory |= 0x10000;
		player->HintMessage( "#Hint_you_are_in_targetzone", FALSE, FALSE );
	}
	player->SetBombIcon( TRUE );
}

inline void BombTargetFlash_Clear( CBasePlayer *player )
{
	player->SetBombIcon( FALSE );
}

inline void RescueZoneIcon_Set( CBasePlayer *player )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, player->pev );
		WRITE_BYTE( 1 );
		WRITE_STRING( "rescue" );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 160 );
		WRITE_BYTE( 0 );
	MESSAGE_END();

	if ( player->m_iTeam == CT && !(player->m_flDisplayHistory & 0x20000) )
	{
		player->m_flDisplayHistory |= 0x20000;
		player->HintMessage( "#Hint_hostage_rescue_zone", FALSE, FALSE );
	}
}

inline void RescueZoneIcon_Clear( CBasePlayer *player )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, player->pev );
		WRITE_BYTE( 0 );
		WRITE_STRING( "rescue" );
	MESSAGE_END();

	switch ( player->m_iMenu )
	{
	case Menu_ClientBuy:
		MESSAGE_BEGIN( MSG_ONE, gmsgBuyClose, NULL, player->pev );
		MESSAGE_END();
		break;
	case Menu_Buy:
	case Menu_BuyPistol:
	case Menu_BuyRifle:
	case Menu_BuyMachineGun:
	case Menu_BuyShotgun:
	case Menu_BuySubMachineGun:
	case Menu_BuyItem:
		CLIENT_COMMAND( player->edict(), "slot10\n" );
		break;
	}
}

inline void EscapeZoneIcon_Set( CBasePlayer *player )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, player->pev );
		WRITE_BYTE( 1 );
		WRITE_STRING( "escape" );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 160 );
		WRITE_BYTE( 0 );
	MESSAGE_END();

	if ( player->m_iTeam == CT && !(player->m_flDisplayHistory & 0x40000) )
	{
		player->m_flDisplayHistory |= 0x40000;
		player->HintMessage( "#Hint_terrorist_escape_zone", FALSE, FALSE );
	}
}

inline void EscapeZoneIcon_Clear( CBasePlayer *player )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, player->pev );
		WRITE_BYTE( 0 );
		WRITE_STRING( "escape" );
	MESSAGE_END();

	switch ( player->m_iMenu )
	{
	case Menu_ClientBuy:
		MESSAGE_BEGIN( MSG_ONE, gmsgBuyClose, NULL, player->pev );
		MESSAGE_END();
		break;
	case Menu_Buy:
	case Menu_BuyPistol:
	case Menu_BuyRifle:
	case Menu_BuyMachineGun:
	case Menu_BuyShotgun:
	case Menu_BuySubMachineGun:
	case Menu_BuyItem:
		CLIENT_COMMAND( player->edict(), "slot10\n" );
		break;
	}
}

inline void VIP_SafetyZoneIcon_Set( CBasePlayer *player )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, player->pev );
		WRITE_BYTE( 1 );
		WRITE_STRING( "vipsafety" );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 160 );
		WRITE_BYTE( 0 );
	MESSAGE_END();

	if ( player->m_iTeam == CT && !(player->m_flDisplayHistory & 0x80000) )
	{
		player->m_flDisplayHistory |= 0x80000;
		player->HintMessage( "#Hint_ct_vip_zone", TRUE, FALSE );
	}
	else if ( player->m_iTeam == TERRORIST && !(player->m_flDisplayHistory & 0x80000) )
	{
		player->m_flDisplayHistory |= 0x80000;
		player->HintMessage( "#Hint_terrorist_vip_zone", TRUE, FALSE );
	}
}

inline void VIP_SafetyZoneIcon_Clear( CBasePlayer *player )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, player->pev );
		WRITE_BYTE( 0 );
		WRITE_STRING( "vipsafety" );
	MESSAGE_END();

	switch ( player->m_iMenu )
	{
	case Menu_ClientBuy:
		MESSAGE_BEGIN( MSG_ONE, gmsgBuyClose, NULL, player->pev );
		MESSAGE_END();
		break;
	case Menu_Buy:
	case Menu_BuyPistol:
	case Menu_BuyRifle:
	case Menu_BuyMachineGun:
	case Menu_BuyShotgun:
	case Menu_BuySubMachineGun:
	case Menu_BuyItem:
		CLIENT_COMMAND( player->edict(), "slot10\n" );
		break;
	}
}

void CBasePlayer::SendFOV( int fov )
{
	m_iFOV = m_iClientFOV = pev->fov = fov;
	MESSAGE_BEGIN( MSG_ONE, gmsgSetFOV, NULL, pev );
		WRITE_BYTE( fov );
	MESSAGE_END();
}

entvars_t *g_pevLastInflictor;

void CBasePlayer::Killed( entvars_t *pevAttacker, int iGib )
{
	CSound *pSound;
	m_canSwitchObserverModes = false;
	if ( m_LastHitGroup == HITGROUP_HEAD )
		m_bHeadshotKilled = true;

	TheBots->OnEvent( EVENT_PLAYER_DIED, this, CBaseEntity::Instance( pevAttacker ) );

	// Inferred inactive block between the bot notification and career checks.
	// Both servers record these helpers. The supplied SDK disables this mode.
	if ( IsZombieGame() && TheCSBots() && TheCSBots()->IsBombPlanted() )
	{
		IntenseFunctor apply;
		ForEachPlayer( apply );
	}

	if ( ((CHalfLifeMultiplay *)g_pGameRules)->IsCareer() )
	{
		if ( !IsBot() )
			TheCareerTasks->HandleEvent( EVENT_DIE, NULL, this );

		TheCareerTasks->HandleDeath( m_iTeam, this );
		if ( !m_bKilledByBomb )
		{
			CBaseEntity *pAttackerEntity = CBaseEntity::Instance( pevAttacker );
			CBasePlayer *pAttacker = pAttackerEntity->IsPlayer() ? (CBasePlayer *)pAttackerEntity : NULL;
			bool killerHasShield = pAttacker && pAttacker->HasShield();

			bool wasBlind = false;
			if ( IsBot() )
			{
				CCSBot *pBot = (CCSBot *)this;
				wasBlind = pBot->IsBlind();
			}

			for ( int i = 1; i <= gpGlobals->maxClients; ++i )
			{
				CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( i );
				if ( pPlayer && !pPlayer->IsBot() )
				{
					bool killedByHumanPlayer = pevAttacker == pPlayer->pev;
					if ( killedByHumanPlayer && m_iTeam != pPlayer->m_iTeam )
						TheCareerTasks->HandleEnemyKill( wasBlind, GetWeaponName( g_pevLastInflictor, pevAttacker ),
							m_bHeadshotKilled, killerHasShield, this, pPlayer );
				}
			}
		}
	}

	if ( !m_bKilledByBomb )
		g_pGameRules->PlayerKilled( this, pevAttacker, g_pevLastInflictor );

	MESSAGE_BEGIN( MSG_ONE, gmsgNVGToggle, NULL, pev );
		WRITE_BYTE( 0 );
	MESSAGE_END();
	m_bNightVisionOn = false;

	for ( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBasePlayer *pObserver = (CBasePlayer *)UTIL_PlayerByIndex( i );
		if ( pObserver && pObserver->IsObservingPlayer( this ) )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgNVGToggle, NULL, pObserver->pev );
				WRITE_BYTE( 0 );
			MESSAGE_END();
			pObserver->m_bNightVisionOn = false;
		}
	}

	if ( m_pTank )
	{
		m_pTank->Use( this, this, USE_OFF, 0 );
		m_pTank = NULL;
	}

	pSound = CSoundEnt::SoundPointerForIndex( CSoundEnt::ClientSoundIndex( edict() ) );
	if ( pSound )
		pSound->Reset();

	SetAnimation( PLAYER_DIE );

	if ( m_pActiveItem && m_pActiveItem->m_pPlayer )
	{
		if ( m_pActiveItem->m_iId == WEAPON_HEGRENADE )
		{
			if ( (pev->button & IN_ATTACK) && m_rgAmmo[((CBasePlayerWeapon *)m_pActiveItem)->m_iPrimaryAmmoType] )
			{
				CHEGrenade *pHEGrenade = (CHEGrenade *)m_pActiveItem;
				CGrenade::ShootTimed2( pev, pev->origin + pev->view_ofs, pev->angles, 1.5, m_iTeam, pHEGrenade->m_usCreateExplosion );
			}
		}
		else if ( m_pActiveItem->m_iId == WEAPON_FLASHBANG )
		{
			if ( (pev->button & IN_ATTACK) && m_rgAmmo[((CBasePlayerWeapon *)m_pActiveItem)->m_iPrimaryAmmoType] )
				CGrenade::ShootTimed( pev, pev->origin + pev->view_ofs, pev->angles, 1.5 );
		}
		else if ( m_pActiveItem->m_iId == WEAPON_SMOKEGRENADE )
		{
			if ( (pev->button & IN_ATTACK) && m_rgAmmo[((CBasePlayerWeapon *)m_pActiveItem)->m_iPrimaryAmmoType] )
			{
				CSmokeGrenade *pSmoke = (CSmokeGrenade *)m_pActiveItem;
				CGrenade::ShootSmokeGrenade( pev, pev->origin + pev->view_ofs, pev->angles, 1.5, pSmoke->m_usCreateSmoke );
			}
		}
	}

	pev->modelindex = m_modelIndexPlayer;
	pev->deadflag = DEAD_DYING;
	pev->movetype = MOVETYPE_TOSS;
	pev->takedamage = DAMAGE_NO;
	pev->gamestate = 1;
	m_bShieldDrawn = false;
	pev->flags &= ~FL_ONGROUND;

	if ( fadetoblack.value )
		UTIL_ScreenFade( this, Vector( 0, 0, 0 ), 3, 3, 255, FFADE_OUT | FFADE_STAYOUT );
	else
	{
		pev->iuser1 = OBS_CHASE_FREE;
		pev->iuser2 = ENTINDEX( edict() );
		pev->iuser3 = ENTINDEX( ENT( pevAttacker ) );
		m_hObserverTarget = UTIL_PlayerByIndex( pev->iuser3 );

		MESSAGE_BEGIN( MSG_ONE, gmsgADStop, NULL, pev );
		MESSAGE_END();
	}

	SetScoreboardAttributes( NULL );

	if ( m_iThrowDirection )
	{
		switch ( m_iThrowDirection )
		{
		case 1:
			UTIL_MakeVectors( pev->angles );
			pev->velocity = gpGlobals->v_forward * RANDOM_FLOAT( 100, 200 );
			pev->velocity.z = RANDOM_FLOAT( 50, 100 );
			break;
		case 2:
			UTIL_MakeVectors( pev->angles );
			pev->velocity = gpGlobals->v_forward * RANDOM_FLOAT( -100, -200 );
			pev->velocity.z = RANDOM_FLOAT( 50, 100 );
			break;
		case 3:
			if ( !strcmp( STRING( pevAttacker->classname ), "player" ) )
			{
				UTIL_MakeVectors( pevAttacker->angles );
				pev->velocity = gpGlobals->v_forward * RANDOM_FLOAT( 200, 300 );
				pev->velocity.z = RANDOM_FLOAT( 200, 300 );
			}
			break;
		case 4:
			pev->velocity = m_vBlastVector / m_vBlastVector.Length() * (2300 - m_vBlastVector.Length()) / 4;
			pev->velocity.z = (2300 - m_vBlastVector.Length()) / 2.75;
			break;
		case 5:
			pev->velocity = m_vBlastVector / m_vBlastVector.Length() * (500 - m_vBlastVector.Length());
			pev->velocity.z = (350 - m_vBlastVector.Length()) * 1.5;
			break;
		case 6:
			if ( !strcmp( STRING( pevAttacker->classname ), "player" ) )
			{
				UTIL_MakeVectors( pevAttacker->angles );
				pev->velocity = gpGlobals->v_forward * RANDOM_FLOAT( 200, 300 );
			}
			break;
		}

		pev->angles.y = UTIL_VecToAngles( -pev->velocity ).y;
		pev->v_angle.y = pev->angles.y;
		m_iThrowDirection = 0;
	}

	m_iClientHealth = 0;
	MESSAGE_BEGIN( MSG_ONE, gmsgHealth, NULL, pev );
		WRITE_BYTE( m_iClientHealth );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_ONE, gmsgCurWeapon, NULL, pev );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 0xFF );
		WRITE_BYTE( 0xFF );
	MESSAGE_END();
	SendFOV( 0 );

	((CHalfLifeMultiplay *)g_pGameRules)->CheckWinConditions();
	m_bNotKilled = false;
	if ( m_bHasC4 )
	{
		DropPlayerItem( "weapon_c4" );
		SetProgressBarTime( 0 );
	}
	else if ( m_bHasDefuser )
	{
		m_bHasDefuser = false;
		pev->body = 0;
		GiveNamedItem( "item_thighpack" );
		MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pev );
			WRITE_BYTE( 0 );
			WRITE_STRING( "defuser" );
		MESSAGE_END();
		SendItemStatus( this );
	}

	if ( m_bIsDefusing )
		SetProgressBarTime( 0 );
	m_bIsDefusing = false;
	BuyZoneIcon_Clear( this );

	SetThink( &CBasePlayer::PlayerDeathThink );
	pev->nextthink = gpGlobals->time + 0.1;
	pev->solid = SOLID_NOT;

	if ( m_bPunishedForTK )
	{
		m_bPunishedForTK = false;
		HintMessage( "#Hint_cannot_play_because_tk", TRUE, TRUE );
	}

	if ( (pev->health < -9000 && iGib != GIB_NEVER) || iGib == GIB_ALWAYS )
	{
		pev->solid = SOLID_NOT;
		GibMonster();
		pev->effects |= EF_NODRAW;
		((CHalfLifeMultiplay *)g_pGameRules)->CheckWinConditions();
		return;
	}

	DeathSound();
	pev->angles.x = 0;
	pev->angles.z = 0;

	if ( !(m_flDisplayHistory & 0x400000) )
	{
		HintMessage( "#Spec_Duck", TRUE, TRUE );
		m_flDisplayHistory |= 0x400000;
	}
}

BOOL CBasePlayer::IsBombGuy( void )
{
	if ( !g_pGameRules->IsMultiplayer() )
		return FALSE;
	return m_bHasC4;
}

void CBasePlayer::SetAnimation( PLAYER_ANIM playerAnim )
{
	int animDesired;
	float speed;
	char szAnim[64];
	int hopSeq, leapSeq;

	if ( !pev->modelindex )
		return;

	if ( ( playerAnim == PLAYER_FLINCH || playerAnim == PLAYER_LARGE_FLINCH ) && HasShield() )
		return;

	if ( playerAnim != PLAYER_FLINCH && playerAnim != PLAYER_LARGE_FLINCH && m_flFlinchTime >= gpGlobals->time )
	{
		if ( pev->health > 0 )
			return;
	}

	speed = pev->velocity.Length2D();

	if ( pev->flags & FL_FROZEN )
	{
		speed = 0;
		playerAnim = PLAYER_IDLE;
	}

	hopSeq = LookupActivity( ACT_HOP );
	leapSeq = LookupActivity( ACT_LEAP );

	switch ( playerAnim )
	{
	case PLAYER_JUMP:
		switch ( m_Activity )
		{
		case ACT_HOVER:
		case ACT_SWIM:
		case ACT_DIESIMPLE:
			m_IdealActivity = m_Activity;
			break;
		default:
			m_IdealActivity = ACT_HOP;
			TheBots->OnEvent( EVENT_PLAYER_JUMPED, this );
			break;
		}
		break;

	case PLAYER_SUPERJUMP:
		switch ( m_Activity )
		{
		case ACT_HOVER:
		case ACT_SWIM:
		case ACT_DIESIMPLE:
			m_IdealActivity = m_Activity;
			break;
		default:
			m_IdealActivity = ACT_LEAP;
			break;
		}
		break;

	case PLAYER_DIE:
		m_IdealActivity = ACT_DIESIMPLE;
		DeathSound();
		break;

	case PLAYER_ATTACK1:
		switch ( m_Activity )
		{
		case ACT_HOVER:
		case ACT_SWIM:
		case ACT_DIESIMPLE:
			m_IdealActivity = m_Activity;
			break;
		default:
			m_IdealActivity = ACT_RANGE_ATTACK1;
			TheBots->OnEvent( EVENT_WEAPON_FIRED, this );
			break;
		}
		break;

	case PLAYER_ATTACK2:
		switch ( m_Activity )
		{
		case ACT_HOVER:
		case ACT_SWIM:
		case ACT_DIESIMPLE:
			m_IdealActivity = m_Activity;
			break;
		default:
			m_IdealActivity = ACT_RANGE_ATTACK2;
			TheBots->OnEvent( EVENT_WEAPON_FIRED, this );
			break;
		}
		break;

	case PLAYER_RELOAD:
		switch ( m_Activity )
		{
		case ACT_HOVER:
		case ACT_SWIM:
		case ACT_DIESIMPLE:
			m_IdealActivity = m_Activity;
			break;
		default:
			m_IdealActivity = ACT_RELOAD;
			TheBots->OnEvent( EVENT_WEAPON_RELOADED, this );
			break;
		}
		break;

	case PLAYER_IDLE:
	case PLAYER_WALK:
		if ( !(pev->flags & FL_ONGROUND) && (m_Activity == ACT_HOP || m_Activity == ACT_LEAP) )
			m_IdealActivity = m_Activity;
		else if ( pev->waterlevel > 1 )
		{
			if ( speed == 0 )
				m_IdealActivity = ACT_HOVER;
			else
				m_IdealActivity = ACT_SWIM;
		}
		else
			m_IdealActivity = ACT_WALK;
		break;

	case PLAYER_HOLDBOMB:
		m_IdealActivity = ACT_HOLDBOMB;
		break;

	case PLAYER_FLINCH:
		m_IdealActivity = ACT_FLINCH;
		break;
	case PLAYER_LARGE_FLINCH:
		m_IdealActivity = ACT_LARGE_FLINCH;
		break;
	}

	switch ( m_IdealActivity )
	{
	default:
		if ( m_Activity == m_IdealActivity )
			return;
		m_Activity = m_IdealActivity;
		animDesired = LookupActivity( m_Activity );
		if ( pev->sequence == animDesired )
			return;

		pev->gaitsequence = 0;
		pev->sequence = animDesired;
		pev->frame = 0;
		ResetSequenceInfo();
		return;

	case ACT_HOP:
	case ACT_LEAP:
		if ( m_Activity == m_IdealActivity )
			return;

		switch ( m_Activity )
		{
		case ACT_RANGE_ATTACK1:
			strcpy( szAnim, "ref_shoot_" );
			break;
		case ACT_RANGE_ATTACK2:
			strcpy( szAnim, "ref_shoot2_" );
			break;
		case ACT_RELOAD:
			strcpy( szAnim, "ref_reload_" );
			break;
		default:
			strcpy( szAnim, "ref_aim_" );
			break;
		}

		strcat( szAnim, m_szAnimExtention );
		animDesired = LookupSequence( szAnim );
		if ( animDesired == -1 )
			animDesired = 0;

		if ( pev->sequence != animDesired || !m_fSequenceLoops )
		{
			pev->frame = 0;
			if ( !m_fSequenceLoops )
				pev->effects |= EF_NOINTERP;
		}

		if ( m_IdealActivity == ACT_LEAP )
			pev->gaitsequence = LookupActivity( ACT_LEAP );
		else
			pev->gaitsequence = LookupActivity( ACT_HOP );
		m_Activity = m_IdealActivity;
		break;

	case ACT_RANGE_ATTACK1:
		m_flLastFired = gpGlobals->time;
		if ( pev->flags & FL_DUCKING )
			strcpy( szAnim, "crouch_shoot_" );
		else
			strcpy( szAnim, "ref_shoot_" );

		strcat( szAnim, m_szAnimExtention );
		animDesired = LookupSequence( szAnim );
		if ( animDesired == -1 )
			animDesired = 0;

		pev->sequence = animDesired;
		pev->frame = 0;
		ResetSequenceInfo();
		m_Activity = m_IdealActivity;
		break;

	case ACT_RANGE_ATTACK2:
		m_flLastFired = gpGlobals->time;
		if ( pev->flags & FL_DUCKING )
			strcpy( szAnim, "crouch_shoot2_" );
		else
			strcpy( szAnim, "ref_shoot2_" );

		strcat( szAnim, m_szAnimExtention );
		animDesired = LookupSequence( szAnim );
		if ( animDesired == -1 )
			animDesired = 0;

		pev->sequence = animDesired;
		pev->frame = 0;
		ResetSequenceInfo();
		m_Activity = m_IdealActivity;
		break;

	case ACT_RELOAD:
		if ( pev->flags & FL_DUCKING )
			strcpy( szAnim, "crouch_reload_" );
		else
			strcpy( szAnim, "ref_reload_" );

		strcat( szAnim, m_szAnimExtention );
		animDesired = LookupSequence( szAnim );
		if ( animDesired == -1 )
			animDesired = 0;

		if ( pev->sequence != animDesired || !m_fSequenceLoops )
		{
			pev->frame = 0;
			if ( !m_fSequenceLoops )
				pev->effects |= EF_NOINTERP;
		}

		m_Activity = m_IdealActivity;
		break;

	case ACT_HOLDBOMB:
		if ( pev->flags & FL_DUCKING )
			strcpy( szAnim, "crouch_aim_" );
		else
			strcpy( szAnim, "ref_aim_" );
		strcat( szAnim, m_szAnimExtention );
		animDesired = LookupSequence( szAnim );
		if ( animDesired == -1 )
			animDesired = 0;

		m_Activity = m_IdealActivity;
		break;

	case ACT_WALK:
		if ( (m_Activity != ACT_FLINCH && m_Activity != ACT_LARGE_FLINCH &&
			m_Activity != ACT_RANGE_ATTACK1 && m_Activity != ACT_RANGE_ATTACK2 && m_Activity != ACT_RELOAD)
			|| m_fSequenceFinished )
		{
			if ( speed > 135 && gpGlobals->time > m_flLastFired + 4 )
			{
				strcpy( szAnim, "run_" );
				strcat( szAnim, m_szAnimExtention );
				animDesired = LookupSequence( szAnim );
				if ( animDesired == -1 )
				{
					if ( pev->flags & FL_DUCKING )
						strcpy( szAnim, "crouch_aim_" );
					else
						strcpy( szAnim, "ref_aim_" );
					strcat( szAnim, m_szAnimExtention );
					animDesired = LookupSequence( szAnim );
					if ( animDesired == -1 )
						animDesired = 0;

					m_Activity = ACT_RUN;
					pev->gaitsequence = LookupActivity( ACT_RUN );
				}
				else
				{
					m_Activity = ACT_RUN;
					pev->gaitsequence = animDesired;
				}
			}
			else
			{
				if ( pev->flags & FL_DUCKING )
					strcpy( szAnim, "crouch_aim_" );
				else
					strcpy( szAnim, "ref_aim_" );

				strcat( szAnim, m_szAnimExtention );
				animDesired = LookupSequence( szAnim );
				if ( animDesired == -1 )
					animDesired = 0;
				m_Activity = ACT_WALK;
			}

			const float footstepSpeed = 150.0f;
			if ( m_Activity == ACT_RUN && pev->velocity.Length() > footstepSpeed )
				TheBots->OnEvent( EVENT_PLAYER_FOOTSTEP, this );
		}
		else
			animDesired = pev->sequence;

		if ( speed > 135 )
			pev->gaitsequence = LookupActivity( ACT_RUN );
		else
			pev->gaitsequence = LookupActivity( ACT_WALK );
		break;

	case ACT_FLINCH:
	case ACT_LARGE_FLINCH:
		m_Activity = m_IdealActivity;

		if ( ( playerAnim == PLAYER_FLINCH || playerAnim == PLAYER_LARGE_FLINCH ) && HasShield() )
			return;

		switch ( m_LastHitGroup )
		{
		case HITGROUP_GENERIC:
			if ( RANDOM_LONG( 0, 1 ) )
				animDesired = LookupSequence( "head_flinch" );
			else
				animDesired = LookupSequence( "gut_flinch" );
			break;
		case HITGROUP_HEAD:
		case HITGROUP_CHEST:
			animDesired = LookupSequence( "head_flinch" );
			break;
		case HITGROUP_SHIELD:
			animDesired = 0;
			break;
		case HITGROUP_STOMACH:
		case HITGROUP_LEFTARM:
		case HITGROUP_RIGHTARM:
		case HITGROUP_LEFTLEG:
		case HITGROUP_RIGHTLEG:
			animDesired = LookupSequence( "gut_flinch" );
			break;
		default:
			animDesired = LookupSequence( "gut_flinch" );
			break;
		}
		if ( animDesired == -1 )
			animDesired = 0;
		break;

	case ACT_DIESIMPLE:
		if ( m_Activity == m_IdealActivity )
			return;

		m_Activity = m_IdealActivity;
		m_flDeathThrowTime = 0;
		m_iThrowDirection = 0;

		switch ( m_LastHitGroup )
		{
		case HITGROUP_GENERIC:
			switch ( RANDOM_LONG( 0, 8 ) )
			{
			case 0:
				animDesired = LookupActivity( ACT_DIE_HEADSHOT );
				m_iThrowDirection = 2;
				break;
			case 1:
				animDesired = LookupActivity( ACT_DIE_GUTSHOT );
				break;
			case 2:
				animDesired = LookupActivity( ACT_DIE_BACKSHOT );
				m_iThrowDirection = 3;
				break;
			default:
			case 3:
				animDesired = LookupActivity( ACT_DIESIMPLE );
				break;
			case 4:
				animDesired = LookupActivity( ACT_DIEBACKWARD );
				m_iThrowDirection = 3;
				break;
			case 5:
				animDesired = LookupActivity( ACT_DIEFORWARD );
				m_iThrowDirection = 1;
				break;
			case 6:
				animDesired = LookupActivity( ACT_DIE_CHESTSHOT );
				break;
			case 7:
				animDesired = LookupActivity( ACT_DIE_GUTSHOT );
				break;
			case 8:
				animDesired = LookupActivity( ACT_DIE_HEADSHOT );
				break;
			}
			break;

		case HITGROUP_HEAD:
			{
				int j = RANDOM_LONG( 0, 8 );
				m_bHeadshotKilled = true;

				if ( m_bHighDamage )
					++j;

				if ( j == 1 || j == 2 )
					m_iThrowDirection = 2;
				else if ( j == 3 || j == 4 )
					m_iThrowDirection = 1;
				else if ( j == 5 || j == 6 )
					m_iThrowDirection = 3;
				else
					m_iThrowDirection = 0;

				animDesired = LookupActivity( ACT_DIE_HEADSHOT );
			}
			break;
		case HITGROUP_CHEST:
			animDesired = LookupActivity( ACT_DIE_CHESTSHOT );
			break;
		case HITGROUP_STOMACH:
			animDesired = LookupActivity( ACT_DIE_GUTSHOT );
			break;
		case HITGROUP_LEFTARM:
			animDesired = LookupSequence( "left" );
			break;
		case HITGROUP_RIGHTARM:
			if ( RANDOM_LONG( 0, 1 ) )
				m_iThrowDirection = 3;
			else
				m_iThrowDirection = 6;
			animDesired = LookupSequence( "right" );
			break;
		case HITGROUP_LEFTLEG:
			animDesired = LookupActivity( ACT_DIESIMPLE );
			break;
		case HITGROUP_RIGHTLEG:
			animDesired = LookupActivity( ACT_DIESIMPLE );
			break;
		default:
			animDesired = LookupActivity( ACT_DIESIMPLE );
			break;
		}

		if ( pev->flags & FL_DUCKING )
		{
			animDesired = LookupSequence( "crouch_die" );
			m_iThrowDirection = 2;
		}
		else if ( m_bKilledByBomb || m_bKilledByGrenade )
		{
			UTIL_MakeVectors( pev->angles );
			float flDot = DotProduct( gpGlobals->v_forward, m_vBlastVector );
			if ( flDot > 0 )
				animDesired = LookupSequence( "left" );
			else if ( RANDOM_LONG( 0, 1 ) )
				animDesired = LookupSequence( "crouch_die" );
			else
				animDesired = LookupActivity( ACT_DIE_HEADSHOT );

			if ( m_bKilledByBomb )
				m_iThrowDirection = 4;
			else if ( m_bKilledByGrenade )
				m_iThrowDirection = 5;
		}

		if ( animDesired == -1 )
			animDesired = 0;
		if ( pev->sequence == animDesired )
			return;

		pev->gaitsequence = 0;
		pev->sequence = animDesired;
		pev->frame = 0;
		ResetSequenceInfo();
		return;
	}

	if ( pev->gaitsequence != hopSeq && pev->gaitsequence != leapSeq )
	{
		if ( pev->flags & FL_DUCKING )
		{
			if ( speed == 0 )
				pev->gaitsequence = LookupActivity( ACT_CROUCHIDLE );
			else
				pev->gaitsequence = LookupActivity( ACT_CROUCH );
		}
		else if ( speed > 135 )
		{
			if ( gpGlobals->time > m_flLastFired + 4 && m_Activity != ACT_FLINCH && m_Activity != ACT_LARGE_FLINCH )
			{
				strcpy( szAnim, "run_" );
				strcat( szAnim, m_szAnimExtention );
				animDesired = LookupSequence( szAnim );
				if ( animDesired == -1 )
				{
					if ( pev->flags & FL_DUCKING )
						strcpy( szAnim, "crouch_aim_" );
					else
						strcpy( szAnim, "ref_aim_" );
					strcat( szAnim, m_szAnimExtention );
					animDesired = LookupSequence( szAnim );
					m_Activity = ACT_RUN;
					pev->gaitsequence = LookupActivity( ACT_RUN );
				}
				else
				{
					m_Activity = ACT_RUN;
					pev->gaitsequence = animDesired;
				}
			}
			else
				pev->gaitsequence = LookupActivity( ACT_RUN );
		}
		else if ( speed > 0 )
			pev->gaitsequence = LookupActivity( ACT_WALK );
		else
			pev->gaitsequence = LookupActivity( ACT_IDLE );
	}

	if ( pev->sequence == animDesired )
		return;

	pev->sequence = animDesired;
	pev->frame = 0;
	ResetSequenceInfo();
}

void CBasePlayer::WaterMove()
{
	int air;

	if (pev->movetype == MOVETYPE_NOCLIP || pev->movetype == MOVETYPE_NONE)
		return;

	if (pev->health < 0)
		return;

	if (pev->waterlevel != 3)
	{
		if (pev->air_finished < gpGlobals->time)
			EMIT_SOUND(ENT(pev), CHAN_VOICE, "player/pl_wade1.wav", 1, ATTN_NORM);
		else if (pev->air_finished < gpGlobals->time + 9)
			EMIT_SOUND(ENT(pev), CHAN_VOICE, "player/pl_wade2.wav", 1, ATTN_NORM);

		pev->air_finished = gpGlobals->time + AIRTIME;
		pev->dmg = 2;

		if (m_idrowndmg > m_idrownrestored)
		{
			m_bitsDamageType |= DMG_DROWNRECOVER;
			m_bitsDamageType &= ~DMG_DROWN;
			m_rgbTimeBasedDamage[itbd_DrownRecover] = 0;
		}
	}
	else
	{
		m_bitsDamageType &= ~DMG_DROWNRECOVER;
		m_rgbTimeBasedDamage[itbd_DrownRecover] = 0;

		if (pev->air_finished < gpGlobals->time)
		{
			if (pev->pain_finished < gpGlobals->time)
			{
				pev->dmg += 1;
				if (pev->dmg > 5)
					pev->dmg = 5;
				TakeDamage(VARS(eoNullEntity), VARS(eoNullEntity), pev->dmg, DMG_DROWN);
				pev->pain_finished = gpGlobals->time + 1;

				m_idrowndmg += pev->dmg;
			}
		}
		else
		{
			m_bitsDamageType &= ~DMG_DROWN;
		}
	}

	if (!pev->waterlevel)
	{
		if (FBitSet(pev->flags, FL_INWATER))
		{
			ClearBits(pev->flags, FL_INWATER);
		}
		return;
	}

	air = (int)(pev->air_finished - gpGlobals->time);
	if (!RANDOM_LONG(0,0x1f) && RANDOM_LONG(0,AIRTIME-1) >= air)
	{
		switch (RANDOM_LONG(0,3))
			{
			case 0:	EMIT_SOUND(ENT(pev), CHAN_BODY, "player/pl_swim1.wav", 0.8, ATTN_NORM); break;
			case 1:	EMIT_SOUND(ENT(pev), CHAN_BODY, "player/pl_swim2.wav", 0.8, ATTN_NORM); break;
			case 2:	EMIT_SOUND(ENT(pev), CHAN_BODY, "player/pl_swim3.wav", 0.8, ATTN_NORM); break;
			case 3:	EMIT_SOUND(ENT(pev), CHAN_BODY, "player/pl_swim4.wav", 0.8, ATTN_NORM); break;
		}
	}

	if (pev->watertype == CONTENT_LAVA)
	{
		if (pev->dmgtime < gpGlobals->time)
			TakeDamage(VARS(eoNullEntity), VARS(eoNullEntity), 10 * pev->waterlevel, DMG_BURN);
	}
	else if (pev->watertype == CONTENT_SLIME)
	{
		pev->dmgtime = gpGlobals->time + 1;
		TakeDamage(VARS(eoNullEntity), VARS(eoNullEntity), 4 * pev->waterlevel, DMG_ACID);
	}

	if (!FBitSet(pev->flags, FL_INWATER))
	{
		SetBits(pev->flags, FL_INWATER);
		pev->dmgtime = 0;
	}
}

BOOL CBasePlayer::IsOnLadder( void )
{
	return ( pev->movetype == MOVETYPE_FLY );
}

void CBasePlayer::ThrowWeapon( char *pszItemName )
{
	CBasePlayerItem *pWeapon;
	for ( int i = 0; i < C4_SLOT; ++i )
	{
		for ( pWeapon = m_rgpPlayerItems[i]; pWeapon; pWeapon = pWeapon->m_pNext )
		{
			if ( !strcmp( pszItemName, STRING(pWeapon->pev->classname) ) )
			{
				DropPlayerItem( pszItemName );
				return;
			}
		}
	}
}

class CWShield : public CBaseEntity
{
	EHANDLE m_hEntToIgnoreTouchesFrom;
	float m_flTimeToIgnoreTouches;

public:
	void SetCantBePickedUpByUser( CBaseEntity *pEntity, float duration )
	{
		m_hEntToIgnoreTouchesFrom = pEntity;
		m_flTimeToIgnoreTouches = gpGlobals->time + duration;
	}

private:
	virtual void Spawn( void );
	virtual void EXPORT Touch( CBaseEntity *pOther );
};

LINK_ENTITY_TO_CLASS( weapon_shield, CWShield );

void CWShield::Spawn( void )
{
	pev->movetype = MOVETYPE_TOSS;
	pev->solid = SOLID_TRIGGER;
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	SET_MODEL( edict(), "models/w_shield.mdl" );
}

void CWShield::Touch( CBaseEntity *pOther )
{
	if ( !pOther->IsPlayer() )
		return;

	if ( pOther->pev->deadflag != DEAD_NO )
		return;

	if ( m_hEntToIgnoreTouchesFrom.Get() && pOther == m_hEntToIgnoreTouchesFrom )
	{
		if ( m_flTimeToIgnoreTouches > gpGlobals->time )
			return;

		m_hEntToIgnoreTouchesFrom = NULL;
	}

	CBasePlayer *pPlayer = (CBasePlayer *)pOther;
	if ( pPlayer->m_bHasPrimary )
		return;
	if ( pPlayer->m_rgpPlayerItems[PISTOL_SLOT] && pPlayer->m_rgpPlayerItems[PISTOL_SLOT]->m_iId == WEAPON_ELITE )
		return;
	if ( pPlayer->m_pActiveItem && !pPlayer->m_pActiveItem->CanHolster() )
		return;
	if ( pPlayer->m_bIsVIP )
		return;

	pPlayer->GiveShield( true );

	EMIT_SOUND( ENT(pev), CHAN_ITEM, "items/gunpickup2.wav", 1, ATTN_NORM );
	UTIL_Remove( this );
	pev->nextthink = gpGlobals->time + 0.1f;
}

void CBasePlayer::GiveShield( bool bDeploy )
{
	m_bOwnsShield = true;
	m_bHasPrimary = true;

	if ( m_pActiveItem && bDeploy )
	{
		if ( m_rgAmmo[((CBasePlayerWeapon *)m_pActiveItem)->m_iPrimaryAmmoType] > 0 )
			m_pActiveItem->Holster();

		if ( !m_pActiveItem->Deploy() )
			((CBasePlayerWeapon *)m_pActiveItem)->RetireWeapon();
	}

	pev->gamestate = 0;
}

void CBasePlayer::RemoveShield( void )
{
	if ( !HasShield() )
		return;

	m_bOwnsShield = false;
	m_bHasPrimary = false;
	m_bShieldDrawn = false;
	pev->gamestate = 1;
	UpdateShieldCrosshair( true );
}

void CBasePlayer::DropShield( bool bDeploy )
{
	if ( !HasShield() )
		return;
	if ( m_pActiveItem && !m_pActiveItem->CanHolster() )
		return;

	if ( m_pActiveItem && ( m_pActiveItem->m_iId == WEAPON_HEGRENADE ||
		m_pActiveItem->m_iId == WEAPON_SMOKEGRENADE || m_pActiveItem->m_iId == WEAPON_FLASHBANG ) &&
		m_rgAmmo[((CBasePlayerWeapon *)m_pActiveItem)->m_iPrimaryAmmoType] <= 0 )
	{
		g_pGameRules->GetNextBestWeapon( this, m_pActiveItem );
	}

	if ( m_pActiveItem && m_pActiveItem->m_flStartThrow != 0 )
		m_pActiveItem->Holster();

	if ( m_pActiveItem && ((CBasePlayerWeapon *)m_pActiveItem)->m_fInReload )
	{
		((CBasePlayerWeapon *)m_pActiveItem)->m_fInReload = FALSE;
		m_flNextAttack = 0;
	}

	CBasePlayerWeapon *pWeapon = (CBasePlayerWeapon *)m_pActiveItem;
	if ( IsProtectedByShield() && pWeapon )
		pWeapon->SecondaryAttack();

	m_bShieldDrawn = false;
	RemoveShield();

	if ( m_pActiveItem && bDeploy )
		m_pActiveItem->Deploy();

	UTIL_MakeVectors( pev->angles );
	CWShield *pShield = (CWShield *)CBaseEntity::Create( "weapon_shield", pev->origin + gpGlobals->v_forward * 10,
		pev->angles, edict() );
	pShield->pev->angles.x = 0;
	pShield->pev->angles.z = 0;
	pShield->pev->velocity = gpGlobals->v_forward * 400;
	pShield->SetThink( &CBaseEntity::SUB_Remove );
	pShield->pev->nextthink = gpGlobals->time + 300;
	pShield->SetCantBePickedUpByUser( this, 2 );
}

bool CBasePlayer::HasShield( void )
{
	return m_bOwnsShield;
}

void CBasePlayer::ThrowPrimary( void )
{
	ThrowWeapon( "weapon_m249" );
	ThrowWeapon( "weapon_g3sg1" );
	ThrowWeapon( "weapon_sg550" );
	ThrowWeapon( "weapon_awp" );
	ThrowWeapon( "weapon_mp5navy" );
	ThrowWeapon( "weapon_tmp" );
	ThrowWeapon( "weapon_p90" );
	ThrowWeapon( "weapon_ump45" );
	ThrowWeapon( "weapon_m4a1" );
	ThrowWeapon( "weapon_m3" );
	ThrowWeapon( "weapon_sg552" );
	ThrowWeapon( "weapon_scout" );
	ThrowWeapon( "weapon_galil" );
	ThrowWeapon( "weapon_famas" );

	DropShield( true );
}

void CBasePlayer::AddAccount( int amount, bool bTrackChange )
{
	m_iAccount += amount;
	if ( m_iAccount < 0 )
		m_iAccount = 0;
	else if ( m_iAccount > 16000 )
		m_iAccount = 16000;

	MESSAGE_BEGIN( MSG_ONE, gmsgMoney, NULL, pev );
		WRITE_LONG( m_iAccount );
		WRITE_BYTE( bTrackChange );
	MESSAGE_END();
}

void CBasePlayer::ResetMenu( void )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgShowMenu, NULL, pev );
		WRITE_SHORT( 0 );
		WRITE_CHAR( 0 );
		WRITE_BYTE( 0 );
		WRITE_STRING( "" );
	MESSAGE_END();
}

void CBasePlayer::SyncRoundTimer( void )
{
	float tmRemaining;

	if ( g_pGameRules->IsMultiplayer() )
		tmRemaining = ((CHalfLifeMultiplay *)g_pGameRules)->TimeRemaining();
	else
		tmRemaining = 0;

	MESSAGE_BEGIN( MSG_ONE, gmsgRoundTime, NULL, pev );
		WRITE_SHORT( (int)tmRemaining < 0 ? 0 : (int)tmRemaining );
	MESSAGE_END();

	if ( g_pGameRules->IsMultiplayer() )
	{
		CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
		if ( g_pGameRules->IsFreezePeriod() && TheTutor && !IsObserver() && IsAlive() )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgBlinkAcct, NULL, pev );
				WRITE_BYTE( 30 );
			MESSAGE_END();
		}

		if ( !mp->IsCareer() )
			return;

		if ( tmRemaining )
			tmRemaining = TheCareerTasks->GetTaskTime() - ( gpGlobals->time - mp->m_fRoundCount );

		int remaining = tmRemaining < 0 ? 0 : (int)tmRemaining;
		if ( mp->IsFreezePeriod() )
			remaining = -1;
		if ( TheCareerTasks->GetFinishedTaskTime() )
			remaining = -TheCareerTasks->GetFinishedTaskTime();

		bool shouldCountDown = !mp->IsFreezePeriod() && !TheCareerTasks->GetFinishedTaskTime();

		int fadeOutDelay = 0;
		if ( !mp->IsFreezePeriod() && ( TheCareerTasks->GetFinishedTaskTime() ||
			TheCareerTasks->GetRoundElapsedTime() >= TheCareerTasks->GetTaskTime() ) )
			fadeOutDelay = 3;

		if ( !TheCareerTasks->GetFinishedTaskTime() || mp->m_iTotalRoundsPlayed == TheCareerTasks->GetFinishedTaskRound() )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgTaskTime, NULL, pev );
				WRITE_SHORT( remaining );
				WRITE_BYTE( shouldCountDown );
				WRITE_BYTE( fadeOutDelay );
			MESSAGE_END();
		}
	}
}

void CBasePlayer::RemoveLevelText( void )
{
	ResetMenu();
}

void CBasePlayer::MenuPrint( CBasePlayer *pl, const char *msg )
{
	const char *msg_portion;
	char sbuf[51];
	int allowed = 0xFFFF;
	int display_time = -1;

	while ( strlen( msg ) >= 50 )
	{
		msg_portion = msg;
		strncpy( sbuf, msg_portion, 50 );
		msg += 50;
		sbuf[50] = 0;

		MESSAGE_BEGIN( MSG_ONE, gmsgShowMenu, NULL, pl->pev );
			WRITE_SHORT( allowed );
			WRITE_CHAR( display_time );
			WRITE_BYTE( 1 );
			WRITE_STRING( sbuf );
		MESSAGE_END();
	}

	MESSAGE_BEGIN( MSG_ONE, gmsgShowMenu, NULL, pl->pev );
		WRITE_SHORT( allowed );
		WRITE_CHAR( display_time );
		WRITE_BYTE( 0 );
		WRITE_STRING( msg );
	MESSAGE_END();
}

void CBasePlayer::MakeVIP( void )
{
	pev->body = 0;
	m_iModelName = MODEL_VIP;
	SET_CLIENT_KEY_VALUE( entindex(), g_engfuncs.pfnGetInfoKeyBuffer( edict() ), "model", "vip" );
	UTIL_LogPrintf( "\"%s<%i><%s><CT>\" triggered \"Became_VIP\"\n",
		STRING( pev->netname ), GETPLAYERUSERID( edict() ), GETPLAYERAUTHID( edict() ) );
	m_iTeam = CT;
	m_bIsVIP = true;
	m_bNotKilled = false;

	((CHalfLifeMultiplay *)g_pGameRules)->m_pVIP = this;
	((CHalfLifeMultiplay *)g_pGameRules)->m_iConsecutiveVIP = 1;
}

void CBasePlayer::JoiningThink( void )
{
	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;

	switch ( m_iJoiningState )
	{
	case JOINED:
		return;
	case SHOWLTEXT:
		ResetMenu();
		m_iJoiningState = SHOWTEAMSELECT;

		MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pev );
			WRITE_BYTE( 0 );
			WRITE_STRING( "defuser" );
		MESSAGE_END();

		m_bHasDefuser = false;
		m_fLastMovement = gpGlobals->time;
		m_bMissionBriefing = false;
		SendItemStatus( this );
		break;

	case READINGLTEXT:
		if ( m_afButtonPressed & (IN_ATTACK | IN_ATTACK2 | IN_JUMP) )
		{
			m_afButtonPressed &= ~(IN_ATTACK | IN_ATTACK2 | IN_JUMP);
			RemoveLevelText();
			m_iJoiningState = SHOWTEAMSELECT;
		}
		break;

	case GETINTOGAME:
	{
		m_bNotKilled = false;
		m_iIgnoreGlobalChat = 0;
		m_iTeamKills = 0;
		m_iFOV = 90;
		memset( &m_rebuyStruct, 0, sizeof(m_rebuyStruct) );
		m_bIsInRebuy = false;
		m_bJustConnected = false;
		m_fLastMovement = gpGlobals->time;
		ResetMaxSpeed();
		m_iJoiningState = JOINED;

		CHalfLifeMultiplay *MPRules = (CHalfLifeMultiplay *)g_pGameRules;
		if ( MPRules->m_bMapHasEscapeZone && m_iTeam == CT )
		{
			m_iAccount = 0;
			CheckStartMoney();
			AddAccount( (int)startmoney.value, true );
		}
		if ( !g_pGameRules->FPlayerCanRespawn( this ) )
		{
			pev->deadflag = DEAD_RESPAWNABLE;
			MAKE_STRING_CLASS( "player", pev );
			pev->flags &= (FL_PROXY | FL_FAKECLIENT);
			pev->flags |= FL_CLIENT | FL_SPECTATOR;

			edict_t *pentSpawnSpot = MPRules->GetPlayerSpawnSpot( this );
			StartObserver( pev->origin, VARS( pentSpawnSpot )->angles );

			MPRules->CheckWinConditions();
			MESSAGE_BEGIN( MSG_ALL, gmsgTeamInfo );
				WRITE_BYTE( entindex() );
				if ( m_iTeam == CT )
					WRITE_STRING( "CT" );
				else if ( m_iTeam == TERRORIST )
					WRITE_STRING( "TERRORIST" );
				else if ( m_iTeam == SPECTATOR )
					WRITE_STRING( "SPECTATOR" );
				else
					WRITE_STRING( "UNASSIGNED" );
			MESSAGE_END();

			MESSAGE_BEGIN( MSG_ALL, gmsgLocation );
				WRITE_BYTE( entindex() );
				WRITE_STRING( "" );
			MESSAGE_END();

			MESSAGE_BEGIN( MSG_ALL, gmsgScoreInfo );
				WRITE_BYTE( ENTINDEX( edict() ) );
				WRITE_SHORT( (int)pev->frags );
				WRITE_SHORT( m_iDeaths );
				WRITE_SHORT( 0 );
				WRITE_SHORT( m_iTeam );
			MESSAGE_END();

			if ( !(m_flDisplayHistory & (1<<22)) )
			{
				HintMessage( "#Spec_Duck", TRUE, TRUE );
				m_flDisplayHistory |= (1<<22);
			}
		}
		else
		{
			Spawn();
			MPRules->CheckWinConditions();

			if ( !MPRules->m_fTeamCount && MPRules->m_bMapHasBombTarget && !MPRules->IsThereABomber() && !MPRules->IsThereABomb() )
				MPRules->GiveC4();

			if ( m_iTeam == TERRORIST )
				++MPRules->m_iNumEscapers;
		}
		return;
	}
	default:
		break;
	}

	if ( m_pIntroCamera && gpGlobals->time >= m_fIntroCamTime )
	{
		CBaseEntity *Target;
		Vector CamAngles;
		m_pIntroCamera = UTIL_FindEntityByClassname( m_pIntroCamera, "trigger_camera" );
		if ( !m_pIntroCamera )
			m_pIntroCamera = UTIL_FindEntityByClassname( NULL, "trigger_camera" );

		Target = UTIL_FindEntityByTargetname( NULL, STRING( m_pIntroCamera->pev->target ) );
		if ( !Target )
		{
			m_pIntroCamera = NULL;
			return;
		}

		CamAngles = Target->pev->origin - m_pIntroCamera->pev->origin;
		CamAngles = CamAngles.Normalize();
		CamAngles = UTIL_VecToAngles( CamAngles );
		CamAngles.x = -CamAngles.x;
		UTIL_SetOrigin( pev, m_pIntroCamera->pev->origin );
		pev->angles = CamAngles;
		pev->v_angle = pev->angles;
		pev->velocity = g_vecZero;
		pev->punchangle = g_vecZero;
		pev->fixangle = TRUE;
		pev->view_ofs = g_vecZero;
		m_fIntroCamTime = gpGlobals->time + 6;
	}
}

void CBasePlayer::Disappear( void )
{
	CSound *pSound;
	if ( m_pTank )
	{
		m_pTank->Use( this, this, USE_OFF, 0 );
		m_pTank = NULL;
	}

	pSound = CSoundEnt::SoundPointerForIndex( CSoundEnt::ClientSoundIndex( edict() ) );
	if ( pSound )
		pSound->Reset();

	m_fSequenceFinished = TRUE;
	pev->modelindex = m_modelIndexPlayer;
	pev->view_ofs = Vector( 0, 0, -8 );
	pev->deadflag = DEAD_DYING;
	pev->solid = SOLID_NOT;
	pev->flags &= ~FL_ONGROUND;

	m_iClientHealth = 0;
	MESSAGE_BEGIN( MSG_ONE, gmsgHealth, NULL, pev );
		WRITE_BYTE( m_iClientHealth );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_ONE, gmsgCurWeapon, NULL, pev );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 0xFF );
		WRITE_BYTE( 0xFF );
	MESSAGE_END();
	SendFOV( 0 );

	((CHalfLifeMultiplay *)g_pGameRules)->CheckWinConditions();
	m_bNotKilled = false;
	if ( m_bHasC4 )
	{
		DropPlayerItem( "weapon_c4" );
		SetProgressBarTime( 0 );
	}
	else if ( m_bHasDefuser )
	{
		m_bHasDefuser = false;
		pev->body = 0;
		GiveNamedItem( "item_thighpack" );
		MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pev );
			WRITE_BYTE( 0 );
			WRITE_STRING( "defuser" );
		MESSAGE_END();
		SendItemStatus( this );
		SetProgressBarTime( 0 );
	}

	BuyZoneIcon_Clear( this );
	SetThink( &CBasePlayer::PlayerDeathThink );
	pev->nextthink = gpGlobals->time + 0.1;
	pev->angles.x = 0;
	pev->angles.z = 0;
}

void CBasePlayer::PlayerDeathThink( void )
{
	float flForward;
	if ( m_iJoiningState != JOINED )
		return;

	if ( FBitSet( pev->flags, FL_ONGROUND ) )
	{
		flForward = pev->velocity.Length() - 20;
		if ( flForward <= 0 )
			pev->velocity = g_vecZero;
		else
			pev->velocity = flForward * pev->velocity.Normalize();
	}

	// A weapon can kill its owner inside its own attack method.
	// Wait until the next think before moving it to a weapon box.
	if ( HasWeapons() )
		PackDeadPlayerItems();

	if ( pev->modelindex && !m_fSequenceFinished && pev->deadflag == DEAD_DYING )
	{
		StudioFrameAdvance();
		return;
	}

	if ( pev->movetype != MOVETYPE_NONE && FBitSet( pev->flags, FL_ONGROUND ) )
		pev->movetype = MOVETYPE_NONE;

	if ( pev->deadflag == DEAD_DYING )
	{
		m_fDeadTime = gpGlobals->time;
		pev->deadflag = DEAD_DEAD;
	}

	StopAnimation();
	pev->effects |= EF_NOINTERP;

	BOOL fAnyButtonDown = pev->button & ~IN_SCORE;

	if ( g_pGameRules->IsMultiplayer() && gpGlobals->time > m_fDeadTime + 3 && !(m_afPhysicsFlags & PFLAG_OBSERVER) )
	{
		SpawnClientSideCorpse();
		StartDeathCam();
	}

	if ( pev->deadflag == DEAD_DEAD && m_iTeam != UNASSIGNED && m_iTeam != SPECTATOR )
	{
		if ( fAnyButtonDown )
			return;

		if ( g_pGameRules->FPlayerCanRespawn( this ) )
		{
			pev->deadflag = DEAD_RESPAWNABLE;
			if ( g_pGameRules->IsMultiplayer() )
				((CHalfLifeMultiplay *)g_pGameRules)->CheckWinConditions();
		}

		pev->nextthink = gpGlobals->time + 0.1;
	}
	else if ( pev->deadflag == DEAD_RESPAWNABLE )
	{
		respawn( pev, FALSE );
		pev->button = 0;
		pev->nextthink = -1;
	}
}

void CBasePlayer::RoundRespawn( void )
{
	m_canSwitchObserverModes = true;
	if ( m_bJustKilledTeammate && CVAR_GET_FLOAT( "mp_tkpunish" ) )
	{
		m_bJustKilledTeammate = false;
		CLIENT_COMMAND( edict(), "kill\n" );
		m_bPunishedForTK = true;
	}

	if ( m_iMenu != Menu_ChooseAppearance )
	{
		respawn( pev, FALSE );
		pev->button = 0;
		pev->nextthink = -1;
	}
	if ( m_pActiveItem )
	{
		if ( m_pActiveItem->iItemSlot() == GRENADE_SLOT )
			SwitchWeapon( m_pActiveItem );
	}

	m_lastLocation[0] = '\0';
}

void CBasePlayer::StartDeathCam( void )
{
	if ( pev->view_ofs == g_vecZero )
		return;
	StartObserver( pev->origin, pev->angles );
	if ( TheBots )
		TheBots->OnEvent( EVENT_DEATH_CAMERA_START, this );
}

void CBasePlayer::StartObserver( Vector vecPosition, Vector vecViewAngle )
{
	static int iFirstTime = 1;

	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_KILLPLAYERATTACHMENTS );
		WRITE_BYTE( (BYTE)entindex() );
	MESSAGE_END();

	if ( m_pActiveItem )
		m_pActiveItem->Holster();

	if ( m_pTank )
	{
		m_pTank->Use( this, this, USE_OFF, 0 );
		m_pTank = NULL;
	}

	MESSAGE_BEGIN( MSG_ONE, gmsgCurWeapon, NULL, pev );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 0xFF );
		WRITE_BYTE( 0xFF );
	MESSAGE_END();

	SendFOV( 0 );

	m_iHideHUD = HIDEHUD_HEALTH | HIDEHUD_WEAPONS;
	m_afPhysicsFlags |= PFLAG_OBSERVER;
	pev->effects = EF_NODRAW;
	pev->view_ofs = g_vecZero;
	pev->angles = pev->v_angle = vecViewAngle;
	pev->fixangle = TRUE;
	pev->solid = SOLID_NOT;
	pev->takedamage = DAMAGE_NO;
	pev->movetype = MOVETYPE_NONE;
	UTIL_SetOrigin( pev, vecPosition );

	ClearBits( m_afPhysicsFlags, PFLAG_DUCKING );
	ClearBits( pev->flags, FL_DUCKING );
	pev->health = 1;
	m_iObserverC4State = 0;
	m_bObserverHasDefuser = false;
	m_iObserverWeapon = 0;

	m_flNextObserverInput = 0;
	pev->iuser1 = 0;

	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
	if ( iFirstTime && mp && mp->IsCareer() && !IsBot() )
	{
		Observer_SetMode( OBS_CHASE_LOCKED );
		CLIENT_COMMAND( edict(), "spec_autodirector_internal 1\n" );
		iFirstTime = 0;
	}
	else
		Observer_SetMode( m_iObserverLastMode );

	ResetMaxSpeed();

	MESSAGE_BEGIN( MSG_ALL, gmsgSpectator );
		WRITE_BYTE( ENTINDEX( edict() ) );
		WRITE_BYTE( 1 );
	MESSAGE_END();
}

static bool CanSeeUseable( CBasePlayer *me, CBaseEntity *entity )
{
	Vector eye = me->pev->origin + me->pev->view_ofs;

	if ( FClassnameIs( entity->pev, "hostage_entity" ) )
	{
		TraceResult result;
		Vector head = entity->pev->origin + Vector( 0, 0, 72.0f * 0.9f );
		Vector chest = entity->pev->origin + Vector( 0, 0, 72.0f * 0.5f );
		Vector knees = entity->pev->origin + Vector( 0, 0, 72.0f * 0.25f );

		UTIL_TraceLine( eye, chest, ignore_monsters, ignore_glass, ENT( entity->pev ), &result );
		if ( result.flFraction >= 1 )
			return true;

		UTIL_TraceLine( eye, head, ignore_monsters, ignore_glass, ENT( entity->pev ), &result );
		if ( result.flFraction >= 1 )
			return true;

		UTIL_TraceLine( eye, knees, ignore_monsters, ignore_glass, ENT( entity->pev ), &result );
		if ( result.flFraction >= 1 )
			return true;
		return false;
	}

	return true;
}

void CBasePlayer::PlayerUse ( void )
{
	bool useNewHostages = !TheNavAreaList.empty();

	if ( ! ((pev->button | m_afButtonPressed | m_afButtonReleased) & IN_USE) )
		return;

	if ( m_afButtonPressed & IN_USE )
	{
		if ( m_pTank != NULL )
		{
			m_pTank->Use( this, this, USE_OFF, 0 );
			m_pTank = NULL;
			return;
		}
		else
		{
			if ( m_afPhysicsFlags & PFLAG_ONTRAIN )
			{
				m_afPhysicsFlags &= ~PFLAG_ONTRAIN;
				m_iTrain = TRAIN_NEW|TRAIN_OFF;
				CBaseEntity *pTrain = CBaseEntity::Instance( pev->groundentity );
				if (pTrain && (pTrain->Classify() == CLASS_VEHICLE))
					((CFuncVehicle*)pTrain)->m_pDriver = NULL;
				return;
			}
			else
			{
				CBaseEntity *pTrain = CBaseEntity::Instance( pev->groundentity );

				if ( pTrain && !(pev->button & IN_JUMP) && FBitSet(pev->flags, FL_ONGROUND) && (pTrain->ObjectCaps() & FCAP_DIRECTIONAL_USE) && pTrain->OnControls(pev) )
				{
					m_afPhysicsFlags |= PFLAG_ONTRAIN;
					m_iTrain = TrainSpeed(pTrain->pev->speed, pTrain->pev->impulse);
					m_iTrain |= TRAIN_NEW;
					if (pTrain->Classify() == CLASS_VEHICLE)
					{
						EMIT_SOUND( ENT(pev), CHAN_ITEM, "plats/vehicle_ignition.wav", 0.8, ATTN_NORM);
						((CFuncVehicle*)pTrain)->m_pDriver = this;
					}
					else
						EMIT_SOUND( ENT(pev), CHAN_ITEM, "plats/train_use1.wav", 0.8, ATTN_NORM);
					return;
				}
			}
		}
	}

	CBaseEntity *pObject = NULL;
	CBaseEntity *pClosest = NULL;
	Vector		vecLOS;
	float flMaxDot = VIEW_FIELD_NARROW;
	float flDot;

	UTIL_MakeVectors ( pev->v_angle );

	if ( useNewHostages )
	{
		const float useHostageRange = 1000.0f;
		TraceResult result;
		UTIL_TraceLine( pev->origin + pev->view_ofs,
			pev->origin + pev->view_ofs + gpGlobals->v_forward * useHostageRange,
			dont_ignore_monsters, edict(), &result );
		if ( result.flFraction < 1 )
		{
			CBaseEntity *hit = CBaseEntity::Instance( result.pHit );
			if ( hit && FClassnameIs( hit->pev, "hostage_entity" ) && CanSeeUseable( this, hit ) )
				pClosest = hit;
		}

		if ( !pClosest )
		{
			while ((pObject = UTIL_FindEntityInSphere( pObject, pev->origin, useHostageRange )) != NULL)
			{
				if (FClassnameIs( pObject->pev, "hostage_entity" ))
				{
					vecLOS = (VecBModelOrigin( pObject->pev ) - (pev->origin + pev->view_ofs));

					vecLOS.NormalizeInPlace();

					flDot = DotProduct (vecLOS , gpGlobals->v_forward);
					if (flDot > flMaxDot && CanSeeUseable( this, pObject ) )
					{
						pClosest = pObject;
						flMaxDot = flDot;
					}
				}
			}
		}
	}

	if ( !pClosest )
	{
		while ((pObject = UTIL_FindEntityInSphere( pObject, pev->origin, 64 )) != NULL)
		{
			if (pObject->ObjectCaps() & (FCAP_IMPULSE_USE | FCAP_CONTINUOUS_USE | FCAP_ONOFF_USE))
			{
				vecLOS = (VecBModelOrigin( pObject->pev ) - (pev->origin + pev->view_ofs));

				vecLOS.NormalizeInPlace();

				flDot = DotProduct (vecLOS , gpGlobals->v_forward);
				if (flDot > flMaxDot )
				{
					pClosest = pObject;
					flMaxDot = flDot;
				}
			}
		}
	}

	pObject = pClosest;

	if ( pObject )
	{
		if ( !useNewHostages || CanSeeUseable( this, pObject ) )
		{
			int caps = pObject->ObjectCaps();

			if ( m_afButtonPressed & IN_USE )
				EMIT_SOUND( ENT(pev), CHAN_ITEM, "common/wpn_select.wav", 0.4, ATTN_NORM);

			if ( ( (pev->button & IN_USE) && (caps & FCAP_CONTINUOUS_USE) ) ||
				 ( (m_afButtonPressed & IN_USE) && (caps & (FCAP_IMPULSE_USE|FCAP_ONOFF_USE)) ) )
			{
				if ( caps & FCAP_CONTINUOUS_USE )
					m_afPhysicsFlags |= PFLAG_USING;

				pObject->Use( this, this, USE_SET, 1 );
				return;
			}

			if ( (m_afButtonReleased & IN_USE) && (pObject->ObjectCaps() & FCAP_ONOFF_USE) )
			{
				pObject->Use( this, this, USE_SET, 0 );
				return;
			}
		}
	}

	if ( m_afButtonPressed & IN_USE )
		EMIT_SOUND( ENT(pev), CHAN_ITEM, "common/wpn_denyselect.wav", 0.4, ATTN_NORM );
}

void CBasePlayer::HostageUsed( void )
{
	if ( !(m_flDisplayHistory & 0x10) )
	{
		switch ( m_iTeam )
		{
		case TERRORIST:
			HintMessage( "#Hint_use_hostage_to_stop_him", FALSE, FALSE );
			break;
		case CT:
			HintMessage( "#Hint_lead_hostage_to_rescue_point", FALSE, FALSE );
			break;
		}

		m_flDisplayHistory |= 0x10;
	}
}

void CBasePlayer::Jump()
{
	Vector		vecWallCheckDir;// direction we're tracing a line to find a wall when walljumping
	Vector		vecAdjustedVelocity;
	Vector		vecSpot;
	TraceResult	tr;

	if (FBitSet(pev->flags, FL_WATERJUMP))
		return;

	if (pev->waterlevel >= 2)
	{
		return;
	}

	// jump velocity is sqrt( height * gravity * 2)

	// If this isn't the first frame pressing the jump button, break out.
	if ( !FBitSet( m_afButtonPressed, IN_JUMP ) )
		return;         // don't pogo stick

	if ( !(pev->flags & FL_ONGROUND) || !pev->groundentity )
	{
		return;
	}

// many features in this function use v_forward, so makevectors now.
	UTIL_MakeVectors (pev->angles);

	// ClearBits(pev->flags, FL_ONGROUND);		// don't stairwalk

	SetAnimation( PLAYER_JUMP );

	if ( (pev->flags & FL_DUCKING) || (m_afPhysicsFlags & PFLAG_DUCKING) )
	{
		if ( m_fLongJump && (pev->button & IN_DUCK) &&
			( gpGlobals->time - m_flDuckTime < 1 ) &&
			pev->velocity.Length() > 50 )
		{
			SetAnimation( PLAYER_SUPERJUMP );
		}
	}

	// If you're standing on a conveyor, add its velocity to yours (for momentum)
	entvars_t *pevGround = VARS(pev->groundentity);
	if ( pevGround && (pevGround->flags & FL_CONVEYOR) )
	{
		pev->velocity = pev->velocity + pev->basevelocity;
	}

	// Moving trains and vehicles also carry their velocity into a jump.
	if ( ( pevGround && ( !strcmp( "func_tracktrain", STRING(pevGround->classname) ) ||
			!strcmp( "func_train", STRING(pevGround->classname) ) ) ) ||
		 !strcmp( "func_vehicle", STRING(pevGround->classname) ) )
		pev->velocity = pev->velocity + pevGround->velocity;
}

void FixPlayerCrouchStuck( edict_t *pPlayer )
{
	TraceResult trace;

	// Move up as many as 18 pixels if the player is stuck.
	for ( int i = 0; i < 18; i++ )
	{
		UTIL_TraceHull( pPlayer->v.origin, pPlayer->v.origin, dont_ignore_monsters, head_hull, pPlayer, &trace );
		if ( trace.fStartSolid )
			pPlayer->v.origin.z ++;
		else
			break;
	}
}

void CBasePlayer::Duck( )
{
	if ( pev->button & IN_DUCK )
		SetAnimation( PLAYER_WALK );
}

int  CBasePlayer::Classify ( void )
{
	return CLASS_PLAYER;
}

void CBasePlayer::AddPoints( int score, BOOL bAllowNegativeScore )
{
	// Positive score always adds
	if ( score < 0 )
	{
		if ( !bAllowNegativeScore )
		{
			if ( pev->frags < 0 )		// Can't go more negative
				return;

			if ( -score > pev->frags )	// Will this go negative?
			{
				score = -pev->frags;		// Sum will be 0
			}
		}
	}

	pev->frags += score;

	MESSAGE_BEGIN( MSG_BROADCAST, gmsgScoreInfo );
		WRITE_BYTE( ENTINDEX( pev->pContainingEntity ) );
		WRITE_SHORT( pev->frags );
		WRITE_SHORT( m_iDeaths );
		WRITE_SHORT( 0 );
		WRITE_SHORT( m_iTeam );
	MESSAGE_END();
}

bool CBasePlayer::CanPlayerBuy( bool display )
{
	bool result = true;
	if ( !g_pGameRules->IsMultiplayer() )
		return ((CHalfLifeTraining *)g_pGameRules)->PlayerCanBuy( this );

	if ( pev->deadflag != DEAD_NO )
		return false;

	if ( !(m_signals.GetState() & SIGNAL_BUY) )
		return false;

	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
	int buyTime = CVAR_GET_FLOAT( "mp_buytime" ) * 60;
	if ( buyTime < 15 )
	{
		buyTime = 15;
		CVAR_SET_FLOAT( "mp_buytime", 0.25 );
	}

	if ( gpGlobals->time - mp->m_fRoundCount > buyTime )
	{
		if ( display )
			ClientPrint( pev, HUD_PRINTCENTER, "#Cant_buy", UTIL_dtos1( buyTime ) );
		result = false;
	}
	else if ( m_bIsVIP )
	{
		if ( display )
			ClientPrint( pev, HUD_PRINTCENTER, "#VIP_cant_buy" );
		result = false;
	}
	else if ( mp->m_bCTCantBuy && m_iTeam == CT )
	{
		if ( display )
			ClientPrint( pev, HUD_PRINTCENTER, "#CT_cant_buy" );
		result = false;
	}
	else if ( mp->m_bTCantBuy && m_iTeam == TERRORIST )
	{
		if ( display )
			ClientPrint( pev, HUD_PRINTCENTER, "#Terrorist_cant_buy" );
		result = false;
	}

	return result;
}

void CBasePlayer::PreThink(void)
{
	int buttonsChanged = (m_afButtonLast ^ pev->button);

	if ( buttonsChanged )
		m_fLastMovement = gpGlobals->time;

	m_afButtonPressed = buttonsChanged & pev->button;
	m_afButtonReleased = buttonsChanged & (~pev->button);

	m_hintMessageQueue.Update( *this );
	g_pGameRules->PlayerThink( this );

	if ( g_fGameOver )
		return;

	if ( m_iJoiningState != JOINED )
		JoiningThink();

	if ( m_bMissionBriefing )
	{
		if ( m_afButtonPressed & (IN_ATTACK | IN_ATTACK2) )
		{
			m_afButtonPressed &= ~(IN_ATTACK | IN_ATTACK2);
			RemoveLevelText();
			m_bMissionBriefing = false;
		}
	}

	UTIL_MakeVectors( pev->v_angle );

	ItemPreFrame( );
	WaterMove();

	if ( pev->flags & FL_ONGROUND )
	{
		if ( m_flVelocityModifier < 1.0f )
		{
			m_flVelocityModifier += 0.01;
			pev->velocity = pev->velocity * m_flVelocityModifier;
		}

		if ( m_flVelocityModifier > 1.0f )
			m_flVelocityModifier = 1;
	}

	if ( m_flIdleCheckTime <= gpGlobals->time || !m_flIdleCheckTime )
	{
		m_flIdleCheckTime = gpGlobals->time + 5;
		if ( gpGlobals->time - m_fLastMovement > ((CHalfLifeMultiplay *)g_pGameRules)->m_fMaxIdlePeriod &&
			!IsBot() )
		{
			if ( CVAR_GET_FLOAT( "mp_autokick" ) )
			{
				UTIL_LogPrintf( "\"%s<%i><%s><%s>\" triggered \"Game_idle_kick\" (auto)\n",
					STRING( pev->netname ), GETPLAYERUSERID( edict() ), GETPLAYERAUTHID( edict() ), GetTeam( m_iTeam ) );
				UTIL_ClientPrintAll( HUD_PRINTCONSOLE, "#Game_idle_kick", STRING( pev->netname ) );
				SERVER_COMMAND( UTIL_VarArgs( "kick \"%s\"\n", STRING( pev->netname ) ) );
				m_fLastMovement = gpGlobals->time;
			}
		}
	}

	if ( g_pGameRules && g_pGameRules->FAllowFlashlight() )
		m_iHideHUD &= ~HIDEHUD_FLASHLIGHT;
	else
		m_iHideHUD |= HIDEHUD_FLASHLIGHT;

	UpdateClientData();

	CheckTimeBasedDamage();

	CheckSuitUpdate();

	if ( m_afPhysicsFlags & PFLAG_ONTRAIN )
		pev->flags |= FL_ONTRAIN;
	else
		pev->flags &= ~FL_ONTRAIN;

	if ( IsObserver() && (m_afPhysicsFlags & PFLAG_OBSERVER) )
	{
		Observer_HandleButtons();
		Observer_CheckTarget();
		Observer_CheckProperties();
		return;
	}

	if ( pev->deadflag >= DEAD_DYING && pev->deadflag != DEAD_RESPAWNABLE )
	{
		PlayerDeathThink();
		return;
	}

	CBaseEntity *pGroundEntity = CBaseEntity::Instance( pev->groundentity );
	if ( pGroundEntity && pGroundEntity->Classify() == CLASS_VEHICLE )
		pev->iuser4 = 1;
	else
		pev->iuser4 = 0;

	if ( m_afPhysicsFlags & PFLAG_ONTRAIN )
	{
		CBaseEntity *pTrain = CBaseEntity::Instance( pev->groundentity );
		float vel;

		if ( !pTrain )
		{
			TraceResult trainTrace;

			UTIL_TraceLine( pev->origin, pev->origin + Vector(0,0,-38), ignore_monsters, ENT(pev), &trainTrace );

			if ( trainTrace.flFraction != 1.0 && trainTrace.pHit )
				pTrain = CBaseEntity::Instance( trainTrace.pHit );

			// The server clears the driver unconditionally when control is lost.
			if ( !pTrain || !(pTrain->ObjectCaps() & FCAP_DIRECTIONAL_USE) || !pTrain->OnControls(pev) )
			{
				m_afPhysicsFlags &= ~PFLAG_ONTRAIN;
				m_iTrain = TRAIN_NEW|TRAIN_OFF;
				((CFuncVehicle *)pTrain)->m_pDriver = NULL;
				return;
			}
		}
		else if ( !FBitSet( pev->flags, FL_ONGROUND ) || FBitSet( pTrain->pev->spawnflags, SF_TRACKTRAIN_NOCONTROL ) )
		{
			m_afPhysicsFlags &= ~PFLAG_ONTRAIN;
			m_iTrain = TRAIN_NEW|TRAIN_OFF;
			((CFuncVehicle *)pTrain)->m_pDriver = NULL;
			return;
		}

		pev->velocity = g_vecZero;
		vel = 0;
		if (pTrain->Classify() == CLASS_VEHICLE)
		{
			if ( pev->button & IN_FORWARD )
			{
				vel = 1;
				pTrain->Use( this, this, USE_SET, (float)vel );
			}
			if ( pev->button & IN_BACK )
			{
				vel = -1;
				pTrain->Use( this, this, USE_SET, (float)vel );
			}
			if ( pev->button & IN_MOVELEFT)
			{
				vel = 20;
				pTrain->Use( this, this, USE_SET, (float)vel );
			}
			if ( pev->button & IN_MOVERIGHT)
			{
				vel = 30;
				pTrain->Use( this, this, USE_SET, (float)vel );
			}
		}
		else
		{
			if ( m_afButtonPressed & IN_FORWARD )
			{
				vel = 1;
				pTrain->Use( this, this, USE_SET, (float)vel );
			}
			else if ( m_afButtonPressed & IN_BACK )
			{
				vel = -1;
				pTrain->Use( this, this, USE_SET, (float)vel );
			}
		}

		if (vel)
		{
			m_iTrain = TrainSpeed(pTrain->pev->speed, pTrain->pev->impulse);
			m_iTrain |= TRAIN_ACTIVE|TRAIN_NEW;
		}
	} else if (m_iTrain & TRAIN_ACTIVE)
		m_iTrain = TRAIN_NEW;

	if (pev->button & IN_JUMP)
	{
		Jump();
	}

	if ((pev->button & IN_DUCK) || FBitSet(pev->flags,FL_DUCKING) || (m_afPhysicsFlags & PFLAG_DUCKING) )
		Duck();

	if ( !FBitSet ( pev->flags, FL_ONGROUND ) )
	{
		m_flFallVelocity = -pev->velocity.z;
	}

	m_hEnemy = NULL;

	if ( m_afPhysicsFlags & PFLAG_ONBARNACLE )
	{
		pev->velocity = g_vecZero;
	}

	if ( !(m_flDisplayHistory & 2) && CanPlayerBuy( false ) )
	{
		HintMessage( "#Hint_press_buy_to_purchase", FALSE, FALSE );
		m_flDisplayHistory |= 2;
	}
	UpdateLocation( false );
}

void CBasePlayer::CheckTimeBasedDamage()
{
	int i;
	BYTE bDuration = 0;

	static float gtbdPrev = 0.0;

	if (!(m_bitsDamageType & DMG_TIMEBASED))
		return;

	// only check for time based damage approx. every 2 seconds
	if (abs(gpGlobals->time - m_tbdPrev) < 2.0)
		return;

	m_tbdPrev = gpGlobals->time;

	for (i = 0; i < CDMG_TIMEBASED; i++)
	{
		// make sure bit is set for damage type
		if (m_bitsDamageType & (DMG_PARALYZE << i))
		{
			switch (i)
			{
			case itbd_Paralyze:
				// UNDONE - flag movement as half-speed
				bDuration = PARALYZE_DURATION;
				break;
			case itbd_NerveGas:
//				TakeDamage(pev, pev, NERVEGAS_DAMAGE, DMG_GENERIC);
				bDuration = NERVEGAS_DURATION;
				break;
			case itbd_Poison:
				TakeDamage(pev, pev, POISON_DAMAGE, DMG_GENERIC);
				bDuration = POISON_DURATION;
				break;
			case itbd_Radiation:
//				TakeDamage(pev, pev, RADIATION_DAMAGE, DMG_GENERIC);
				bDuration = RADIATION_DURATION;
				break;
			case itbd_DrownRecover:
				// NOTE: this hack is actually used to RESTORE health
				// after the player has been drowning and finally takes a breath
				if (m_idrowndmg > m_idrownrestored)
				{
					int idif = min(m_idrowndmg - m_idrownrestored, 10);

					TakeHealth(idif, DMG_GENERIC);
					m_idrownrestored += idif;
				}
				bDuration = 4;	// get up to 5*10 = 50 points back
				break;
			case itbd_Acid:
//				TakeDamage(pev, pev, ACID_DAMAGE, DMG_GENERIC);
				bDuration = ACID_DURATION;
				break;
			case itbd_SlowBurn:
//				TakeDamage(pev, pev, SLOWBURN_DAMAGE, DMG_GENERIC);
				bDuration = SLOWBURN_DURATION;
				break;
			case itbd_SlowFreeze:
//				TakeDamage(pev, pev, SLOWFREEZE_DAMAGE, DMG_GENERIC);
				bDuration = SLOWFREEZE_DURATION;
				break;
			default:
				bDuration = 0;
			}

			if (m_rgbTimeBasedDamage[i])
			{
				// use up an antitoxin on poison or nervegas after a few seconds of damage
				if (((i == itbd_NerveGas) && (m_rgbTimeBasedDamage[i] < NERVEGAS_DURATION)) ||
					((i == itbd_Poison)   && (m_rgbTimeBasedDamage[i] < POISON_DURATION)))
				{
					if (m_rgItems[ITEM_ANTIDOTE])
					{
						m_rgbTimeBasedDamage[i] = 0;
						m_rgItems[ITEM_ANTIDOTE]--;
						SetSuitUpdate("!HEV_HEAL4", FALSE, SUIT_REPEAT_OK);
					}
				}

				// decrement damage duration, detect when done.
				if (!m_rgbTimeBasedDamage[i] || --m_rgbTimeBasedDamage[i] == 0)
				{
					m_rgbTimeBasedDamage[i] = 0;
					// if we're done, clear damage bits
					m_bitsDamageType &= ~(DMG_PARALYZE << i);
				}
			}
			else
				// first time taking this damage type - init damage duration
				m_rgbTimeBasedDamage[i] = bDuration;
		}
	}
}

void CBasePlayer::UpdateGeigerCounter( void )
{
	BYTE range;

	// delay per update ie: don't flood net with these msgs
	if (gpGlobals->time < m_flgeigerDelay)
		return;

	m_flgeigerDelay = gpGlobals->time + GEIGERDELAY;

	// send range to radition source to client

	range = (BYTE) (m_flgeigerRange / 4);

	if (range != m_igeigerRangePrev)
	{
		m_igeigerRangePrev = range;

		MESSAGE_BEGIN( MSG_ONE, gmsgGeigerRange, NULL, pev );
			WRITE_BYTE( range );
		MESSAGE_END();
	}

	// reset counter and semaphore
	if (!RANDOM_LONG(0,3))
		m_flgeigerRange = 1000;

}

void CBasePlayer::CheckSuitUpdate()
{
	int i;
	int isentence = 0;
	int isearch = m_iSuitPlayNext;

	// Ignore suit updates if no suit
	if ( !(pev->weapons & (1<<WEAPON_SUIT)) )
		return;

	// if in range of radiation source, ping geiger counter
	UpdateGeigerCounter();

	if ( g_pGameRules->IsMultiplayer() )
	{
		// don't bother updating HEV voice in multiplayer.
		return;
	}

	if ( gpGlobals->time >= m_flSuitUpdate && m_flSuitUpdate > 0)
	{
		// play a sentence off of the end of the queue
		for (i = 0; i < CSUITPLAYLIST; i++)
			{
			if (isentence = m_rgSuitPlayList[isearch])
				break;

			if (++isearch == CSUITPLAYLIST)
				isearch = 0;
			}

		if (isentence)
		{
			m_rgSuitPlayList[isearch] = 0;
			if (isentence > 0)
			{
				// play sentence number

				char sentence[CBSENTENCENAME_MAX+1];
				strcpy(sentence, "!");
				strcat(sentence, gszallsentencenames[isentence]);
				EMIT_SOUND_SUIT(ENT(pev), sentence);
			}
			else
			{
				// play sentence group
				EMIT_GROUPID_SUIT(ENT(pev), -isentence);
			}
		m_flSuitUpdate = gpGlobals->time + SUITUPDATETIME;
		}
		else
			// queue is empty, don't check
			m_flSuitUpdate = 0;
	}
}

void CBasePlayer::SetSuitUpdate( char *name, int group, int noRepeatTime )
{
}

void CBasePlayer::CheckPowerups( entvars_t *pev )
{
	if ( pev->health <= 0 )
		return;
	pev->modelindex = m_modelIndexPlayer;
}

void CBasePlayer::SetNewPlayerModel( const char *modelName )
{
	SET_MODEL( edict(), modelName );
	m_modelIndexPlayer = pev->modelindex;
}

void CBasePlayer::UpdatePlayerSound ( void )
{
	int iBodyVolume;
	int iVolume;
	CSound *pSound;

	pSound = CSoundEnt::SoundPointerForIndex( CSoundEnt::ClientSoundIndex( edict() ) );

	if ( !pSound )
	{
		ALERT ( at_console, "Client lost reserved sound!\n" );
		return;
	}

	pSound->m_iType = bits_SOUND_NONE;

	// now calculate the best target volume for the sound. If the player's weapon
	// is louder than his body/movement, use the weapon volume, else, use the body volume.

	if ( FBitSet ( pev->flags, FL_ONGROUND ) )
	{
		iBodyVolume = pev->velocity.Length();

		// clamp the noise that can be made by the body, in case a push trigger,
		// weapon recoil, or anything shoves the player abnormally fast.
		if ( iBodyVolume > 512 )
		{
			iBodyVolume = 512;
		}
	}
	else
	{
		iBodyVolume = 0;
	}

	if ( pev->button & IN_JUMP )
	{
		iBodyVolume += 100;
	}

// convert player move speed and actions into sound audible by monsters.
	if ( m_iWeaponVolume > iBodyVolume )
	{
		m_iTargetVolume = m_iWeaponVolume;

		// OR in the bits for COMBAT sound if the weapon is being louder than the player.
		pSound->m_iType |= bits_SOUND_COMBAT;
	}
	else
	{
		m_iTargetVolume = iBodyVolume;
	}

	// decay weapon volume over time so bits_SOUND_COMBAT stays set for a while
	m_iWeaponVolume -= 250 * gpGlobals->frametime;
	if ( m_iWeaponVolume < 0 )
	{
		iVolume = 0;
	}

	// if target volume is greater than the player sound's current volume, we paste the new volume in
	// immediately. If target is less than the current volume, current volume is not set immediately to the
	// lower volume, rather works itself towards target volume over time. This gives monsters a much better chance
	// to hear a sound, especially if they don't listen every frame.
	iVolume = pSound->m_iVolume;

	if ( m_iTargetVolume > iVolume )
	{
		iVolume = m_iTargetVolume;
	}
	else if ( iVolume > m_iTargetVolume )
	{
		iVolume -= 250 * gpGlobals->frametime;

		if ( iVolume < m_iTargetVolume )
		{
			iVolume = 0;
		}
	}

	if ( m_fNoPlayerSound )
	{
		// debugging flag, lets players move around and shoot without monsters hearing.
		iVolume = 0;
	}

	if ( gpGlobals->time > m_flStopExtraSoundTime )
	{
		// since the extra sound that a weapon emits only lasts for one client frame, we keep that sound around for a server frame or two
		// after actual emission to make sure it gets heard.
		m_iExtraSoundTypes = 0;
	}

	if ( pSound )
	{
		pSound->m_vecOrigin = pev->origin;
		pSound->m_iType |= ( bits_SOUND_PLAYER | m_iExtraSoundTypes );
		pSound->m_iVolume = iVolume;
	}

	// keep track of virtual muzzle flash
	m_iWeaponFlash -= 256 * gpGlobals->frametime;
	if (m_iWeaponFlash < 0)
		m_iWeaponFlash = 0;

	UTIL_MakeVectors ( pev->angles );
	gpGlobals->v_forward.z = 0;

	// Below are a couple of useful little bits that make it easier to determine just how much noise the
	// player is making.
	// UTIL_ParticleEffect ( pev->origin + gpGlobals->v_forward * iVolume, g_vecZero, 255, 25 );
	//ALERT ( at_console, "%d/%d\n", iVolume, m_iTargetVolume );
}

void CBasePlayer::PostThink()
{
	if ( g_fGameOver )
		goto pt_end;

	if (!IsAlive())
		goto pt_end;

	if ( m_pTank != NULL )
	{
		if ( m_pTank->OnControls( pev ) && !pev->weaponmodel )
		{
			m_pTank->Use( this, this, USE_SET, 2 );
		}
		else
		{
			m_pTank->Use( this, this, USE_OFF, 0 );
			m_pTank = NULL;
		}
	}

	ItemPostFrame( );

	// The ground check is the likely path in the recovered branch layout.
	if ( HLSDK_LIKELY( FBitSet( pev->flags, FL_ONGROUND ) != 0 ) &&
		pev->health > 0 && m_flFallVelocity >= PLAYER_FALL_PUNCH_THRESHHOLD )
	{
		if (pev->watertype == CONTENT_WATER)
		{
		}
		else if ( m_flFallVelocity > PLAYER_MAX_SAFE_FALL_SPEED )
		{
			float flFallDamage = g_pGameRules->FlPlayerFallDamage( this );

			if ( flFallDamage > pev->health )
			{
				EMIT_SOUND(ENT(pev), CHAN_ITEM, "common/bodysplat.wav", 1, ATTN_NORM);
			}

			if ( flFallDamage > 0 )
			{
				m_LastHitGroup = HITGROUP_GENERIC;
				TakeDamage(VARS(eoNullEntity), VARS(eoNullEntity), flFallDamage, DMG_FALL );
				pev->punchangle.x = 0;
				TheBots->OnEvent( EVENT_PLAYER_LANDED_FROM_HEIGHT, this );
			}
		}

		if ( IsAlive() )
		{
			SetAnimation( PLAYER_WALK );
		}
    }

	if (FBitSet(pev->flags, FL_ONGROUND))
	{
		if (m_flFallVelocity > 64 && !g_pGameRules->IsMultiplayer())
		{
			CSoundEnt::InsertSound ( bits_SOUND_PLAYER, pev->origin, m_flFallVelocity, 0.2 );
		}
		m_flFallVelocity = 0;
	}

	if ( IsAlive() )
	{
		if (!pev->velocity.x && !pev->velocity.y)
			{
				if ( pev->gaitsequence != 5 )
					SetAnimation( PLAYER_IDLE );
			}
		else if ( FBitSet(pev->flags, FL_ONGROUND) )
			SetAnimation( PLAYER_WALK );
		else if (pev->waterlevel > 1)
			SetAnimation( PLAYER_WALK );
	}

	StudioFrameAdvance( );
	CheckPowerups(pev);

	UpdatePlayerSound();

pt_end:
#if defined( CLIENT_WEAPONS )

	for ( int i = 0 ; i < MAX_ITEM_TYPES ; i++ )
	{
		if ( m_rgpPlayerItems[ i ] )
		{
			CBasePlayerItem *pPlayerItem = m_rgpPlayerItems[ i ];

			while ( pPlayerItem )
			{
				CBasePlayerWeapon *gun;

				gun = (CBasePlayerWeapon *)pPlayerItem->GetWeaponPtr();

				if ( gun && gun->UseDecrement() )
				{
					gun->m_flNextPrimaryAttack		= std::max( gun->m_flNextPrimaryAttack - gpGlobals->frametime, -1.0f );
					gun->m_flNextSecondaryAttack	= std::max( gun->m_flNextSecondaryAttack - gpGlobals->frametime, -0.001f );

					if ( gun->m_flTimeWeaponIdle != 1000 )
					{
						gun->m_flTimeWeaponIdle		= std::max( gun->m_flTimeWeaponIdle - gpGlobals->frametime, -0.001f );
					}
				}

				pPlayerItem = pPlayerItem->m_pNext;
			}
		}
	}

	m_flNextAttack -= gpGlobals->frametime;
	if ( m_flNextAttack < -0.001 )
		m_flNextAttack = -0.001;

#endif

	m_afButtonLast = pev->button;
	m_iGaitsequence = pev->gaitsequence;
	StudioProcessGait();
}

BOOL IsSpawnPointValid( CBaseEntity *pPlayer, CBaseEntity *pSpot )
{
	if ( !pSpot->IsTriggered( pPlayer ) )
	{
		return FALSE;
	}

	CBaseEntity *ent = UTIL_FindEntityInSphere( NULL, pSpot->pev->origin, 64 );
	while ( ent )
	{
		// if ent is a client, don't spawn on 'em
		if ( ent->IsPlayer() && ent != pPlayer )
			return FALSE;
		ent = UTIL_FindEntityInSphere( ent, pSpot->pev->origin, 64 );
	}

	return TRUE;
}

CBaseEntity *g_pLastSpawn;
CBaseEntity *g_pLastCTSpawn;
CBaseEntity *g_pLastTerroristSpawn;

struct ZombieSpawn
{
	CBaseEntity *entity;
	CountdownTimer useableTimer;
};

static ZombieSpawn zombieSpawn[256];
static int zombieSpawnCount;

inline int FNullEnt( CBaseEntity *ent )
{
	return !ent || FNullEnt( ent->edict() );
}

void InitZombieSpawns( void )
{
	zombieSpawnCount = 0;
	g_pSelectedZombieSpawn = NULL;

	CBaseEntity *spot = UTIL_FindEntityByClassname( NULL, "info_player_start" );
	while ( spot )
	{
		if ( spot->pev->origin != Vector( 0, 0, 0 ) )
		{
			zombieSpawn[zombieSpawnCount].entity = spot;
			zombieSpawn[zombieSpawnCount].useableTimer.Invalidate();
			++zombieSpawnCount;
		}
		spot = UTIL_FindEntityByClassname( spot, "info_player_start" );
	}
}

CBaseEntity *FindZombieSpawn( CBaseEntity *player, bool forceSpawn )
{
	// Both servers return NULL in the supplied mode.
	return NULL;
}

edict_t *EntSelectSpawnPoint( CBaseEntity *pPlayer )
{
	CBaseEntity *pSpot;
	edict_t		*player;

	player = pPlayer->edict();

	if (g_pGameRules->IsCoOp())
	{
		pSpot = UTIL_FindEntityByClassname( g_pLastSpawn, "info_player_coop");
		if ( !FNullEnt(pSpot) )
			goto ReturnSpot;
		pSpot = UTIL_FindEntityByClassname( g_pLastSpawn, "info_player_start");
		if ( !FNullEnt(pSpot) )
			goto ReturnSpot;
	}
	else if ( g_pGameRules->IsDeathmatch() && ((CBasePlayer *)pPlayer)->m_bIsVIP )
	{
		pSpot = UTIL_FindEntityByClassname( NULL, "info_vip_start" );
		if ( !FNullEnt( pSpot ) )
			goto ReturnSpot;
		goto SelectCT;
	}
	else if ( g_pGameRules->IsDeathmatch() && ((CBasePlayer *)pPlayer)->m_iTeam == CT )
	{
SelectCT:
		// Inferred fallback in the gap before the regular spawn search.
		if ( IsZombieGame() )
		{
			pSpot = FindZombieSpawn( pPlayer, false );
			if ( pSpot )
				goto ReturnSpot;
		}

		pSpot = UTIL_FindEntityByClassname( g_pLastCTSpawn, "info_player_start" );
		if ( FNullEnt( pSpot ) )
			pSpot = UTIL_FindEntityByClassname( pSpot, "info_player_start" );

		CBaseEntity *pFirstSpot = pSpot;

		do
		{
			if ( pSpot )
			{
				if ( IsSpawnPointValid( pPlayer, pSpot ) )
				{
					if ( pSpot->pev->origin == Vector( 0, 0, 0 ) )
					{
						pSpot = UTIL_FindEntityByClassname( pSpot, "info_player_start" );
						continue;
					}

					goto ReturnSpot;
				}
			}

			pSpot = UTIL_FindEntityByClassname( pSpot, "info_player_start" );
		} while ( pSpot != pFirstSpot );

		if ( !FNullEnt( pSpot ) )
		{
			CBaseEntity *ent = UTIL_FindEntityInSphere( NULL, pSpot->pev->origin, 64 );
			while ( ent )
			{
				if ( ent->IsPlayer() && !(ent->edict() == player) )
					ent->TakeDamage( VARS(INDEXENT(0)), VARS(INDEXENT(0)), 200, DMG_GENERIC );
				ent = UTIL_FindEntityInSphere( ent, pSpot->pev->origin, 64 );
			}
			goto ReturnSpot;
		}
	}
	else if ( g_pGameRules->IsDeathmatch() && ((CBasePlayer *)pPlayer)->m_iTeam == TERRORIST )
	{
		pSpot = UTIL_FindEntityByClassname( g_pLastTerroristSpawn, "info_player_deathmatch" );
		if ( FNullEnt( pSpot ) )
			pSpot = UTIL_FindEntityByClassname( pSpot, "info_player_deathmatch" );

		CBaseEntity *pFirstSpot = pSpot;

		do
		{
			if ( pSpot )
			{
				if ( IsSpawnPointValid( pPlayer, pSpot ) )
				{
					if ( pSpot->pev->origin == Vector( 0, 0, 0 ) )
					{
						pSpot = UTIL_FindEntityByClassname( pSpot, "info_player_deathmatch" );
						continue;
					}

					goto ReturnSpot;
				}
			}

			pSpot = UTIL_FindEntityByClassname( pSpot, "info_player_deathmatch" );
		} while ( pSpot != pFirstSpot );

		if ( !FNullEnt( pSpot ) )
		{
			CBaseEntity *ent = UTIL_FindEntityInSphere( NULL, pSpot->pev->origin, 64 );
			while ( ent )
			{
				if ( ent->IsPlayer() && !(ent->edict() == player) )
					ent->TakeDamage( VARS(INDEXENT(0)), VARS(INDEXENT(0)), 200, DMG_GENERIC );
				ent = UTIL_FindEntityInSphere( ent, pSpot->pev->origin, 64 );
			}
			goto ReturnSpot;
		}
	}

	if ( FStringNull( gpGlobals->startspot ) || !strlen(STRING(gpGlobals->startspot)))
	{
		pSpot = UTIL_FindEntityByClassname(NULL, "info_player_deathmatch");
		if ( !FNullEnt(pSpot) )
			goto ReturnSpot;
	}
	else
	{
		pSpot = UTIL_FindEntityByTargetname( NULL, STRING(gpGlobals->startspot) );
		if ( !FNullEnt(pSpot) )
			goto ReturnSpot;
	}

ReturnSpot:
	if ( FNullEnt( pSpot ) )
	{
		ALERT(at_error, "PutClientInServer: no info_player_start on level");
		return INDEXENT(0);
	}

	if ( ((CBasePlayer *)pPlayer)->m_iTeam == TERRORIST )
		g_pLastTerroristSpawn = pSpot;
	else
		g_pLastCTSpawn = pSpot;
	return pSpot->edict();
}

inline void SetScoreAttrib( CBasePlayer *dest, CBasePlayer *src )
{
	int attributes = src->pev->deadflag != DEAD_NO ? 1 : 0;
	if ( src->m_bHasC4 )
		attributes |= 2;
	if ( src->m_bIsVIP )
		attributes |= 4;
	if ( src->m_bHasDefuser )
		attributes |= 8;

	if ( gmsgScoreAttrib )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgScoreAttrib, NULL, dest->edict() );
			WRITE_BYTE( src->entindex() );
			WRITE_BYTE( attributes );
		MESSAGE_END();
	}
}

void CBasePlayer::Spawn( void )
{
	m_iGaitsequence = 0;
	m_flGaitframe = 0;
	m_flGaityaw = 0;
	m_prevgaitorigin = Vector( 0, 0, 0 );
	m_flGaitMovement = 0;
	m_progressStart = 0;
	m_progressEnd = 0;

	MAKE_STRING_CLASS( "player", pev );
	pev->health = 100;
	if ( !m_bNotKilled )
	{
		pev->armorvalue = 0;
		m_iKevlar = 0;
	}
	pev->maxspeed = 1000;
	pev->takedamage = DAMAGE_AIM;
	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_WALK;
	pev->max_health = pev->health;
	pev->flags &= FL_PROXY;
	pev->flags |= FL_CLIENT;
	pev->air_finished = gpGlobals->time + 12;
	pev->dmg = 2;
	pev->effects = 0;
	pev->deadflag = DEAD_NO;
	pev->dmg_take = 0;
	pev->dmg_save = 0;
	m_bitsHUDDamage = -1;
	m_bitsDamageType = 0;
	m_afPhysicsFlags = 0;
	m_fLongJump = FALSE;
	m_iClientFOV = 0;
	m_pentCurBombTarget = NULL;

	if ( m_bOwnsShield )
		pev->gamestate = 0;
	else
		pev->gamestate = 1;

	ResetStamina();

	pev->friction = 1;
	pev->gravity = 1;
	g_engfuncs.pfnSetPhysicsKeyValue( edict(), "slj", "0" );
	g_engfuncs.pfnSetPhysicsKeyValue( edict(), "hl", "1" );

	m_hintMessageQueue.Reset();

	m_flVelocityModifier = 1;
	m_iLastZoom = 90;
	m_flLastTalk = 0;
	m_flIdleCheckTime = 0;
	m_flRadioTime = 0;
	m_iRadioMessages = 60;
	m_bHasC4 = false;
	m_bKilledByBomb = false;
	m_bKilledByGrenade = false;
	m_flDisplayHistory &= ~0x1442;
	m_tmHandleSignals = 0;
	m_fCamSwitch = 0;
	m_iChaseTarget = 1;
	m_bEscaped = false;
	m_tmNextRadarUpdate = gpGlobals->time;
	m_tmNextAccountHealthUpdate = gpGlobals->time;
	m_vLastOrigin = Vector( 0, 0, 0 );
	m_iCurrentKickVote = 0;
	m_flNextVoteTime = 0;
	m_bJustKilledTeammate = false;
	SET_VIEW( edict(), edict() );
	m_hObserverTarget = NULL;
	pev->iuser1 = pev->iuser2 = pev->iuser3 = 0;
	m_flLastFired = -15;
	m_bHeadshotKilled = false;
	m_bReceivesNoMoneyNextRound = false;
	m_bShieldDrawn = false;
	m_blindUntilTime = 0;
	m_blindStartTime = 0;
	m_blindHoldTime = 0;
	m_blindFadeTime = 0;
	m_blindAlpha = 0;
	m_canSwitchObserverModes = true;
	m_lastLocation[0] = '\0';

	m_bitsDamageType &= ~( DMG_DROWN | DMG_DROWNRECOVER );
	m_rgbTimeBasedDamage[itbd_DrownRecover] = 0;
	m_idrowndmg = 0;
	m_idrownrestored = 0;

	if ( m_iObserverC4State )
	{
		m_iObserverC4State = 0;
		MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pev );
			WRITE_BYTE( 0 );
			WRITE_STRING( "c4" );
		MESSAGE_END();
	}

	if ( m_bObserverHasDefuser )
	{
		m_bObserverHasDefuser = false;
		MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pev );
			WRITE_BYTE( 0 );
			WRITE_STRING( "defuser" );
		MESSAGE_END();
	}

	MESSAGE_BEGIN( MSG_ONE, SVC_ROOMTYPE, NULL, pev );
		WRITE_SHORT( CVAR_GET_FLOAT( "room_type" ) );
	MESSAGE_END();

	m_bCanShoot = !g_pGameRules->IsFreezePeriod();
	m_SbarString0[0] = '\0';
	++m_iNumSpawns;

	int i;
	for ( i = 0; i < 20; ++i )
		m_vRecentPath[i] = Vector( 0, 0, 0 );

	if ( m_pActiveItem && !pev->viewmodel )
	{
		if ( m_pActiveItem->m_iId == WEAPON_AWP )
			pev->viewmodel = MAKE_STRING( "models/v_awp.mdl" );
		else if ( m_pActiveItem->m_iId == WEAPON_G3SG1 )
			pev->viewmodel = MAKE_STRING( "models/v_g3sg1.mdl" );
		else if ( m_pActiveItem->m_iId == WEAPON_SCOUT )
			pev->viewmodel = MAKE_STRING( "models/v_scout.mdl" );
		else if ( m_pActiveItem->m_iId == WEAPON_SG550 )
			pev->viewmodel = MAKE_STRING( "models/v_sg550.mdl" );
	}

	m_iFOV = 90;
	m_flNextDecalTime = 0;
	m_flgeigerDelay = gpGlobals->time + 2;
	m_flTimeStepSound = 0;
	m_iStepLeft = 0;
	m_flFieldOfView = 0.5;
	m_bloodColor = BLOOD_COLOR_RED;
	m_flNextAttack = 0;
	StartSneaking();

	m_iFlashBattery = 99;
	m_flFlashLightTime = 1;

	if ( m_bHasDefuser )
		pev->body = 1;
	else
		pev->body = 0;

	if ( m_bMissionBriefing )
	{
		RemoveLevelText();
		m_bMissionBriefing = false;
	}

	m_flFallVelocity = 0;
	if ( !g_skipCareerInitialSpawn )
		g_pGameRules->GetPlayerSpawnSpot( this );

	if ( !pev->modelindex )
	{
		SET_MODEL( edict(), "models/player.mdl" );
		m_modelIndexPlayer = pev->modelindex;
	}

	pev->sequence = LookupActivity( ACT_IDLE );

	if ( pev->flags & FL_DUCKING )
		UTIL_SetSize( pev, VEC_DUCK_HULL_MIN, Vector( 16, 16, 32 ) );
	else
		UTIL_SetSize( pev, VEC_HULL_MIN, VEC_HULL_MAX );

	pev->view_ofs = Vector( 0, 0, 17 );
	Precache();
	m_HackedGunPos = Vector( 0, 32, 0 );

	if ( m_iPlayerSound == -1 )
		ALERT( at_console, "Couldn't alloc player sound slot!\n" );

	m_fNoPlayerSound = FALSE;
	m_pLastItem = NULL;
	m_fWeapon = FALSE;
	m_pClientActiveItem = NULL;
	m_iClientBattery = -1;
	m_fInitHUD = TRUE;

	m_iHideHUD &= ~( HIDEHUD_WEAPONS | HIDEHUD_HEALTH | HIDEHUD_TIMER | HIDEHUD_MONEY );
	if ( !m_bNotKilled )
	{
		m_iClientHideHUD = -1;
		for ( i = 0; i < MAX_AMMO_SLOTS; i++ )
			m_rgAmmo[i] = 0;
		m_bHasPrimary = false;
		m_bHasNightVision = false;
		SendItemStatus( this );
	}
	else
	{
		for ( i = 0; i < MAX_AMMO_SLOTS; i++ )
			m_rgAmmoLast[i] = -1;
	}

	MESSAGE_BEGIN( MSG_ONE, gmsgNVGToggle, NULL, pev );
		WRITE_BYTE( 0 );
	MESSAGE_END();
	m_bNightVisionOn = false;

	for ( i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBasePlayer *pObserver = (CBasePlayer *)UTIL_PlayerByIndex( i );
		if ( pObserver && pObserver->IsObservingPlayer( this ) )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgNVGToggle, NULL, pObserver->pev );
				WRITE_BYTE( 0 );
			MESSAGE_END();
			pObserver->m_bNightVisionOn = false;
		}
	}

	m_lastx = m_lasty = 0;
	g_pGameRules->PlayerSpawn( this );
	m_bNotKilled = true;
	m_bIsDefusing = false;
	SetProgressBarTime( 0 );
	ResetMaxSpeed();

	UTIL_SetOrigin( pev, pev->origin );

	if ( m_bIsVIP )
	{
		m_iKevlar = 2;
		pev->armorvalue = 200;
		HintMessage( "#Hint_you_are_the_vip", TRUE, TRUE );
	}

	SetScoreboardAttributes( NULL );

	MESSAGE_BEGIN( MSG_ALL, gmsgTeamInfo );
		WRITE_BYTE( entindex() );
		if ( m_iTeam == CT )
			WRITE_STRING( "CT" );
		else if ( m_iTeam == TERRORIST )
			WRITE_STRING( "TERRORIST" );
		else if ( m_iTeam == SPECTATOR )
			WRITE_STRING( "SPECTATOR" );
		else
			WRITE_STRING( "UNASSIGNED" );
	MESSAGE_END();

	UpdateLocation( true );

	MESSAGE_BEGIN( MSG_ALL, gmsgScoreInfo );
		WRITE_BYTE( ENTINDEX( edict() ) );
		WRITE_SHORT( pev->frags );
		WRITE_SHORT( m_iDeaths );
		WRITE_SHORT( 0 );
		WRITE_SHORT( m_iTeam );
	MESSAGE_END();

	if ( m_bHasChangedName )
	{
		char *infobuffer = g_engfuncs.pfnGetInfoKeyBuffer( edict() );
		if ( !FStrEq( m_szNewName, g_engfuncs.pfnInfoKeyValue( infobuffer, "name" ) ) )
			g_engfuncs.pfnSetClientKeyValue( entindex(), infobuffer, "name", m_szNewName );
		m_bHasChangedName = false;
		m_szNewName[0] = '\0';
	}

	UTIL_ScreenFade( this, Vector( 0, 0, 0 ), 0.001, 0, 0, 0 );
	SyncRoundTimer();

	if ( TheBots )
		TheBots->OnEvent( EVENT_PLAYER_SPAWNED, this );

	sv_aim = CVAR_GET_POINTER( "sv_aim" );
	m_allowAutoFollowTime = 0;

	for ( i = 0; i < ARRAYSIZE(m_flLastCommandTime); ++i )
		m_flLastCommandTime[i] = -1;
}

void CBasePlayer::Precache( void )
{
	// in the event that the player JUST spawned, and the level node graph
	// was loaded, fix all of the node graph pointers before the game starts.

	// !!!BUGBUG - now that we have multiplayer, this needs to be moved!
	if ( WorldGraph.m_fGraphPresent && !WorldGraph.m_fGraphPointersSet )
	{
		if ( !WorldGraph.FSetGraphPointers() )
		{
			ALERT ( at_console, "**Graph pointers were not set!\n");
		}
		else
		{
			ALERT ( at_console, "**Graph Pointers Set!\n" );
		}
	}

	// SOUNDS / MODELS ARE PRECACHED in ClientPrecache() (game specific)
	// because they need to precache before any clients have connected

	// init geiger counter vars during spawn and each time
	// we cross a level transition

	m_flgeigerRange = 1000;
	m_igeigerRangePrev = 1000;

	m_bitsDamageType = 0;
	m_bitsHUDDamage = -1;

	m_iClientBattery = -1;

	m_iTrain = TRAIN_NEW;

	// Make sure any necessary user messages have been registered
	LinkUserMessages();

	m_iUpdateTime = 5;  // won't update for 1/2 a second

	if ( gInitHUD )
		m_fInitHUD = TRUE;
}

int CBasePlayer::Save( CSave &save )
{
	if ( !CBaseMonster::Save(save) )
		return 0;

	return save.WriteFields( "PLAYER", this, m_playerSaveData, ARRAYSIZE(m_playerSaveData) );
}

void CBasePlayer::SetScoreboardAttributes( CBasePlayer *destination )
{
	if ( destination )
	{
		SetScoreAttrib( destination, this );
		return;
	}

	for ( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBasePlayer *player = static_cast<CBasePlayer *>( UTIL_PlayerByIndex( i ) );
		if ( player && !FNullEnt( player->edict() ) )
			SetScoreAttrib( player, this );
	}
}

void CBasePlayer::RenewItems(void)
{

}

int CBasePlayer::Restore( CRestore &restore )
{
	if ( !CBaseMonster::Restore(restore) )
		return 0;

	int status = restore.ReadFields( "PLAYER", this, m_playerSaveData, ARRAYSIZE(m_playerSaveData) );

	SAVERESTOREDATA *pSaveData = (SAVERESTOREDATA *)gpGlobals->pSaveData;
	// landmark isn't present.
	if ( !pSaveData->fUseLandmark )
	{
		ALERT( at_console, "No Landmark:%s\n", pSaveData->szLandmarkName );

		// default to normal spawn
		edict_t* pentSpawnSpot = EntSelectSpawnPoint( this );
		pev->origin = VARS(pentSpawnSpot)->origin + Vector(0,0,1);
		pev->angles = VARS(pentSpawnSpot)->angles;
	}
	pev->v_angle.z = 0;	// Clear out roll
	pev->angles = pev->v_angle;

	pev->fixangle = TRUE;           // turn this way immediately

// Copied from spawn() for now
	m_bloodColor	= BLOOD_COLOR_RED;

	m_modelIndexPlayer = pev->modelindex;

	if ( FBitSet(pev->flags, FL_DUCKING) )
	{
		// Use the crouch HACK
		//FixPlayerCrouchStuck( edict() );
		// Don't need to do this with new player prediction code.
		UTIL_SetSize(pev, VEC_DUCK_HULL_MIN, Vector( 16, 16, 32 ));
	}
	else
	{
		UTIL_SetSize(pev, VEC_HULL_MIN, VEC_HULL_MAX);
	}

	RenewItems();
	TabulateAmmo();

	m_flDisplayHistory &= ~0x6F8BBC;
	SetScoreboardAttributes( NULL );
	return status;
}

void CBasePlayer::Reset( void )
{
	pev->frags = 0;
	m_iDeaths = 0;
	m_iAccount = 0;
	AddAccount( 0, false );
	m_bNotKilled = false;

	RemoveShield();
	CheckStartMoney();
	AddAccount( (int)startmoney.value, true );

	MESSAGE_BEGIN( MSG_ALL, gmsgScoreInfo );
		WRITE_BYTE( ENTINDEX( edict() ) );
		WRITE_SHORT( 0 );
		WRITE_SHORT( 0 );
		WRITE_SHORT( 0 );
		WRITE_SHORT( m_iTeam );
	MESSAGE_END();
}

void CBasePlayer::SelectNextItem( int iItem )
{
	CBasePlayerItem *pItem;

	pItem = m_rgpPlayerItems[ iItem ];

	if (!pItem)
		return;

	if (pItem == m_pActiveItem)
	{
		// select the next one in the chain
		pItem = m_pActiveItem->m_pNext;
		if (! pItem)
		{
			return;
		}

		CBasePlayerItem *pLast;
		pLast = pItem;
		while (pLast->m_pNext)
			pLast = pLast->m_pNext;

		// relink chain
		pLast->m_pNext = m_pActiveItem;
		m_pActiveItem->m_pNext = NULL;
		m_rgpPlayerItems[ iItem ] = pItem;
	}

	ResetAutoaim( );

	// FIX, this needs to queue them up and delay
	if (m_pActiveItem)
	{
		m_pActiveItem->Holster( );
	}

	if ( HasShield() )
	{
		CBasePlayerWeapon *pWeapon = (CBasePlayerWeapon *)m_pActiveItem;
		pWeapon->m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
		m_bShieldDrawn = false;
	}

	m_pLastItem = m_pActiveItem;
	m_pActiveItem = pItem;

	if ( m_pActiveItem )
	{
		UpdateShieldCrosshair( true );
		m_pActiveItem->Deploy();
		m_pActiveItem->UpdateItemInfo();
		ResetMaxSpeed();
	}
}

void CBasePlayer::SelectItem(const char *pstr)
{
	if (!pstr)
		return;

	CBasePlayerItem *pItem = NULL;

	for (int i = 0; i < MAX_ITEM_TYPES; i++)
	{
		if (m_rgpPlayerItems[i])
		{
			pItem = m_rgpPlayerItems[i];

			while (pItem)
			{
				if (FClassnameIs(pItem->pev, pstr))
					break;
				pItem = pItem->m_pNext;
			}
		}

		if (pItem)
			break;
	}

	if (!pItem)
		return;

	if (pItem == m_pActiveItem)
		return;

	ResetAutoaim( );

	// FIX, this needs to queue them up and delay
	if (m_pActiveItem)
		m_pActiveItem->Holster( );

	m_pLastItem = m_pActiveItem;
	m_pActiveItem = pItem;
	if ( m_pActiveItem )
	{
		CBasePlayerWeapon *pWeapon = (CBasePlayerWeapon *)m_pActiveItem;
		pWeapon->m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
		m_bShieldDrawn = false;

		UpdateShieldCrosshair( true );
		m_pActiveItem->Deploy();
		m_pActiveItem->UpdateItemInfo();
		ResetMaxSpeed();
	}
}

void CBasePlayer::SelectLastItem(void)
{
	if ( m_pActiveItem && !m_pActiveItem->CanHolster() )
		return;

	if ( !m_pLastItem || m_pLastItem == m_pActiveItem )
	{
		for ( int i = 1; i <= 3; ++i )
		{
			if ( m_rgpPlayerItems[i] && m_rgpPlayerItems[i] != m_pActiveItem )
			{
				m_pLastItem = m_rgpPlayerItems[i];
				break;
			}
		}

		if ( !m_pLastItem || m_pLastItem == m_pActiveItem )
			return;
	}

	ResetAutoaim();

	if ( m_pActiveItem )
		m_pActiveItem->Holster();

	if ( HasShield() )
	{
		CBasePlayerWeapon *pWeapon = (CBasePlayerWeapon *)m_pActiveItem;
		if ( pWeapon )
			pWeapon->m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;

		m_bShieldDrawn = false;
	}

	CBasePlayerItem *pTemp = m_pActiveItem;
	m_pActiveItem = m_pLastItem;
	m_pLastItem = pTemp;

	m_pActiveItem->Deploy();
	m_pActiveItem->UpdateItemInfo();
	UpdateShieldCrosshair( true );
	ResetMaxSpeed();
}

BOOL CBasePlayer::HasWeapons( void )
{
	int i;

	for ( i = 0 ; i < MAX_ITEM_TYPES ; i++ )
	{
		if ( m_rgpPlayerItems[ i ] )
		{
			return TRUE;
		}
	}

	return FALSE;
}

void CBasePlayer::SelectPrevItem( int iItem )
{
}

const char *CBasePlayer::TeamID( void )
{
	if ( pev == NULL )		// Not fully connected yet
		return "";

	// return their team name
	return m_szTeamName;
}

class CSprayCan : public CBaseEntity
{
public:
	void	Spawn ( entvars_t *pevOwner );
	void	Think( void );

	virtual int	ObjectCaps( void ) { return FCAP_DONT_SAVE; }
};

void CSprayCan::Spawn ( entvars_t *pevOwner )
{
	pev->origin = pevOwner->origin + Vector ( 0 , 0 , 32 );
	pev->angles = pevOwner->v_angle;
	pev->owner = ENT(pevOwner);
	pev->frame = 0;

	pev->nextthink = gpGlobals->time + 0.1;
	EMIT_SOUND(ENT(pev), CHAN_VOICE, "player/sprayer.wav", 1, ATTN_NORM);
}

void CSprayCan::Think( void )
{
	TraceResult	tr;
	int playernum;
	int nFrames;
	CBasePlayer *pPlayer;

	pPlayer = (CBasePlayer *)GET_PRIVATE(pev->owner);

	if (pPlayer)
		nFrames = pPlayer->GetCustomDecalFrames();
	else
		nFrames = -1;

	playernum = ENTINDEX(pev->owner);

	// ALERT(at_console, "Spray by player %i, %i of %i\n", playernum, (int)(pev->frame + 1), nFrames);

	UTIL_MakeVectors(pev->angles);
	UTIL_TraceLine ( pev->origin, pev->origin + gpGlobals->v_forward * 128, ignore_monsters, pev->owner, & tr);

	// No customization present.
	if (nFrames == -1)
	{
		UTIL_DecalTrace( &tr, DECAL_LAMBDA6 );
		UTIL_Remove( this );
	}
	else
	{
		UTIL_PlayerDecalTrace( &tr, playernum, pev->frame, TRUE );
		// Just painted last custom frame.
		if ( pev->frame++ >= (nFrames - 1))
			UTIL_Remove( this );
	}

	pev->nextthink = gpGlobals->time + 0.1;
}

class	CBloodSplat : public CBaseEntity
{
public:
	void	Spawn ( entvars_t *pevOwner );
	void	Spray ( void );
};

void CBloodSplat::Spawn ( entvars_t *pevOwner )
{
	pev->origin = pevOwner->origin + Vector ( 0 , 0 , 32 );
	pev->angles = pevOwner->v_angle;
	pev->owner = ENT(pevOwner);

	SetThink ( &CBloodSplat::Spray );
	pev->nextthink = gpGlobals->time + 0.1;
}

void CBloodSplat::Spray ( void )
{
	// These bindings defer call resolution until after Scout orders the functions.
	// Both calls remain direct and the compiler emits no pointer storage.
	static void ( *BloodTrace )( const Vector &, const Vector &, IGNORE_MONSTERS, edict_t *, TraceResult * ) = UTIL_TraceLine;
	static void ( *BloodDecal )( TraceResult *, int ) = UTIL_BloodDecalTrace;

	TraceResult	tr;

	if ( g_Language != LANGUAGE_GERMAN )
	{
		UTIL_MakeVectors(pev->angles);
		BloodTrace( pev->origin, pev->origin + gpGlobals->v_forward * 128, ignore_monsters, pev->owner, &tr );
		BloodDecal( &tr, BLOOD_COLOR_RED );
	}
	SetThink ( &CBloodSplat::SUB_Remove );
	pev->nextthink = gpGlobals->time + 0.1;
}

void CBasePlayer::GiveNamedItem( const char *pszName )
{
	edict_t	*pent;

	int istr = MAKE_STRING(pszName);

	pent = CREATE_NAMED_ENTITY(istr);
	if ( FNullEnt( pent ) )
	{
		ALERT ( at_console, "NULL Ent in GiveNamedItem!\n" );
		return;
	}
	VARS( pent )->origin = pev->origin;
	pent->v.spawnflags |= SF_NORESPAWN;
	pent->v.effects |= EF_NODRAW;

	DispatchSpawn( pent );
	DispatchTouch( pent, ENT( pev ) );
}

//==============================================

CBaseEntity *FindEntityForward( CBaseEntity *pMe )
{
	TraceResult tr;

	UTIL_MakeVectors(pMe->pev->v_angle);
	UTIL_TraceLine(pMe->pev->origin + pMe->pev->view_ofs,pMe->pev->origin + pMe->pev->view_ofs + gpGlobals->v_forward * 8192,dont_ignore_monsters, pMe->edict(), &tr );
	if ( tr.flFraction != 1.0 && !FNullEnt( tr.pHit) )
	{
		CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
		return pHit;
	}
	return NULL;
}

BOOL CBasePlayer::FlashlightIsOn( void )
{
	return FBitSet(pev->effects, EF_DIMLIGHT);
}

void CBasePlayer::FlashlightTurnOn( void )
{
	if ( !g_pGameRules->FAllowFlashlight() )
	{
		return;
	}

	if ( (pev->weapons & (1<<WEAPON_SUIT)) )
	{
		EMIT_SOUND_DYN( ENT(pev), CHAN_ITEM, SOUND_FLASHLIGHT_ON, 1.0, ATTN_NORM, 0, PITCH_NORM );
		SetBits(pev->effects, EF_DIMLIGHT);
		MESSAGE_BEGIN( MSG_ONE, gmsgFlashlight, NULL, pev );
		WRITE_BYTE(1);
		WRITE_BYTE(m_iFlashBattery);
		MESSAGE_END();

		m_flFlashLightTime = FLASH_DRAIN_TIME + gpGlobals->time;

	}
}

void CBasePlayer::FlashlightTurnOff( void )
{
	EMIT_SOUND_DYN( ENT(pev), CHAN_ITEM, SOUND_FLASHLIGHT_OFF, 1.0, ATTN_NORM, 0, PITCH_NORM );
    ClearBits(pev->effects, EF_DIMLIGHT);
	MESSAGE_BEGIN( MSG_ONE, gmsgFlashlight, NULL, pev );
	WRITE_BYTE(0);
	WRITE_BYTE(m_iFlashBattery);
	MESSAGE_END();

	m_flFlashLightTime = FLASH_CHARGE_TIME + gpGlobals->time;

}

void CBasePlayer::ForceClientDllUpdate( void )
{
	m_iClientHealth  = -1;
	m_iClientBattery = -1;
	m_iTrain |= TRAIN_NEW;  // Force new train message.
	m_fWeapon = FALSE;          // Force weapon send
	m_fInitHUD = TRUE;		// Force HUD gmsgResetHUD message

	// Now force all the necessary messages
	//  to be sent.
	UpdateClientData();
	HandleSignals();
}

void CBasePlayer::ImpulseCommands( )
{
	TraceResult	tr;

	PlayerUse();

	int iImpulse = (int)pev->impulse;
	switch (iImpulse)
	{
	case 99:
		{
		int iOn;

		if (!gmsgLogo)
		{
			iOn = 1;
			gmsgLogo = REG_USER_MSG("Logo", 1);
		}
		else
		{
			iOn = 0;
		}

		ASSERT( gmsgLogo > 0 );

		MESSAGE_BEGIN( MSG_ONE, gmsgLogo, NULL, pev );
			WRITE_BYTE(iOn);
		MESSAGE_END();

		if(!iOn)
			gmsgLogo = 0;
		break;
		}
	case 100:

		if ( FlashlightIsOn() )
		{
			FlashlightTurnOff();
		}
		else
		{
			FlashlightTurnOn();
		}
		break;

	case	201:

		if ( gpGlobals->time < m_flNextDecalTime )
		{
			break;
		}

		UTIL_MakeVectors(pev->v_angle);
		UTIL_TraceLine ( pev->origin + pev->view_ofs, pev->origin + pev->view_ofs + gpGlobals->v_forward * 128, ignore_monsters, ENT(pev), & tr);

		if ( tr.flFraction != 1.0 )
		{
			m_flNextDecalTime = gpGlobals->time + CVAR_GET_FLOAT( "decalfrequency" );
			CSprayCan *pCan = GetClassPtr((CSprayCan *)NULL);
			pCan->Spawn( pev );
		}

		break;

	default:

		CheatImpulseCommands( iImpulse );
		break;
	}

	pev->impulse = 0;
}

void CBasePlayer::CheatImpulseCommands( int iImpulse )
{
#if !defined( HLDEMO_BUILD )
	if ( CVAR_GET_FLOAT( "sv_cheats" ) == 0.0 )
	{
		return;
	}

	CBaseEntity *pEntity;
	TraceResult tr;

	switch ( iImpulse )
	{
	case 76:
		{
			if (!giPrecacheGrunt)
			{
				giPrecacheGrunt = 1;
				ALERT(at_console, "You must now restart to use Grunt-o-matic.\n");
			}
			else
			{
				UTIL_MakeVectors( Vector( 0, pev->v_angle.y, 0 ) );
				Create("monster_human_grunt", pev->origin + gpGlobals->v_forward * 128, pev->angles);
			}
			break;
		}

	case 101:
		gEvilImpulse101 = TRUE;
		AddAccount( 16000, true );
		ALERT( at_console, "Crediting %s with $16000\n", STRING( pev->netname ) );
		break;

	case 102:

		CGib::SpawnRandomGibs( pev, 1, 1 );
		break;

	case 103:

		pEntity = FindEntityForward( this );
		if ( pEntity )
		{
			CBaseMonster *pMonster = pEntity->MyMonsterPointer();
			if ( pMonster )
				pMonster->ReportAIState();
		}
		break;

	case 104:

		gGlobalState.DumpGlobals();
		break;

	case 105:
		{
			if ( m_fNoPlayerSound )
			{
				ALERT ( at_console, "Player is audible\n" );
				m_fNoPlayerSound = FALSE;
			}
			else
			{
				ALERT ( at_console, "Player is silent\n" );
				m_fNoPlayerSound = TRUE;
			}
			break;
		}

	case 106:

		pEntity = FindEntityForward( this );
		if ( pEntity )
		{
			ALERT ( at_console, "Classname: %s", STRING( pEntity->pev->classname ) );

			if ( !FStringNull ( pEntity->pev->targetname ) )
			{
				ALERT ( at_console, " - Targetname: %s\n", STRING( pEntity->pev->targetname ) );
			}
			else
			{
				ALERT ( at_console, " - TargetName: No Targetname\n" );
			}

			ALERT ( at_console, "Model: %s\n", STRING( pEntity->pev->model ) );
			if ( pEntity->pev->globalname )
				ALERT ( at_console, "Globalname: %s\n", STRING( pEntity->pev->globalname ) );
		}
		break;

	case 107:
		{
			TraceResult tr;

			edict_t		*pWorld = g_engfuncs.pfnPEntityOfEntIndex( 0 );

			Vector start = pev->origin + pev->view_ofs;
			Vector end = start + gpGlobals->v_forward * 1024;
			UTIL_TraceLine( start, end, ignore_monsters, edict(), &tr );
			if ( tr.pHit )
				pWorld = tr.pHit;
			const char *pTextureName = TRACE_TEXTURE( pWorld, start, end );
			if ( pTextureName )
				ALERT( at_console, "Texture: %s\n", pTextureName );
		}
		break;
	case 195:
		{
			Create("node_viewer_fly", pev->origin, pev->angles);
		}
		break;
	case 196:
		{
			Create("node_viewer_large", pev->origin, pev->angles);
		}
		break;
	case 197:
		{
			Create("node_viewer_human", pev->origin, pev->angles);
		}
		break;
	case 199:
		{
			ALERT ( at_console, "%d\n", WorldGraph.FindNearestNode ( pev->origin, bits_NODE_LAND ) );
			WorldGraph.ShowNodeConnections ( WorldGraph.FindNearestNode ( pev->origin, bits_NODE_LAND ) );
		}
		break;
	case 202:
		UTIL_MakeVectors(pev->v_angle);
		UTIL_TraceLine ( pev->origin + pev->view_ofs, pev->origin + pev->view_ofs + gpGlobals->v_forward * 128, ignore_monsters, ENT(pev), & tr);

		if ( tr.flFraction != 1.0 )
		{
			CBloodSplat *pBlood = GetClassPtr((CBloodSplat *)NULL);
			pBlood->Spawn( pev );
		}
		break;
	case 203:
		pEntity = FindEntityForward( this );
		if ( pEntity )
		{
			if ( pEntity->pev->takedamage )
				pEntity->SetThink(&CBaseEntity::SUB_Remove);
		}
		break;

	case 204:
		UTIL_BloodDrips( pev->origin, Vector( 0, 0, 1 ), BLOOD_COLOR_RED, 2000 );

		TraceResult tr;
		Vector dir;
		for ( int r = 1; r <= 3; ++r )
		{
			float bloodRange = r * 50.0f;
			for ( int i = 0; i < 50; ++i )
			{
				dir.x = RANDOM_FLOAT( -1, 1 );
				dir.y = RANDOM_FLOAT( -1, 1 );
				dir.z = RANDOM_FLOAT( -1, 1 );
				if ( dir.x == 0 && dir.y == 0 && dir.z == 0 )
					dir.z = -1;
				else
					dir.NormalizeInPlace();

				UTIL_TraceLine( pev->origin + pev->view_ofs, pev->origin + pev->view_ofs + dir * bloodRange,
					ignore_monsters, ENT( pev ), &tr );
				if ( tr.flFraction < 1.0f )
					UTIL_BloodDecalTrace( &tr, BLOOD_COLOR_RED );
			}
		}
		break;
	}
#endif
}

static void OLD_CheckBuyZone( CBasePlayer *player )
{
	const char *pszSpawnClass = NULL;
	switch ( player->m_iTeam )
	{
	case TERRORIST:
		pszSpawnClass = "info_player_deathmatch";
		break;
	case CT:
		pszSpawnClass = "info_player_start";
		break;
	default:
		return;
	}

	CBaseEntity *pSpot = UTIL_FindEntityByClassname( NULL, pszSpawnClass );
	while ( pSpot )
	{
		if ( (pSpot->pev->origin - player->pev->origin).Length() < 200 )
		{
			player->m_signals.Signal( SIGNAL_BUY );
			return;
		}
		pSpot = UTIL_FindEntityByClassname( pSpot, pszSpawnClass );
	}
}

static void OLD_CheckBombTarget( CBasePlayer *player )
{
	CBaseEntity *pSpot = UTIL_FindEntityByClassname( NULL, "info_bomb_target" );
	while ( pSpot )
	{
		if ( (pSpot->pev->origin - player->pev->origin).Length() <= 256 )
		{
			player->m_signals.Signal( SIGNAL_BOMB );
			return;
		}
		pSpot = UTIL_FindEntityByClassname( pSpot, "info_bomb_target" );
	}
}

static void OLD_CheckRescueZone( CBasePlayer *player )
{
	CBaseEntity *pSpot = UTIL_FindEntityByClassname( NULL, "info_hostage_rescue" );
	while ( pSpot )
	{
		if ( (pSpot->pev->origin - player->pev->origin).Length() <= 256 )
		{
			player->m_signals.Signal( SIGNAL_RESCUE );
			return;
		}
		pSpot = UTIL_FindEntityByClassname( pSpot, "info_hostage_rescue" );
	}
}

void CBasePlayer::HandleSignals( void )
{
	if ( g_pGameRules->IsMultiplayer() )
	{
		CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;
		if ( !mp->m_bMapHasBuyZone )
			OLD_CheckBuyZone( this );
		if ( !mp->m_bMapHasBombZone )
			OLD_CheckBombTarget( this );
		if ( !mp->m_bMapHasRescueZone )
			OLD_CheckRescueZone( this );
	}

	int changed = m_signals.Update();
	int state = m_signals.GetState();

	if ( changed & SIGNAL_BUY )
	{
		if ( state & SIGNAL_BUY )
			BuyZoneIcon_Set( this );
		else
			BuyZoneIcon_Clear( this );
	}

	if ( changed & SIGNAL_BOMB )
	{
		if ( state & SIGNAL_BOMB )
			BombTargetFlash_Set( this );
		else
			BombTargetFlash_Clear( this );
	}

	if ( changed & SIGNAL_RESCUE )
	{
		if ( state & SIGNAL_RESCUE )
			RescueZoneIcon_Set( this );
		else
			RescueZoneIcon_Clear( this );
	}

	if ( changed & SIGNAL_ESCAPE )
	{
		if ( state & SIGNAL_ESCAPE )
			EscapeZoneIcon_Set( this );
		else
			EscapeZoneIcon_Clear( this );
	}

	if ( changed & SIGNAL_VIPSAFETY )
	{
		if ( state & SIGNAL_VIPSAFETY )
			VIP_SafetyZoneIcon_Set( this );
		else
			VIP_SafetyZoneIcon_Clear( this );
	}
}

int CBasePlayer::AddPlayerItem( CBasePlayerItem *pItem )
{
	CBasePlayerItem *pInsert;

	pInsert = m_rgpPlayerItems[pItem->iItemSlot()];

	while (pInsert)
	{
		if (FClassnameIs( pInsert->pev, STRING( pItem->pev->classname) ))
		{
			if (pItem->AddDuplicate( pInsert ))
			{
				g_pGameRules->PlayerGotWeapon ( this, pItem );
				pItem->CheckRespawn();

				// ugly hack to update clip w/o an update clip message
				pInsert->UpdateItemInfo( );
				if (m_pActiveItem)
					m_pActiveItem->UpdateItemInfo( );

				pItem->Kill( );
			}
			else if (gEvilImpulse101)
			{
				// FIXME: remove anyway for deathmatch testing
				pItem->Kill( );
			}
			return FALSE;
		}
		pInsert = pInsert->m_pNext;
	}

	if (pItem->AddToPlayer( this ))
	{
		g_pGameRules->PlayerGotWeapon( this, pItem );
		if ( pItem->iItemSlot() == PRIMARY_WEAPON_SLOT )
			m_bHasPrimary = true;

		pItem->CheckRespawn();

		pItem->m_pNext = m_rgpPlayerItems[pItem->iItemSlot()];
		m_rgpPlayerItems[pItem->iItemSlot()] = pItem;

		if ( m_bOwnsShield )
			pev->gamestate = 0;

		if ( g_pGameRules->FShouldSwitchWeapon( this, pItem ) && !m_bShieldDrawn )
		{
			SwitchWeapon( pItem );
		}

		return TRUE;
	}
	else if (gEvilImpulse101)
	{
		// FIXME: remove anyway for deathmatch testing
		pItem->Kill( );
	}
	return FALSE;
}

int CBasePlayer::RemovePlayerItem( CBasePlayerItem *pItem )
{
	if (m_pActiveItem == pItem)
	{
		ResetAutoaim( );
		pItem->pev->nextthink = 0;// crowbar may be trying to swing again, etc.
		pItem->SetThink( NULL );
		m_pActiveItem = NULL;
		pev->viewmodel = 0;
		pev->weaponmodel = 0;
	}
	if ( m_pLastItem == pItem )
		m_pLastItem = NULL;

	CBasePlayerItem *pPrev = m_rgpPlayerItems[pItem->iItemSlot()];

	if (pPrev == pItem)
	{
		m_rgpPlayerItems[pItem->iItemSlot()] = pItem->m_pNext;
		return TRUE;
	}
	else
	{
		while (pPrev && pPrev->m_pNext != pItem)
		{
			pPrev = pPrev->m_pNext;
		}
		if (pPrev)
		{
			pPrev->m_pNext = pItem->m_pNext;
			return TRUE;
		}
	}
	return FALSE;
}

int CBasePlayer::GiveAmmo( int iCount, char *szName, int iMax )
{
	if ( pev->flags & FL_SPECTATOR )
		return -1;

	if ( !szName )
	{
		// no ammo.
		return -1;
	}

	if ( !g_pGameRules->CanHaveAmmo( this, szName, iMax ) )
	{
		// game rules say I can't have any more of this ammo type.
		return -1;
	}

	int i = 0;

	i = GetAmmoIndex( szName );

	if ( i < 0 || i >= MAX_AMMO_SLOTS )
		return -1;

	int iAdd = min( iCount, iMax - m_rgAmmo[i] );
	if ( iAdd < 1 )
		return i;

	m_rgAmmo[ i ] += iAdd;

	if ( gmsgAmmoPickup )  // make sure the ammo messages have been linked first
	{
		// Send the message that ammo has been picked up
		MESSAGE_BEGIN( MSG_ONE, gmsgAmmoPickup, NULL, pev );
			WRITE_BYTE( GetAmmoIndex(szName) );		// ammo ID
			WRITE_BYTE( iAdd );		// amount
		MESSAGE_END();
	}

	TabulateAmmo();

	return i;
}

void CBasePlayer::ItemPreFrame()
{
#if defined( CLIENT_WEAPONS )
    if ( m_flNextAttack > 0 )
#else
    if ( gpGlobals->time < m_flNextAttack )
#endif
	{
		return;
	}

	if (!m_pActiveItem)
		return;

	m_pActiveItem->ItemPreFrame( );
}

void CBasePlayer::ItemPostFrame()
{
	static int fInSelect = FALSE;

	if ( m_pTank != NULL )
		return;

	if ( m_pActiveItem && HasShield() )
	{
		if ( ((CBasePlayerWeapon *)m_pActiveItem)->m_fInReload && (pev->button & IN_ATTACK2) )
		{
			m_flNextAttack = 0;
		}
	}

	if ( m_flNextAttack > 0 )
		return;

	ImpulseCommands();

	if ( m_pActiveItem )
		m_pActiveItem->ItemPostFrame();
}

int CBasePlayer::AmmoInventory( int iAmmoIndex )
{
	if (iAmmoIndex == -1)
	{
		return -1;
	}

	return m_rgAmmo[ iAmmoIndex ];
}

int CBasePlayer::GetAmmoIndex(const char *psz)
{
	int i;

	if (!psz)
		return -1;

	for (i = 1; i < MAX_AMMO_SLOTS; i++)
	{
		if ( !CBasePlayerItem::AmmoInfoArray[i].pszName )
			continue;

		if (stricmp( psz, CBasePlayerItem::AmmoInfoArray[i].pszName ) == 0)
			return i;
	}

	return -1;
}

void CBasePlayer::SendAmmoUpdate(void)
{
	for (int i=0; i < MAX_AMMO_SLOTS;i++)
	{
		if (m_rgAmmo[i] != m_rgAmmoLast[i])
		{
			m_rgAmmoLast[i] = m_rgAmmo[i];

			ASSERT( m_rgAmmo[i] >= 0 );
			ASSERT( m_rgAmmo[i] < 255 );

			// send "Ammo" update message
			MESSAGE_BEGIN( MSG_ONE, gmsgAmmoX, NULL, pev );
				WRITE_BYTE( i );
				WRITE_BYTE( max( min( m_rgAmmo[i], 254 ), 0 ) );  // clamp the value to one byte
			MESSAGE_END();
		}
	}
}

void CBasePlayer::SendHostagePos( void )
{
	CBaseEntity *pHostage = UTIL_FindEntityByClassname( NULL, "hostage_entity" );
	while ( pHostage )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgHostagePos, NULL, pev );
			WRITE_BYTE( 1 );
			WRITE_BYTE( ((CHostage *)pHostage)->m_iHostageIndex );
			WRITE_COORD( pHostage->pev->origin.x );
			WRITE_COORD( pHostage->pev->origin.y );
			WRITE_COORD( pHostage->pev->origin.z );
		MESSAGE_END();
		pHostage = UTIL_FindEntityByClassname( pHostage, "hostage_entity" );
	}
	SendHostageIcons();
}

void CBasePlayer::SendHostageIcons( void )
{
	if ( !UTIL_IsGame( "czero" ) )
		return;

	CBaseEntity *pHostage = UTIL_FindEntityByClassname( NULL, "hostage_entity" );
	int numHostages = 0;
	while ( pHostage )
	{
		if ( pHostage->pev->deadflag == DEAD_NO )
			++numHostages;
		pHostage = UTIL_FindEntityByClassname( pHostage, "hostage_entity" );
	}

	if ( numHostages > 4 )
		numHostages = 4;

	if ( numHostages )
	{
		const int BufLen = 16;
		char buf[BufLen];
		snprintf( buf, BufLen, "hostage%d", numHostages );
		MESSAGE_BEGIN( MSG_ONE, gmsgScenarioIcon, NULL, pev );
			WRITE_BYTE( 1 );
			WRITE_STRING( buf );
			WRITE_BYTE( 0 );
		MESSAGE_END();
	}
	else
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgScenarioIcon, NULL, pev );
			WRITE_BYTE( 0 );
		MESSAGE_END();
	}
}

void CBasePlayer::SendWeatherInfo( void )
{
	CBaseEntity *pPoint = UTIL_FindEntityByClassname( NULL, "env_rain" );
	CBaseEntity *pPoint2 = UTIL_FindEntityByClassname( NULL, "func_rain" );
	if ( pPoint || pPoint2 )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgReceiveW, NULL, pev );
			WRITE_BYTE( 1 );
		MESSAGE_END();
		return;
	}

	pPoint = UTIL_FindEntityByClassname( NULL, "env_snow" );
	pPoint2 = UTIL_FindEntityByClassname( NULL, "func_snow" );
	if ( pPoint || pPoint2 )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgReceiveW, NULL, pev );
			WRITE_BYTE( 2 );
		MESSAGE_END();
	}
}

void CBasePlayer::UpdateClientData( void )
{
	if (m_fInitHUD)
	{
		m_fInitHUD = FALSE;
		gInitHUD = FALSE;
		m_signals.Update();

		MESSAGE_BEGIN( MSG_ONE, gmsgResetHUD, NULL, pev );
		MESSAGE_END();

		if ( !m_fGameHUDInitialized )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgInitHUD, NULL, pev );
			MESSAGE_END();

			CBaseEntity *pEntity = UTIL_FindEntityByClassname( NULL, "env_fog" );
			if ( pEntity )
			{
				CClientFog *pFog = (CClientFog *)pEntity;
				int r = pFog->pev->rendercolor.x;
				int g = pFog->pev->rendercolor.y;
				int b = pFog->pev->rendercolor.z;
				r = std::max( 0, std::min( 255, r ) );
				g = std::max( 0, std::min( 255, g ) );
				b = std::max( 0, std::min( 255, b ) );

				union
				{
					float f;
					char b[4];
				} density;
				density.f = pFog->m_fDensity;

				MESSAGE_BEGIN( MSG_ONE, gmsgFog, NULL, pev );
					WRITE_BYTE( r );
					WRITE_BYTE( g );
					WRITE_BYTE( b );
					WRITE_BYTE( density.b[0] );
					WRITE_BYTE( density.b[1] );
					WRITE_BYTE( density.b[2] );
					WRITE_BYTE( density.b[3] );
				MESSAGE_END();
			}
			g_pGameRules->InitHUD( this );
			m_fGameHUDInitialized = TRUE;

			if ( g_pGameRules->IsMultiplayer() )
			{
				FireTargets( "game_playerjoin", this, this, USE_TOGGLE, 0 );
			}

			m_iObserverLastMode = OBS_ROAMING;
			m_iObserverC4State = 0;
			m_bObserverHasDefuser = false;
			m_bObserverAutoDirector = false;
		}

		FireTargets( "game_playerspawn", this, this, USE_TOGGLE, 0 );

		MESSAGE_BEGIN( MSG_ONE, gmsgMoney, NULL, pev );
			WRITE_LONG( m_iAccount );
			WRITE_BYTE( 0 );
		MESSAGE_END();

		if ( m_bHasDefuser )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pev );
				WRITE_BYTE( 1 );
				WRITE_STRING( "defuser" );
				WRITE_BYTE( 0 );
				WRITE_BYTE( 160 );
				WRITE_BYTE( 0 );
			MESSAGE_END();
		}

		SetBombIcon( FALSE );
		SyncRoundTimer();
		SendHostagePos();
		SendWeatherInfo();

		if ( g_pGameRules->IsMultiplayer() )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgTeamScore, NULL, pev );
				WRITE_STRING( "CT" );
				WRITE_SHORT( ((CHalfLifeMultiplay *)g_pGameRules)->m_iNumCTWins );
			MESSAGE_END();

			MESSAGE_BEGIN( MSG_ONE, gmsgTeamScore, NULL, pev );
				WRITE_STRING( "TERRORIST" );
				WRITE_SHORT( ((CHalfLifeMultiplay *)g_pGameRules)->m_iNumTerroristWins );
			MESSAGE_END();
		}
	}

	if ( m_iHideHUD != m_iClientHideHUD )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgHideWeapon, NULL, pev );
			WRITE_BYTE( m_iHideHUD );
		MESSAGE_END();

		m_iClientHideHUD = m_iHideHUD;
	}

	if ( m_iFOV != m_iClientFOV )
	{
		pev->fov = m_iFOV;
		MESSAGE_BEGIN( MSG_ONE, gmsgSetFOV, NULL, pev );
			WRITE_BYTE( m_iFOV );
		MESSAGE_END();

		MESSAGE_BEGIN( MSG_SPEC, gmsgHLTV );
			WRITE_BYTE( ENTINDEX( edict() ) );
			WRITE_BYTE( m_iFOV );
		MESSAGE_END();
	}

	if (gDisplayTitle)
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgShowGameTitle, NULL, pev );
		WRITE_BYTE( 0 );
		MESSAGE_END();
		gDisplayTitle = 0;
	}

	if ((int)pev->health != m_iClientHealth)
	{
		int iHealth = pev->health > 255 ? 255 : (pev->health < 0 ? 0 : (int)pev->health);
		if ( pev->health > 0.0f && pev->health <= 1.0f )
			iHealth = 1;

		MESSAGE_BEGIN( MSG_ONE, gmsgHealth, NULL, pev );
			WRITE_BYTE( iHealth );
		MESSAGE_END();

		m_iClientHealth = pev->health;
	}

	if ((int)pev->armorvalue != m_iClientBattery)
	{
		m_iClientBattery = pev->armorvalue;

		ASSERT( gmsgBattery > 0 );

		MESSAGE_BEGIN( MSG_ONE, gmsgBattery, NULL, pev );
			WRITE_SHORT( (int)pev->armorvalue);
		MESSAGE_END();
	}

	if (pev->dmg_take || pev->dmg_save || m_bitsHUDDamage != m_bitsDamageType)
	{
		Vector damageOrigin = pev->origin;

		edict_t *other = pev->dmg_inflictor;
		if ( other )
		{
			CBaseEntity *pEntity = CBaseEntity::Instance(other);
			if ( pEntity )
				damageOrigin = pEntity->Center();
		}

		int visibleDamageBits = m_bitsDamageType & DMG_SHOWNHUD;

		MESSAGE_BEGIN( MSG_ONE, gmsgDamage, NULL, pev );
			WRITE_BYTE( pev->dmg_save );
			WRITE_BYTE( pev->dmg_take );
			WRITE_LONG( visibleDamageBits );
			WRITE_COORD( damageOrigin.x );
			WRITE_COORD( damageOrigin.y );
			WRITE_COORD( damageOrigin.z );
		MESSAGE_END();

		pev->dmg_take = 0;
		pev->dmg_save = 0;
		m_bitsHUDDamage = m_bitsDamageType;

		m_bitsDamageType &= DMG_TIMEBASED;
	}

	if ((m_flFlashLightTime) && (m_flFlashLightTime <= gpGlobals->time))
	{
		if (FlashlightIsOn())
		{
			if (m_iFlashBattery)
			{
				m_flFlashLightTime = FLASH_DRAIN_TIME + gpGlobals->time;
				m_iFlashBattery--;

				if (!m_iFlashBattery)
					FlashlightTurnOff();
			}
		}
		else
		{
			if (m_iFlashBattery < 100)
			{
				m_flFlashLightTime = FLASH_CHARGE_TIME + gpGlobals->time;
				m_iFlashBattery++;
			}
			else
				m_flFlashLightTime = 0;
		}

		MESSAGE_BEGIN( MSG_ONE, gmsgFlashBattery, NULL, pev );
		WRITE_BYTE(m_iFlashBattery);
		MESSAGE_END();
	}

	if (m_iTrain & TRAIN_NEW)
	{
		ASSERT( gmsgTrain > 0 );

		MESSAGE_BEGIN( MSG_ONE, gmsgTrain, NULL, pev );
			WRITE_BYTE(m_iTrain & 0xF);
		MESSAGE_END();

		m_iTrain &= ~TRAIN_NEW;
	}

	SendAmmoUpdate();

	int i;
	for ( i = 0; i < MAX_ITEM_TYPES; i++ )
	{
		if ( m_rgpPlayerItems[i] )
		{
			int weapon_id = m_rgpPlayerItems[i]->m_iId;
			m_rgpPlayerItems[i]->UpdateClientData( this );
		}
	}

	m_pClientActiveItem = m_pActiveItem;
	m_iClientFOV = m_iFOV;

	if ( m_flNextSBarUpdateTime < gpGlobals->time )
	{
		UpdateStatusBar();
		m_flNextSBarUpdateTime = gpGlobals->time + 0.2;
	}

	if ( !(m_flDisplayHistory & 0x8000) && m_pActiveItem && m_pActiveItem->IsWeapon() )
	{
		CBasePlayerWeapon *w = (CBasePlayerWeapon *)m_pActiveItem;
		if ( !(w->iFlags() & ITEM_FLAG_EXHAUSTIBLE) &&
			!AmmoInventory( w->m_iPrimaryAmmoType ) && !w->m_iClip )
		{
			m_flDisplayHistory |= 0x8000;
			HintMessage( "#Hint_out_of_ammo", FALSE, FALSE );
		}
	}

	if ( gpGlobals->time > m_tmHandleSignals )
	{
		m_tmHandleSignals = gpGlobals->time + 0.5;
		HandleSignals();
	}

	if ( pev->deadflag == DEAD_NO && gpGlobals->time > m_tmNextRadarUpdate )
	{
		m_tmNextRadarUpdate = gpGlobals->time + 1;
		if ( (pev->origin - m_vLastOrigin).Length() >= 64 )
		{
			for ( i = 1; i <= gpGlobals->maxClients; ++i )
			{
				CBaseEntity *pPlayer = UTIL_PlayerByIndex( i );
				if ( pPlayer && entindex() != i )
				{
					CBasePlayer *player = GetClassPtr( (CBasePlayer *)pPlayer->pev );
					if ( pPlayer->pev->flags != FL_DORMANT && pPlayer->pev->deadflag == DEAD_NO && player->m_iTeam == m_iTeam )
					{
						MESSAGE_BEGIN( MSG_ONE, gmsgRadar, NULL, pPlayer->pev );
							WRITE_BYTE( entindex() );
							WRITE_COORD( pev->origin.x );
							WRITE_COORD( pev->origin.y );
							WRITE_COORD( pev->origin.z );
						MESSAGE_END();
					}
				}
			}
		}
		m_vLastOrigin = pev->origin;
	}

	bool bIsPlayingTeam = m_iTeam == TERRORIST || m_iTeam == CT;
	bool bNextUpdate = gpGlobals->time > m_tmNextAccountHealthUpdate;
	bool bAccountUpdate = m_iLastAccount != m_iAccount;
	bool bHealthUpdate = m_iLastClientHealth != m_iClientHealth;

	if ( bIsPlayingTeam && (bNextUpdate || bAccountUpdate || bHealthUpdate) )
	{
		if ( bNextUpdate )
			m_tmNextAccountHealthUpdate = gpGlobals->time + 5;

		for ( i = 1; i <= gpGlobals->maxClients; ++i )
		{
			CBaseEntity *pPlayer = UTIL_PlayerByIndex( i );
			if ( pPlayer )
			{
				CBasePlayer *player = GetClassPtr( (CBasePlayer *)pPlayer->pev );
				int iShowHealth = (int)scoreboard_showhealth.value;
				int iShowAccount = (int)scoreboard_showmoney.value;

				bool bSendHealth = iShowHealth == m_iTeam ||
					(iShowHealth == 3 && player->m_iTeam == m_iTeam) ||
					iShowHealth == 4 ||
					(iShowHealth == 5 && (player->m_iTeam == m_iTeam || player->m_iTeam == SPECTATOR));
				bool bSendAccount = iShowAccount == m_iTeam ||
					(iShowAccount == 3 && player->m_iTeam == m_iTeam) ||
					iShowAccount == 4 ||
					(iShowAccount == 5 && (player->m_iTeam == m_iTeam || player->m_iTeam == SPECTATOR));

				if ( bNextUpdate || (bSendHealth && bHealthUpdate) )
				{
					MESSAGE_BEGIN( MSG_ONE, gmsgHealthInfo, NULL, pPlayer->pev );
						WRITE_BYTE( entindex() );
						WRITE_LONG( bSendHealth ? m_iClientHealth : -1 );
					MESSAGE_END();
				}

				if ( bNextUpdate || (bSendAccount && bAccountUpdate) )
				{
					MESSAGE_BEGIN( MSG_ONE, gmsgAccount, NULL, pPlayer->pev );
						WRITE_BYTE( entindex() );
						WRITE_LONG( bSendAccount ? m_iAccount : -1 );
					MESSAGE_END();
				}
			}
		}
		m_iLastAccount = m_iAccount;
		m_iLastClientHealth = m_iClientHealth;
	}
}

BOOL CBasePlayer::FBecomeProne ( void )
{
	m_afPhysicsFlags |= PFLAG_ONBARNACLE;
	return TRUE;
}

void CBasePlayer::BarnacleVictimBitten ( entvars_t *pevBarnacle )
{
	TakeDamage ( pevBarnacle, pevBarnacle, pev->health + pev->armorvalue, DMG_SLASH | DMG_ALWAYSGIB );
}

void CBasePlayer::BarnacleVictimReleased ( void )
{
	m_afPhysicsFlags &= ~PFLAG_ONBARNACLE;
}

int CBasePlayer::Illumination( void )
{
	int iIllum = CBaseEntity::Illumination( );

	iIllum += m_iWeaponFlash;
	if (iIllum > 255)
		return 255;
	return iIllum;
}

void CBasePlayer::EnableControl(BOOL fControl)
{
	if (!fControl)
		pev->flags |= FL_FROZEN;
	else
		pev->flags &= ~FL_FROZEN;

}

void CBasePlayer::ResetMaxSpeed( void )
{
	float speed;

	if ( pev->iuser1 )
		speed = 900;
	else if ( g_pGameRules->IsMultiplayer() && g_pGameRules->IsFreezePeriod() )
		speed = 1;
	else if ( m_bIsVIP )
		speed = 227;
	else if ( m_pActiveItem )
		speed = m_pActiveItem->GetMaxSpeed();
	else
		speed = 240;

	pev->maxspeed = speed;
}

bool CBasePlayer::HintMessage( const char *pMessage, BOOL bDisplayIfPlayerDead, BOOL bOverride )
{
	if ( !bDisplayIfPlayerDead && !IsAlive() )
		return false;
	if ( bOverride )
		return m_hintMessageQueue.AddMessage( pMessage, 6.0f, true, NULL );
	if ( m_bShowHints )
		return m_hintMessageQueue.AddMessage( pMessage, 6.0f, true, NULL );
	return true;
}

Vector CBasePlayer::GetAutoaimVector( float flDelta )
{
	if (g_iSkillLevel == SKILL_HARD)
	{
		UTIL_MakeVectors( pev->v_angle + pev->punchangle );
		return gpGlobals->v_forward;
	}

	Vector vecSrc = GetGunPosition( );
	float flDist = 8192;

	// always use non-sticky autoaim
	// UNDONE: use sever variable to chose!
	if (1 || g_iSkillLevel == SKILL_MEDIUM)
	{
		m_vecAutoAim = Vector( 0, 0, 0 );
		// flDelta *= 0.5;
	}

	BOOL m_fOldTargeting = m_fOnTarget;
	Vector angles = AutoaimDeflection(vecSrc, flDist, flDelta );

	// update ontarget if changed
	if ( !g_pGameRules->AllowAutoTargetCrosshair() )
		m_fOnTarget = 0;
	else if (m_fOldTargeting != m_fOnTarget)
	{
		m_pActiveItem->UpdateItemInfo( );
	}

	if (angles.x > 180)
		angles.x -= 360;
	if (angles.x < -180)
		angles.x += 360;
	if (angles.y > 180)
		angles.y -= 360;
	if (angles.y < -180)
		angles.y += 360;

	if (angles.x > 25)
		angles.x = 25;
	if (angles.x < -25)
		angles.x = -25;
	if (angles.y > 12)
		angles.y = 12;
	if (angles.y < -12)
		angles.y = -12;

	// always use non-sticky autoaim
	// UNDONE: use sever variable to chose!
	if (0 || g_iSkillLevel == SKILL_EASY)
	{
		m_vecAutoAim = m_vecAutoAim * 0.67 + angles * 0.33;
	}
	else
	{
		m_vecAutoAim = angles * 0.9;
	}

	// m_vecAutoAim = m_vecAutoAim * 0.99;

	// Don't send across network if sv_aim is 0
	if ( sv_aim && sv_aim->value > 0 )
	{
		if ( m_vecAutoAim.x != m_lastx ||
			 m_vecAutoAim.y != m_lasty )
		{
			SET_CROSSHAIRANGLE( edict(), -m_vecAutoAim.x, m_vecAutoAim.y );

			m_lastx = m_vecAutoAim.x;
			m_lasty = m_vecAutoAim.y;
		}
	}

	// ALERT( at_console, "%f %f\n", angles.x, angles.y );

	UTIL_MakeVectors( pev->v_angle + pev->punchangle + m_vecAutoAim );
	return gpGlobals->v_forward;
}

Vector CBasePlayer::AutoaimDeflection( Vector &vecSrc, float flDist, float flDelta )
{
	m_fOnTarget = FALSE;
	return g_vecZero;
}

void CBasePlayer::ResetAutoaim( )
{
	if (m_vecAutoAim.x != 0 || m_vecAutoAim.y != 0)
	{
		m_vecAutoAim = Vector( 0, 0, 0 );
		SET_CROSSHAIRANGLE( edict(), 0, 0 );
	}
	m_fOnTarget = FALSE;
}

void CBasePlayer::SetCustomDecalFrames( int nFrames )
{
	if (nFrames > 0 &&
		nFrames < 8)
		m_nCustomSprayFrames = nFrames;
	else
		m_nCustomSprayFrames = -1;
}

int CBasePlayer::GetCustomDecalFrames( void )
{
	return m_nCustomSprayFrames;
}

void CBasePlayer::Blind( float duration, float holdTime, float fadeTime, int alpha )
{
	m_blindUntilTime = gpGlobals->time + duration;
	m_blindStartTime = gpGlobals->time;
	m_blindHoldTime = holdTime;
	m_blindFadeTime = fadeTime;
	m_blindAlpha = alpha;
}

void CBasePlayer::InitStatusBar()
{
	m_flStatusBarDisappearDelay = 0;
	m_SbarString0[0] = 0;
}

void CBasePlayer::UpdateStatusBar( void )
{
	int newSBarState[SBAR_END];
	char sbuf0[128];

	memset( newSBarState, 0, sizeof(newSBarState) );
	strcpy( sbuf0, m_SbarString0 );

	TraceResult tr;
	UTIL_MakeVectors( pev->v_angle + pev->punchangle );
	Vector vecSrc = EyePosition();
	Vector vecEnd = vecSrc + gpGlobals->v_forward * ((pev->flags & FL_SPECTATOR) ? 8192 : 2048);
	UTIL_TraceLine( vecSrc, vecEnd, dont_ignore_monsters, edict(), &tr );

	if ( tr.flFraction != 1 )
	{
		if ( !FNullEnt( tr.pHit ) )
		{
			CBaseEntity *pEntity = CBaseEntity::Instance( tr.pHit );
			bool isVisiblePlayer = pEntity->Classify() == CLASS_PLAYER;
			if ( TheBots->IsLineBlockedBySmoke( &pev->origin, &pEntity->pev->origin ) )
				isVisiblePlayer = false;

			if ( IsBlind() )
				isVisiblePlayer = false;

			if ( isVisiblePlayer )
			{
				newSBarState[SBAR_ID_TARGETNAME] = ENTINDEX( pEntity->edict() );
				if ( ((CBasePlayer *)pEntity)->m_iTeam == m_iTeam )
					newSBarState[SBAR_ID_TARGETTYPE] = 1;
				else
					newSBarState[SBAR_ID_TARGETTYPE] = 2;

				if ( ((CBasePlayer *)pEntity)->m_iTeam == m_iTeam || IsObserver() )
				{
					if ( playerid.value == 2 && !IsObserver() )
						strcpy( sbuf0, " " );
					else
						strcpy( sbuf0, "1 %c1: %p2\n2  %h: %i3%%" );

					newSBarState[SBAR_ID_TARGETHEALTH] = 100 * (pEntity->pev->health / pEntity->pev->max_health);
					if ( !(m_flDisplayHistory & 0x80) && !(pev->flags & FL_SPECTATOR) )
					{
						m_flDisplayHistory |= 0x80;
						HintMessage( "#Hint_spotted_a_friend", FALSE, FALSE );
					}
				}
				else
				{
					if ( playerid.value == 1 || playerid.value == 2 )
						strcpy( sbuf0, " " );
					else
						strcpy( sbuf0, "1 %c1: %p2" );

					if ( !(m_flDisplayHistory & 0x100) )
					{
						m_flDisplayHistory |= 0x100;
						HintMessage( "#Hint_spotted_an_enemy", FALSE, FALSE );
					}
				}
			}
			else if ( pEntity->Classify() == CLASS_HUMAN_PASSIVE )
			{
				if ( playerid.value == 2 && !IsObserver() )
					strcpy( sbuf0, " " );
				else
					strcpy( sbuf0, "1 %c1  %h: %i3%%" );

				newSBarState[SBAR_ID_TARGETTYPE] = 3;
				newSBarState[SBAR_ID_TARGETHEALTH] = 100 * (pEntity->pev->health / pEntity->pev->max_health);
				if ( !(m_flDisplayHistory & 4) && tr.flFraction > 0.1 )
				{
					m_flDisplayHistory |= 4;
					switch ( m_iTeam )
					{
					case TERRORIST:
						HintMessage( "#Hint_prevent_hostage_rescue", TRUE, FALSE );
						break;
					case CT:
						HintMessage( "#Hint_rescue_the_hostages", TRUE, FALSE );
						break;
					}
				}
				else if ( m_iTeam == CT && !(m_flDisplayHistory & 8) && tr.flFraction <= 0.1 )
				{
					m_flDisplayHistory |= 4 | 8;
					HintMessage( "#Hint_press_use_so_hostage_will_follow", FALSE, FALSE );
				}
			}
			m_flStatusBarDisappearDelay = gpGlobals->time + 2;
		}
	}
	else if ( m_flStatusBarDisappearDelay > gpGlobals->time )
	{
		newSBarState[SBAR_ID_TARGETTYPE] = m_izSBarState[SBAR_ID_TARGETTYPE];
		newSBarState[SBAR_ID_TARGETNAME] = m_izSBarState[SBAR_ID_TARGETNAME];
		newSBarState[SBAR_ID_TARGETHEALTH] = m_izSBarState[SBAR_ID_TARGETHEALTH];
	}

	BOOL bForceResend = FALSE;
	if ( strcmp( sbuf0, m_SbarString0 ) )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgStatusText, NULL, pev );
			WRITE_BYTE( 0 );
			WRITE_STRING( sbuf0 );
		MESSAGE_END();
		strcpy( m_SbarString0, sbuf0 );
		bForceResend = TRUE;
	}

	for ( int i = 1; i < SBAR_END; ++i )
	{
		if ( newSBarState[i] != m_izSBarState[i] || bForceResend )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgStatusValue, NULL, edict() );
				WRITE_BYTE( i );
				WRITE_SHORT( newSBarState[i] );
			MESSAGE_END();
			m_izSBarState[i] = newSBarState[i];
		}
	}
}

void CBasePlayer::DropPlayerItem( const char *pszItemName )
{
	if ( !*pszItemName )
		pszItemName = NULL;

	if ( m_bIsVIP )
	{
		ClientPrint( pev, HUD_PRINTCENTER, "#Weapon_Cannot_Be_Dropped" );
		return;
	}

	CBasePlayerItem *pWeapon;
	int i;

	if ( !pszItemName )
	{
		if ( HasShield() )
		{
			DropShield( true );
			return;
		}
	}

	for ( i = 0; i < MAX_ITEM_TYPES; ++i )
	{
		pWeapon = m_rgpPlayerItems[i];
		while ( pWeapon )
		{
			if ( pszItemName )
			{
				if ( !strcmp( pszItemName, STRING(pWeapon->pev->classname) ) )
					break;
			}
			else if ( pWeapon == m_pActiveItem )
				break;
			pWeapon = pWeapon->m_pNext;
		}

		if ( pWeapon )
		{
			if ( !pWeapon->CanDrop() )
			{
				ClientPrint( pev, HUD_PRINTCENTER, "#Weapon_Cannot_Be_Dropped" );
				return;
			}

			pev->weapons &= ~(1 << pWeapon->m_iId);
			g_pGameRules->GetNextBestWeapon( this, pWeapon );

			UTIL_MakeVectors( pev->angles );

			if ( pWeapon->iItemSlot() == PRIMARY_WEAPON_SLOT )
				m_bHasPrimary = false;

			if ( !strcmp( STRING(pWeapon->pev->classname), "weapon_c4" ) )
			{
				m_bHasC4 = false;
				pev->body = 0;
				SetBombIcon( FALSE );
				pWeapon->m_pPlayer->SetProgressBarTime( 0 );

				if ( ((CHalfLifeMultiplay *)g_pGameRules)->m_fTeamCount == 0 )
				{
					UTIL_LogPrintf( "\"%s<%i><%s><TERRORIST>\" triggered \"Dropped_The_Bomb\"\n",
						STRING(pev->netname), GETPLAYERUSERID(edict()), GETPLAYERAUTHID(edict()) );

					g_pGameRules->m_bBombDropped = TRUE;

					CBaseEntity *pEntity = UTIL_FindEntityByClassname( NULL, "player" );
					CBasePlayer *pTempPlayer;
					while ( pEntity && !FNullEnt( pEntity->edict() ) )
					{
						if ( pEntity->IsPlayer() && pEntity->pev->flags != FL_DORMANT )
						{
							pTempPlayer = GetClassPtr( (CBasePlayer *)pEntity->pev );
							if ( pTempPlayer->pev->deadflag == DEAD_NO && pTempPlayer->m_iTeam == TERRORIST )
							{
								ClientPrint( pTempPlayer->pev, HUD_PRINTCENTER, "#Game_bomb_drop", STRING(pev->netname) );

								MESSAGE_BEGIN( MSG_ONE, gmsgBombDrop, NULL, pTempPlayer->pev );
									WRITE_COORD( pev->origin.x );
									WRITE_COORD( pev->origin.y );
									WRITE_COORD( pev->origin.z );
									WRITE_BYTE( 0 );
								MESSAGE_END();
							}
						}
						pEntity = UTIL_FindEntityByClassname( pEntity, "player" );
					}
				}
			}

			CWeaponBox *pWeaponBox = (CWeaponBox *)CBaseEntity::Create( "weaponbox", pev->origin + gpGlobals->v_forward * 10,
				pev->angles, edict() );
			pWeaponBox->pev->angles.x = 0;
			pWeaponBox->pev->angles.z = 0;
			pWeaponBox->SetThink( &CWeaponBox::Kill );
			pWeaponBox->pev->nextthink = gpGlobals->time + 300;
			pWeaponBox->PackWeapon( pWeapon );
			pWeaponBox->pev->velocity = gpGlobals->v_forward * 400;

			pWeaponBox->m_bIsBomb = false;

			if ( !strcmp( STRING(pWeapon->pev->classname), "weapon_c4" ) )
			{
				pWeaponBox->m_bIsBomb = true;
				pWeaponBox->SetThink( &CWeaponBox::BombThink );
				pWeaponBox->pev->nextthink = gpGlobals->time + 1;

				CCSBotManager *csBots = static_cast<CCSBotManager *>( TheBots );
				csBots->SetLooseBomb( pWeaponBox );
				csBots->OnEvent( EVENT_BOMB_DROPPED );
			}

			if ( pWeapon->iFlags() & ITEM_FLAG_EXHAUSTIBLE )
			{
				int iAmmoIndex = GetAmmoIndex( pWeapon->pszAmmo1() );
				if ( iAmmoIndex != -1 )
				{
					pWeaponBox->PackAmmo( MAKE_STRING( pWeapon->pszAmmo1() ), AmmoInventory( iAmmoIndex ) > 0 );
					m_rgAmmo[iAmmoIndex] = 0;
				}
			}

			const char *modelName = GetCSModelName( pWeapon->m_iId );
			if ( modelName )
				SET_MODEL( pWeaponBox->edict(), modelName );
			break;
		}
	}
}

BOOL CBasePlayer::HasPlayerItem( CBasePlayerItem *pCheckItem )
{
	CBasePlayerItem *pItem = m_rgpPlayerItems[pCheckItem->iItemSlot()];

	while (pItem)
	{
		if (FClassnameIs( pItem->pev, STRING( pCheckItem->pev->classname) ))
		{
			return TRUE;
		}
		pItem = pItem->m_pNext;
	}

	return FALSE;
}

BOOL CBasePlayer::HasNamedPlayerItem( const char *pszItemName )
{
	CBasePlayerItem *pItem;
	int i;

	for ( i = 0 ; i < MAX_ITEM_TYPES ; i++ )
	{
		pItem = m_rgpPlayerItems[ i ];

		while (pItem)
		{
			if ( !strcmp( pszItemName, STRING( pItem->pev->classname ) ) )
			{
				return TRUE;
			}
			pItem = pItem->m_pNext;
		}
	}

	return FALSE;
}

void CBasePlayer::SwitchTeam( void )
{
	int oldTeam = m_iTeam;

	if ( m_iTeam == CT )
	{
		m_iTeam = TERRORIST;
		switch ( m_iModelName )
		{
		case MODEL_URBAN:
			m_iModelName = MODEL_LEET;
			SET_CLIENT_KEY_VALUE( entindex(), g_engfuncs.pfnGetInfoKeyBuffer( edict() ), "model", "leet" );
			break;
		case MODEL_GSG9:
			m_iModelName = MODEL_TERROR;
			SET_CLIENT_KEY_VALUE( entindex(), g_engfuncs.pfnGetInfoKeyBuffer( edict() ), "model", "terror" );
			break;
		case MODEL_GIGN:
			m_iModelName = MODEL_GUERILLA;
			SET_CLIENT_KEY_VALUE( entindex(), g_engfuncs.pfnGetInfoKeyBuffer( edict() ), "model", "guerilla" );
			break;
		case MODEL_SAS:
			m_iModelName = MODEL_ARCTIC;
			SET_CLIENT_KEY_VALUE( entindex(), g_engfuncs.pfnGetInfoKeyBuffer( edict() ), "model", "arctic" );
			break;
		case MODEL_SPETSNAZ:
			if ( UTIL_IsGame( "czero" ) )
			{
				m_iModelName = MODEL_MILITIA;
				SET_CLIENT_KEY_VALUE( entindex(), g_engfuncs.pfnGetInfoKeyBuffer( edict() ), "model", "militia" );
				break;
			}
			// Other games use the custom skin check.
		default:
			if ( !IsBot() || !TheBotProfiles->GetCustomSkinModelname( m_iModelName ) )
			{
				m_iModelName = MODEL_TERROR;
				SET_CLIENT_KEY_VALUE( entindex(), g_engfuncs.pfnGetInfoKeyBuffer( edict() ), "model", "terror" );
			}
			break;
		}
	}
	else if ( m_iTeam == TERRORIST )
	{
		m_iTeam = CT;
		switch ( m_iModelName )
		{
		case MODEL_TERROR:
			m_iModelName = MODEL_GSG9;
			SET_CLIENT_KEY_VALUE( entindex(), g_engfuncs.pfnGetInfoKeyBuffer( edict() ), "model", "gsg9" );
			break;
		case MODEL_LEET:
			m_iModelName = MODEL_URBAN;
			SET_CLIENT_KEY_VALUE( entindex(), g_engfuncs.pfnGetInfoKeyBuffer( edict() ), "model", "urban" );
			break;
		case MODEL_ARCTIC:
			m_iModelName = MODEL_SAS;
			SET_CLIENT_KEY_VALUE( entindex(), g_engfuncs.pfnGetInfoKeyBuffer( edict() ), "model", "sas" );
			break;
		case MODEL_GUERILLA:
			m_iModelName = MODEL_GIGN;
			SET_CLIENT_KEY_VALUE( entindex(), g_engfuncs.pfnGetInfoKeyBuffer( edict() ), "model", "gign" );
			break;
		case MODEL_MILITIA:
			if ( UTIL_IsGame( "czero" ) )
			{
				m_iModelName = MODEL_SPETSNAZ;
				SET_CLIENT_KEY_VALUE( entindex(), g_engfuncs.pfnGetInfoKeyBuffer( edict() ), "model", "spetsnaz" );
				break;
			}
			// Other games use the custom skin check.
		default:
			if ( !IsBot() || !TheBotProfiles->GetCustomSkinModelname( m_iModelName ) )
			{
				m_iModelName = MODEL_URBAN;
				SET_CLIENT_KEY_VALUE( entindex(), g_engfuncs.pfnGetInfoKeyBuffer( edict() ), "model", "urban" );
			}
			break;
		}
	}

	MESSAGE_BEGIN( MSG_ALL, gmsgTeamInfo );
		WRITE_BYTE( entindex() );
		if ( m_iTeam == CT )
			WRITE_STRING( "CT" );
		else if ( m_iTeam == TERRORIST )
			WRITE_STRING( "TERRORIST" );
		else if ( m_iTeam == SPECTATOR )
			WRITE_STRING( "SPECTATOR" );
		else
			WRITE_STRING( "UNASSIGNED" );
	MESSAGE_END();

	TheBots->OnEvent( EVENT_PLAYER_CHANGED_TEAM, this );
	UpdateLocation( true );

	if ( m_iTeam != UNASSIGNED )
		SetScoreboardAttributes( NULL );

	UTIL_ClientPrintAll( HUD_PRINTNOTIFY, m_iTeam == TERRORIST ? "#Game_join_terrorist_auto" : "#Game_join_ct_auto",
		pev->netname && STRING( pev->netname )[0] ? STRING( pev->netname ) : "<unconnected>" );

	if ( m_bHasDefuser )
	{
		m_bHasDefuser = false;
		pev->body = 0;

		MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pev );
			WRITE_BYTE( 0 );
			WRITE_STRING( "defuser" );
		MESSAGE_END();
		SendItemStatus( this );
		SetProgressBarTime( 0 );

		for ( int i = 0; i < MAX_ITEM_TYPES; ++i )
		{
			m_pActiveItem = m_rgpPlayerItems[i];
			if ( m_pActiveItem && !strcmp( STRING( m_pActiveItem->pev->classname ), "item_thighpack" ) )
			{
				m_pActiveItem->Drop();
				m_rgpPlayerItems[i] = NULL;
			}
		}
	}

	char *szOldTeam = GetTeam( oldTeam );
	char *szNewTeam = GetTeam( m_iTeam );

	UTIL_LogPrintf( "\"%s<%i><%s><%s>\" joined team \"%s\" (auto)\n", STRING( pev->netname ),
		GETPLAYERUSERID( edict() ), GETPLAYERAUTHID( edict() ), szOldTeam, szNewTeam );

	if ( IsBot() )
	{
		CCSBot *pBot = (CCSBot *)this;
		if ( pBot )
		{
			const BotProfile *pProfile = pBot->GetProfile();
			if ( pProfile )
			{
				bool kick = false;
				if ( m_iTeam == CT && !pProfile->IsValidForTeam( BOT_TEAM_CT ) )
					kick = true;
				if ( m_iTeam == TERRORIST && !pProfile->IsValidForTeam( BOT_TEAM_T ) )
					kick = true;
				if ( kick )
					SERVER_COMMAND( UTIL_VarArgs( "kick \"%s\"\n", STRING( pev->netname ) ) );
			}
		}
	}
}

void CBasePlayer::UpdateShieldCrosshair( bool draw )
{
	if ( draw )
		m_iHideHUD &= ~HIDEHUD_CROSSHAIR;
	else
		m_iHideHUD |= HIDEHUD_CROSSHAIR;
}

BOOL CBasePlayer::SwitchWeapon( CBasePlayerItem *pWeapon )
{
	if ( !pWeapon->CanDeploy() )
		return FALSE;

	ResetAutoaim();
	if ( m_pActiveItem )
		m_pActiveItem->Holster();

	m_pLastItem = m_pActiveItem;
	m_pActiveItem = pWeapon;
	pWeapon->Deploy();

	if ( pWeapon->m_pPlayer )
		pWeapon->m_pPlayer->ResetMaxSpeed();

	if ( m_bOwnsShield )
		UpdateShieldCrosshair( true );

	return TRUE;
}

void CBasePlayer::TabulateAmmo( void )
{
	ammo_buckshot = AmmoInventory( GetAmmoIndex( "buckshot" ) );
	ammo_9mm = AmmoInventory( GetAmmoIndex( "9mm" ) );
	ammo_556nato = AmmoInventory( GetAmmoIndex( "556Nato" ) );
	ammo_556natobox = AmmoInventory( GetAmmoIndex( "556NatoBox" ) );
	ammo_762nato = AmmoInventory( GetAmmoIndex( "762Nato" ) );
	ammo_45acp = AmmoInventory( GetAmmoIndex( "45acp" ) );
	ammo_50ae = AmmoInventory( GetAmmoIndex( "50AE" ) );
	ammo_338mag = AmmoInventory( GetAmmoIndex( "338Magnum" ) );
	ammo_57mm = AmmoInventory( GetAmmoIndex( "57mm" ) );
	ammo_357sig = AmmoInventory( GetAmmoIndex( "357SIG" ) );
}

class CDeadHEV : public CBaseMonster
{
public:
	void Spawn( void );
	int	Classify ( void ) { return	CLASS_HUMAN_MILITARY; }

	void KeyValue( KeyValueData *pkvd );

	int	m_iPose;// which sequence to display	-- temporary, don't need to save
	static char *m_szPoses[4];
};

char *CDeadHEV::m_szPoses[] = { "deadback", "deadsitting", "deadstomach", "deadtable" };

void CDeadHEV::KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "pose"))
	{
		m_iPose = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else
		CBaseMonster::KeyValue( pkvd );
}

LINK_ENTITY_TO_CLASS( monster_hevsuit_dead, CDeadHEV );

//=========================================================
// ********** DeadHEV SPAWN **********
//=========================================================

void CDeadHEV :: Spawn( void )
{
	PRECACHE_MODEL("models/player.mdl");
	SET_MODEL(ENT(pev), "models/player.mdl");

	pev->effects		= 0;
	pev->yaw_speed		= 8;
	pev->sequence		= 0;
	pev->body			= 1;
	m_bloodColor		= BLOOD_COLOR_RED;

	pev->sequence = LookupSequence( m_szPoses[m_iPose] );

	if (pev->sequence == -1)
	{
		ALERT ( at_console, "Dead hevsuit with bad pose\n" );
		pev->sequence = 0;
		pev->effects = EF_BRIGHTFIELD;
	}

	// Corpses have less health
	pev->health			= 8;

	MonsterInitDead();
}

class CStripWeapons : public CPointEntity
{
public:
	void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

private:
};

LINK_ENTITY_TO_CLASS( player_weaponstrip, CStripWeapons );

void CStripWeapons :: Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBasePlayer *pPlayer = NULL;

	if ( pActivator && pActivator->IsPlayer() )
	{
		pPlayer = (CBasePlayer *)pActivator;
	}
	else if ( !g_pGameRules->IsDeathmatch() )
	{
		pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex( 1 ) );
	}

	if ( pPlayer )
		pPlayer->RemoveAllItems( FALSE );
}

class CRevertSaved : public CPointEntity
{
public:
	void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void	EXPORT MessageThink( void );
	void	EXPORT LoadThink( void );
	void	KeyValue( KeyValueData *pkvd );

	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );
	static	TYPEDESCRIPTION m_SaveData[];

	inline	float	Duration( void ) { return pev->dmg_take; }
	inline	float	HoldTime( void ) { return pev->dmg_save; }
	inline	float	MessageTime( void ) { return m_messageTime; }
	inline	float	LoadTime( void ) { return m_loadTime; }

	inline	void	SetDuration( float duration ) { pev->dmg_take = duration; }
	inline	void	SetHoldTime( float hold ) { pev->dmg_save = hold; }
	inline	void	SetMessageTime( float time ) { m_messageTime = time; }
	inline	void	SetLoadTime( float time ) { m_loadTime = time; }

private:
	float	m_messageTime;
	float	m_loadTime;
};

LINK_ENTITY_TO_CLASS( player_loadsaved, CRevertSaved );

TYPEDESCRIPTION	CRevertSaved::m_SaveData[] =
{
	DEFINE_FIELD( CRevertSaved, m_messageTime, FIELD_FLOAT ),	// These are not actual times, but durations, so save as floats
	DEFINE_FIELD( CRevertSaved, m_loadTime, FIELD_FLOAT ),
};

IMPLEMENT_SAVERESTORE( CRevertSaved, CPointEntity );

void CRevertSaved :: KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "duration"))
	{
		SetDuration( atof(pkvd->szValue) );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "holdtime"))
	{
		SetHoldTime( atof(pkvd->szValue) );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "messagetime"))
	{
		SetMessageTime( atof(pkvd->szValue) );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "loadtime"))
	{
		SetLoadTime( atof(pkvd->szValue) );
		pkvd->fHandled = TRUE;
	}
	else
		CPointEntity::KeyValue( pkvd );
}

void CRevertSaved :: Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	UTIL_ScreenFadeAll( pev->rendercolor, Duration(), HoldTime(), pev->renderamt, FFADE_OUT );
	pev->nextthink = gpGlobals->time + MessageTime();
	SetThink( &CRevertSaved::MessageThink );
}

void CRevertSaved :: MessageThink( void )
{
	UTIL_ShowMessageAll( STRING(pev->message) );
	float nextThink = LoadTime() - MessageTime();
	if ( nextThink > 0 )
	{
		pev->nextthink = gpGlobals->time + nextThink;
		SetThink( &CRevertSaved::LoadThink );
	}
	else
		LoadThink();
}

void CRevertSaved :: LoadThink( void )
{
	if ( !gpGlobals->deathmatch )
	{
		SERVER_COMMAND("reload\n");
	}
}

//=========================================================
// Multiplayer intermission spots.
//=========================================================
class CInfoIntermission:public CPointEntity
{
	void Spawn( void );
	void Think( void );
};

void CInfoIntermission::Spawn( void )
{
	UTIL_SetOrigin( pev, pev->origin );
	pev->solid = SOLID_NOT;
	pev->effects = EF_NODRAW;
	pev->v_angle = g_vecZero;

	pev->nextthink = gpGlobals->time + 2;// let targets spawn!

}

void CInfoIntermission::Think ( void )
{
	edict_t *pTarget;

	// find my target
	pTarget = FIND_ENTITY_BY_TARGETNAME( NULL, STRING(pev->target) );

	if ( !FNullEnt(pTarget) )
	{
		pev->v_angle = UTIL_VecToAngles( (pTarget->v.origin - pev->origin).Normalize() );
		pev->v_angle.x = -pev->v_angle.x;
	}
}

LINK_ENTITY_TO_CLASS( info_intermission, CInfoIntermission );

void CBasePlayer::StudioEstimateGait( void )
{
	float dt;
	Vector est_velocity;

	dt = (gpGlobals->frametime);
	dt = (std::max)( 0.0f, dt );
	dt = (std::min)( 1.0f, dt );

	if (dt == 0)
	{
		m_flGaitMovement = 0;
		return;
	}

	// Use the SDK array constructor to retain the x87 order here and in CalculateYawBlend.
	est_velocity = Vector( (float *)pev->origin ) - m_prevgaitorigin;
	m_prevgaitorigin = pev->origin;
	m_flGaitMovement = est_velocity.Length();
	if ( dt <= 0 || m_flGaitMovement / dt < 5 )
	{
		m_flGaitMovement = 0;
		est_velocity[0] = 0;
		est_velocity[1] = 0;
	}

	if ( est_velocity[1] == 0 && est_velocity[0] == 0 )
	{
		float flYawDiff = pev->angles.y - m_flGaityaw;
		float flYaw = flYawDiff;
		flYawDiff = flYawDiff - (int)(flYawDiff / 360) * 360;
		if (flYawDiff > 180)
			flYawDiff -= 360;
		if (flYawDiff < -180)
			flYawDiff += 360;

		flYaw = fmod( flYaw, 360.0 );
		if ( flYaw < -180 )
			flYaw += 360;
		else if ( flYaw > 180 )
			flYaw -= 360;

		if ( flYaw > -5 && flYaw < 5 )
			m_flYawModifier = 0.05f;
		if ( flYaw < -90 || flYaw > 90 )
			m_flYawModifier = 3.5f;

		if (dt < 0.25)
			flYawDiff *= dt * m_flYawModifier;
		else
			flYawDiff *= dt;

		if ( abs( (int)flYawDiff ) < 0.1 )
			flYawDiff = 0;
		m_flGaityaw += flYawDiff;
		m_flGaityaw = m_flGaityaw - (int)(m_flGaityaw / 360) * 360;

		m_flGaitMovement = 0;
	}
	else
	{
		m_flGaityaw = (atan2(est_velocity[1], est_velocity[0]) * 180 / M_PI);
		if (m_flGaityaw > 180)
			m_flGaityaw = 180;
		if (m_flGaityaw < -180)
			m_flGaityaw = -180;
	}
}

void CBasePlayer::StudioPlayerBlend( int *pBlend, float *pPitch )
{
	float range = 45.0f;

	*pBlend = (int)( *pPitch * 3 );
	if ( *pBlend <= -range )
		*pBlend = 255;
	else if ( *pBlend >= range )
		*pBlend = 0;
	else
		*pBlend = (int)( (range - *pBlend) * 255.0f / ( range * 2 ) );

	*pPitch = 0;
}

void CBasePlayer::CalculatePitchBlend( void )
{
	int iBlend;
	float temp = pev->angles.x;

	StudioPlayerBlend( &iBlend, &temp );
	pev->blending[1] = iBlend;
	m_flPitch = iBlend;
}

void CBasePlayer::CalculateYawBlend( void )
{
	float dt;
	float flYaw;

	dt = gpGlobals->frametime;
	dt = (std::max)( 0.0f, dt );
	dt = (std::min)( 1.0f, dt );

	StudioEstimateGait();

	// calc side to side turning
	flYaw = pev->angles.y - m_flGaityaw;

	flYaw = fmod( flYaw, 360.0 );

	if (flYaw < -180)
	{
		flYaw = flYaw + 360;
	}
	else if (flYaw > 180)
	{
		flYaw = flYaw - 360;
	}

	float maxyaw = 120.0;

	if ( m_flGaitMovement != 0 )
	{
		if (flYaw > maxyaw)
		{
			m_flGaityaw = m_flGaityaw - 180;
			m_flGaitMovement = -m_flGaitMovement;
			flYaw = flYaw - 180;
		}
		else if (flYaw < -maxyaw)
		{
			m_flGaityaw = m_flGaityaw + 180;
			m_flGaitMovement = -m_flGaitMovement;
			flYaw = flYaw + 180;
		}
	}

	float blend_yaw = ( flYaw / 90.0 ) * 128.0 + 127.0;
	blend_yaw = (std::min)( 255.0f, blend_yaw );
	blend_yaw = (std::max)( 0.0f, blend_yaw );

	blend_yaw = 255.0 - blend_yaw;

	pev->blending[0] = (int)blend_yaw;
	m_flYaw = blend_yaw;
}

void CBasePlayer::StudioProcessGait( void )
{
	mstudioseqdesc_t *pseqdesc;
	float dt;

	dt = gpGlobals->frametime;
	dt = (std::max)( 0.0f, dt );
	dt = (std::min)( 1.0f, dt );

	CalculateYawBlend();
	CalculatePitchBlend();

	model_s *model = (model_s *)GET_MODEL_PTR( edict() );
	if ( !model )
		return;
	studiohdr_t *pstudiohdr = (studiohdr_t *)model;
	pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + pev->gaitsequence;

	// Calc gait frame
	if (pseqdesc->linearmovement[0] > 0)
	{
		m_flGaitframe += (m_flGaitMovement / pseqdesc->linearmovement[0]) * pseqdesc->numframes;
	}
	else
	{
		m_flGaitframe += pseqdesc->fps * dt * pev->framerate;
	}

	// Do modulo
	m_flGaitframe = m_flGaitframe - (int)(m_flGaitframe / pseqdesc->numframes) * pseqdesc->numframes;
	if (m_flGaitframe < 0)
	{
		m_flGaitframe += pseqdesc->numframes;
	}
}

void CBasePlayer::ResetStamina( void )
{
	pev->fuser1 = 0;
	pev->fuser3 = 0;
	pev->fuser2 = 0;
}

float GetPlayerPitch( const edict_t *pEdict )
{
	CBasePlayer *pPlayer;

	if ( !pEdict )
		return 0;

	pPlayer = dynamic_cast<CBasePlayer *>( CBaseEntity::Instance( (entvars_t *)&pEdict->v ) );
	if ( pPlayer )
		return pPlayer->m_flPitch;

	return 0;
}

float GetPlayerYaw( const edict_t *pEdict )
{
	CBasePlayer *pPlayer;

	if ( !pEdict )
		return 0;

	pPlayer = dynamic_cast<CBasePlayer *>( CBaseEntity::Instance( (entvars_t *)&pEdict->v ) );
	if ( pPlayer )
		return pPlayer->m_flYaw;

	return 0;
}

int GetPlayerGaitsequence( const edict_t *pEdict )
{
	CBasePlayer *pPlayer;

	if ( !pEdict )
		return 1;

	pPlayer = dynamic_cast<CBasePlayer *>( CBaseEntity::Instance( (entvars_t *)&pEdict->v ) );
	if ( pPlayer )
		return pPlayer->m_iGaitsequence;

	return 1;
}

void CBasePlayer::SpawnClientSideCorpse( void )
{
	char *infobuffer = g_engfuncs.pfnGetInfoKeyBuffer( edict() );
	char *pModel = g_engfuncs.pfnInfoKeyValue( infobuffer, "model" );
	MESSAGE_BEGIN( MSG_ALL, gmsgSendCorpse );
		WRITE_STRING( pModel );
		WRITE_LONG( pev->origin.x * 128.0 );
		WRITE_LONG( pev->origin.y * 128.0 );
		WRITE_LONG( pev->origin.z * 128.0 );
		WRITE_COORD( pev->angles.x );
		WRITE_COORD( pev->angles.y );
		WRITE_COORD( pev->angles.z );
		WRITE_LONG( (pev->animtime - gpGlobals->time) * 100 );
		WRITE_BYTE( pev->sequence );
		WRITE_BYTE( pev->body );
		WRITE_BYTE( m_iTeam );
		WRITE_BYTE( entindex() );
	MESSAGE_END();
	m_canSwitchObserverModes = true;
	if ( TheTutor )
		TheTutor->OnEvent( EVENT_CLIENT_CORPSE_SPAWNED, this, NULL );
}

BOOL CBasePlayer::IsArmored( int nHitGroup )
{
	BOOL fApplyArmor = FALSE;

	if ( m_iKevlar )
	{
		switch ( nHitGroup )
		{
		case HITGROUP_GENERIC:
		case HITGROUP_CHEST:
		case HITGROUP_STOMACH:
		case HITGROUP_LEFTARM:
		case HITGROUP_RIGHTARM:
			fApplyArmor = TRUE;
			break;
		case HITGROUP_HEAD:
			if ( m_iKevlar == 2 )
				fApplyArmor = TRUE;
			break;
		}
	}
	return fApplyArmor;
}

BOOL CBasePlayer::ShouldDoLargeFlinch( int nHitGroup, int nGunType )
{
	if ( pev->flags & FL_DUCKING )
		return FALSE;

	if ( nHitGroup == HITGROUP_LEFTLEG )
		return FALSE;

	if ( nHitGroup == HITGROUP_RIGHTLEG )
		return FALSE;

	switch ( nGunType )
	{
	case WEAPON_SCOUT:
	case WEAPON_AUG:
	case WEAPON_SG550:
	case WEAPON_GALIL:
	case WEAPON_FAMAS:
	case WEAPON_AWP:
	case WEAPON_M3:
	case WEAPON_M4A1:
	case WEAPON_G3SG1:
	case WEAPON_DEAGLE:
	case WEAPON_SG552:
	case WEAPON_AK47:
		return TRUE;
	}
	return FALSE;
}

void CBasePlayer::SetPrefsFromUserinfo( char *infobuffer )
{
	const char *pszKeyVal = g_engfuncs.pfnInfoKeyValue( infobuffer, "_cl_autowepswitch" );
	if ( !*pszKeyVal )
		m_iAutoWepSwitch = 1;
	else
		m_iAutoWepSwitch = atoi( pszKeyVal );

	pszKeyVal = g_engfuncs.pfnInfoKeyValue( infobuffer, "_vgui_menus" );
	if ( !*pszKeyVal )
		m_bVGUIMenus = true;
	else
		m_bVGUIMenus = atoi( pszKeyVal ) != 0;

	pszKeyVal = g_engfuncs.pfnInfoKeyValue( infobuffer, "_ah" );
	if ( !*pszKeyVal )
		m_bShowHints = true;
	else
		m_bShowHints = atoi( pszKeyVal ) != 0;
}

bool CBasePlayer::IsLookingAtPosition( const Vector *pos, float angleTolerance ) const
{
	Vector to = *pos - (pev->origin + pev->view_ofs);
	Vector idealAngle = UTIL_VecToAngles( to );
	idealAngle.x = 360 - idealAngle.x;

	float deltaYaw = NormalizeAngle( idealAngle.y - pev->v_angle.y );
	float deltaPitch = NormalizeAngle( idealAngle.x - pev->v_angle.x );
	return abs( deltaYaw ) < angleTolerance && abs( deltaPitch ) < angleTolerance;
}

struct WeaponStruct
{
	int m_type;
	int m_price;
	int m_side;
	int m_slot;
	int m_ammoPrice;
};

WeaponStruct g_weaponStruct[MAX_WEAPONS] =
{
	{ WEAPON_NONE, 0, 0, 0, 0 },
	{ WEAPON_P228, P228_PRICE, 3, PISTOL_SLOT, AMMO_357SIG_PRICE },
	{ WEAPON_SCOUT, SCOUT_PRICE, 3, PRIMARY_WEAPON_SLOT, AMMO_762MM_PRICE },
	{ WEAPON_XM1014, XM1014_PRICE, 3, PRIMARY_WEAPON_SLOT, AMMO_BUCKSHOT_PRICE },
	{ WEAPON_MAC10, MAC10_PRICE, 2, PRIMARY_WEAPON_SLOT, AMMO_45ACP_PRICE },
	{ WEAPON_AUG, AUG_PRICE, 1, PRIMARY_WEAPON_SLOT, AMMO_556MM_PRICE },
	{ WEAPON_ELITE, ELITE_PRICE, 2, PISTOL_SLOT, AMMO_9MM_PRICE },
	{ WEAPON_FIVESEVEN, FIVESEVEN_PRICE, 3, PISTOL_SLOT, AMMO_357SIG_PRICE },
	{ WEAPON_UMP45, UMP45_PRICE, 1, PRIMARY_WEAPON_SLOT, AMMO_45ACP_PRICE },
	{ WEAPON_SG550, SG550_PRICE, 1, PRIMARY_WEAPON_SLOT, AMMO_556MM_PRICE },
	{ WEAPON_USP, USP_PRICE, 3, PISTOL_SLOT, AMMO_45ACP_PRICE },
	{ WEAPON_GLOCK18, GLOCK18_PRICE, 3, PISTOL_SLOT, AMMO_9MM_PRICE },
	{ WEAPON_MP5N, MP5NAVY_PRICE, 3, PRIMARY_WEAPON_SLOT, AMMO_9MM_PRICE },
	{ WEAPON_AWP, AWP_PRICE, 3, PRIMARY_WEAPON_SLOT, AMMO_338MAG_PRICE },
	{ WEAPON_M249, M249_PRICE, 3, PRIMARY_WEAPON_SLOT, AMMO_556MM_PRICE },
	{ WEAPON_M3, M3_PRICE, 3, PRIMARY_WEAPON_SLOT, AMMO_BUCKSHOT_PRICE },
	{ WEAPON_M4A1, M4A1_PRICE, 1, PRIMARY_WEAPON_SLOT, AMMO_556MM_PRICE },
	{ WEAPON_TMP, TMP_PRICE, 1, PRIMARY_WEAPON_SLOT, AMMO_9MM_PRICE },
	{ WEAPON_G3SG1, G3SG1_PRICE, 2, PRIMARY_WEAPON_SLOT, AMMO_762MM_PRICE },
	{ WEAPON_DEAGLE, DEAGLE_PRICE, 3, PISTOL_SLOT, AMMO_50AE_PRICE },
	{ WEAPON_SG552, SG552_PRICE, 2, PRIMARY_WEAPON_SLOT, AMMO_556MM_PRICE },
	{ WEAPON_AK47, AK47_PRICE, 2, PRIMARY_WEAPON_SLOT, AMMO_762MM_PRICE },
	{ WEAPON_P90, P90_PRICE, 3, PRIMARY_WEAPON_SLOT, AMMO_357SIG_PRICE },
	{ WEAPON_FAMAS, FAMAS_PRICE, 1, PRIMARY_WEAPON_SLOT, AMMO_556MM_PRICE },
	// The affordability table lists 2250 here, although the Galil costs 2000 to buy.
	{ WEAPON_GALIL, 2250, 2, PRIMARY_WEAPON_SLOT, AMMO_556MM_PRICE },
	{ WEAPON_SHIELDGUN, SHIELDGUN_PRICE, 1, PRIMARY_WEAPON_SLOT, 0 },
};

bool CBasePlayer::CanAffordPrimary( void )
{
	int account = m_iAccount;
	if ( m_iTeam == CT )
	{
		WeaponStruct *temp;
		for ( int i = 0; i < MAX_WEAPONS; ++i )
		{
			temp = &g_weaponStruct[i];
			if ( !(temp->m_side & 1) )
				continue;
			if ( temp->m_slot != PRIMARY_WEAPON_SLOT )
				continue;
			if ( account >= temp->m_price )
				return true;
		}
	}
	else if ( m_iTeam == TERRORIST )
	{
		WeaponStruct *temp;
		for ( int i = 0; i < MAX_WEAPONS; ++i )
		{
			temp = &g_weaponStruct[i];
			if ( !(temp->m_side & 2) )
				continue;
			if ( temp->m_slot != PRIMARY_WEAPON_SLOT )
				continue;
			if ( account >= temp->m_price )
				return true;
		}
	}
	return false;
}

bool CBasePlayer::CanAffordPrimaryAmmo( void )
{
	CBasePlayerWeapon *primary = (CBasePlayerWeapon *)m_rgpPlayerItems[PRIMARY_WEAPON_SLOT];
	if ( !primary )
		return false;

	for ( int i = 0; i < MAX_WEAPONS; ++i )
	{
		WeaponStruct *temp = &g_weaponStruct[i];
		if ( primary->m_iId == temp->m_type && m_iAccount >= temp->m_ammoPrice )
			return true;
	}
	return false;
}

bool CBasePlayer::CanAffordSecondaryAmmo( void )
{
	CBasePlayerWeapon *secondary = (CBasePlayerWeapon *)m_rgpPlayerItems[PISTOL_SLOT];
	if ( !secondary )
		return false;

	for ( int i = 0; i < MAX_WEAPONS; ++i )
	{
		WeaponStruct *temp = &g_weaponStruct[i];
		if ( secondary->m_iId == temp->m_type && m_iAccount >= temp->m_ammoPrice )
			return true;
	}
	return false;
}

bool CBasePlayer::CanAffordArmor( void )
{
	if ( m_iKevlar == 1 && pev->armorvalue == 100 && m_iAccount >= HELMET_PRICE )
		return true;
	return m_iAccount >= KEVLAR_PRICE;
}

bool CBasePlayer::CanAffordDefuseKit( void )
{
	return m_iAccount >= DEFUSEKIT_PRICE;
}

bool CBasePlayer::CanAffordGrenade( void )
{
	if ( m_iAccount >= HEGRENADE_PRICE )
		return true;
	if ( m_iAccount >= FLASHBANG_PRICE )
		return true;
	if ( m_iAccount >= SMOKEGRENADE_PRICE )
		return true;

	return false;
}

bool CBasePlayer::NeedsPrimaryAmmo( void )
{
	CBasePlayerWeapon *primary = (CBasePlayerWeapon *)m_rgpPlayerItems[PRIMARY_WEAPON_SLOT];
	if ( !primary || primary->m_iId == WEAPON_SHIELDGUN )
		return false;
	return m_rgAmmo[primary->m_iPrimaryAmmoType] < primary->iMaxAmmo1();
}

bool CBasePlayer::NeedsSecondaryAmmo( void )
{
	CBasePlayerWeapon *secondary = (CBasePlayerWeapon *)m_rgpPlayerItems[PISTOL_SLOT];
	if ( !secondary )
		return false;
	return m_rgAmmo[secondary->m_iPrimaryAmmoType] < secondary->iMaxAmmo1();
}

bool CBasePlayer::NeedsArmor( void )
{
	if ( !m_iKevlar )
		return true;
	return pev->armorvalue < 50;
}

bool CBasePlayer::NeedsDefuseKit( void )
{
	if ( m_bHasDefuser )
		return false;
	if ( m_iTeam != CT )
		return false;
	CHalfLifeMultiplay *mpRules = (CHalfLifeMultiplay *)g_pGameRules;
	return mpRules->m_bMapHasBombTarget;
}

bool CBasePlayer::NeedsGrenade( void )
{
	int iAmmoIndex;

	iAmmoIndex = GetAmmoIndex( "HEGrenade" );
	if ( iAmmoIndex != -1 )
	{
		if ( AmmoInventory( iAmmoIndex ) )
			return false;
	}

	iAmmoIndex = GetAmmoIndex( "Flashbang" );
	if ( iAmmoIndex != -1 )
	{
		if ( AmmoInventory( iAmmoIndex ) )
			return false;
	}

	iAmmoIndex = GetAmmoIndex( "SmokeGrenade" );
	if ( iAmmoIndex != -1 )
	{
		if ( AmmoInventory( iAmmoIndex ) )
			return false;
	}

	return true;
}

void CBasePlayer::ClientCommand( const char *cmd, const char *arg1, const char *arg2, const char *arg3 )
{
	BotArgs[0] = cmd;
	BotArgs[1] = arg1;
	BotArgs[2] = arg2;
	BotArgs[3] = arg3;

	UseBotArgs = true;
	::ClientCommand( edict() );
	UseBotArgs = false;
}

static char *shotgunAutoBuyString = "xm1014 m3";
static char *sniperrifleAutoBuyString = "awp sg550 g3sg1 scout";
static char *smgAutoBuyString = "p90 ump45 mp5 tmp mac10";
static char *machinegunAutoBuyString = "m249";
static char *pistolAutoBuyString = "deagle elites fn57 usp glock p228 shield";
static char *rifleAutoBuyString = "sg552 aug ak47 m4a1 galil famas";
static char *grenadeAutoBuyString = "hegren";
static char *flashkillAutoBuyString = "flash flash";

const char *GetBuyStringForWeaponClass( int weaponClass )
{
	switch ( weaponClass )
	{
	case WEAPONCLASS_PISTOL:
		return pistolAutoBuyString;
	case WEAPONCLASS_SNIPERRIFLE:
		return sniperrifleAutoBuyString;
	case WEAPONCLASS_GRENADE:
		return grenadeAutoBuyString;
	case WEAPONCLASS_SHOTGUN:
		return shotgunAutoBuyString;
	case WEAPONCLASS_SUBMACHINEGUN:
		return smgAutoBuyString;
	case WEAPONCLASS_MACHINEGUN:
		return machinegunAutoBuyString;
	case WEAPONCLASS_RIFLE:
		return rifleAutoBuyString;
	default:
		return NULL;
	}
}

void CBasePlayer::ClearAutoBuyData( void )
{
	m_autoBuyString[0] = '\0';
}

void CBasePlayer::AddAutoBuyData( const char *str )
{
	int len = strlen( m_autoBuyString );
	if ( len >= (int)sizeof(m_autoBuyString) - 1 )
		return;
	if ( len > 0 )
	{
		strcat( m_autoBuyString, " " );
		++len;
	}
	strncat( m_autoBuyString, str, sizeof(m_autoBuyString) - len );
}

void CBasePlayer::InitRebuyData( const char *str )
{
	if ( !str || strlen( str ) > 256 )
		return;

	if ( m_rebuyString )
	{
		delete [] m_rebuyString;
		m_rebuyString = NULL;
	}
	m_rebuyString = new char[strlen( str ) + 1];
	strcpy( m_rebuyString, str );
	m_rebuyString[strlen( str )] = 0;
}

void CBasePlayer::AutoBuy( void )
{
	const char *c;
	bool boughtPrimary = false;
	bool boughtSecondary = false;

	c = PickFlashKillWeaponString();
	if ( c )
		ParseAutoBuyString( c, boughtPrimary, boughtSecondary );
	c = PickGrenadeKillWeaponString();
	if ( c )
		ParseAutoBuyString( c, boughtPrimary, boughtSecondary );

	char prioritizedString[256];
	c = PickPrimaryCareerTaskWeapon();
	if ( c )
	{
		strcpy( prioritizedString, c );
		PrioritizeAutoBuyString( prioritizedString, m_autoBuyString );
		ParseAutoBuyString( prioritizedString, boughtPrimary, boughtSecondary );
	}
	c = PickSecondaryCareerTaskWeapon();
	if ( c )
	{
		strcpy( prioritizedString, c );
		PrioritizeAutoBuyString( prioritizedString, m_autoBuyString );
		ParseAutoBuyString( prioritizedString, boughtPrimary, boughtSecondary );
	}
	if ( m_autoBuyString )
		ParseAutoBuyString( m_autoBuyString, boughtPrimary, boughtSecondary );

	c = PickFlashKillWeaponString();
	if ( c )
		ParseAutoBuyString( c, boughtPrimary, boughtSecondary );

	if ( TheTutor )
		TheTutor->OnEvent( EVENT_PLAYER_LEFT_BUY_ZONE, NULL, NULL );
}

bool IsPrimaryWeaponClass( int classId )
{
	switch ( classId )
	{
	case WEAPONCLASS_SHOTGUN:
	case WEAPONCLASS_SNIPERRIFLE:
	case WEAPONCLASS_SUBMACHINEGUN:
	case WEAPONCLASS_MACHINEGUN:
	case WEAPONCLASS_RIFLE:
		return true;
	}
	return false;
}

bool IsPrimaryWeaponId( int id )
{
	const char *alias = WeaponIDToAlias( id );
	if ( !alias )
		return false;

	int classId = AliasToWeaponClass( alias );
	return IsPrimaryWeaponClass( classId );
}

bool IsSecondaryWeaponClass( int classId )
{
	return classId == WEAPONCLASS_PISTOL;
}

bool IsSecondaryWeaponId( int id )
{
	const char *alias = WeaponIDToAlias( id );
	if ( !alias )
		return false;

	int classId = AliasToWeaponClass( alias );
	return IsSecondaryWeaponClass( classId );
}

const char *GetWeaponAliasFromName( const char *weaponName )
{
	if ( !strncmp( "weapon_", weaponName, 7 ) )
		return weaponName + 7;
	return weaponName;
}

bool CurrentWeaponSatisfies( CBasePlayerWeapon *pWeapon, int id, int classId )
{
	if ( !pWeapon )
		return false;

	const char *weaponName = GetWeaponAliasFromName( pWeapon->pszName() );
	if ( id && id == AliasToWeaponID( weaponName ) )
		return true;
	if ( classId && classId == AliasToWeaponClass( weaponName ) )
		return true;
	return false;
}

const char *CBasePlayer::PickPrimaryCareerTaskWeapon( void )
{
	const int BufLen = 256;
	static char buf[BufLen];
	if ( !TheCareerTasks )
		return NULL;

	CBasePlayerWeapon *primary = (CBasePlayerWeapon *)m_rgpPlayerItems[PRIMARY_WEAPON_SLOT];
	std::vector<CCareerTask *> taskVector;
	CareerTaskListIt it;
	for ( it = TheCareerTasks->GetTasks()->begin(); it != TheCareerTasks->GetTasks()->end(); ++it )
	{
		CCareerTask *pTask = *it;

		if ( !pTask->IsComplete() && pTask->IsValidFor( this ) &&
			pTask->GetWeaponId() != WEAPON_HEGRENADE )
		{
			if ( IsPrimaryWeaponId( pTask->GetWeaponId() ) || IsPrimaryWeaponClass( pTask->GetWeaponClassId() ) )
			{
				if ( CurrentWeaponSatisfies( primary, pTask->GetWeaponId(), pTask->GetWeaponClassId() ) )
				{
					if ( !IsPrimaryWeaponId( pTask->GetWeaponId() ) )
					{
						return GetBuyStringForWeaponClass( pTask->GetWeaponClassId() );
					}
					return WeaponIDToAlias( pTask->GetWeaponId() );
				}
				taskVector.push_back( pTask );
			}
		}
	}

	if ( taskVector.size() > 1 )
	{
		int taskNum = RANDOM_LONG( 0, taskVector.size() - 1 );
		CCareerTask *temp = taskVector[0];
		taskVector[0] = taskVector[taskNum];
		taskVector[taskNum] = temp;
	}

	buf[0] = 0;
	for ( int i = 0; i < taskVector.size(); ++i )
	{
		CCareerTask *pTask = taskVector[i];
		if ( IsPrimaryWeaponId( pTask->GetWeaponId() ) )
			strncat( buf, WeaponIDToAlias( pTask->GetWeaponId() ), BufLen );
		else if ( IsPrimaryWeaponClass( pTask->GetWeaponClassId() ) )
			strncat( buf, GetBuyStringForWeaponClass( pTask->GetWeaponClassId() ), BufLen );
		strncat( buf, " ", BufLen );
	}

	return buf[0] ? buf : NULL;
}

const char *CBasePlayer::PickSecondaryCareerTaskWeapon( void )
{
	const int BufLen = 256;
	static char buf[BufLen];
	if ( !TheCareerTasks )
		return NULL;

	CBasePlayerWeapon *secondary = (CBasePlayerWeapon *)m_rgpPlayerItems[PISTOL_SLOT];
	std::vector<CCareerTask *> taskVector;
	CareerTaskListIt it;
	for ( it = TheCareerTasks->GetTasks()->begin(); it != TheCareerTasks->GetTasks()->end(); ++it )
	{
		CCareerTask *pTask = *it;

		if ( !pTask->IsComplete() && pTask->IsValidFor( this ) &&
			pTask->GetWeaponId() != WEAPON_HEGRENADE )
		{
			if ( IsSecondaryWeaponId( pTask->GetWeaponId() ) || IsSecondaryWeaponClass( pTask->GetWeaponClassId() ) )
			{
				if ( CurrentWeaponSatisfies( secondary, pTask->GetWeaponId(), pTask->GetWeaponClassId() ) )
				{
					if ( !IsSecondaryWeaponId( pTask->GetWeaponId() ) )
					{
						return GetBuyStringForWeaponClass( pTask->GetWeaponClassId() );
					}
					return WeaponIDToAlias( pTask->GetWeaponId() );
				}
				taskVector.push_back( pTask );
			}
		}
	}

	if ( taskVector.size() > 1 )
	{
		int taskNum = RANDOM_LONG( 0, taskVector.size() - 1 );
		CCareerTask *temp = taskVector[0];
		taskVector[0] = taskVector[taskNum];
		taskVector[taskNum] = temp;
	}

	buf[0] = 0;
	for ( int i = 0; i < taskVector.size(); ++i )
	{
		CCareerTask *pTask = taskVector[i];
		if ( IsSecondaryWeaponId( pTask->GetWeaponId() ) )
			strncat( buf, WeaponIDToAlias( pTask->GetWeaponId() ), BufLen );
		else if ( IsSecondaryWeaponClass( pTask->GetWeaponClassId() ) )
			strncat( buf, GetBuyStringForWeaponClass( pTask->GetWeaponClassId() ), BufLen );
		strncat( buf, " ", BufLen );
	}

	return buf[0] ? buf : NULL;
}

const char *CBasePlayer::PickFlashKillWeaponString( void )
{
	bool foundOne = false;
	CareerTaskListIt it = TheCareerTasks->GetTasks()->begin();
	while ( it != TheCareerTasks->GetTasks()->end() && !foundOne )
	{
		CCareerTask *pTask = *it;

		if ( !pTask->IsComplete() && pTask->IsValidFor( this ) &&
			!stricmp( pTask->GetTaskName(), "killblind" ) )
		{
			foundOne = true;
		}

		++it;
	}

	if ( !foundOne )
	{
		return NULL;
	}

	return flashkillAutoBuyString;
}

const char *CBasePlayer::PickGrenadeKillWeaponString( void )
{
	bool foundOne = false;
	CareerTaskListIt it = TheCareerTasks->GetTasks()->begin();
	while ( it != TheCareerTasks->GetTasks()->end() && !foundOne )
	{
		CCareerTask *pTask = *it;

		if ( !pTask->IsComplete() && pTask->IsValidFor( this ) &&
			pTask->GetWeaponId() == WEAPON_HEGRENADE )
		{
			foundOne = true;
		}

		++it;
	}

	if ( !foundOne )
	{
		return NULL;
	}

	return grenadeAutoBuyString;
}

void CBasePlayer::PrioritizeAutoBuyString( char *autobuyString, const char *priorityString )
{
	char newString[256];
	int newStringPos = 0;
	char priorityToken[32];

	if ( !priorityString || !autobuyString )
		return;

	const char *priorityChar = priorityString;
	while ( *priorityChar )
	{
		int i = 0;
		while ( *priorityChar && *priorityChar != ' ' )
		{
			priorityToken[i] = *priorityChar;
			++i;
			++priorityChar;
		}

		priorityToken[i] = 0;
		while ( *priorityChar == ' ' )
			++priorityChar;

		if ( !priorityToken[0] )
			continue;

		char *autoBuyPosition = strstr( autobuyString, priorityToken );
		if ( autoBuyPosition )
		{
			while ( *autoBuyPosition && *autoBuyPosition != ' ' )
			{
				newString[newStringPos] = *autoBuyPosition;
				*autoBuyPosition = ' ';
				++newStringPos;
				++autoBuyPosition;
			}
			newString[newStringPos++] = ' ';
		}
	}

	char *autobuyPosition = autobuyString;
	while ( *autobuyPosition )
	{
		while ( *autobuyPosition == ' ' )
			++autobuyPosition;
		while ( *autobuyPosition && *autobuyPosition != ' ' )
		{
			newString[newStringPos] = *autobuyPosition;
			++newStringPos;
			++autobuyPosition;
		}
		newString[newStringPos++] = ' ';
	}
	newString[newStringPos] = 0;
	sprintf( autobuyString, "%s", newString );
}

void CBasePlayer::ParseAutoBuyString( const char *string, bool &boughtPrimary, bool &boughtSecondary )
{
	char command[32];
	const char *c = string;
	if ( !c )
		return;

	while ( *c )
	{
		int i = 0;
		while ( *c && *c != ' ' && i < sizeof(command) - 1 )
		{
			command[i] = *c;
			++c;
			++i;
		}
		if ( *c == ' ' )
			++c;
		command[i] = 0;

		i = 0;
		while ( command[i] )
		{
			if ( command[i] == ' ' )
			{
				command[i] = 0;
				break;
			}
			++i;
		}

		if ( !command[0] )
			continue;

		AutoBuyInfoStruct *commandInfo = GetAutoBuyCommandInfo( command );
		if ( ShouldExecuteAutoBuyCommand( commandInfo, boughtPrimary, boughtSecondary ) )
		{
			ClientCommand( command );
			PostAutoBuyCommandProcessing( commandInfo, boughtPrimary, boughtSecondary );
		}
	}
}

bool CBasePlayer::ShouldExecuteAutoBuyCommand( const AutoBuyInfoStruct *commandInfo, bool boughtPrimary, bool boughtSecondary )
{
	if ( !commandInfo )
		return false;
	if ( boughtPrimary && (commandInfo->m_class & AUTOBUYCLASS_PRIMARY) && !(commandInfo->m_class & AUTOBUYCLASS_AMMO) )
		return false;
	if ( boughtSecondary && (commandInfo->m_class & AUTOBUYCLASS_SECONDARY) && !(commandInfo->m_class & AUTOBUYCLASS_AMMO) )
		return false;
	return true;
}

AutoBuyInfoStruct *CBasePlayer::GetAutoBuyCommandInfo( const char *command )
{
	AutoBuyInfoStruct *ret = NULL;
	int i = 0;
	AutoBuyInfoStruct *temp = g_autoBuyInfo;
	while ( !ret && temp->m_class )
	{
		temp = &g_autoBuyInfo[i++];
		if ( !stricmp( temp->m_command, command ) )
			ret = temp;
	}
	return ret;
}

void CBasePlayer::PostAutoBuyCommandProcessing( const AutoBuyInfoStruct *commandInfo, bool &boughtPrimary, bool &boughtSecondary )
{
	CBasePlayerWeapon *primary = (CBasePlayerWeapon *)m_rgpPlayerItems[PRIMARY_WEAPON_SLOT];
	CBasePlayerWeapon *secondary = (CBasePlayerWeapon *)m_rgpPlayerItems[PISTOL_SLOT];

	if ( !commandInfo )
		return;

	if ( primary && !stricmp( STRING( primary->pev->classname ), commandInfo->m_classname ) )
		boughtPrimary = true;
	else if ( !primary && (commandInfo->m_class & AUTOBUYCLASS_SHIELD) && HasShield() )
		boughtPrimary = true;
	else if ( secondary && !stricmp( STRING( secondary->pev->classname ), commandInfo->m_classname ) )
		boughtSecondary = true;
}

void CBasePlayer::BuildRebuyStruct( void )
{
	if ( m_bIsInRebuy )
		return;

	CBasePlayerWeapon *primary = (CBasePlayerWeapon *)m_rgpPlayerItems[PRIMARY_WEAPON_SLOT];
	CBasePlayerWeapon *secondary = (CBasePlayerWeapon *)m_rgpPlayerItems[PISTOL_SLOT];

	if ( primary )
	{
		m_rebuyStruct.m_primaryWeapon = primary->m_iId;
		m_rebuyStruct.m_primaryAmmo = m_rgAmmo[primary->m_iPrimaryAmmoType];
	}
	else if ( m_bOwnsShield )
	{
		m_rebuyStruct.m_primaryWeapon = WEAPON_SHIELDGUN;
		m_rebuyStruct.m_primaryAmmo = 0;
	}
	else
	{
		m_rebuyStruct.m_primaryWeapon = WEAPON_NONE;
		m_rebuyStruct.m_primaryAmmo = 0;
	}

	if ( secondary )
	{
		m_rebuyStruct.m_secondaryWeapon = secondary->m_iId;
		m_rebuyStruct.m_secondaryAmmo = m_rgAmmo[secondary->m_iPrimaryAmmoType];
	}
	else
	{
		m_rebuyStruct.m_secondaryWeapon = WEAPON_NONE;
		m_rebuyStruct.m_secondaryAmmo = 0;
	}

	int iAmmoIndex;

	iAmmoIndex = GetAmmoIndex( "HEGrenade" );
	if ( iAmmoIndex != -1 )
		m_rebuyStruct.m_heGrenade = m_rgAmmo[iAmmoIndex];
	else
		m_rebuyStruct.m_heGrenade = 0;
	iAmmoIndex = GetAmmoIndex( "Flashbang" );
	if ( iAmmoIndex != -1 )
		m_rebuyStruct.m_flashbang = m_rgAmmo[iAmmoIndex];
	else
		m_rebuyStruct.m_flashbang = 0;
	iAmmoIndex = GetAmmoIndex( "SmokeGrenade" );
	if ( iAmmoIndex != -1 )
		m_rebuyStruct.m_smokeGrenade = m_rgAmmo[iAmmoIndex];
	else
		m_rebuyStruct.m_smokeGrenade = 0;
	m_rebuyStruct.m_defuser = m_bHasDefuser;
	m_rebuyStruct.m_nightVision = m_bHasNightVision;
	m_rebuyStruct.m_armor = m_iKevlar;
}

void CBasePlayer::Rebuy( void )
{
	m_bIsInRebuy = true;

	char *fileData = m_rebuyString;
	fileData = MP_COM_Parse( fileData );
	char *token = MP_COM_GetToken();

	while ( fileData )
	{
		if ( !stricmp( token, "primaryWeapon" ) )
			RebuyPrimaryWeapon();
		else if ( !stricmp( token, "primaryAmmo" ) )
			RebuyPrimaryAmmo();
		else if ( !stricmp( token, "secondaryWeapon" ) )
			RebuySecondaryWeapon();
		else if ( !stricmp( token, "secondaryAmmo" ) )
			RebuySecondaryAmmo();
		else if ( !stricmp( token, "hegrenade" ) )
			RebuyHEGrenade();
		else if ( !stricmp( token, "flashbang" ) )
			RebuyFlashbang();
		else if ( !stricmp( token, "smokegrenade" ) )
			RebuySmokeGrenade();
		else if ( !stricmp( token, "defuser" ) )
			RebuyDefuser();
		else if ( !stricmp( token, "nightvision" ) )
			RebuyNightVision();
		else if ( !stricmp( token, "armor" ) )
			RebuyArmor();

		fileData = MP_COM_Parse( fileData );
		token = MP_COM_GetToken();
	}

	m_bIsInRebuy = false;

	if ( TheTutor )
		TheTutor->OnEvent( EVENT_PLAYER_LEFT_BUY_ZONE, NULL, NULL );
}

void CBasePlayer::RebuyPrimaryWeapon( void )
{
	if ( m_rgpPlayerItems[PRIMARY_WEAPON_SLOT] )
		return;

	if ( m_rebuyStruct.m_primaryWeapon )
	{
		const char *alias = WeaponIDToAlias( m_rebuyStruct.m_primaryWeapon );
		if ( alias )
			ClientCommand( alias );
	}
}

void CBasePlayer::RebuyPrimaryAmmo( void )
{
	CBasePlayerWeapon *primary = (CBasePlayerWeapon *)m_rgpPlayerItems[PRIMARY_WEAPON_SLOT];
	if ( !primary )
		return;

	if ( m_rebuyStruct.m_primaryAmmo > m_rgAmmo[primary->m_iPrimaryAmmoType] )
		ClientCommand( "primammo" );
}

void CBasePlayer::RebuySecondaryWeapon( void )
{
	if ( m_rebuyStruct.m_secondaryWeapon )
	{
		const char *alias = WeaponIDToAlias( m_rebuyStruct.m_secondaryWeapon );
		if ( alias )
			ClientCommand( alias );
	}
}

void CBasePlayer::RebuySecondaryAmmo( void )
{
	CBasePlayerWeapon *secondary = (CBasePlayerWeapon *)m_rgpPlayerItems[PISTOL_SLOT];
	if ( !secondary )
		return;

	if ( m_rebuyStruct.m_secondaryAmmo > m_rgAmmo[secondary->m_iPrimaryAmmoType] )
		ClientCommand( "secammo" );
}

void CBasePlayer::RebuyHEGrenade( void )
{
	int iAmmoIndex = GetAmmoIndex( "HEGrenade" );
	if ( iAmmoIndex == -1 )
		return;

	int numToBuy = m_rebuyStruct.m_heGrenade - m_rgAmmo[iAmmoIndex];
	if ( numToBuy > 0 )
	{
		for ( int i = 0; i < numToBuy; ++i )
			ClientCommand( "hegren" );
	}
}

void CBasePlayer::RebuyFlashbang( void )
{
	int iAmmoIndex = GetAmmoIndex( "Flashbang" );
	if ( iAmmoIndex == -1 )
		return;

	int numToBuy = m_rebuyStruct.m_flashbang - m_rgAmmo[iAmmoIndex];
	if ( numToBuy > 0 )
	{
		for ( int i = 0; i < numToBuy; ++i )
			ClientCommand( "flash" );
	}
}

void CBasePlayer::RebuySmokeGrenade( void )
{
	int iAmmoIndex = GetAmmoIndex( "SmokeGrenade" );
	if ( iAmmoIndex == -1 )
		return;

	int numToBuy = m_rebuyStruct.m_smokeGrenade - m_rgAmmo[iAmmoIndex];
	if ( numToBuy > 0 )
	{
		for ( int i = 0; i < numToBuy; ++i )
			ClientCommand( "sgren" );
	}
}

void CBasePlayer::RebuyDefuser( void )
{
	if ( m_rebuyStruct.m_defuser && !m_bHasDefuser )
		ClientCommand( "defuser" );
}

void CBasePlayer::RebuyNightVision( void )
{
	if ( m_rebuyStruct.m_nightVision && !m_bHasNightVision )
		ClientCommand( "nvgs" );
}

void CBasePlayer::RebuyArmor( void )
{
	if ( !m_rebuyStruct.m_armor )
		return;
	if ( m_rebuyStruct.m_armor <= m_iKevlar )
		return;

	if ( m_rebuyStruct.m_armor == 1 )
		ClientCommand( "vest" );
	else
		ClientCommand( "vesthelm" );
}

bool CBasePlayer::IsObservingPlayer( CBasePlayer *pPlayer )
{
	if ( pev->flags != FL_DORMANT && pPlayer && !FNullEnt( pPlayer->edict() ) )
	{
		if ( pev->iuser1 == OBS_IN_EYE && pev->iuser2 == pPlayer->entindex() )
			return true;
	}
	return false;
}

void CBasePlayer::UpdateLocation( bool forceUpdate )
{
	if ( !forceUpdate )
	{
		if ( m_flLastUpdateTime >= gpGlobals->time + 2 )
			return;
	}

	const char *placeName = "";
	if ( pev->deadflag == DEAD_NO && UTIL_IsGame( "czero" ) )
	{
		Place playerPlace = TheNavAreaGrid.GetPlace( &pev->origin );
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

	if ( placeName[0] && ( !m_lastLocation[0] || strcmp( placeName, m_lastLocation + 1 ) ) )
	{
		m_flLastUpdateTime = gpGlobals->time;
		snprintf( m_lastLocation, sizeof(m_lastLocation), "#%s", placeName );

		for ( int i = 1; i <= gpGlobals->maxClients; ++i )
		{
			CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex( i );
			if ( !player )
				continue;

			if ( m_iTeam == player->m_iTeam || player->m_iTeam == SPECTATOR )
			{
				MESSAGE_BEGIN( MSG_ONE, gmsgLocation, NULL, player->edict() );
					WRITE_BYTE( entindex() );
					WRITE_STRING( m_lastLocation );
				MESSAGE_END();
			}
			else if ( forceUpdate )
			{
				MESSAGE_BEGIN( MSG_ONE, gmsgLocation, NULL, player->edict() );
					WRITE_BYTE( entindex() );
					WRITE_STRING( "" );
				MESSAGE_END();
			}
		}
	}
}
