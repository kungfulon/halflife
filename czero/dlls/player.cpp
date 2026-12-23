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
/*

===== player.cpp ========================================================

  functions dealing with the player

*/

#include "extdll.h"
#include "util.h"

#include "cbase.h"
#include "player.h"
#include "trains.h"
#include "nodes.h"
#include "weapons.h"
#include "soundent.h"
#include "monsters.h"
#include "shake.h"
#include "decals.h"
#include "gamerules.h"
#include "game.h"
#include "pm_shared.h"
#include "hltv.h"
#include "cdll_dll.h"
#include "triggers.h"
#include "effects.h"
#include "studio.h"
#include "com_model.h"
#include "shared_util.h"

// #define DUCKFIX

extern DLL_GLOBAL ULONG		g_ulModelIndexPlayer;
extern DLL_GLOBAL BOOL		g_fGameOver;
int gEvilImpulse101;
extern DLL_GLOBAL int		g_iSkillLevel, gDisplayTitle;

BOOL gInitHUD = TRUE;
int LEVEL_BonusLevels = 0xfc000;
int CBasePlayer::gLevelLocks = LEVEL_BonusLevels | 6;

extern cvar_t logdetail;

extern void CopyToBodyQue(entvars_t* pev);
extern void respawn(entvars_t *pev, BOOL fCopyCorpse);
extern Vector VecBModelOrigin(entvars_t *pevBModel );
void UpdateEntitiesOnClientConnect( edict_t *pPlayer );
extern edict_t *EntSelectSpawnPoint( CBaseEntity *pPlayer );

// the world node graph
extern CGraph	WorldGraph;

#define min(a,b) (((a) < (b)) ? (a) : (b))
#define max(a,b) (((a) > (b)) ? (a) : (b))

#define TRAIN_ACTIVE	0x80
#define HIDEHUD_TIMER (1<<4)
#define HIDEHUD_MONEY (1<<5)
#define HIDEHUD_NIGHTVISION (1<<7)
#define HIDEHUD_CROSSHAIR (1<<6)
#define HITGROUP_SHIELD 8
#define DMG_GRENADE (1 << 24)
#define EF_NIGHTVISION (1<<8)
#define EF_SNIPERLASER (1<<9)
#define TRAIN_NEW		0xc0
#define TRAIN_OFF		0x00
#define TRAIN_NEUTRAL	0x01
#define TRAIN_SLOW		0x02
#define TRAIN_MEDIUM	0x03
#define TRAIN_FAST		0x04
#define TRAIN_BACK		0x05
#define	FLASH_DRAIN_TIME	 1.2 //100 units/3 minutes
#define	FLASH_CHARGE_TIME	 0.2 // 100 units/20 seconds  (seconds per unit)
#define AIRTIME	12		// lung full of air lasts this many seconds
#define	PLAYER_SEARCH_RADIUS	(float)64
#define CLIMB_SHAKE_FREQUENCY	22	// how many frames in between screen shakes when climbing
#define	MAX_CLIMB_SPEED			200	// fastest vertical climbing speed possible
#define	CLIMB_SPEED_DEC			15	// climbing deceleration rate
#define	CLIMB_PUNCH_X			-7  // how far to 'punch' client X axis when climbing
#define CLIMB_PUNCH_Z			7	// how far to 'punch' client Z axis when climbing
#define GEIGERDELAY 0.25
#define SUITUPDATETIME	3.5
#define SUITFIRSTUPDATETIME 0.1
#define clamp( val, min, max ) ( ((val) > (max)) ? (max) : ( ((val) < (min)) ? (min) : (val) ) )
#define DOT_1DEGREE   0.9998476951564
#define DOT_2DEGREE   0.9993908270191
#define DOT_3DEGREE   0.9986295347546
#define DOT_4DEGREE   0.9975640502598
#define DOT_5DEGREE   0.9961946980917
#define DOT_6DEGREE   0.9945218953683
#define DOT_7DEGREE   0.9925461516413
#define DOT_8DEGREE   0.9902680687416
#define DOT_9DEGREE   0.9876883405951
#define DOT_10DEGREE  0.9848077530122
#define DOT_15DEGREE  0.9659258262891
#define DOT_20DEGREE  0.9396926207859
#define DOT_25DEGREE  0.9063077870367

#define ARMOR_RATIO 0.5f
#define ARMOR_BONUS 0.5f

TYPEDESCRIPTION CBasePlayer::m_playerSaveData[] =
{
	DEFINE_FIELD( CBasePlayer, m_flFlashLightTime, FIELD_TIME ),
	DEFINE_FIELD( CBasePlayer, m_iFlashBattery, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_afButtonLast, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_afButtonPressed, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_afButtonReleased, FIELD_INTEGER ),
	DEFINE_ARRAY( CBasePlayer, m_rgItems, FIELD_INTEGER, 5 ),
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
	DEFINE_ARRAY( CBasePlayer, m_rgpPlayerItems, FIELD_CLASSPTR, 7 ),
	DEFINE_FIELD( CBasePlayer, m_pActiveItem, FIELD_CLASSPTR ),
	DEFINE_FIELD( CBasePlayer, m_pClientActiveItem, FIELD_CLASSPTR ),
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
	DEFINE_FIELD( CBasePlayer, m_tbdPrev, FIELD_TIME ),
	DEFINE_FIELD( CBasePlayer, m_pTank, FIELD_EHANDLE ),
	DEFINE_FIELD( CBasePlayer, m_iHideHUD, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_iFOV, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_iIncognito, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_iAccessoryBits, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_iTeam, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, random_seed, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_flFlinchTime, FIELD_FLOAT ),
	DEFINE_FIELD( CBasePlayer, m_flAnimTime, FIELD_FLOAT ),
	DEFINE_FIELD( CBasePlayer, m_bHighDamage, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_flVelocityModifier, FIELD_FLOAT ),
	DEFINE_FIELD( CBasePlayer, m_iLastZoom, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_bResumeZoom, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_flEjectBrass, FIELD_FLOAT ),
	DEFINE_FIELD( CBasePlayer, m_iKevlar, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_bNotKilled, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_bHasPrimary, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_flDeathThrowTime, FIELD_TIME ),
	DEFINE_FIELD( CBasePlayer, m_iThrowDirection, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_flLastTalk, FIELD_FLOAT ),
	DEFINE_FIELD( CBasePlayer, m_bJustConnected, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_fLastMovement, FIELD_FLOAT ),
	DEFINE_FIELD( CBasePlayer, m_bHasNightVision, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_bNightVisionOn, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_flIdleCheckTime, FIELD_FLOAT ),
	DEFINE_FIELD( CBasePlayer, m_iHostagesKilled, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_bIsDefusing, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_bFirstConnected, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_bFirstRestore, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_iHudIcons, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_iHudIconsCorrectWeapon, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_iHudIconsInPosition, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_stealthTrigger, FIELD_CLASSPTR ),
	DEFINE_FIELD( CBasePlayer, m_toolTrigger, FIELD_CLASSPTR ),
	DEFINE_FIELD( CBasePlayer, m_cameraTrigger, FIELD_CLASSPTR ),
	DEFINE_FIELD( CBasePlayer, m_lastx, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_lasty, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_flStartCharge, FIELD_FLOAT ),
	DEFINE_FIELD( CBasePlayer, m_flAmmoStartCharge, FIELD_FLOAT ),
	DEFINE_FIELD( CBasePlayer, m_flPlayAftershock, FIELD_FLOAT ),
	DEFINE_FIELD( CBasePlayer, m_flNextAmmoBurn, FIELD_FLOAT ),
	DEFINE_ARRAY( CBasePlayer, m_izSBarState, FIELD_INTEGER, 4 ),
	DEFINE_FIELD( CBasePlayer, m_flNextSBarUpdateTime, FIELD_TIME ),
	DEFINE_FIELD( CBasePlayer, m_flStatusBarDisappearDelay, FIELD_TIME ),
	DEFINE_ARRAY( CBasePlayer, m_SbarString0, FIELD_CHARACTER, 128 ),
	DEFINE_ARRAY( CBasePlayer, m_SbarString1, FIELD_CHARACTER, 128 ),
	DEFINE_FIELD( CBasePlayer, m_flNextChatTime, FIELD_FLOAT ),
	DEFINE_FIELD( CBasePlayer, m_iAutoWepSwitch, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_bVGUIMenus, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_bShowHints, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_bShieldDrawn, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_bLeftHanded, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_defuseTime, FIELD_FLOAT ),
	DEFINE_FIELD( CBasePlayer, m_fiberCamOrigin, FIELD_VECTOR ),
	DEFINE_FIELD( CBasePlayer, m_fiberCamAngle, FIELD_VECTOR ),
	DEFINE_FIELD( CBasePlayer, m_fiberCamID, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_inFiberCam, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_endingMission, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBasePlayer, m_LevelLocks, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, savedHudBits, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, savedIconBits, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayer, m_chatterTime, FIELD_TIME ),
	DEFINE_FIELD( CBasePlayer, m_forceEquip, FIELD_BOOLEAN ),
};

int giPrecacheGrunt;
int gmsgShake;
int gmsgFade;
int gmsgSelAmmo;
int gmsgFlashlight;
int gmsgFlashBattery;
int gmsgResetHUD;
int gmsgInitHUD;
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
int gmsgDeathMsg;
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
int gmsgSetCurWeap;
int gmsgSayText;
int gmsgTextMsg;
int gmsgSetFOV;
int gmsgShowMenu;
int gmsgGeigerRange;
int gmsgTeamNames;
int gmsgReceiveW;
int gmsgStatusText;
int gmsgStatusValue;
int gmsgBarTime;
int gmsgParticle;
int gmsgPartState;
int gmsgAccesBits;
int gmsgNightVision;
int gmsgSniperLaser;
int gmsgFiberCamera;
int gmsgSecurityCamera;
int gmsgHudIcons;
int gmsgLevelLocks;
int gmsgWorldMap;
int gmsgWindInfo;
int gmsgGrassInfo;

void LinkUserMessages( void )
{
	if ( gmsgSelAmmo )
		return;

	gmsgSelAmmo = REG_USER_MSG( "SelAmmo", 4 );
	gmsgCurWeapon = REG_USER_MSG( "CurWeapon", 4 );
	gmsgGeigerRange = REG_USER_MSG( "Geiger", 1 );
	gmsgFlashlight = REG_USER_MSG( "Flashlight", 2 );
	gmsgFlashBattery = REG_USER_MSG( "FlashBat", 1 );
	gmsgHealth = REG_USER_MSG( "Health", 1 );
	gmsgDamage = REG_USER_MSG( "Damage", 12 );
	gmsgBattery = REG_USER_MSG( "Battery", 2 );
	gmsgTrain = REG_USER_MSG( "Train", 1 );
	gmsgHudText = REG_USER_MSG( "HudText", -1 );
	gmsgSayText = REG_USER_MSG( "SayText", -1 );
	gmsgTextMsg = REG_USER_MSG( "TextMsg", -1 );
	gmsgWeaponList = REG_USER_MSG( "WeaponList", -1 );
	gmsgResetHUD = REG_USER_MSG( "ResetHUD", 1 );
	gmsgInitHUD = REG_USER_MSG( "InitHUD", 14 );
	gmsgShowGameTitle = REG_USER_MSG( "GameTitle", 1 );
	gmsgDeathMsg = REG_USER_MSG( "DeathMsg", -1 );
	gmsgScoreInfo = REG_USER_MSG( "ScoreInfo", 9 );
	gmsgTeamInfo = REG_USER_MSG( "TeamInfo", -1 );
	gmsgTeamScore = REG_USER_MSG( "TeamScore", -1 );
	gmsgGameMode = REG_USER_MSG( "GameMode", 1 );
	gmsgMOTD = REG_USER_MSG( "MOTD", -1 );
	gmsgServerName = REG_USER_MSG( "ServerName", -1 );
	gmsgAmmoPickup = REG_USER_MSG( "AmmoPickup", 2 );
	gmsgWeapPickup = REG_USER_MSG( "WeapPickup", 2 );
	gmsgItemPickup = REG_USER_MSG( "ItemPickup", -1 );
	gmsgHideWeapon = REG_USER_MSG( "HideWeapon", 1 );
	gmsgSetFOV = REG_USER_MSG( "SetFOV", 1 );
	gmsgShowMenu = REG_USER_MSG( "ShowMenu", -1 );
	gmsgShake = REG_USER_MSG( "ScreenShake", 6 );
	gmsgFade = REG_USER_MSG( "ScreenFade", 10 );
	gmsgAmmoX = REG_USER_MSG( "AmmoX", 2 );
	gmsgTeamNames = REG_USER_MSG( "TeamNames", -1 );
	gmsgParticle = REG_USER_MSG( "Particles", -1 );
	gmsgPartState = REG_USER_MSG( "PartState", -1 );
	gmsgReceiveW = REG_USER_MSG( "ReceiveW", 1 );
	gmsgStatusText = REG_USER_MSG( "StatusText", -1 );
	gmsgStatusValue = REG_USER_MSG( "StatusValue", 3 );
	gmsgAccesBits = REG_USER_MSG( "AccesBits", -1 );
	gmsgNightVision = REG_USER_MSG( "NightVision", 1 );
	gmsgSniperLaser = REG_USER_MSG( "SniperLaser", 1 );
	gmsgFiberCamera = REG_USER_MSG( "FiberCamera", -1 );
	gmsgSecurityCamera = REG_USER_MSG( "SecurityCam", -1 );
	gmsgHudIcons = REG_USER_MSG( "HudIcons", 6 );
	gmsgBarTime = REG_USER_MSG( "BarTime", 2 );
	gmsgLevelLocks = REG_USER_MSG( "LevelLocks", 4 );
	gmsgWorldMap = REG_USER_MSG( "MapInfo", 0 );
	gmsgWindInfo = REG_USER_MSG( "WindInfo", -1 );
	gmsgGrassInfo = REG_USER_MSG( "GrassInfo", -1 );
}

LINK_ENTITY_TO_CLASS( player, CBasePlayer );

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

void CBasePlayer::DeathSound()
{
	// temporarily using pain sounds for death sounds
	switch (RANDOM_LONG(1,5))
	{
	case 1:
		EMIT_SOUND(ENT(pev), CHAN_VOICE, "player/pl_pain5.wav", 1, ATTN_NORM);
		break;
	case 2:
		EMIT_SOUND(ENT(pev), CHAN_VOICE, "player/pl_pain6.wav", 1, ATTN_NORM);
		break;
	case 3:
		EMIT_SOUND(ENT(pev), CHAN_VOICE, "player/pl_pain7.wav", 1, ATTN_NORM);
		break;
	}
}

int CBasePlayer :: TakeHealth( float flHealth, int bitsDamageType )
{
	return CBaseMonster :: TakeHealth (flHealth, bitsDamageType);

}

Vector CBasePlayer :: GetGunPosition( )
{
//	UTIL_MakeVectors(pev->v_angle);
//	m_HackedGunPos = pev->view_ofs;
	Vector origin;

	origin = pev->origin + pev->view_ofs;

	return origin;
}

void CBasePlayer::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
	bool bShouldBleed = true;
	bool bShouldSpark = false;

	if ( pev->takedamage )
	{
		m_LastHitGroup = ptr->iHitgroup;

		CBaseEntity *pAttacker = CBaseEntity::Instance( pevAttacker );
		Vector v = pAttacker->pev->origin;

		if ( m_pActiveItem && FClassnameIs( m_pActiveItem->pev, "weapon_shieldgun" ) && FInViewCone( &v ) )
		{
			CBasePlayerWeapon *weap = (CBasePlayerWeapon *)m_pActiveItem;
			if ( weap->m_iWeaponState & WPNSTATE_SHIELD_DRAWN )
				ptr->iHitgroup = HITGROUP_SHIELD;
		}

		switch ( ptr->iHitgroup )
		{
		case HITGROUP_SHIELD:
			bShouldBleed = false;
			if ( RANDOM_LONG( 0, 1 ) )
				EMIT_SOUND( ENT(pev), CHAN_WEAPON, "weapons/ric_metal-1.wav", 1, ATTN_NORM );
			else
				EMIT_SOUND( ENT(pev), CHAN_WEAPON, "weapons/ric_metal-2.wav", 1, ATTN_NORM );

			UTIL_Sparks( ptr->vecEndPos );

			pev->punchangle.x = flDamage * RANDOM_FLOAT( -0.15, 0.15 );
			pev->punchangle.z = flDamage * RANDOM_FLOAT( -0.15, 0.15 );

			if ( pev->punchangle.x < 4 )
				pev->punchangle.x = -4;
			if ( pev->punchangle.z < -5 )
				pev->punchangle.z = -5;
			else if ( pev->punchangle.z > 5 )
				pev->punchangle.z = 5;
			break;

		case HITGROUP_GENERIC:
			break;

		case HITGROUP_HEAD:
			if ( m_iKevlar == 2 )
			{
				bShouldBleed = false;
				bShouldSpark = true;
			}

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
			break;
		case HITGROUP_RIGHTLEG:
			break;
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
				CBasePlayer *pPlayer = (CBasePlayer *)( CBaseEntity::Instance( pKiller ) );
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

void LogAttack(CBasePlayer *pAttacker, CBasePlayer *pVictim, int teamAttack, int healthHit, int armorHit, int newHealth, int newArmor, const char *killer_weapon_name)
{
}

bool CBasePlayer::HintMessage( const char *pMessage, BOOL bDisplayIfPlayerDead, BOOL bOverride )
{
	if ( !bDisplayIfPlayerDead && !IsAlive() )
		return false;
	if ( bOverride )
		return m_hintMessageQueue.AddMessage( pMessage );
	if ( m_bShowHints )
		return m_hintMessageQueue.AddMessage( pMessage );
	return true;
}

void CBasePlayer::GetCTHelp(CBaseEntity *newEnemy)
{
	CBaseEntity *pEntity = NULL;
	while ( (pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, 512 )) != NULL )
	{
		if ( strstr( STRING( pEntity->pev->classname ), "monster_ct_" ) )
		{
			CBaseMonster *pMonster = pEntity->MyMonsterPointer();
			if ( !pMonster->m_hEnemy )
			{
				pMonster->m_hEnemy = newEnemy;
				pMonster->m_vecEnemyLKP = newEnemy->pev->origin;
				pMonster->SetConditions( bits_COND_NEW_ENEMY );
			}
		}
	}
}

int CBasePlayer::TakeDamage(entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType)
{
	int bitsDamage = bitsDamageType;
	int ffound = TRUE;
	int fmajor;
	int fcritical;
	int fTookDamage;
	int ftrivial;
	float flRatio = ARMOR_RATIO;
	float flShieldRatio = 0;
	float flBonus = ARMOR_BONUS;
	float flHealthPrev = pev->health;
	// Original player attacks with no active item can read an unset gun ID below.
	int iGunType;
	bool bGasGrenade = false;

	CBaseEntity *pInflictor = CBaseEntity::Instance( pevInflictor );
	Vector v = pInflictor->pev->origin;
	if ( m_pActiveItem && FClassnameIs( m_pActiveItem->pev, "weapon_shieldgun" ) && FInViewCone( &v ) )
	{
		CBasePlayerWeapon *weap = (CBasePlayerWeapon *)m_pActiveItem;
		if ( weap->m_iWeaponState & WPNSTATE_SHIELD_DRAWN )
			m_LastHitGroup = HITGROUP_SHIELD;
	}

	if ( m_LastHitGroup == HITGROUP_SHIELD && !(bitsDamageType & (DMG_BLAST | DMG_GRENADE)) )
	{
		// Preserve the original x87 order of the squared terms.
		Vector delta = pev->origin - pevInflictor->origin;
		float dist = sqrt( delta.y * delta.y + delta.x * delta.x + delta.z * delta.z );
		if ( dist > 256 )
			return 0;

		flDamage = (int)((48 / dist) * flDamage * 0.75f);
	}

	int teamAttack = 0, armorHit = 0;
	CBasePlayer *pAttack = NULL;
	if ( pev->weapons & (1 << WEAPON_SHIELDGUN) )
		flShieldRatio = 0.2f;
	if ( m_bIsVIP == TRUE )
		flRatio *= 0.5;

	if ( bitsDamageType & (DMG_BLAST | DMG_GRENADE) )
	{
		if ( !IsAlive() )
			return 0;

		// Inferred repeat of the blast check. Scout eliminates it.
		if ( bitsDamageType & (DMG_GRENADE | DMG_BLAST) )
		{
			CGrenade *pGrenade;
			CBaseEntity *pInflictor = GetClassPtr( (CBaseEntity *)pevInflictor );

			bool bMolotov = !strcmp( STRING(pInflictor->pev->classname), "molotov" );
			bool bLAW = !strcmp( STRING(pInflictor->pev->classname), "law_rocket" );
			bool bGrenade = !strcmp( STRING(pInflictor->pev->classname), "grenade" );
			if ( bGrenade || bLAW || bMolotov )
			{
				pGrenade = GetClassPtr( (CGrenade *)pevInflictor );
				if ( bMolotov )
					UTIL_ScreenFade( this, Vector( 209, 48, 7 ), 0.2, 0.8, 102, FFADE_IN );

				if ( !CVAR_GET_FLOAT( "mp_friendlyfire" ) )
				{
					if ( pGrenade->m_iTeam == m_iTeam && pevAttacker != &edict()->v )
						return 0;
				}
				else
				{
					if ( pGrenade->m_iTeam == m_iTeam )
						teamAttack = 1;

					pAttack = (CBasePlayer *)( CBaseEntity::Instance( pevAttacker ) );
				}
			}
		}

		if ( !FNullEnt( ENT( pevInflictor ) ) )
			m_vBlastVector = pev->origin - pevInflictor->origin;

		if ( m_iKevlar )
		{
			if ( m_iKevlar == 1 && (m_LastHitGroup == HITGROUP_GENERIC ||
				 (m_LastHitGroup >= HITGROUP_CHEST && m_LastHitGroup <= HITGROUP_RIGHTARM)) )
			{
				float flNew = flDamage * flRatio;
				float flArmor = (flDamage - flNew);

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
					pev->armorvalue -= flArmor;
					armorHit = oldValue - (int)pev->armorvalue;
				}

				flDamage = flNew;
				if ( pev->armorvalue <= 0 )
					m_iKevlar = 0;

			}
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

		if ( player->m_iTeam == m_iTeam )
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

			flDamage *= 0.35;
		}

		if ( player->m_pActiveItem )
		{
			iGunType = player->m_pActiveItem->m_iId;
			flRatio += flShieldRatio;

			if ( !player->m_pActiveItem->m_bIsAccessory )
			{
				// The case order and four unmodified ratios are inferred.
				// Keep equal ratios separate to preserve Scout's jump table.
				switch ( iGunType )
				{
				case WEAPON_SHIELDGUN: flRatio *= 1.5; break;
				case WEAPON_M4A1: flRatio *= 1.4; break;
				case WEAPON_MP5NAVY: break;
				case WEAPON_AWP: flRatio *= 1.95; break;
				case WEAPON_SG552: flRatio *= 1.4; break;
				case WEAPON_G3SG1: flRatio *= 1.65; break;
				case WEAPON_SG550: flRatio *= 1.45; break;
				case WEAPON_M249: flRatio *= 1.5; break;
				case WEAPON_M60: flRatio *= 1.8; break;
				case WEAPON_USP: break;
				case WEAPON_M3: break;
				case WEAPON_DEAGLE: flRatio *= 1.5; break;
				case WEAPON_ELITE: flRatio *= 1.05; break;
				case WEAPON_AK47: flRatio *= 1.55; break;
				case WEAPON_FAMAS: flRatio *= 1.4; break;
				case WEAPON_GLOCK18: flRatio *= 1.05; break;
				case WEAPON_GALIL: flRatio *= 1.55; break;
				case WEAPON_P90: flRatio *= 1.5; break;
				case WEAPON_UMP45: break;
				case WEAPON_FIVESEVEN: flRatio *= 1.5; break;
				case WEAPON_MAC10: flRatio *= 0.95; break;
				case WEAPON_P228: flRatio *= 1.25; break;
				case WEAPON_SCOUT: flRatio *= 1.7; break;
				case WEAPON_AUG: flRatio *= 1.4; break;
				}
			}
			else
			{
				switch ( iGunType )
				{
				case ACCESSORY_KNIFE:
					flRatio *= 1.7;
					break;
				case 10:
					flRatio *= 1.7;
					break;
				case ACCESSORY_LAWS:
					flRatio *= 1.5;
					break;
				}
			}
		}

		if ( !(pev->flags & FL_DUCKING) &&
			((iGunType == WEAPON_AUG || iGunType == WEAPON_AWP || iGunType == WEAPON_M3 ||
			  iGunType == WEAPON_G3SG1 || iGunType == WEAPON_M4A1) ||
			 (iGunType == WEAPON_SCOUT || iGunType == WEAPON_SG552 || iGunType == WEAPON_AK47 ||
			  iGunType == WEAPON_GALIL || iGunType == WEAPON_FAMAS || iGunType == WEAPON_DEAGLE || iGunType == WEAPON_SG550)) )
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
			if ( (m_LastHitGroup == HITGROUP_HEAD && flDamage > 60) ||
				 (m_LastHitGroup != HITGROUP_HEAD && flDamage > 20) )
				m_bHighDamage = true;
			else
				m_bHighDamage = false;
			SetAnimation( PLAYER_FLINCH );
		}
	}

	m_lastDamageAmount = (int)flDamage;

	// The repeated kevlar checks are inferred. Scout folds them away.
	if ( m_iKevlar && !(bitsDamageType & (DMG_FALL | DMG_DROWN)) && m_iKevlar )
	{
		float flNew = flDamage * flRatio;
		float flArmor = (flDamage - flNew) * flBonus;

		if ( flArmor > pev->armorvalue && m_iKevlar )
		{
			armorHit = (int)flArmor;
			flArmor = pev->armorvalue * (1 / flBonus);
			flNew = flDamage - flArmor;
			pev->armorvalue = 0;
		}
		else
		{
			int oldValue = (int)pev->armorvalue;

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

	int i;
	for ( i = 0; i < CDMG_TIMEBASED; ++i )
	{
		if ( bitsDamageType & (DMG_PARALYZE << i) )
			m_rgbTimeBasedDamage[i] = 0;
	}

	CBaseEntity *newEnemy = CBaseEntity::Instance( pevAttacker );
	GetCTHelp( newEnemy );

	MESSAGE_BEGIN( MSG_SPEC, SVC_DIRECTOR );
		WRITE_BYTE( 9 );
		WRITE_BYTE( DRC_CMD_EVENT );
		WRITE_SHORT( ENTINDEX( edict() ) );
		WRITE_SHORT( ENTINDEX( ENT( pevInflictor ) ) );
		WRITE_LONG( 5 );
	MESSAGE_END();

	ftrivial = (pev->health > 75 || m_lastDamageAmount < 5);
	fmajor = (m_lastDamageAmount > 25);
	fcritical = (pev->health < 30);

	if ( bitsDamageType & DMG_SHOCK )
	{
		if ( RANDOM_LONG( 0, 99 ) < 50 )
			EMIT_SOUND( edict(), CHAN_VOICE, "player/electro1.wav", 1, ATTN_NORM );
		else
			EMIT_SOUND( edict(), CHAN_VOICE, "player/electro2.wav", 1, ATTN_NORM );
	}

	if ( bitsDamageType & DMG_BURN )
	{
		if ( RANDOM_LONG( 0, 99 ) < 50 )
			EMIT_SOUND( edict(), CHAN_VOICE, "player/burn1.wav", 1, ATTN_NORM );
		else
			EMIT_SOUND( edict(), CHAN_VOICE, "player/burn2.wav", 1, ATTN_NORM );
	}

	m_bitsDamageType |= bitsDamage; // Save this so we can report it to the client
	m_bitsHUDDamage = -1;  // make sure the damage bits get resent

	while (fTookDamage && (!ftrivial || (bitsDamage & DMG_TIMEBASED)) && ffound && bitsDamage)
	{
		ffound = FALSE;

		if (bitsDamage & DMG_CLUB)
		{
			if (fmajor)
				SetSuitUpdate("!HEV_DMG4", FALSE, SUIT_NEXT_IN_30SEC);	// minor fracture
			bitsDamage &= ~DMG_CLUB;
			ffound = TRUE;
		}
		if (bitsDamage & (DMG_FALL | DMG_CRUSH))
		{
			if (fmajor)
				SetSuitUpdate("!HEV_DMG5", FALSE, SUIT_NEXT_IN_30SEC);	// major fracture
			else
				SetSuitUpdate("!HEV_DMG4", FALSE, SUIT_NEXT_IN_30SEC);	// minor fracture

			bitsDamage &= ~(DMG_FALL | DMG_CRUSH);
			ffound = TRUE;
		}

		if (bitsDamage & DMG_BULLET)
		{
			if (m_lastDamageAmount > 5)
				SetSuitUpdate("!HEV_DMG6", FALSE, SUIT_NEXT_IN_30SEC);	// blood loss detected
			//else
			//	SetSuitUpdate("!HEV_DMG0", FALSE, SUIT_NEXT_IN_30SEC);	// minor laceration

			bitsDamage &= ~DMG_BULLET;
			ffound = TRUE;
		}

		if (bitsDamage & DMG_SLASH)
		{
			if (fmajor)
				SetSuitUpdate("!HEV_DMG1", FALSE, SUIT_NEXT_IN_30SEC);	// major laceration
			else
				SetSuitUpdate("!HEV_DMG0", FALSE, SUIT_NEXT_IN_30SEC);	// minor laceration

			bitsDamage &= ~DMG_SLASH;
			ffound = TRUE;
		}

		if (bitsDamage & DMG_SONIC)
		{
			if (fmajor)
				SetSuitUpdate("!HEV_DMG2", FALSE, SUIT_NEXT_IN_1MIN);	// internal bleeding
			bitsDamage &= ~DMG_SONIC;
			ffound = TRUE;
		}

		if (bitsDamage & (DMG_POISON | DMG_PARALYZE))
		{
			SetSuitUpdate("!HEV_DMG3", FALSE, SUIT_NEXT_IN_1MIN);	// blood toxins detected
			bitsDamage &= ~(DMG_POISON | DMG_PARALYZE);
			ffound = TRUE;
		}

		if (bitsDamage & DMG_ACID)
		{
			SetSuitUpdate("!HEV_DET1", FALSE, SUIT_NEXT_IN_1MIN);	// hazardous chemicals detected
			bitsDamage &= ~DMG_ACID;
			ffound = TRUE;
		}

		if (bitsDamage & DMG_NERVEGAS)
		{
			SetSuitUpdate("!HEV_DET0", FALSE, SUIT_NEXT_IN_1MIN);	// biohazard detected
			bitsDamage &= ~DMG_NERVEGAS;
			ffound = TRUE;
		}

		if (bitsDamage & DMG_RADIATION)
		{
			SetSuitUpdate("!HEV_DET2", FALSE, SUIT_NEXT_IN_1MIN);	// radiation detected
			bitsDamage &= ~DMG_RADIATION;
			ffound = TRUE;
		}
		if (bitsDamage & DMG_SHOCK)
		{
			bitsDamage &= ~DMG_SHOCK;
			ffound = TRUE;
		}
	}

	if (fTookDamage && !ftrivial && fmajor && flHealthPrev >= 75)
	{
		// first time we take major damage...
		// turn automedic on if not on
		SetSuitUpdate("!HEV_MED1", FALSE, SUIT_NEXT_IN_30MIN);	// automedic on

		// give morphine shot if not given recently
		SetSuitUpdate("!HEV_HEAL7", FALSE, SUIT_NEXT_IN_30MIN);	// morphine shot
	}

	if (fTookDamage && !ftrivial && fcritical && flHealthPrev < 75)
	{

		// already took major damage, now it's critical...
		if (pev->health < 6)
			SetSuitUpdate("!HEV_HLTH3", FALSE, SUIT_NEXT_IN_10MIN);	// near death
		else if (pev->health < 20)
			SetSuitUpdate("!HEV_HLTH2", FALSE, SUIT_NEXT_IN_10MIN);	// health critical

		// give critical health warnings
		if (!RANDOM_LONG(0,3) && flHealthPrev < 50)
			SetSuitUpdate("!HEV_DMG7", FALSE, SUIT_NEXT_IN_5MIN); //seek medical attention
	}

	// if we're taking time based damage, warn about its continuing effects
	if (fTookDamage && (bitsDamageType & DMG_TIMEBASED) && flHealthPrev < 75)
		{
			if (flHealthPrev < 50)
			{
				if (!RANDOM_LONG(0,3))
					SetSuitUpdate("!HEV_DMG7", FALSE, SUIT_NEXT_IN_5MIN); //seek medical attention
			}
			else
				SetSuitUpdate("!HEV_HLTH1", FALSE, SUIT_NEXT_IN_10MIN);	// health dropping
		}

	return fTookDamage;
}

void CBasePlayer::PackDeadPlayerItems( void )
{
	int iWeaponRules;
	int iAmmoRules;
	int i;
	CBasePlayerWeapon *rgpPackWeapons[ 20 ];// 20 hardcoded for now. How to determine exactly how many weapons we have?
	int iPackAmmo[ MAX_AMMO_SLOTS + 1];
	int iPW = 0;// index into packweapons array
	int iPA = 0;// index into packammo array

	memset(rgpPackWeapons, 0, sizeof(rgpPackWeapons) );
	memset(iPackAmmo, -1, sizeof(iPackAmmo) );

	// get the game rules
	iWeaponRules = g_pGameRules->DeadPlayerWeapons( this );
 	iAmmoRules = g_pGameRules->DeadPlayerAmmo( this );

	if ( iWeaponRules == GR_PLR_DROP_GUN_NO && iAmmoRules == GR_PLR_DROP_AMMO_NO )
	{
		// nothing to pack. Remove the weapons and return. Don't call create on the box!
		RemoveAllItems( TRUE );
		return;
	}

// go through all of the weapons and make a list of the ones to pack
	for ( i = 0 ; i < MAX_ITEM_TYPES ; i++ )
	{
		if ( m_rgpPlayerItems[ i ] )
		{
			// there's a weapon here. Should I pack it?
			CBasePlayerItem *pPlayerItem = m_rgpPlayerItems[ i ];

			while ( pPlayerItem )
			{
				switch( iWeaponRules )
				{
				case GR_PLR_DROP_GUN_ACTIVE:
					if ( m_pActiveItem && pPlayerItem == m_pActiveItem )
					{
						rgpPackWeapons[ iPW++ ] = (CBasePlayerWeapon *)pPlayerItem;
					}
					break;

				case GR_PLR_DROP_GUN_ALL:
					rgpPackWeapons[ iPW++ ] = (CBasePlayerWeapon *)pPlayerItem;
					break;

				default:
					break;
				}

				pPlayerItem = pPlayerItem->m_pNext;
			}
		}
	}

// now go through ammo and make a list of which types to pack.
	if ( iAmmoRules != GR_PLR_DROP_AMMO_NO )
	{
		for ( i = 0 ; i < MAX_AMMO_SLOTS ; i++ )
		{
			if ( m_rgAmmo[ i ] > 0 )
			{
				// player has some ammo of this type.
				switch ( iAmmoRules )
				{
				case GR_PLR_DROP_AMMO_ALL:
					iPackAmmo[ iPA++ ] = i;
					break;

				case GR_PLR_DROP_AMMO_ACTIVE:
					if ( m_pActiveItem && i == m_pActiveItem->PrimaryAmmoIndex() )
					{
						// this is the primary ammo type for the active weapon
						iPackAmmo[ iPA++ ] = i;
					}
					else if ( m_pActiveItem && i == m_pActiveItem->SecondaryAmmoIndex() )
					{
						// this is the secondary ammo type for the active weapon
						iPackAmmo[ iPA++ ] = i;
					}
					break;

				default:
					break;
				}
			}
		}
	}

// create a box to pack the stuff into.
	CWeaponBox *pWeaponBox = (CWeaponBox *)CBaseEntity::Create( "weaponbox", pev->origin, pev->angles, edict() );

	pWeaponBox->pev->angles.x = 0;// don't let weaponbox tilt.
	pWeaponBox->pev->angles.z = 0;

	pWeaponBox->SetThink( &CWeaponBox::Kill );
	pWeaponBox->pev->nextthink = gpGlobals->time + 120;

// back these two lists up to their first elements
	iPA = 0;
	iPW = 0;

	while ( iPackAmmo[iPA] != -1 )
	{
		pWeaponBox->PackAmmo( MAKE_STRING( CBasePlayerItem::AmmoInfoArray[iPackAmmo[iPA]].pszName ), m_rgAmmo[iPackAmmo[iPA]] );
		iPA++;
	}

	while ( rgpPackWeapons[iPW] )
	{
		pWeaponBox->PackWeapon( rgpPackWeapons[iPW] );
		iPW++;
	}

	pWeaponBox->pev->velocity = pev->velocity * 1.2;

	RemoveAllItems( TRUE );// now strip off everything that wasn't handled by the code above.
}

void CBasePlayer::RemoveAllItems( BOOL removeSuit )
{
	if (m_pActiveItem)
	{
		ResetAutoaim( );
		m_pActiveItem->Holster( );
		m_pActiveItem = NULL;
	}

	FlashlightTurnOff();
	if ( m_bHasNightVision )
	{
		NightVisionTurnOff();
		m_bHasNightVision = FALSE;
	}
	m_pLastItem = NULL;

	int i;
	CBasePlayerItem *pPendingItem;
	for (i = 0; i < MAX_ITEM_TYPES; i++)
	{
		m_pActiveItem = m_rgpPlayerItems[i];
		while (m_pActiveItem)
		{
			pPendingItem = m_pActiveItem->m_pNext;
			m_pActiveItem->Drop( );
			m_pActiveItem = pPendingItem;
		}
		m_rgpPlayerItems[i] = NULL;
	}
	m_pActiveItem = NULL;

	pev->viewmodel		= 0;
	pev->weaponmodel	= 0;

	if ( removeSuit )
	{
		pev->weapons = 0;
		m_iAccessoryBits = 0;
	}
	else
	{
		pev->weapons &= ~WEAPON_ALLWEAPONS;
		m_iAccessoryBits &= ~WEAPON_ALLWEAPONS;
	}

	for ( i = 0; i < MAX_AMMO_SLOTS;i++)
		m_rgAmmo[i] = 0;

	UpdateClientData();
	// send Selected Weapon Message to our client
	MESSAGE_BEGIN( MSG_ONE, gmsgCurWeapon, NULL, pev );
		WRITE_BYTE(0);
		WRITE_BYTE(0);
		WRITE_BYTE(0);
		WRITE_BYTE(0);
	MESSAGE_END();
}

void CBasePlayer::SetProgressBarTime( int time )
{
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

entvars_t *g_pevLastInflictor;

void CBasePlayer::Killed( entvars_t *pevAttacker, int iGib )
{
	CSound *pSound;
	if ( m_LastHitGroup == HITGROUP_HEAD )
		m_bHeadshotKilled = true;

	if ( !m_bKilledByBomb )
		g_pGameRules->PlayerKilled( this, pevAttacker, g_pevLastInflictor );

	if ( m_pTank )
	{
		m_pTank->Use( this, this, USE_OFF, 0 );
		m_pTank = NULL;
	}

	pSound = CSoundEnt::SoundPointerForIndex( CSoundEnt::ClientSoundIndex( edict() ) );
	if ( pSound )
		pSound->Reset();

	SetAnimation( PLAYER_DIE );

	pev->modelindex = g_ulModelIndexPlayer;
	pev->deadflag = DEAD_DYING;
	pev->movetype = MOVETYPE_TOSS;
	pev->takedamage = DAMAGE_NO;
	pev->gamestate = 1;
	m_bShieldDrawn = false;
	pev->flags &= ~FL_FROZEN;
	pev->flags &= ~FL_ONGROUND;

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

		m_iThrowDirection = 0;
	}

	SetSuitUpdate( NULL, FALSE, 0 );
	m_iClientHealth = 0;
	MESSAGE_BEGIN( MSG_ONE, gmsgHealth, NULL, pev );
		WRITE_BYTE( m_iClientHealth );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_ONE, gmsgCurWeapon, NULL, pev );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 0xFF );
		WRITE_BYTE( 0xFF );
		WRITE_BYTE( 0xFF );
	MESSAGE_END();

	m_iFOV = m_iClientFOV = 0;
	MESSAGE_BEGIN( MSG_ONE, gmsgSetFOV, NULL, pev );
		WRITE_BYTE( 0 );
	MESSAGE_END();

	m_bNotKilled = false;
	if ( m_bHasC4 == TRUE )
	{
		DropPlayerItem( "weapon_c4" );
	}
	else if ( m_bHasDefuser == TRUE )
	{
		m_bHasDefuser = false;
		pev->body = 0;
		GiveNamedItem( "item_thighpack" );
	}

	m_bIsDefusing = false;

	SetThink( &CBasePlayer::PlayerDeathThink );
	pev->nextthink = gpGlobals->time + 0.1;
	pev->solid = SOLID_NOT;

	if ( m_bPunishedForTK )
	{
		m_bPunishedForTK = false;
	}

	if ( (pev->health < -9000 && iGib != GIB_NEVER) || (iGib == GIB_ALWAYS && g_iSkillLevel != 0) )
	{
		pev->solid = SOLID_NOT;
		GibMonster();
		pev->effects |= EF_NODRAW;
		return;
	}

	DeathSound();
	pev->angles.x = 0;
	pev->angles.z = 0;
}

void CBasePlayer::SetAnimation( PLAYER_ANIM playerAnim )
{
	int animDesired;
	float speed;
	char szAnim[64];
	int hopSeq, leapSeq;

	if ( !pev->modelindex )
		return;

	if ( ( playerAnim == PLAYER_FLINCH || playerAnim == PLAYER_LARGE_FLINCH ) && (pev->weapons & (1 << WEAPON_SHIELDGUN)) )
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

	case ACT_WALK:
		if ( (m_Activity != ACT_RANGE_ATTACK1 && m_Activity != ACT_RANGE_ATTACK2 &&
			m_Activity != ACT_FLINCH && m_Activity != ACT_LARGE_FLINCH && m_Activity != ACT_RELOAD)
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
					if ( !m_szAnimExtention[0] )
						strcpy( m_szAnimExtention, "knife" );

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

		if ( ( playerAnim == PLAYER_FLINCH || playerAnim == PLAYER_LARGE_FLINCH ) &&
			(pev->weapons & (1 << WEAPON_SHIELDGUN)) && m_bShieldDrawn )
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

				if ( m_bHighDamage == TRUE )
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
		else if ( m_bKilledByBomb == TRUE || m_bKilledByGrenade == TRUE )
		{
			UTIL_MakeVectors( pev->angles );
			float flDot = DotProduct( gpGlobals->v_forward, m_vBlastVector );
			if ( flDot > 0 )
				animDesired = LookupSequence( "left" );
			else if ( RANDOM_LONG( 0, 1 ) )
				animDesired = LookupSequence( "crouch_die" );
			else
				animDesired = LookupActivity( ACT_DIE_HEADSHOT );

			if ( m_bKilledByBomb == TRUE )
				m_iThrowDirection = 4;
			else if ( m_bKilledByGrenade == TRUE )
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

void CBasePlayer::TabulateAmmo( void )
{
	ammo_buckshot = AmmoInventory( GetAmmoIndex( "buckshot" ) );
	ammo_9mm = AmmoInventory( GetAmmoIndex( "9mm" ) );
	ammo_556nato = AmmoInventory( GetAmmoIndex( "556Nato" ) );
	ammo_556natobox = AmmoInventory( GetAmmoIndex( "556NatoBox" ) );
	ammo_762nato = AmmoInventory( GetAmmoIndex( "762Nato" ) );
	ammo_762natobox = AmmoInventory( GetAmmoIndex( "762NatoBox" ) );
	ammo_45acp = AmmoInventory( GetAmmoIndex( "45acp" ) );
	ammo_50ae = AmmoInventory( GetAmmoIndex( "50AE" ) );
	ammo_338mag = AmmoInventory( GetAmmoIndex( "338Magnum" ) );
	ammo_57mm = AmmoInventory( GetAmmoIndex( "57mm" ) );
	ammo_357sig = AmmoInventory( GetAmmoIndex( "357SIG" ) );
}

void CBasePlayer::WaterMove()
{
	int air;

	if (pev->movetype == MOVETYPE_NOCLIP)
		return;

	if (pev->health < 0)
		return;

	// waterlevel 0 - not in water
	// waterlevel 1 - feet in water
	// waterlevel 2 - waist in water
	// waterlevel 3 - head in water

	if (pev->waterlevel != 3)
	{
		// not underwater

		// play 'up for air' sound
		if (pev->air_finished < gpGlobals->time)
			EMIT_SOUND(ENT(pev), CHAN_VOICE, "player/pl_wade1.wav", 1, ATTN_NORM);
		else if (pev->air_finished < gpGlobals->time + 9)
			EMIT_SOUND(ENT(pev), CHAN_VOICE, "player/pl_wade2.wav", 1, ATTN_NORM);

		pev->air_finished = gpGlobals->time + AIRTIME;
		pev->dmg = 2;

		// if we took drowning damage, give it back slowly
		if (m_idrowndmg > m_idrownrestored)
		{
			// set drowning damage bit.  hack - dmg_drownrecover actually
			// makes the time based damage code 'give back' health over time.
			// make sure counter is cleared so we start count correctly.

			// NOTE: this actually causes the count to continue restarting
			// until all drowning damage is healed.

			m_bitsDamageType |= DMG_DROWNRECOVER;
			m_bitsDamageType &= ~DMG_DROWN;
			m_rgbTimeBasedDamage[itbd_DrownRecover] = 0;
		}

	}
	else
	{	// fully under water
		// stop restoring damage while underwater
		m_bitsDamageType &= ~DMG_DROWNRECOVER;
		m_rgbTimeBasedDamage[itbd_DrownRecover] = 0;

		if (pev->air_finished < gpGlobals->time)		// drown!
		{
			if (pev->pain_finished < gpGlobals->time)
			{
				// take drowning damage
				pev->dmg += 1;
				if (pev->dmg > 5)
					pev->dmg = 5;
				TakeDamage(VARS(eoNullEntity), VARS(eoNullEntity), pev->dmg, DMG_DROWN);
				pev->pain_finished = gpGlobals->time + 1;

				// track drowning damage, give it back when
				// player finally takes a breath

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

	// make bubbles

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

	if (pev->watertype == CONTENT_LAVA)		// do damage
	{
		if (pev->dmgtime < gpGlobals->time)
			TakeDamage(VARS(eoNullEntity), VARS(eoNullEntity), 10 * pev->waterlevel, DMG_BURN);
	}
	else if (pev->watertype == CONTENT_SLIME)		// do damage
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

void CBasePlayer::PlayerDeathThink(void)
{
	float flForward;

	if (FBitSet(pev->flags, FL_ONGROUND))
	{
		flForward = pev->velocity.Length() - 20;
		if (flForward <= 0)
			pev->velocity = g_vecZero;
		else
			pev->velocity = flForward * pev->velocity.Normalize();
	}

	if ( HasWeapons() )
	{
		// we drop the guns here because weapons that have an area effect and can kill their user
		// will sometimes crash coming back from CBasePlayer::Killed() if they kill their owner because the
		// player class sometimes is freed. It's safer to manipulate the weapons once we know
		// we aren't calling into any of their code anymore through the player pointer.
		PackDeadPlayerItems();
	}

	if (pev->modelindex && (!m_fSequenceFinished) && (pev->deadflag == DEAD_DYING))
	{
		StudioFrameAdvance( );

		m_iRespawnFrames++;
		if ( m_iRespawnFrames < 120 )   // 120 frames at 30fps -- animations should be no longer than this
			return;
	}

	// once we're done animating our death and we're on the ground, we want to set movetype to None so our dead body won't do collisions and stuff anymore
	// this prevents a bug where the dead body would go to a player's head if he walked over it while the dead player was clicking their button to respawn
	if ( pev->movetype != MOVETYPE_NONE && FBitSet(pev->flags, FL_ONGROUND) )
		pev->movetype = MOVETYPE_NONE;

	if ( pev->deadflag == DEAD_DYING )
		pev->deadflag = DEAD_DEAD;

	StopAnimation();

	pev->effects |= EF_NOINTERP;
	pev->framerate = 0.0;

	BOOL fAnyButtonDown = (pev->button & ~IN_SCORE );

	// wait for all buttons released
	if (pev->deadflag == DEAD_DEAD)
	{
		if (fAnyButtonDown)
			return;

		if ( g_pGameRules->FPlayerCanRespawn( this ) )
		{
			m_fDeadTime = gpGlobals->time;
			pev->deadflag = DEAD_RESPAWNABLE;
		}

		return;
	}

// if the player has been dead for one second longer than allowed by forcerespawn,
// forcerespawn isn't on. Send the player off to an intermission camera until they
// choose to respawn.
	if ( g_pGameRules->IsMultiplayer() && ( gpGlobals->time > (m_fDeadTime + 6) ) &&  !(m_afPhysicsFlags & PFLAG_OBSERVER) )
	{
		// go to dead camera.
		StartDeathCam();
	}

// wait for any button down,  or mp_forcerespawn is set and the respawn time is up
	if (!fAnyButtonDown
		&& !( g_pGameRules->IsMultiplayer() && forcerespawn.value > 0 && (gpGlobals->time > (m_fDeadTime + 5))) )
		return;

	pev->button = 0;
	m_iRespawnFrames = 0.0f;

	//ALERT(at_console, "Respawn\n");

	respawn(pev, !(m_afPhysicsFlags & PFLAG_OBSERVER) );// don't copy a corpse if we're in deathcam.
	pev->nextthink = -1;
}

void CBasePlayer::StartFiberCamera(Vector cam_origin, Vector cam_angle, const int cameraEntityID)
{
	MESSAGE_BEGIN( MSG_ONE, gmsgFiberCamera, NULL, pev );
		WRITE_BYTE( 1 );
		WRITE_SHORT( cameraEntityID );
		WRITE_COORD( cam_origin.x );
		WRITE_COORD( cam_origin.y );
		WRITE_COORD( cam_origin.z );
		WRITE_COORD( cam_angle.x );
		WRITE_COORD( cam_angle.y );
		WRITE_COORD( cam_angle.z );
	MESSAGE_END();

	pev->iuser1 = 2;
	pev->iuser2 = cameraEntityID;
	SET_VIEW( edict(), INDEXENT( cameraEntityID ) );

	m_fiberCamOrigin = cam_origin;
	m_fiberCamAngle = cam_angle;
	m_fiberCamID = cameraEntityID;
	m_inFiberCam = true;
}

void CBasePlayer::StopFiberCamera()
{
	MESSAGE_BEGIN( MSG_ONE, gmsgFiberCamera, NULL, pev );
		WRITE_BYTE( 0 );
		WRITE_SHORT( 0 );
		WRITE_COORD( 0 );
		WRITE_COORD( 0 );
		WRITE_COORD( 0 );
		WRITE_COORD( 0 );
		WRITE_COORD( 0 );
		WRITE_COORD( 0 );
	MESSAGE_END();

	pev->iuser1 = 0;
	pev->iuser2 = 0;
	SET_VIEW( edict(), edict() );

	m_fiberCamOrigin = Vector( 0, 0, 0 );
	m_fiberCamAngle = Vector( 0, 0, 0 );
	m_fiberCamID = 0;
	m_inFiberCam = false;
}

void CBasePlayer::StartDeathCam( void )
{
	edict_t *pSpot, *pNewSpot;
	int iRand;

	if ( pev->view_ofs == g_vecZero )
	{
		// don't accept subsequent attempts to StartDeathCam()
		return;
	}

	pSpot = FIND_ENTITY_BY_CLASSNAME( NULL, "info_intermission");

	if ( !FNullEnt( pSpot ) )
	{
		// at least one intermission spot in the world.
		iRand = RANDOM_LONG( 0, 3 );

		while ( iRand > 0 )
		{
			pNewSpot = FIND_ENTITY_BY_CLASSNAME( pSpot, "info_intermission");

			if ( pNewSpot )
			{
				pSpot = pNewSpot;
			}

			iRand--;
		}

		CopyToBodyQue( pev );

		StartObserver( pSpot->v.origin, pSpot->v.v_angle );
	}
	else
	{
		// no intermission spot. Push them up in the air, looking down at their corpse
		TraceResult tr;
		CopyToBodyQue( pev );
		UTIL_TraceLine( pev->origin, pev->origin + Vector( 0, 0, 128 ), ignore_monsters, edict(), &tr );

		StartObserver( tr.vecEndPos, UTIL_VecToAngles( tr.vecEndPos - pev->origin ) );
	}
}

void CBasePlayer::StartObserver(Vector vecPosition, Vector vecViewAngle)
{
	m_afPhysicsFlags |= PFLAG_OBSERVER;
	pev->view_ofs = g_vecZero;
	pev->v_angle = vecViewAngle;
	pev->angles = pev->v_angle;
	pev->fixangle = 1;
	pev->solid = SOLID_NOT;
	pev->takedamage = DAMAGE_NO;
	pev->movetype = MOVETYPE_NONE;
	pev->modelindex = 0;
	UTIL_SetOrigin( pev, vecPosition );
}

BOOL CBasePlayer::HandleBombDefuse()
{
	if ( !m_toolTrigger )
		return FALSE;

	if ( m_toolTrigger->IsBombDefuseTrigger() )
	{
		if ( m_afButtonReleased & IN_USE )
		{
			SetProgressBarTime( 0 );
			m_defuseTime = 0;
			STOP_SOUND( edict(), CHAN_BODY, "ambience/defuse_loop.wav" );
			return TRUE;
		}
		if ( m_toolTrigger->IsPlayerInPosition() && (m_afButtonPressed & IN_USE) )
		{
			SetProgressBarTime( m_toolTrigger->GetBombDefuseTime() );
			m_defuseTime = gpGlobals->time + m_toolTrigger->GetBombDefuseTime();
			EMIT_SOUND( edict(), CHAN_BODY, "ambience/defuse_loop.wav", 1, ATTN_NORM );
			return TRUE;
		}
	}
	return FALSE;
}

void CBasePlayer::PlayerUse ( void )
{
	// Was use pressed or released?
	if ( ! ((pev->button | m_afButtonPressed | m_afButtonReleased) & IN_USE) )
		return;

	if ( HandleBombDefuse() )
		return;

	// Hit Use on a train?
	if ( m_afButtonPressed & IN_USE )
	{
		if ( m_pTank != NULL )
		{
			// Stop controlling the tank
			// TODO: Send HUD Update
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
				return;
			}
			else
			{	// Start controlling the train!
				CBaseEntity *pTrain = CBaseEntity::Instance( pev->groundentity );

				if ( pTrain && !(pev->button & IN_JUMP) && FBitSet(pev->flags, FL_ONGROUND) && (pTrain->ObjectCaps() & FCAP_DIRECTIONAL_USE) && pTrain->OnControls(pev) )
				{
					m_afPhysicsFlags |= PFLAG_ONTRAIN;
					m_iTrain = TrainSpeed(pTrain->pev->speed, pTrain->pev->impulse);
					m_iTrain |= TRAIN_NEW;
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

	UTIL_MakeVectors ( pev->v_angle );// so we know which way we are facing

	while ((pObject = UTIL_FindEntityInSphere( pObject, pev->origin, PLAYER_SEARCH_RADIUS )) != NULL)
	{

		if (pObject->ObjectCaps() & (FCAP_IMPULSE_USE | FCAP_CONTINUOUS_USE | FCAP_ONOFF_USE))
		{
			// !!!PERFORMANCE- should this check be done on a per case basis AFTER we've determined that
			// this object is actually usable? This dot is being done for every object within PLAYER_SEARCH_RADIUS
			// when player hits the use key. How many objects can be in that area, anyway? (sjb)
			vecLOS = (VecBModelOrigin( pObject->pev ) - (pev->origin + pev->view_ofs));

			// This essentially moves the origin of the target to the corner nearest the player to test to see
			// if it's "hull" is in the view cone
			vecLOS = UTIL_ClampVectorToBox( vecLOS, pObject->pev->size * 0.5 );

			flDot = DotProduct (vecLOS , gpGlobals->v_forward);
			if (flDot > flMaxDot )
			{// only if the item is in front of the user
				pClosest = pObject;
				flMaxDot = flDot;
//				ALERT( at_console, "%s : %f\n", STRING( pObject->pev->classname ), flDot );
			}
//			ALERT( at_console, "%s : %f\n", STRING( pObject->pev->classname ), flDot );
		}
	}
	pObject = pClosest;

	// Found an object
	if (pObject )
	{
		//!!!UNDONE: traceline here to prevent USEing buttons through walls
		int caps = pObject->ObjectCaps();

		if ( m_afButtonPressed & IN_USE )
			EMIT_SOUND( ENT(pev), CHAN_ITEM, "common/wpn_select.wav", 0.4, ATTN_NORM);

		if ( ( (pev->button & IN_USE) && (caps & FCAP_CONTINUOUS_USE) ) ||
			 ( (m_afButtonPressed & IN_USE) && (caps & (FCAP_IMPULSE_USE|FCAP_ONOFF_USE)) ) )
		{
			if ( caps & FCAP_CONTINUOUS_USE )
				m_afPhysicsFlags |= PFLAG_USING;

			pObject->Use( this, this, USE_SET, 1 );
		}
		// UNDONE: Send different USE codes for ON/OFF.  Cache last ONOFF_USE object to send 'off' if you turn away
		else if ( (m_afButtonReleased & IN_USE) && (pObject->ObjectCaps() & FCAP_ONOFF_USE) )	// BUGBUG This is an "off" use
		{
			pObject->Use( this, this, USE_SET, 0 );
		}
	}
	else
	{
		if ( m_afButtonPressed & IN_USE )
			EMIT_SOUND( ENT(pev), CHAN_ITEM, "common/wpn_denyselect.wav", 0.4, ATTN_NORM);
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

	if ( m_fLongJump &&
		(pev->button & IN_DUCK) &&
		( pev->flDuckTime > 0 ) &&
		pev->velocity.Length() > 50 )
	{
		SetAnimation( PLAYER_SUPERJUMP );
	}

	// If you're standing on a conveyor, add it's velocity to yours (for momentum)
	entvars_t *pevGround = VARS(pev->groundentity);
	if ( pevGround && (pevGround->flags & FL_CONVEYOR) )
	{
		pev->velocity = pev->velocity + pev->basevelocity;
	}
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
	if (pev->button & IN_DUCK)
	{
		if ( m_IdealActivity != ACT_LEAP )
		{
			SetAnimation( PLAYER_WALK );
		}
	}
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

	MESSAGE_BEGIN( MSG_ALL, gmsgScoreInfo );
		WRITE_BYTE( ENTINDEX(edict()) );
		WRITE_SHORT( pev->frags );
		WRITE_SHORT( m_iDeaths );
		WRITE_SHORT( 0 );
		WRITE_SHORT( g_pGameRules->GetTeamIndex( m_szTeamName ) + 1 );
	MESSAGE_END();
}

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

void CBasePlayer::InitStatusBar()
{
	m_flStatusBarDisappearDelay = 0;
	m_SbarString1[0] = m_SbarString0[0] = 0;
}

void CBasePlayer::UpdateStatusBar()
{
	int newSBarState[ SBAR_END ];
	char sbuf0[ SBAR_STRING_SIZE ];
	char sbuf1[ SBAR_STRING_SIZE ];

	memset( newSBarState, 0, sizeof(newSBarState) );
	strcpy( sbuf0, m_SbarString0 );
	strcpy( sbuf1, m_SbarString1 );

	// Find an ID Target
	TraceResult tr;
	UTIL_MakeVectors( pev->v_angle + pev->punchangle );
	Vector vecSrc = EyePosition();
	Vector vecEnd = vecSrc + (gpGlobals->v_forward * MAX_ID_RANGE);
	UTIL_TraceLine( vecSrc, vecEnd, dont_ignore_monsters, edict(), &tr);

	if (tr.flFraction != 1.0)
	{
		if ( !FNullEnt( tr.pHit ) )
		{
			CBaseEntity *pEntity = CBaseEntity::Instance( tr.pHit );

			if (pEntity->Classify() == CLASS_PLAYER )
			{
				newSBarState[ SBAR_ID_TARGETNAME ] = ENTINDEX( pEntity->edict() );
				strcpy( sbuf1, "1 %p1\n2 Health: %i2%%\n3 Armor: %i3%%" );

				// allies and medics get to see the targets health
				if ( g_pGameRules->PlayerRelationship( this, pEntity ) == GR_TEAMMATE )
				{
					newSBarState[ SBAR_ID_TARGETHEALTH ] = 100 * (pEntity->pev->health / pEntity->pev->max_health);
					newSBarState[ SBAR_ID_TARGETARMOR ] = pEntity->pev->armorvalue; //No need to get it % based since 100 it's the max.
				}

				m_flStatusBarDisappearDelay = gpGlobals->time + 1.0;
			}
		}
		else if ( m_flStatusBarDisappearDelay > gpGlobals->time )
		{
			// hold the values for a short amount of time after viewing the object
			newSBarState[ SBAR_ID_TARGETNAME ] = m_izSBarState[ SBAR_ID_TARGETNAME ];
			newSBarState[ SBAR_ID_TARGETHEALTH ] = m_izSBarState[ SBAR_ID_TARGETHEALTH ];
			newSBarState[ SBAR_ID_TARGETARMOR ] = m_izSBarState[ SBAR_ID_TARGETARMOR ];
		}
	}

	BOOL bForceResend = FALSE;

	if ( strcmp( sbuf0, m_SbarString0 ) )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgStatusText, NULL, pev );
			WRITE_BYTE( 0 );
			WRITE_STRING( sbuf0 );
		MESSAGE_END();

		strcpy( m_SbarString0, sbuf0 );

		// make sure everything's resent
		bForceResend = TRUE;
	}

	if ( strcmp( sbuf1, m_SbarString1 ) )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgStatusText, NULL, pev );
			WRITE_BYTE( 1 );
			WRITE_STRING( sbuf1 );
		MESSAGE_END();

		strcpy( m_SbarString1, sbuf1 );

		// make sure everything's resent
		bForceResend = TRUE;
	}

	// Check values and send if they don't match
	for (int i = 1; i < SBAR_END; i++)
	{
		if ( newSBarState[i] != m_izSBarState[i] || bForceResend )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgStatusValue, NULL, pev );
				WRITE_BYTE( i );
				WRITE_SHORT( newSBarState[i] );
			MESSAGE_END();

			m_izSBarState[i] = newSBarState[i];
		}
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

void CBasePlayer::SendGrassInfo()
{
	CWorld *world = (CWorld *)CBaseEntity::Instance( 0 );
	MESSAGE_BEGIN( MSG_ONE, gmsgGrassInfo, NULL, pev );
		if ( !world->m_iGrassSpriteName )
			WRITE_STRING( "" );
		else
			WRITE_STRING( STRING( world->m_iGrassSpriteName ) );
		WRITE_COORD( world->m_fGrassFadeDist );
		WRITE_COORD( world->m_fGrassMinHeight );
		WRITE_COORD( world->m_fGrassMaxHeight );
		WRITE_LONG( world->m_iGrassDensity );
	MESSAGE_END();
}

void CBasePlayer::SendWindInfo()
{
	CWorld *world = (CWorld *)CBaseEntity::Instance( 0 );
	MESSAGE_BEGIN( MSG_ONE, gmsgWindInfo, NULL, pev );
		WRITE_COORD( world->m_fWindDirectionMinX );
		WRITE_COORD( world->m_fWindDirectionMaxX );
		WRITE_COORD( world->m_fWindDirectionMinY );
		WRITE_COORD( world->m_fWindDirectionMaxY );
		WRITE_COORD( world->m_fWindChangeTimeMin );
		WRITE_COORD( world->m_fWindChangeTimeMax );
	MESSAGE_END();
}

void CBasePlayer::SendLevelLockInfo()
{
	if ( CVAR_GET_FLOAT( "cl_newgame" ) )
	{
		gLevelLocks = m_LevelLocks = LEVEL_BonusLevels | 6;
		CVAR_SET_FLOAT( "cl_newgame", 0 );
		CVAR_SET_FLOAT( "cl_levellocks", gLevelLocks );
	}
	MESSAGE_BEGIN( MSG_ONE, gmsgLevelLocks, NULL, pev );
		WRITE_LONG( m_LevelLocks );
	MESSAGE_END();
}

void CBasePlayer::PreThink(void)
{
	int buttonsChanged = (m_afButtonLast ^ pev->button);	// These buttons have changed this frame

	// Debounced button codes for pressed/released
	// UNDONE: Do we need auto-repeat?
	m_afButtonPressed =  buttonsChanged & pev->button;		// The changed ones still down are "pressed"
	m_afButtonReleased = buttonsChanged & (~pev->button);	// The ones not down are "released"

	g_pGameRules->PlayerThink( this );

	if ( g_fGameOver )
		return;         // intermission or finale

	UTIL_MakeVectors(pev->v_angle);             // is this still used?

	ItemPreFrame( );
	WaterMove();

	if ( !m_bHasNightVision )
		m_iHideHUD |= HIDEHUD_NIGHTVISION;

	// JOHN: checks if new client data (for HUD and view control) needs to be sent to the client
	UpdateClientData();

	CheckTimeBasedDamage();

	CheckSuitUpdate();

	if ( m_bFirstRestore )
	{
		m_bFirstRestore = false;
		if ( NightVisionIsOn() )
			NightVisionTurnOn();
		if ( m_inFiberCam )
			FireWeapon();
	}
	if ( m_bFirstConnected )
	{
		m_bFirstConnected = false;
		UpdateEntitiesOnClientConnect( edict() );
	}

	if (pev->deadflag >= DEAD_DYING)
	{
		PlayerDeathThink();
		return;
	}

	// So the correct flags get sent to client asap.
	//
	if ( m_afPhysicsFlags & PFLAG_ONTRAIN )
		pev->flags |= FL_ONTRAIN;
	else
		pev->flags &= ~FL_ONTRAIN;

	// Train speed control
	if ( m_afPhysicsFlags & PFLAG_ONTRAIN )
	{
		CBaseEntity *pTrain = CBaseEntity::Instance( pev->groundentity );
		float vel;

		if ( !pTrain )
		{
			TraceResult trainTrace;
			// Maybe this is on the other side of a level transition
			UTIL_TraceLine( pev->origin, pev->origin + Vector(0,0,-38), ignore_monsters, ENT(pev), &trainTrace );

			// HACKHACK - Just look for the func_tracktrain classname
			if ( trainTrace.flFraction != 1.0 && trainTrace.pHit )
			pTrain = CBaseEntity::Instance( trainTrace.pHit );

			if ( !pTrain || !(pTrain->ObjectCaps() & FCAP_DIRECTIONAL_USE) || !pTrain->OnControls(pev) )
			{
				//ALERT( at_error, "In train mode with no train!\n" );
				m_afPhysicsFlags &= ~PFLAG_ONTRAIN;
				m_iTrain = TRAIN_NEW|TRAIN_OFF;
				return;
			}
		}
		else if ( !FBitSet( pev->flags, FL_ONGROUND ) || FBitSet( pTrain->pev->spawnflags, SF_TRACKTRAIN_NOCONTROL ) || (pev->button & (IN_MOVELEFT|IN_MOVERIGHT)) )
		{
			// Turn off the train if you jump, strafe, or the train controls go dead
			m_afPhysicsFlags &= ~PFLAG_ONTRAIN;
			m_iTrain = TRAIN_NEW|TRAIN_OFF;
			return;
		}

		pev->velocity = g_vecZero;
		vel = 0;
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
		m_iTrain = TRAIN_NEW; // turn off train

	if (pev->button & IN_JUMP)
	{
		// If on a ladder, jump off the ladder
		// else Jump
		Jump();
	}

	// If trying to duck, already ducked, or in the process of ducking
	if ((pev->button & IN_DUCK) || FBitSet(pev->flags,FL_DUCKING) || (m_afPhysicsFlags & PFLAG_DUCKING) )
		Duck();

	if ( !FBitSet ( pev->flags, FL_ONGROUND ) )
	{
		m_flFallVelocity = -pev->velocity.z;
	}

	// StudioFrameAdvance( );//!!!HACKHACK!!! Can't be hit by traceline when not animating?

	// Clear out ladder pointer
	m_hEnemy = NULL;

	if ( m_afPhysicsFlags & PFLAG_ONBARNACLE )
	{
		pev->velocity = g_vecZero;
	}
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
					int idif = min( m_idrowndmg - m_idrownrestored, 10 );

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

void CBasePlayer :: UpdateGeigerCounter( void )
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

void CBasePlayer::SetSuitUpdate(char *name, int fgroup, int iNoRepeatTime)
{
	int i;
	int isentence;
	int iempty = -1;

	// Ignore suit updates if no suit
	if ( !(pev->weapons & (1<<WEAPON_SUIT)) )
		return;

	if ( g_pGameRules->IsMultiplayer() )
	{
		// due to static channel design, etc. We don't play HEV sounds in multiplayer right now.
		return;
	}

	// if name == NULL, then clear out the queue

	if (!name)
	{
		for (i = 0; i < CSUITPLAYLIST; i++)
			m_rgSuitPlayList[i] = 0;
		return;
	}
	// get sentence or group number
	if (!fgroup)
	{
		isentence = SENTENCEG_Lookup(name, NULL);
		if (isentence < 0)
			return;
	}
	else
		// mark group number as negative
		isentence = -SENTENCEG_GetIndex(name);

	// check norepeat list - this list lets us cancel
	// the playback of words or sentences that have already
	// been played within a certain time.

	for (i = 0; i < CSUITNOREPEAT; i++)
	{
		if (isentence == m_rgiSuitNoRepeat[i])
			{
			// this sentence or group is already in
			// the norepeat list

			if (m_rgflSuitNoRepeatTime[i] < gpGlobals->time)
				{
				// norepeat time has expired, clear it out
				m_rgiSuitNoRepeat[i] = 0;
				m_rgflSuitNoRepeatTime[i] = 0.0;
				iempty = i;
				break;
				}
			else
				{
				// don't play, still marked as norepeat
				return;
				}
			}
		// keep track of empty slot
		if (!m_rgiSuitNoRepeat[i])
			iempty = i;
	}

	// sentence is not in norepeat list, save if norepeat time was given

	if (iNoRepeatTime)
	{
		if (iempty < 0)
			iempty = RANDOM_LONG(0, CSUITNOREPEAT-1); // pick random slot to take over
		m_rgiSuitNoRepeat[iempty] = isentence;
		m_rgflSuitNoRepeatTime[iempty] = iNoRepeatTime + gpGlobals->time;
	}

	// find empty spot in queue, or overwrite last spot

	m_rgSuitPlayList[m_iSuitPlayNext++] = isentence;
	if (m_iSuitPlayNext == CSUITPLAYLIST)
		m_iSuitPlayNext = 0;

	if (m_flSuitUpdate <= gpGlobals->time)
	{
		if (m_flSuitUpdate == 0)
			// play queue is empty, don't delay too long before playback
			m_flSuitUpdate = gpGlobals->time + SUITFIRSTUPDATETIME;
		else
			m_flSuitUpdate = gpGlobals->time + SUITUPDATETIME;
	}

}

static void CheckPowerups( entvars_t *pev )
{
	if ( pev->health <= 0 )
		return;

	pev->modelindex = g_ulModelIndexPlayer;
}

void CBasePlayer :: UpdatePlayerSound ( void )
{
	int iBodyVolume;
	int iVolume;
	CSound *pSound;

	pSound = CSoundEnt::SoundPointerForIndex( CSoundEnt :: ClientSoundIndex( edict() ) );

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

		if ( iBodyVolume <= 150 && iBodyVolume > 17 )
			iBodyVolume = 18;

		if ( FBitSet( pev->flags, FL_DUCKING ) && iBodyVolume > 17 )
			iBodyVolume = 18;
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

	//UTIL_MakeVectors ( pev->angles );
	//gpGlobals->v_forward.z = 0;

	// Below are a couple of useful little bits that make it easier to determine just how much noise the
	// player is making.
	// UTIL_ParticleEffect ( pev->origin + gpGlobals->v_forward * iVolume, g_vecZero, 255, 25 );
	//ALERT ( at_console, "%d/%d\n", iVolume, m_iTargetVolume );
}

void CBasePlayer::PostThink()
{
	if ( g_fGameOver )
		return;

	if ( !IsAlive() )
		return;

	if ( m_iHudIcons )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgHudIcons, NULL, pev );
			WRITE_SHORT( m_iHudIcons );
			WRITE_SHORT( m_iHudIconsCorrectWeapon );
			WRITE_SHORT( m_iHudIconsInPosition );
		MESSAGE_END();

		m_iHudIcons = 0;
		m_iHudIconsCorrectWeapon = 0;
		m_iHudIconsInPosition = 0;
	}

	if ( m_toolTrigger && !m_toolTrigger->IsPlayerInTrigger() )
	{
		m_toolTrigger = NULL;

		hudtextparms_t hudTextParms;
		hudTextParms.x = -1;
		hudTextParms.y = 0.01;
		hudTextParms.effect = 0;
		hudTextParms.r1 = 0;
		hudTextParms.g1 = 0;
		hudTextParms.b1 = 255;
		hudTextParms.a1 = 255;
		hudTextParms.r2 = 255;
		hudTextParms.g2 = 255;
		hudTextParms.b2 = 255;
		hudTextParms.a2 = 255;
		hudTextParms.fadeinTime = 0.05;
		hudTextParms.fadeoutTime = 0.05;
		hudTextParms.holdTime = 1;
		hudTextParms.fxTime = 0;
		hudTextParms.channel = 0;
		UTIL_HudMessageAll( hudTextParms, "" );
	}

	if ( m_toolTrigger && m_toolTrigger->IsBombDefuseTrigger() && m_defuseTime )
	{
		if ( !m_toolTrigger->IsPlayerInPosition() )
		{
			SetProgressBarTime( 0 );
			m_defuseTime = 0;
			STOP_SOUND( edict(), CHAN_BODY, "ambience/defuse_loop.wav" );
		}
		else if ( gpGlobals->time > m_defuseTime )
		{
			m_toolTrigger->FireUseTarget( this, this, USE_TOGGLE, 1 );
			SetProgressBarTime( 0 );
			m_defuseTime = 0;
			STOP_SOUND( edict(), CHAN_BODY, "ambience/defuse_loop.wav" );
		}
	}
	else if ( !m_toolTrigger && m_defuseTime )
	{
		SetProgressBarTime( 0 );
		m_defuseTime = 0;
		STOP_SOUND( edict(), CHAN_BODY, "ambience/defuse_loop.wav" );
	}

	// Handle Tank controlling
	if ( m_pTank != NULL )
	{ // if they've moved too far from the gun,  or selected a weapon, unuse the gun
		if ( m_pTank->OnControls( pev ) && !pev->weaponmodel )
		{
			m_pTank->Use( this, this, USE_SET, 2 );	// try fire the gun
		}
		else
		{  // they've moved off the platform
			m_pTank->Use( this, this, USE_OFF, 0 );
			m_pTank = NULL;
		}
	}

// do weapon stuff
	ItemPostFrame( );

// check to see if player landed hard enough to make a sound
// falling farther than half of the maximum safe distance, but not as far a max safe distance will
// play a bootscrape sound, and no damage will be inflicted. Fallling a distance shorter than half
// of maximum safe distance will make no sound. Falling farther than max safe distance will play a
// fallpain sound, and damage will be inflicted based on how far the player fell

	if ( (FBitSet(pev->flags, FL_ONGROUND)) && (pev->health > 0) && m_flFallVelocity >= PLAYER_FALL_PUNCH_THRESHHOLD )
	{
		// ALERT ( at_console, "%f\n", m_flFallVelocity );

		if (pev->watertype == CONTENT_WATER)
		{
			// Did he hit the world or a non-moving entity?
			// BUG - this happens all the time in water, especially when
			// BUG - water has current force
			// if ( !pev->groundentity || VARS(pev->groundentity)->velocity.z == 0 )
				// EMIT_SOUND(ENT(pev), CHAN_BODY, "player/pl_wade1.wav", 1, ATTN_NORM);
		}
		else if ( m_flFallVelocity > PLAYER_MAX_SAFE_FALL_SPEED )
		{// after this point, we start doing damage

			float flFallDamage = g_pGameRules->FlPlayerFallDamage( this );

			if ( flFallDamage > pev->health )
			{//splat
				// note: play on item channel because we play footstep landing on body channel
				EMIT_SOUND(ENT(pev), CHAN_ITEM, "common/bodysplat.wav", 1, ATTN_NORM);
			}

			if ( flFallDamage > 0 )
			{
				TakeDamage(VARS(eoNullEntity), VARS(eoNullEntity), flFallDamage, DMG_FALL );
				pev->punchangle.x = 0;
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
			// ALERT( at_console, "fall %f\n", m_flFallVelocity );
		}
		m_flFallVelocity = 0;
	}

	// select the proper animation for the player character
	if ( IsAlive() )
	{
		if (!pev->velocity.x && !pev->velocity.y)
			SetAnimation( PLAYER_IDLE );
		else if ((pev->velocity.x || pev->velocity.y) && (FBitSet(pev->flags, FL_ONGROUND)))
			SetAnimation( PLAYER_WALK );
		else if (pev->waterlevel > 1)
			SetAnimation( PLAYER_WALK );
	}

	StudioFrameAdvance( );
	CheckPowerups( pev );

	UpdatePlayerSound();

	// Track button info so we can detect 'pressed' and 'released' buttons next frame
	m_afButtonLast = pev->button;
}

BOOL IsSpawnPointValid( CBaseEntity *pPlayer, CBaseEntity *pSpot )
{
	CBaseEntity *ent = NULL;

	if ( !pSpot->IsTriggered( pPlayer ) )
	{
		return FALSE;
	}

	while ( (ent = UTIL_FindEntityInSphere( ent, pSpot->pev->origin, 128 )) != NULL )
	{
		// if ent is a client, don't spawn on 'em
		if ( ent->IsPlayer() && ent != pPlayer )
			return FALSE;
	}

	return TRUE;
}

CBaseEntity *g_pLastSpawn;

inline int FNullEnt( CBaseEntity *ent )
{
	return !ent || FNullEnt( ent->edict() );
}

edict_t *EntSelectSpawnPoint( CBaseEntity *pPlayer )
{
	CBaseEntity *pSpot;
	edict_t		*player;

	player = pPlayer->edict();

// choose a info_player_deathmatch point
	if (g_pGameRules->IsCoOp())
	{
		pSpot = UTIL_FindEntityByClassname( g_pLastSpawn, "info_player_coop");
		if ( !FNullEnt(pSpot) )
			goto ReturnSpot;
		pSpot = UTIL_FindEntityByClassname( g_pLastSpawn, "info_player_start");
		if ( !FNullEnt(pSpot) )
			goto ReturnSpot;
	}
	else if ( g_pGameRules->IsDeathmatch() )
	{
		pSpot = g_pLastSpawn;
		// Randomize the start spot
		for ( int i = RANDOM_LONG(1, 5); i > 0; i-- )
			pSpot = UTIL_FindEntityByClassname( pSpot, "info_player_deathmatch" );
		if ( FNullEnt( pSpot ) )  // skip over the null point
			pSpot = UTIL_FindEntityByClassname( pSpot, "info_player_deathmatch" );

		CBaseEntity *pFirstSpot = pSpot;

		do
		{
			if ( pSpot )
			{
				// check if pSpot is valid
				if ( IsSpawnPointValid( pPlayer, pSpot ) )
				{
					if ( pSpot->pev->origin == Vector( 0, 0, 0 ) )
					{
						pSpot = UTIL_FindEntityByClassname( pSpot, "info_player_deathmatch" );
						continue;
					}

					// if so, go to pSpot
					goto ReturnSpot;
				}
			}
			// increment pSpot
			pSpot = UTIL_FindEntityByClassname( pSpot, "info_player_deathmatch" );
		} while ( pSpot != pFirstSpot ); // loop if we're not back to the start

		// we haven't found a place to spawn yet,  so kill any guy at the first spawn point and spawn there
		if ( !FNullEnt( pSpot ) )
		{
			CBaseEntity *ent = NULL;
			while ( (ent = UTIL_FindEntityInSphere( ent, pSpot->pev->origin, 128 )) != NULL )
			{
				// if ent is a client, kill em (unless they are ourselves)
				if ( ent->IsPlayer() && !(ent->edict() == player) )
					ent->TakeDamage( VARS(INDEXENT(0)), VARS(INDEXENT(0)), 300, DMG_GENERIC );
			}
			goto ReturnSpot;
		}
	}

	// If startspot is set, (re)spawn there.
	if ( FStringNull( gpGlobals->startspot ) || !strlen(STRING(gpGlobals->startspot)))
	{
		pSpot = UTIL_FindEntityByClassname(NULL, "info_player_start");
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

	g_pLastSpawn = pSpot;
	return pSpot->edict();
}

void CBasePlayer::Spawn( void )
{
	m_flStartCharge = gpGlobals->time;
	pev->classname = MAKE_STRING( "player" );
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
	m_iClientFOV = -1;
	m_bFirstConnected = FALSE;

	if ( pev->weapons & (1 << WEAPON_SHIELDGUN) )
		pev->gamestate = 0;
	else
		pev->gamestate = 1;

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
	m_fCamSwitch = 0;
	m_iChaseTarget = 1;
	m_bEscaped = false;
	m_tmNextRadarUpdate = gpGlobals->time;
	m_vLastOrigin = Vector( 0, 0, 0 );
	m_iCurrentKickVote = 0;
	m_flNextVoteTime = 0;
	m_bJustKilledTeammate = false;
	SET_VIEW( edict(), edict() );
	pev->iuser1 = pev->iuser2 = pev->iuser3 = 0;
	m_flLastFired = -15;
	m_bHeadshotKilled = false;
	m_bShieldDrawn = false;
	m_SbarString0[0] = '\0';
	m_SbarString1[0] = '\0';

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
	m_flNextAttack = UTIL_WeaponTimeBase();
	StartSneaking();

	m_iFlashBattery = 99;
	m_flFlashLightTime = 1;

	if ( m_bHasDefuser == TRUE )
		pev->body = 1;
	else
		pev->body = 0;

	m_flFallVelocity = 0;
	g_pGameRules->GetPlayerSpawnSpot( this );

	SET_MODEL( edict(), "models/player.mdl" );
	g_ulModelIndexPlayer = pev->modelindex;
	pev->sequence = LookupActivity( ACT_IDLE );

	if ( pev->flags & FL_DUCKING )
		UTIL_SetSize( pev, VEC_DUCK_HULL_MIN, VEC_DUCK_HULL_MAX );
	else
		UTIL_SetSize( pev, VEC_HULL_MIN, VEC_HULL_MAX );

	pev->view_ofs = VEC_VIEW;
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
		m_bHasPrimary = FALSE;
	}
	else
	{
		for ( i = 0; i < MAX_AMMO_SLOTS; i++ )
			m_rgAmmoLast[i] = -1;
	}

	m_lastx = m_lasty = 0;
	g_pGameRules->PlayerSpawn( this );
	m_bNotKilled = true;
	m_bIsDefusing = false;
	ResetMaxSpeed();

	UTIL_SetOrigin( pev, pev->origin );

	if ( m_bIsVIP == TRUE )
	{
		m_iKevlar = 2;
		pev->armorvalue = 200;
		HintMessage( "#Hint_you_are_the_vip", TRUE, TRUE );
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

	MESSAGE_BEGIN( MSG_ALL, gmsgScoreInfo );
		WRITE_BYTE( ENTINDEX( edict() ) );
		WRITE_SHORT( pev->frags );
		WRITE_SHORT( m_iDeaths );
		WRITE_SHORT( 0 );
		WRITE_SHORT( m_iTeam );
	MESSAGE_END();

	UTIL_ScreenFade( this, Vector( 0, 0, 0 ), 0.001, 0, 0, 0 );

	pev->weapons |= 1 << WEAPON_SUIT;
	m_iTeam = CT;
	m_LevelLocks = gLevelLocks;
	m_iHideHUD |= HIDEHUD_FLASHLIGHT;
	savedHudBits = m_iHideHUD;
}

void CBasePlayer :: Precache( void )
{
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
	m_bFirstConnected = FALSE;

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

    g_ulModelIndexPlayer = pev->modelindex;

	if ( FBitSet(pev->flags, FL_DUCKING) )
	{
		// Use the crouch HACK
		//FixPlayerCrouchStuck( edict() );
		// Don't need to do this with new player prediction code.
		UTIL_SetSize(pev, VEC_DUCK_HULL_MIN, VEC_DUCK_HULL_MAX);
	}
	else
	{
		UTIL_SetSize(pev, VEC_HULL_MIN, VEC_HULL_MAX);
	}

	g_engfuncs.pfnSetPhysicsKeyValue( edict(), "hl", "1" );

	if ( m_fLongJump )
	{
		g_engfuncs.pfnSetPhysicsKeyValue( edict(), "slj", "1" );
	}
	else
	{
		g_engfuncs.pfnSetPhysicsKeyValue( edict(), "slj", "0" );
	}

	RenewItems();

	//Resync ammo data so you can reload - Solokiller
	TabulateAmmo();

	m_bFirstRestore = TRUE;
	gLevelLocks = m_LevelLocks;

	return status;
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

	m_pActiveItem = pItem;

	if (m_pActiveItem)
	{
		m_pActiveItem->Deploy( );
		m_pActiveItem->UpdateItemInfo( );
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

	if (m_pActiveItem)
	{
		m_pActiveItem->Deploy( );
		m_pActiveItem->UpdateItemInfo( );
	}
}

BOOL CBasePlayer::SelectLastItem(void)
{
	if (!m_pLastItem)
	{
		return FALSE;
	}

	if ( m_pActiveItem && !m_pActiveItem->CanHolster() )
	{
		return FALSE;
	}

	ResetAutoaim( );

	// FIX, this needs to queue them up and delay
	if (m_pActiveItem)
		m_pActiveItem->Holster( );

	CBasePlayerItem *pTemp = m_pActiveItem;
	m_pActiveItem = m_pLastItem;
	m_pLastItem = pTemp;
	m_pActiveItem->Deploy( );
	m_pActiveItem->UpdateItemInfo( );
	return TRUE;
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
	void Spawn(entvars_t *);
	virtual void Think();
	virtual int ObjectCaps() { return FCAP_DONT_SAVE; }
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

class CBloodSplat : public CBaseEntity
{
public:
	void Spawn(entvars_t *);
	void Spray();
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
	TraceResult	tr;

	if ( g_Language != LANGUAGE_GERMAN )
	{
		UTIL_MakeVectors(pev->angles);
		UTIL_TraceLine ( pev->origin, pev->origin + gpGlobals->v_forward * 128, ignore_monsters, pev->owner, & tr);

		UTIL_BloodDecalTrace( &tr, BLOOD_COLOR_RED );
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

	DispatchSpawn( pent );
	DispatchTouch( pent, ENT( pev ) );
}

void CBasePlayer::FireWeapon()
{
	if ( m_pActiveItem && m_pActiveItem->IsWeapon() )
		((CBasePlayerWeapon *)m_pActiveItem)->PrimaryAttack();
}

void CBasePlayer::AltFireWeapon()
{
	if ( m_pActiveItem && m_pActiveItem->IsWeapon() )
		((CBasePlayerWeapon *)m_pActiveItem)->SecondaryAttack();
}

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

BOOL CBasePlayer :: FlashlightIsOn( void )
{
	return FBitSet(pev->effects, EF_DIMLIGHT);
}

void CBasePlayer :: FlashlightTurnOn( void )
{
	if ( !g_pGameRules->FAllowFlashlight() )
	{
		return;
	}

	if ( (pev->weapons & (1<<WEAPON_SUIT)) )
	{
		EMIT_SOUND_DYN( ENT(pev), CHAN_WEAPON, SOUND_FLASHLIGHT_ON, 1.0, ATTN_NORM, 0, PITCH_NORM );
		SetBits(pev->effects, EF_DIMLIGHT);
		MESSAGE_BEGIN( MSG_ONE, gmsgFlashlight, NULL, pev );
		WRITE_BYTE(1);
		WRITE_BYTE(m_iFlashBattery);
		MESSAGE_END();

		m_flFlashLightTime = FLASH_DRAIN_TIME + gpGlobals->time;

	}
}

void CBasePlayer :: FlashlightTurnOff( void )
{
	EMIT_SOUND_DYN( ENT(pev), CHAN_WEAPON, SOUND_FLASHLIGHT_OFF, 1.0, ATTN_NORM, 0, PITCH_NORM );
    ClearBits(pev->effects, EF_DIMLIGHT);
	MESSAGE_BEGIN( MSG_ONE, gmsgFlashlight, NULL, pev );
	WRITE_BYTE(0);
	WRITE_BYTE(m_iFlashBattery);
	MESSAGE_END();

	m_flFlashLightTime = FLASH_CHARGE_TIME + gpGlobals->time;

}

BOOL CBasePlayer::NightVisionIsOn()
{
	return FBitSet( pev->effects, EF_NIGHTVISION );
}

void CBasePlayer::NightVisionTurnOn()
{
	if ( !m_bHasNightVision )
		return;

	EMIT_SOUND( edict(), CHAN_WEAPON, SOUND_FLASHLIGHT_ON, 1.0, ATTN_NORM );
	SetBits( pev->effects, EF_NIGHTVISION );
	MESSAGE_BEGIN( MSG_ONE, gmsgNightVision, NULL, pev );
		WRITE_BYTE( 1 );
	MESSAGE_END();
}

void CBasePlayer::NightVisionTurnOff()
{
	EMIT_SOUND( edict(), CHAN_WEAPON, SOUND_FLASHLIGHT_OFF, 1.0, ATTN_NORM );
	ClearBits( pev->effects, EF_NIGHTVISION );
	MESSAGE_BEGIN( MSG_ONE, gmsgNightVision, NULL, pev );
		WRITE_BYTE( 0 );
	MESSAGE_END();
}

BOOL CBasePlayer::SniperLaserIsOn()
{
	return FBitSet( pev->effects, EF_SNIPERLASER );
}

void CBasePlayer::SniperLaserTurnOn()
{
	SetBits( pev->effects, EF_SNIPERLASER );
}

void CBasePlayer::SniperLaserTurnOff()
{
	ClearBits( pev->effects, EF_SNIPERLASER );
}

void CBasePlayer :: ForceClientDllUpdate( void )
{
	m_iClientHealth  = -1;
	m_iClientBattery = -1;
	m_iTrain |= TRAIN_NEW;  // Force new train message.
	m_fWeapon = FALSE;          // Force weapon send
	m_fKnownItem = FALSE;    // Force weaponinit messages.
	m_fInitHUD = TRUE;
	m_fGameHUDInitialized = FALSE;		// Force HUD gmsgResetHUD message

	m_iOldAccessoryBits = 0;
	m_fNewAmmo = FALSE;
	m_iClientHideHUD = -1;

	memset( m_rgAmmoLast, 0, sizeof(m_rgAmmoLast) );

	// Now force all the necessary messages
	//  to be sent.
	UpdateClientData();
}

void CBasePlayer::DisplayObjectives()
{
	CBaseEntity *pEntity = UTIL_FindEntityByClassname( NULL, "trigger_objective" );
	int lineCount = 0;
	while ( pEntity )
	{
		if ( ((CTriggerObjective *)pEntity)->DisplayObjective( lineCount ) )
			lineCount++;
		pEntity = UTIL_FindEntityByClassname( pEntity, "trigger_objective" );
	}
}

void CBasePlayer::ImpulseCommands( )
{
	TraceResult	tr;// UNDONE: kill me! This is temporary for PreAlpha CDs

	// Handle use events
	if ( gpGlobals->frametime <= 0 )
		return;

	PlayerUse();

	int iImpulse = (int)pev->impulse;
	switch (iImpulse)
	{
	case 98:
		DisplayObjectives();
		break;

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
		// send "health" update message
		MESSAGE_BEGIN( MSG_ONE, gmsgLogo, NULL, pev );
			WRITE_BYTE(iOn);
		MESSAGE_END();

		if(!iOn)
			gmsgLogo = 0;
		break;
		}
	case 100:
		if ( NightVisionIsOn() )
		{
			NightVisionTurnOff();
		}
		else
		{
			NightVisionTurnOn();
		}
		break;

	case	201:// paint decal

		if ( gpGlobals->time < m_flNextDecalTime )
		{
			// too early!
			break;
		}

		UTIL_MakeVectors(pev->v_angle);
		UTIL_TraceLine ( pev->origin + pev->view_ofs, pev->origin + pev->view_ofs + gpGlobals->v_forward * 128, ignore_monsters, ENT(pev), & tr);

		if ( tr.flFraction != 1.0 )
		{// line hit something, so paint a decal
			m_flNextDecalTime = gpGlobals->time + decalfrequency.value;
			CSprayCan *pCan = GetClassPtr((CSprayCan *)NULL);
			pCan->Spawn( pev );
		}

		break;

	default:
		// check all of the cheat impulse commands now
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
		UTIL_MakeVectors( Vector( 0, pev->v_angle.y, 0 ) );
		Create( "monster_terrorist_arctic_pistol", pev->origin + gpGlobals->v_forward * 128, pev->angles );
		break;

	case 101:
		gEvilImpulse101 = TRUE;
		m_bHasNightVision = TRUE;
		GiveNamedItem( "weapon_awp" );
		GiveNamedItem( "weapon_ak47" );
		GiveNamedItem( "weapon_deagle" );
		GiveNamedItem( "weapon_knife" );
		GiveNamedItem( "weapon_mp5navy" );
		GiveNamedItem( "weapon_flashbang" );
		GiveNamedItem( "weapon_hegrenade" );
		GiveNamedItem( "weapon_smokegrenade" );
		gEvilImpulse101 = FALSE;
		break;

	case 102:
		// Gibbage!!!
		CGib::SpawnRandomGibs( pev, 1, 1 );
		break;

	case 103:
		// What the hell are you doing?
		pEntity = FindEntityForward( this );
		if ( pEntity )
		{
			CBaseMonster *pMonster = pEntity->MyMonsterPointer();
			if ( pMonster )
				pMonster->ReportAIState();
		}
		break;

	case 104:
		// Dump all of the global state varaibles (and global entity names)
		gGlobalState.DumpGlobals();
		break;

	case	105:// player makes no sound for monsters to hear.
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
		// Give me the classname and targetname of this entity.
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
	case 108:
		for ( int i = 0; i < 3; i++ )
		{
			GiveNamedItem( "ammo_338magnum" );
			GiveNamedItem( "ammo_762nato" );
			GiveNamedItem( "ammo_762natobox" );
			GiveNamedItem( "ammo_556natobox" );
			GiveNamedItem( "ammo_556nato" );
			GiveNamedItem( "ammo_buckshot" );
			GiveNamedItem( "ammo_45acp" );
			GiveNamedItem( "ammo_57mm" );
			GiveNamedItem( "ammo_50ae" );
			GiveNamedItem( "ammo_357sig" );
			GiveNamedItem( "ammo_9mm" );
		}
		// Original behavior: fall through to the flying node viewer.
	case	195:// show shortest paths for entire level to nearest node
		{
			Create("node_viewer_fly", pev->origin, pev->angles);
		}
		break;
	case	196:// show shortest paths for entire level to nearest node
		{
			Create("node_viewer_large", pev->origin, pev->angles);
		}
		break;
	case	197:// show shortest paths for entire level to nearest node
		{
			Create("node_viewer_human", pev->origin, pev->angles);
		}
		break;
	case	199:// show nearest node and all connections
		{
			ALERT ( at_console, "%d\n", WorldGraph.FindNearestNode ( pev->origin, bits_NODE_GROUP_REALM ) );
			WorldGraph.ShowNodeConnections ( WorldGraph.FindNearestNode ( pev->origin, bits_NODE_GROUP_REALM ) );
		}
		break;
	case	202:// Random blood splatter
		UTIL_MakeVectors(pev->v_angle);
		UTIL_TraceLine ( pev->origin + pev->view_ofs, pev->origin + pev->view_ofs + gpGlobals->v_forward * 128, ignore_monsters, ENT(pev), & tr);

		if ( tr.flFraction != 1.0 )
		{// line hit something, so paint a decal
			CBloodSplat *pBlood = GetClassPtr((CBloodSplat *)NULL);
			pBlood->Spawn( pev );
		}
		break;
	case	203:// remove creature.
		pEntity = FindEntityForward( this );
		if ( pEntity )
		{
			if ( pEntity->pev->takedamage )
				pEntity->SetThink(&CBaseEntity::SUB_Remove);
		}
		break;
	}
#endif	// HLDEMO_BUILD
}

int CBasePlayer::AddPlayerItem( CBasePlayerItem *pItem )
{
	const int itemSlot = pItem->iItemSlot();
	CBasePlayerItem *pInsert = m_rgpPlayerItems[itemSlot];

	if (pItem->AddToPlayer( this ))
	{
		g_pGameRules->PlayerGotWeapon ( this, pItem );

		if ( pItem->iItemSlot() == 1 )
			m_bHasPrimary = TRUE;

		pItem->CheckRespawn();

		pItem->m_pNext = m_rgpPlayerItems[pItem->iItemSlot()];
		m_rgpPlayerItems[pItem->iItemSlot()] = pItem;

		// should we switch to this item?
		if ( g_pGameRules->FShouldSwitchWeapon( this, pItem ) || m_forceEquip )
		{
			SwitchWeapon( pItem );
			m_forceEquip = FALSE;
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
		pItem->pev->nextthink = 0;
		pItem->SetThink( NULL );
		m_pActiveItem = NULL;
		pev->viewmodel = 0;
		pev->weaponmodel = 0;
	}
	if ( m_pLastItem == pItem )
		m_pLastItem = NULL;

	CBasePlayerItem *pPrev = m_rgpPlayerItems[pItem->iItemSlot()];

	if ( !pItem->m_bIsAccessory )
		pev->weapons &= ~(1 << pItem->m_iId);
	else
		m_iAccessoryBits &= ~(1 << pItem->m_iId);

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

int CBasePlayer :: GiveAmmo( int iCount, char *szName, int iMax )
{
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
	if ( gpGlobals->time < m_flNextAttack )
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

	// check if the player is using a tank
	if ( m_pTank != NULL )
		return;

	if ( m_cameraTrigger )
	{
		if ( pev->button & (IN_ATTACK | IN_USE) )
		{
			if ( m_cameraTrigger->MinimumTimeMet() )
			{
				m_cameraTrigger->Use( this, this, USE_TOGGLE, 1 );
				m_cameraTrigger = NULL;
				return;
			}
		}
	}

	if ( gpGlobals->time < m_flNextAttack )
	{
		return;
	}

	ImpulseCommands();

	if (!m_pActiveItem)
		return;

	m_pActiveItem->ItemPostFrame( );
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

void CBasePlayer :: UpdateClientData( void )
{
	if (m_fInitHUD)
	{
		m_fInitHUD = FALSE;
		gInitHUD = FALSE;

		MESSAGE_BEGIN( MSG_ONE, gmsgResetHUD, NULL, pev );
			WRITE_BYTE( 0 );
		MESSAGE_END();

		unsigned int m_usHolsterBlowtorch = PRECACHE_EVENT( 1, "events/blowtorchholster.sc" );
		PLAYBACK_EVENT_FULL( 0, edict(), m_usHolsterBlowtorch, 0, (float *)&g_vecZero, (float *)&g_vecZero,
			0, 0, (int)(pev->punchangle.x * 100), (int)(pev->punchangle.y * 100), 0, 0 );

		MESSAGE_BEGIN( MSG_ONE, gmsgSecurityCamera, NULL, pev );
			WRITE_BYTE( 0 );
		MESSAGE_END();

		if ( WorldGraph.m_fGraphPresent && !WorldGraph.m_fGraphPointersSet )
		{
			if ( !WorldGraph.FSetGraphPointers() )
				ALERT( at_console, "**Graph pointers were not set!\n" );
			else
				ALERT( at_console, "**Graph Pointers Set!\n" );
		}

		if ( !m_fGameHUDInitialized )
		{
			SendInitClientMessages();
			g_pGameRules->InitHUD( this );
			m_fGameHUDInitialized = TRUE;

			if ( g_pGameRules->IsMultiplayer() )
			{
				FireTargets( "game_playerjoin", this, this, USE_TOGGLE, 0 );
			}
		}

		FireTargets( "game_playerspawn", this, this, USE_TOGGLE, 0 );

		InitStatusBar();
	}
	else if ( m_bInitClientMsgs )
	{
		if ( WorldGraph.m_fGraphPresent && !WorldGraph.m_fGraphPointersSet )
		{
			if ( !WorldGraph.FSetGraphPointers() )
				ALERT( at_console, "**Graph pointers were not set!\n" );
			else
				ALERT( at_console, "**Graph Pointers Set!\n" );
		}

		SendInitClientMessages();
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
		MESSAGE_BEGIN( MSG_ONE, gmsgSetFOV, NULL, pev );
			WRITE_BYTE( m_iFOV );
		MESSAGE_END();

		// cache FOV change at end of function, so weapon updates can see that FOV has changed
	}

	// HACKHACK -- send the message to display the game title
	if (gDisplayTitle)
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgShowGameTitle, NULL, pev );
		WRITE_BYTE( 0 );
		MESSAGE_END();
		gDisplayTitle = 0;
	}

	if (pev->health != m_iClientHealth)
	{
		int iHealth = max( pev->health, 0 );

		// send "health" update message
		MESSAGE_BEGIN( MSG_ONE, gmsgHealth, NULL, pev );
			WRITE_BYTE( iHealth );
		MESSAGE_END();

		m_iClientHealth = pev->health;
	}

	if (pev->armorvalue != m_iClientBattery)
	{
		m_iClientBattery = pev->armorvalue;

		ASSERT( gmsgBattery > 0 );
		// send "health" update message
		MESSAGE_BEGIN( MSG_ONE, gmsgBattery, NULL, pev );
			WRITE_SHORT( (int)pev->armorvalue);
		MESSAGE_END();
	}

	if (pev->dmg_take || pev->dmg_save || m_bitsHUDDamage != m_bitsDamageType)
	{
		// Comes from inside me if not set
		Vector damageOrigin = pev->origin;
		// send "damage" message
		// causes screen to flash, and pain compass to show direction of damage
		edict_t *other = pev->dmg_inflictor;
		if ( other )
		{
			CBaseEntity *pEntity = CBaseEntity::Instance(other);
			if ( pEntity )
				damageOrigin = pEntity->Center();
		}

		// only send down damage type that have hud art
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

		// Clear off non-time-based damage indicators
		m_bitsDamageType &= DMG_TIMEBASED;
	}

	// Update Flashlight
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
		// send "health" update message
		MESSAGE_BEGIN( MSG_ONE, gmsgTrain, NULL, pev );
			WRITE_BYTE(m_iTrain & 0xF);
		MESSAGE_END();

		m_iTrain &= ~TRAIN_NEW;
	}

	//
	// New Weapon?
	//
	if (!m_fKnownItem)
	{
		m_fKnownItem = TRUE;

	// WeaponInit Message
	// byte  = # of weapons
	//
	// for each weapon:
	// byte		name str length (not including null)
	// bytes... name
	// byte		Ammo Type
	// byte		Ammo2 Type
	// byte		bucket
	// byte		bucket pos
	// byte		flags
	// ????		Icons

		// Send ALL the weapon info now
		int i;

		for (i = 0; i < MAX_WEAPONS; i++)
		{
			ItemInfo& II = CBasePlayerItem::ItemInfoArray[i];

			if ( !II.iId )
				continue;

			const char *pszName;
			if (!II.pszName)
				pszName = "Empty";
			else
				pszName = II.pszName;

			MESSAGE_BEGIN( MSG_ONE, gmsgWeaponList, NULL, pev );
				WRITE_STRING(pszName);			// string	weapon name
				WRITE_BYTE(GetAmmoIndex(II.pszAmmo1));	// byte		Ammo Type
				WRITE_BYTE(II.iMaxAmmo1);				// byte     Max Ammo 1
				WRITE_BYTE(GetAmmoIndex(II.pszAmmo2));	// byte		Ammo2 Type
				WRITE_BYTE(II.iMaxAmmo2);				// byte     Max Ammo 2
				WRITE_BYTE(II.iSlot);					// byte		bucket
				WRITE_BYTE(II.iPosition);				// byte		bucket pos
				WRITE_BYTE(II.iId);						// byte		id (bit index into pev->weapons)
				WRITE_BYTE(II.bIsAccessory);
				WRITE_BYTE(II.iFlags);					// byte		Flags
			MESSAGE_END();
		}
	}

	SendAmmoUpdate();

	if ( m_iAccessoryBits != m_iOldAccessoryBits )
	{
		m_iOldAccessoryBits = m_iAccessoryBits;
		MESSAGE_BEGIN( MSG_ONE, gmsgAccesBits, NULL, pev );
			WRITE_LONG( m_iAccessoryBits );
		MESSAGE_END();
	}

	// Update all the items
	for ( int i = 0; i < MAX_ITEM_TYPES; i++ )
	{
		if ( m_rgpPlayerItems[i] )  // each item updates it's successors
			m_rgpPlayerItems[i]->UpdateClientData( this );
	}

	// Cache and client weapon change
	m_pClientActiveItem = m_pActiveItem;
	m_iClientFOV = m_iFOV;

	// Update Status Bar
	if ( m_flNextSBarUpdateTime < gpGlobals->time )
	{
		UpdateStatusBar();
		m_flNextSBarUpdateTime = gpGlobals->time + 0.2;
	}
}

BOOL CBasePlayer :: FBecomeProne ( void )
{
	m_afPhysicsFlags |= PFLAG_ONBARNACLE;
	return TRUE;
}

void CBasePlayer :: BarnacleVictimBitten ( entvars_t *pevBarnacle )
{
	TakeDamage ( pevBarnacle, pevBarnacle, pev->health + pev->armorvalue, DMG_SLASH | DMG_ALWAYSGIB );
}

void CBasePlayer :: BarnacleVictimReleased ( void )
{
	m_afPhysicsFlags &= ~PFLAG_ONBARNACLE;
}

int CBasePlayer :: Illumination( void )
{
	int iIllum = CBaseEntity::Illumination( );

	iIllum += m_iWeaponFlash;
	if (iIllum > 255)
		return 255;
	return iIllum;
}

void CBasePlayer::SetMaxSpeed(const float speed)
{
	g_engfuncs.pfnSetClientMaxspeed( edict(), speed );
}

void CBasePlayer::ResetMaxSpeed()
{
	float speed;
	if ( g_pGameRules->IsMultiplayer() )
	{
		speed = 1;
		pev->velocity.x = 0;
		pev->velocity.y = 0;
		pev->velocity.z = 0;
	}
	else if ( m_bIsVIP == TRUE )
		speed = 227;
	else if ( m_pActiveItem )
	{
		speed = m_pActiveItem->GetMaxSpeed();
		if ( speed == 1 )
		{
			pev->velocity.x = 0;
			pev->velocity.y = 0;
			pev->velocity.z = 0;
		}
	}
	else
		speed = 240;

	SetMaxSpeed( speed );
}

void CBasePlayer :: EnableControl(BOOL fControl)
{
	if (!fControl)
		pev->flags |= FL_FROZEN;
	else
		pev->flags &= ~FL_FROZEN;

}

Vector CBasePlayer :: GetAutoaimVector( float flDelta )
{
	// The original records the autoaim locals but returns before using them.
	if ( TRUE )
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
	if ( g_psv_aim->value != 0 )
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

Vector CBasePlayer :: AutoaimDeflection( Vector &vecSrc, float flDist, float flDelta  )
{
	edict_t		*pEdict = g_engfuncs.pfnPEntityOfEntIndex( 1 );
	CBaseEntity	*pEntity;
	float		bestdot;
	Vector		bestdir;
	edict_t		*bestent;
	TraceResult tr;

	if ( g_psv_aim->value == 0 )
	{
		m_fOnTarget = FALSE;
		return g_vecZero;
	}

	UTIL_MakeVectors( pev->v_angle + pev->punchangle + m_vecAutoAim );

	// try all possible entities
	bestdir = gpGlobals->v_forward;
	bestdot = flDelta; // +- 10 degrees
	bestent = NULL;

	m_fOnTarget = FALSE;

	UTIL_TraceLine( vecSrc, vecSrc + bestdir * flDist, dont_ignore_monsters, edict(), &tr );

	if ( tr.pHit && tr.pHit->v.takedamage != DAMAGE_NO)
	{
		// don't look through water
		if (!((pev->waterlevel != 3 && tr.pHit->v.waterlevel == 3)
			|| (pev->waterlevel == 3 && tr.pHit->v.waterlevel == 0)))
		{
			if (tr.pHit->v.takedamage == DAMAGE_AIM)
				m_fOnTarget = TRUE;

			return m_vecAutoAim;
		}
	}

	for ( int i = 1; i < gpGlobals->maxEntities; i++, pEdict++ )
	{
		Vector center;
		Vector dir;
		float dot;

		if ( pEdict->free )	// Not in use
			continue;

		if (pEdict->v.takedamage != DAMAGE_AIM)
			continue;
		if (pEdict == edict())
			continue;
//		if (pev->team > 0 && pEdict->v.team == pev->team)
//			continue;	// don't aim at teammate
		if ( !g_pGameRules->ShouldAutoAim( this, pEdict ) )
			continue;

		pEntity = Instance( pEdict );
		if (pEntity == NULL)
			continue;

		if (!pEntity->IsAlive())
			continue;

		// don't look through water
		if ((pev->waterlevel != 3 && pEntity->pev->waterlevel == 3)
			|| (pev->waterlevel == 3 && pEntity->pev->waterlevel == 0))
			continue;

		center = pEntity->BodyTarget( vecSrc );

		dir = (center - vecSrc).Normalize( );

		// make sure it's in front of the player
		if (DotProduct (dir, gpGlobals->v_forward ) < 0)
			continue;

		dot = fabs( DotProduct (dir, gpGlobals->v_right ) )
			+ fabs( DotProduct (dir, gpGlobals->v_up ) ) * 0.5;

		// tweek for distance
		dot *= 1.0 + 0.2 * ((center - vecSrc).Length() / flDist);

		if (dot > bestdot)
			continue;	// to far to turn

		UTIL_TraceLine( vecSrc, center, dont_ignore_monsters, edict(), &tr );
		if (tr.flFraction != 1.0 && tr.pHit != pEdict)
		{
			// ALERT( at_console, "hit %s, can't see %s\n", STRING( tr.pHit->v.classname ), STRING( pEdict->v.classname ) );
			continue;
		}

		// don't shoot at friends
		if (IRelationship( pEntity ) < 0)
		{
			if ( !pEntity->IsPlayer() && !g_pGameRules->IsDeathmatch())
				// ALERT( at_console, "friend\n");
				continue;
		}

		// can shoot at this one
		bestdot = dot;
		bestent = pEdict;
		bestdir = dir;
	}

	if (bestent)
	{
		bestdir = UTIL_VecToAngles (bestdir);
		bestdir.x = -bestdir.x;
		bestdir = bestdir - pev->v_angle - pev->punchangle;

		if (bestent->v.takedamage == DAMAGE_AIM)
			m_fOnTarget = TRUE;

		return bestdir;
	}

	return Vector( 0, 0, 0 );
}

void CBasePlayer :: ResetAutoaim( )
{
	if (m_vecAutoAim.x != 0 || m_vecAutoAim.y != 0)
	{
		m_vecAutoAim = Vector( 0, 0, 0 );
		SET_CROSSHAIRANGLE( edict(), 0, 0 );
	}
	m_fOnTarget = FALSE;
}

void CBasePlayer :: SetCustomDecalFrames( int nFrames )
{
	if (nFrames > 0 &&
		nFrames < 8)
		m_nCustomSprayFrames = nFrames;
	else
		m_nCustomSprayFrames = -1;
}

int CBasePlayer :: GetCustomDecalFrames( void )
{
	return m_nCustomSprayFrames;
}

void CBasePlayer::DropActiveItem()
{
	if ( m_pActiveItem )
	{
		switch ( m_pActiveItem->iItemSlot() )
		{
		case 1:
		case 2:
		case 5:
			DropPlayerItem( "" );
			break;
		}
	}
}

void CBasePlayer::DropPlayerItem(const char *pszItemName)
{
	if ( !strlen( pszItemName ) )
	{
		// if this string has no length, the client didn't type a name!
		// assume player wants to drop the active item.
		// make the string null to make future operations in this function easier
		pszItemName = NULL;
	}

	CBasePlayerItem *pWeapon;
	int i;

	for ( i = 0 ; i < MAX_ITEM_TYPES ; i++ )
	{
		pWeapon = m_rgpPlayerItems[ i ];

		while ( pWeapon )
		{
			if ( pszItemName )
			{
				// try to match by name.
				if ( !strcmp( pszItemName, STRING( pWeapon->pev->classname ) ) )
				{
					// match!
					break;
				}
			}
			else
			{
				// trying to drop active item
				if ( m_pActiveItem == pWeapon )
				{
					// active item!
					break;
				}
			}

			pWeapon = pWeapon->m_pNext;
		}


		// if we land here with a valid pWeapon pointer, that's because we found the
		// item we want to drop and hit a BREAK;  pWeapon is the item.
		if ( pWeapon )
		{
			g_pGameRules->GetNextBestWeapon( this, pWeapon );
			UTIL_MakeVectors( pev->angles );

			if ( !pWeapon->m_bIsAccessory )
				pev->weapons &= ~(1 << pWeapon->m_iId);
			else
				m_iAccessoryBits &= ~(1 << pWeapon->m_iId);

			// The original assumes entity allocation succeeds.
			edict_t *pent = CREATE_NAMED_ENTITY( pWeapon->pev->classname );
			VARS( pent )->origin = pev->origin + gpGlobals->v_forward * 10;
			VARS( pent )->velocity = gpGlobals->v_forward * 400;
			VARS( pent )->angles = pev->angles;
			pent->v.spawnflags |= SF_NORESPAWN;
			DispatchSpawn( pent );

			CBasePlayerWeapon *droppedWeapon = (CBasePlayerWeapon *)CBaseEntity::Instance( VARS( pent ) );
			CBasePlayerWeapon *oldWeapon = (CBasePlayerWeapon *)pWeapon;
			droppedWeapon->m_iDefaultAmmo = oldWeapon->m_iClip;
			DispatchTouch( pent, ENT( pev ) );
			pWeapon->m_pPlayer->RemovePlayerItem( pWeapon );
			return;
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

	return TRUE;
}

class CDeadHEV : public CBaseMonster
{
public:
	virtual void Spawn();
	virtual int Classify() { return CLASS_HUMAN_MILITARY; }
	virtual void KeyValue(KeyValueData *);

	int m_iPose;
	static char *m_szPoses[4];
};

char *CDeadHEV::m_szPoses[] =
{
	"deadback",
	"deadsitting",
	"deadstomach",
	"deadtable"
};

LINK_ENTITY_TO_CLASS( monster_hevsuit_dead, CDeadHEV );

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
	CStripWeapons() : m_item(0) {}
	virtual void Use(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	virtual void KeyValue(KeyValueData *);
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	static TYPEDESCRIPTION m_SaveData[];
	int m_item;
};

LINK_ENTITY_TO_CLASS( player_weaponstrip, CStripWeapons );

TYPEDESCRIPTION CStripWeapons::m_SaveData[] =
{
	DEFINE_FIELD( CStripWeapons, m_item, FIELD_STRING ),
};

IMPLEMENT_SAVERESTORE( CStripWeapons, CPointEntity )

void CStripWeapons::KeyValue(KeyValueData *pkvd)
{
	if ( FStrEq( pkvd->szKeyName, "item" ) )
	{
		m_item = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		pkvd->fHandled = FALSE;
}

void CStripWeapons::Use(CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value)
{
	CBasePlayer *pPlayer = NULL;
	if ( pActivator && pActivator->IsPlayer() )
		pPlayer = (CBasePlayer *)pActivator;
	else if ( !g_pGameRules->IsDeathmatch() )
		pPlayer = (CBasePlayer *)CBaseEntity::Instance( INDEXENT( 1 ) );

	if ( !pPlayer )
		return;

	if ( !m_item )
	{
		pPlayer->RemoveAllItems( FALSE );
		pPlayer->m_iFOV = 90;
		return;
	}

	CBasePlayerItem *pWeapon;
	for ( int i = 0; i < MAX_ITEM_TYPES; i++ )
	{
		pWeapon = pPlayer->m_rgpPlayerItems[i];
		while ( pWeapon )
		{
			if ( FStrEq( STRING( m_item ), STRING( pWeapon->pev->classname ) ) )
				break;

			pWeapon = pWeapon->m_pNext;
		}

		if ( pWeapon )
		{
			if ( pPlayer->m_pActiveItem == pWeapon )
			{
				pPlayer->m_iFOV = 90;
				g_pGameRules->GetNextBestWeapon( pPlayer, pWeapon );
			}
			if ( !pWeapon->m_bIsAccessory )
				pPlayer->pev->weapons &= ~(1 << pWeapon->m_iId);
			else
				pPlayer->m_iAccessoryBits &= ~(1 << pWeapon->m_iId);
			pWeapon->Drop();
			pPlayer->m_rgpPlayerItems[i] = NULL;
			if ( pPlayer->m_pLastItem == pWeapon )
				pPlayer->m_pLastItem = NULL;
			return;
		}
	}
}

class CRevertSaved : public CPointEntity
{
public:
	virtual void Use(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	void EXPORT MessageThink();
	void EXPORT LoadThink();
	virtual void KeyValue(KeyValueData *);
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
	float Duration() { return pev->dmg_take; }
	float HoldTime() { return pev->dmg_save; }
	float MessageTime() { return m_messageTime; }
	float LoadTime() { return m_loadTime; }
	void SetDuration(float value) { pev->dmg_take = value; }
	void SetHoldTime(float value) { pev->dmg_save = value; }
	void SetMessageTime(float value) { m_messageTime = value; }
	void SetLoadTime(float value) { m_loadTime = value; }

	static TYPEDESCRIPTION m_SaveData[];
	float m_messageTime;
	float m_loadTime;
};

LINK_ENTITY_TO_CLASS( player_loadsaved, CRevertSaved );

TYPEDESCRIPTION CRevertSaved::m_SaveData[] =
{
	DEFINE_FIELD( CRevertSaved, m_messageTime, FIELD_FLOAT ),
	DEFINE_FIELD( CRevertSaved, m_loadTime, FIELD_FLOAT ),
};

IMPLEMENT_SAVERESTORE( CRevertSaved, CPointEntity )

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

class CInfoCamera : public CPointEntity
{
public:
	virtual void Spawn();
	virtual void Think();
	virtual void Use(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	static TYPEDESCRIPTION m_SaveData[];
	Vector m_origin;
	Vector m_view_ofs;
	Vector m_angles;
	Vector m_v_angle;
	unsigned int m_afPhysicsFlags;
	int m_fixangle;
	int m_solid;
	float m_takedamage;
	int m_movetype;
	int m_modelindex;
	bool _using;
};

LINK_ENTITY_TO_CLASS( info_camera, CInfoCamera );

TYPEDESCRIPTION CInfoCamera::m_SaveData[] =
{
	DEFINE_FIELD( CInfoCamera, m_origin, FIELD_VECTOR ),
	DEFINE_FIELD( CInfoCamera, m_view_ofs, FIELD_VECTOR ),
	DEFINE_FIELD( CInfoCamera, m_angles, FIELD_VECTOR ),
	DEFINE_FIELD( CInfoCamera, m_afPhysicsFlags, FIELD_INTEGER ),
	DEFINE_FIELD( CInfoCamera, m_fixangle, FIELD_INTEGER ),
	DEFINE_FIELD( CInfoCamera, m_solid, FIELD_INTEGER ),
	DEFINE_FIELD( CInfoCamera, m_takedamage, FIELD_FLOAT ),
	DEFINE_FIELD( CInfoCamera, m_movetype, FIELD_INTEGER ),
	DEFINE_FIELD( CInfoCamera, m_modelindex, FIELD_INTEGER ),
	DEFINE_FIELD( CInfoCamera, _using, FIELD_BOOLEAN ),
};

IMPLEMENT_SAVERESTORE( CInfoCamera, CPointEntity )

void CInfoCamera::Spawn( void )
{
	UTIL_SetOrigin( pev, pev->origin );
	pev->solid = SOLID_NOT;
	pev->effects = EF_NODRAW;
	pev->v_angle = g_vecZero;

	pev->nextthink = gpGlobals->time + 2;// let targets spawn!
	_using = false;
}

void CInfoCamera::Use(CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value)
{
	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( INDEXENT( 1 ) );

	if ( !_using )
	{
		m_angles = pPlayer->pev->angles;
		pPlayer->pev->view_ofs = g_vecZero;
		m_v_angle = pPlayer->pev->v_angle;
		m_afPhysicsFlags = pPlayer->m_afPhysicsFlags;
		m_origin = pPlayer->pev->origin;
		m_modelindex = pPlayer->pev->modelindex;
		m_movetype = pPlayer->pev->movetype;
		m_takedamage = pPlayer->pev->takedamage;
		m_solid = pPlayer->pev->solid;
		pPlayer->StartFiberCamera( pev->origin, pev->v_angle, entindex() );
		_using = true;
	}
	else
	{
		_using = false;
		pPlayer->StopFiberCamera();
		pPlayer->m_afPhysicsFlags = m_afPhysicsFlags;
		pPlayer->pev->view_ofs = g_vecZero;
		pPlayer->pev->fixangle = 1;
		pPlayer->pev->solid = m_solid;
		pPlayer->pev->takedamage = m_takedamage;
		pPlayer->pev->movetype = m_movetype;
		pPlayer->pev->modelindex = m_modelindex;
		pPlayer->pev->angles = m_angles;
		pPlayer->pev->v_angle = m_v_angle;
		UTIL_SetOrigin( pPlayer->pev, m_origin );
	}
}

class CInfoIntermission : public CPointEntity
{
public:
	virtual void Spawn();
	virtual void Think();
};

LINK_ENTITY_TO_CLASS( info_intermission, CInfoIntermission );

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

void CInfoCamera::Think ( void )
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

int CBasePlayer::GetActiveWeaponClassname()
{
	return m_pActiveItem ? m_pActiveItem->pev->classname : 0;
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

void UpdateEntitiesOnClientConnect(edict_t *pPlayer)
{
	edict_t *pEdict = INDEXENT( 1 );
	CBaseEntity *pEntity;
	int iEntCount = 0;

	if ( !pPlayer )
		return;
	if ( !pEdict )
		pEdict = pPlayer;

	for ( int i = 1; i < gpGlobals->maxEntities; i++, pEdict++ )
	{
		if ( iEntCount > NUMBER_OF_ENTITIES() )
			break;

		if ( pEdict->free )
			continue;
		iEntCount++;
		if ( pEdict == pPlayer )
			continue;

		pEntity = CBaseEntity::Instance( pEdict );
		if ( pEntity )
			pEntity->UpdateOnClientConnect( pPlayer );
	}
}

void CBasePlayer::Activate()
{
	m_bInitClientMsgs = true;
}

void CBasePlayer::SendInitClientMessages()
{
	SendFogMessage();
	SendWeatherInfo();
	SendLevelLockInfo();
	SendWindInfo();
	SendGrassInfo();
	m_bInitClientMsgs = false;
}

void CBasePlayer::SendFogMessage()
{
	MESSAGE_BEGIN( MSG_ONE, gmsgInitHUD, NULL, pev );
	CBaseEntity *pEntity = UTIL_FindEntityByClassname( NULL, "env_fog" );
	if ( pEntity )
	{
		ALERT( at_console, "Map has fog!\n" );
		CClientFog *pFog = (CClientFog *)pEntity;
		WRITE_SHORT( pFog->pev->rendercolor.x );
		WRITE_SHORT( pFog->pev->rendercolor.y );
		WRITE_SHORT( pFog->pev->rendercolor.z );
		WRITE_COORD( pFog->m_flDensity );
		WRITE_COORD( pFog->m_fStartDistance );
		WRITE_COORD( pFog->m_fStopDistance );
		WRITE_SHORT( pFog->pev->spawnflags );
	}
	else
	{
		WRITE_SHORT( 0 );
		WRITE_SHORT( 0 );
		WRITE_SHORT( 0 );
		WRITE_COORD( 0 );
		WRITE_COORD( 0 );
		WRITE_COORD( 0 );
		WRITE_SHORT( 0 );
	}
	MESSAGE_END();
}

void CBasePlayer::SetSecurityCamera(bool status, CTriggerCamera *cameraTrigger)
{
	m_cameraTrigger = cameraTrigger;
	MESSAGE_BEGIN( MSG_ONE, gmsgSecurityCamera, NULL, pev );
		WRITE_BYTE( status );
	MESSAGE_END();
}
