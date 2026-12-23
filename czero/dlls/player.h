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
#ifndef PLAYER_H
#define PLAYER_H


#include "pm_materials.h"


#define PLAYER_FATAL_FALL_SPEED		1024// approx 60 feet
#define PLAYER_MAX_SAFE_FALL_SPEED	580// approx 20 feet
#define DAMAGE_FOR_FALL_SPEED		(float) 100 / ( PLAYER_FATAL_FALL_SPEED - PLAYER_MAX_SAFE_FALL_SPEED )// damage per unit per second.
#define PLAYER_MIN_BOUNCE_SPEED		200
#define PLAYER_FALL_PUNCH_THRESHHOLD (float)350 // won't punch player's screen/make scrape noise unless player falling at least this fast.

//
// Player PHYSICS FLAGS bits
//
#define		PFLAG_ONLADDER		( 1<<0 )
#define		PFLAG_ONSWING		( 1<<0 )
#define		PFLAG_ONTRAIN		( 1<<1 )
#define		PFLAG_ONBARNACLE	( 1<<2 )
#define		PFLAG_DUCKING		( 1<<3 )		// In the process of ducking, but totally squatted yet
#define		PFLAG_USING			( 1<<4 )		// Using a continuous entity
#define		PFLAG_OBSERVER		( 1<<5 )		// player is locked in stationary cam mode. Spectators can move, observers can't.

//
// generic player
//
//-----------------------------------------------------
//This is Half-Life player entity
//-----------------------------------------------------
#define CSUITPLAYLIST	4		// max of 4 suit sentences queued up at any time

#define SUIT_GROUP			TRUE
#define	SUIT_SENTENCE		FALSE

#define	SUIT_REPEAT_OK		0
#define SUIT_NEXT_IN_30SEC	30
#define SUIT_NEXT_IN_1MIN	60
#define SUIT_NEXT_IN_5MIN	300
#define SUIT_NEXT_IN_10MIN	600
#define SUIT_NEXT_IN_30MIN	1800
#define SUIT_NEXT_IN_1HOUR	3600

#define CSUITNOREPEAT		32

#define	SOUND_FLASHLIGHT_ON		"items/flashlight1.wav"
#define	SOUND_FLASHLIGHT_OFF	"items/flashlight1.wav"

#define TEAM_NAME_LENGTH	16

#include "hintmessage.h"

class CTriggerStealth;
class CTriggerUseTool;
class CTriggerCamera;

typedef enum
{
	PLAYER_IDLE = 0,
	PLAYER_WALK = 1,
	PLAYER_JUMP = 2,
	PLAYER_SUPERJUMP = 3,
	PLAYER_DIE = 4,
	PLAYER_ATTACK1 = 5,
	PLAYER_ATTACK2 = 6,
	PLAYER_FLINCH = 7,
	PLAYER_LARGE_FLINCH = 8,
	PLAYER_RELOAD = 9,
	PLAYER_HOLDBOMB = 10,
} PLAYER_ANIM;

#define MAX_ID_RANGE 2048
#define SBAR_STRING_SIZE 128

enum sbar_data
{
	SBAR_ID_TARGETNAME = 1,
	SBAR_ID_TARGETHEALTH = 2,
	SBAR_ID_TARGETARMOR = 3,
	SBAR_END = 4,
};

enum TeamName
{
	UNASSIGNED = 0,
	TERRORIST = 1,
	CT = 2,
	SPECTATOR = 3,
};

#define CHAT_INTERVAL 1.0f

class CBasePlayer : public CBaseMonster
{
public:
	CBasePlayer() :
		m_bHasNightVision( FALSE ),
		m_bFirstRestore( FALSE ),
		m_iHudIcons( 0 ),
		m_iHudIconsCorrectWeapon( 0 ),
		m_iHudIconsInPosition( 0 ),
		m_stealthTrigger( NULL ),
		m_toolTrigger( NULL ),
		m_cameraTrigger( NULL ),
		m_inFiberCam( FALSE ),
		m_endingMission( FALSE ),
		m_LevelLocks( 0 ),
		savedHudBits( 0 ),
		savedIconBits( 0 ),
		m_bInitClientMsgs( TRUE ),
		m_chatterTime( 0 ),
		m_forceEquip( FALSE )
	{
	}

	virtual void Spawn();
	void Pain(int, bool);
	virtual void Jump();
	virtual void Duck();
	virtual void PreThink();
	virtual void PostThink();
	virtual Vector GetGunPosition();
	virtual int TakeHealth(float, int);
	virtual void TraceAttack(entvars_t *, float, Vector, TraceResult *, int);
	virtual int TakeDamage(entvars_t *, entvars_t *, float, int);
	virtual void Killed(entvars_t *, int);
	virtual Vector BodyTarget(const Vector &) { return Center( ) + pev->view_ofs * RANDOM_FLOAT( 0.5, 1.1 ); }
	virtual void StartSneaking() { m_tSneaking = gpGlobals->time - 1; }
	virtual void StopSneaking() { m_tSneaking = gpGlobals->time + 30; }
	virtual BOOL IsSneaking() { return m_tSneaking <= gpGlobals->time; }
	virtual BOOL IsAlive() { return (pev->deadflag == DEAD_NO) && pev->health > 0; }
	virtual BOOL ShouldFadeOnDeath() { return FALSE; }
	virtual BOOL IsPlayer() { return TRUE; }
	virtual BOOL IsNetClient() { return TRUE; }
	virtual const char *TeamID();
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
	void Reset();
	void GiveDefaultItems();
	void SetBombIcon(BOOL);
	void SetProgressBarTime(int);
	void SetPlayerModel(BOOL);
	void RenewItems();
	void PackDeadPlayerItems();
	void RemoveAllItems(BOOL);
	BOOL SwitchWeapon(CBasePlayerItem *);
	virtual void UpdateClientData();
	virtual int ObjectCaps() { return CBaseMonster::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	virtual void Precache();
	BOOL IsOnLadder();
	BOOL FlashlightIsOn();
	void FlashlightTurnOn();
	void FlashlightTurnOff();
	BOOL NightVisionIsOn();
	void NightVisionTurnOn();
	void NightVisionTurnOff();
	BOOL SniperLaserIsOn();
	void SniperLaserTurnOn();
	void SniperLaserTurnOff();
	void StartFiberCamera(Vector, Vector, int);
	void StopFiberCamera();
	BOOL HandleBombDefuse();
	void UpdatePlayerSound();
	virtual void DeathSound();
	virtual int Classify();
	void SetAnimation(PLAYER_ANIM);
	void SetWeaponAnimType(const char *);
	virtual void ImpulseCommands();
	void CheatImpulseCommands(int);
	void StartDeathCam();
	void StartObserver(Vector, Vector);
	virtual void AddPoints(int, BOOL);
	virtual void AddPointsToTeam(int, BOOL);
	virtual int AddPlayerItem(CBasePlayerItem *);
	virtual int RemovePlayerItem(CBasePlayerItem *);
	void DropActiveItem();
	void DropPlayerItem(const char *);
	BOOL HasPlayerItem(CBasePlayerItem *);
	BOOL HasNamedPlayerItem(const char *);
	BOOL HasWeapons();
	void SelectPrevItem(int);
	void SelectNextItem(int);
	BOOL SelectLastItem();
	void SelectItem(const char *);
	void ItemPreFrame();
	void ItemPostFrame();
	void GiveNamedItem(const char *);
	void FireWeapon();
	void AltFireWeapon();
	void EnableControl(BOOL);
	void SetMaxSpeed(float);
	void ResetMaxSpeed();
	bool HintMessage(const char *, BOOL, BOOL);
	virtual int GiveAmmo(int, char *, int);
	void SendAmmoUpdate();
	void WaterMove();
	void EXPORT PlayerDeathThink();
	void PlayerUse();
	void CheckSuitUpdate();
	void SetSuitUpdate(char *, int, int);
	void UpdateGeigerCounter();
	void CheckTimeBasedDamage();
	virtual BOOL FBecomeProne();
	virtual void BarnacleVictimBitten(entvars_t *);
	virtual void BarnacleVictimReleased();
	static int GetAmmoIndex(const char *);
	int AmmoInventory(int);
	virtual int Illumination();
	void ResetAutoaim();
	Vector GetAutoaimVector(float);
	Vector AutoaimDeflection(Vector &, float, float);
	void ForceClientDllUpdate();
	void DeathMessage(entvars_t *);
	void SetCustomDecalFrames(int);
	int GetCustomDecalFrames();
	void TabulateAmmo();
	void InitStatusBar();
	void UpdateStatusBar();
	BOOL IsArmored(int);
	BOOL ShouldDoLargeFlinch(int, int);
	void SetPrefsFromUserinfo(char *);
	void UpdateShieldCrosshair(bool);
	int GetActiveWeaponClassname();
	virtual void Activate();
	void SendFogMessage();
	void SendWeatherInfo();
	void SendLevelLockInfo();
	void SendWindInfo();
	void SendGrassInfo();
	bool isEquippingSilently() { return m_equipSilent != FALSE; }
	void setEquipSilent(BOOL silent) { m_equipSilent = silent; }
	void SetSecurityCamera(bool, CTriggerCamera *);
	void SendInitClientMessages();
	void DisplayObjectives();
	void GetCTHelp(CBaseEntity *);

	float m_flFlashLightTime;
	int m_iFlashBattery;
	int m_afButtonLast;
	int m_afButtonPressed;
	int m_afButtonReleased;
	int m_rgItems[5];
	unsigned int m_afPhysicsFlags;
	float m_flTimeStepSound;
	float m_flTimeWeaponIdle;
	float m_flSwimTime;
	float m_flDuckTime;
	float m_flWallJumpTime;
	float m_flSuitUpdate;
	int m_rgSuitPlayList[4];
	int m_iSuitPlayNext;
	int m_rgiSuitNoRepeat[32];
	float m_rgflSuitNoRepeatTime[32];
	int m_lastDamageAmount;
	CBasePlayerItem *m_rgpPlayerItems[MAX_ITEM_TYPES];
	CBasePlayerItem *m_pActiveItem;
	CBasePlayerItem *m_pClientActiveItem;
	CBasePlayerItem *m_pLastItem;
	int m_rgAmmo[MAX_AMMO_TYPES];
	int m_rgAmmoLast[MAX_AMMO_TYPES];
	int m_idrowndmg;
	int m_idrownrestored;
	float m_tSneaking;
	int m_iTrain;
	BOOL m_fWeapon;
	int m_bitsHUDDamage;
	float m_flFallVelocity;
	int m_iTargetVolume;
	int m_iWeaponVolume;
	int m_iExtraSoundTypes;
	int m_iWeaponFlash;
	BOOL m_fLongJump;
	BOOL m_fInitHUD;
	float m_tbdPrev;
	EHANDLE m_pTank;
	int m_iHideHUD;
	int m_iFOV;
	int m_iIncognito;
	int m_iAccessoryBits;
	int m_iOldAccessoryBits;
	TeamName m_iTeam;
	float m_fDeadTime;
	BOOL m_fGameHUDInitialized;
	BOOL m_fNoPlayerSound;
	float m_flStopExtraSoundTime;
	int m_fKnownItem;
	int m_iPlayerSound;
	edict_t *m_pentSndLast;
	float m_flSndRoomtype;
	float m_flSndRange;
	int m_fNewAmmo;
	float m_flgeigerRange;
	float m_flgeigerDelay;
	int m_igeigerRangePrev;
	int m_iStepLeft;
	char m_szTextureName[13];
	char m_chTextureType;
	int m_iUpdateTime;
	int m_iClientHealth;
	int m_iClientBattery;
	int m_iClientHideHUD;
	int m_nCustomSprayFrames;
	Vector m_vecAutoAim;
	BOOL m_fOnTarget;
	int random_seed;
	float m_flFlinchTime;
	float m_flAnimTime;
	BOOL m_bHighDamage;
	float m_flVelocityModifier;
	int m_iLastZoom;
	BOOL m_bResumeZoom;
	float m_flEjectBrass;
	int m_iKevlar;
	BOOL m_bNotKilled;
	int m_iAccount;
	BOOL m_bHasPrimary;
	float m_flDeathThrowTime;
	int m_iThrowDirection;
	float m_flLastTalk;
	BOOL m_bJustConnected;
	BOOL m_bContextHelp;
	CBaseEntity *m_pIntroCamera;
	float m_fIntroCamTime;
	float m_fLastMovement;
	BOOL m_bMissionBriefing;
	BOOL m_bTeamChanged;
	int m_iTeamKills;
	int m_iIgnoreGlobalChat;
	BOOL m_bHasNightVision;
	BOOL m_bNightVisionOn;
	Vector m_vRecentPath[20];
	float m_flIdleCheckTime;
	float m_flRadioTime;
	int m_iRadioMessages;
	BOOL m_bIgnoreRadio;
	BOOL m_bHasC4;
	BOOL m_bHasDefuser;
	BOOL m_bKilledByBomb;
	Vector m_vBlastVector;
	BOOL m_bKilledByGrenade;
	CHintMessageQueue m_hintMessageQueue;
	long m_flDisplayHistory;
	int m_iChaseTarget;
	CBaseEntity *m_pChaseTarget;
	float m_fCamSwitch;
	BOOL m_bEscaped;
	BOOL m_bIsVIP;
	float m_tmNextRadarUpdate;
	Vector m_vLastOrigin;
	int m_iCurrentKickVote;
	float m_flNextVoteTime;
	BOOL m_bJustKilledTeammate;
	int m_iHostagesKilled;
	int m_iMapVote;
	BOOL m_bCanShoot;
	float m_flLastFired;
	float m_flLastAttackedTeammate;
	BOOL m_bHeadshotKilled;
	BOOL m_bPunishedForTK;
	BOOL m_bHasChangedName;
	BOOL m_bIsDefusing;
	BOOL m_bFirstConnected;
	BOOL m_bFirstRestore;
	float m_fNextSuicideTime;
	int m_iClientFOV;
	int m_iHudIcons;
	int m_iHudIconsCorrectWeapon;
	int m_iHudIconsInPosition;
	int ammo_buckshot;
	int ammo_9mm;
	int ammo_556nato;
	int ammo_556natobox;
	int ammo_762nato;
	int ammo_762natobox;
	int ammo_45acp;
	int ammo_50ae;
	int ammo_338mag;
	int ammo_57mm;
	int ammo_357sig;
	int ammo_66mm;
	int m_iDeaths;
	float m_iRespawnFrames;
	CTriggerStealth *m_stealthTrigger;
	CTriggerUseTool *m_toolTrigger;
	CTriggerCamera *m_cameraTrigger;
	int m_lastx;
	int m_lasty;
	float m_flNextDecalTime;
	char m_szTeamName[16];
	float m_flStartCharge;
	float m_flAmmoStartCharge;
	float m_flPlayAftershock;
	float m_flNextAmmoBurn;
	int m_izSBarState[4];
	float m_flNextSBarUpdateTime;
	float m_flStatusBarDisappearDelay;
	char m_SbarString0[128];
	char m_SbarString1[128];
	float m_flNextChatTime;
	int m_iAutoWepSwitch;
	BOOL m_bVGUIMenus;
	BOOL m_bShowHints;
	BOOL m_bShieldDrawn;
	BOOL m_bLeftHanded;
	float m_defuseTime;
	char m_szAnimExtention[32];
	Vector m_fiberCamOrigin;
	Vector m_fiberCamAngle;
	int m_fiberCamID;
	BOOL m_inFiberCam;
	BOOL m_endingMission;
	int m_LevelLocks;
	static int gLevelLocks;
	int savedHudBits;
	int savedIconBits;
	BOOL m_equipSilent;
	BOOL m_bInitClientMsgs;
	float m_chatterTime;
	BOOL m_forceEquip;
	static TYPEDESCRIPTION m_playerSaveData[];
};

#define AUTOAIM_2DEGREES  0.0348994967025
#define AUTOAIM_5DEGREES  0.08715574274766
#define AUTOAIM_8DEGREES  0.1391731009601
#define AUTOAIM_10DEGREES 0.1736481776669


extern int	gmsgHudText;
extern BOOL gInitHUD;

#endif // PLAYER_H
