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
#ifndef WEAPONS_H
#define WEAPONS_H

extern Vector gAIOffset;

#include "effects.h"

class CBasePlayer;
extern int gmsgWeapPickup;

void DeactivateSatchels( CBasePlayer *pOwner );


class CGrenade : public CBaseMonster
{
public:
	typedef enum { SATCHEL_DETONATE = 0, SATCHEL_RELEASE } SATCHELCODE;
	virtual void Spawn();
	static CGrenade *ShootTimed(entvars_t *, Vector, Vector, float, float, int);
	static CGrenade *ShootTimed2(entvars_t *, Vector, Vector, float, int, unsigned short);
	static CGrenade *ShootContact(entvars_t *, Vector, Vector);
	static CGrenade *ShootSmokeGrenade(entvars_t *, Vector, Vector, float, unsigned short);
	static CGrenade *ShootSatchelCharge(entvars_t *, Vector, Vector);
	static void UseSatchelCharges(entvars_t *, SATCHELCODE);
	void Explode(Vector, Vector);
	void Explode(TraceResult *, int);
	void Explode2(TraceResult *, int);
	void Explode3(TraceResult *, int);
	void SG_Explode(TraceResult *, int);
	void EXPORT Smoke();
	void EXPORT Smoke2();
	void EXPORT Smoke3_A();
	void EXPORT Smoke3_B();
	void EXPORT Smoke3_C();
	void EXPORT SG_Smoke();
	void EXPORT BounceTouch(CBaseEntity *);
	void EXPORT SlideTouch(CBaseEntity *);
	void EXPORT C4Touch(CBaseEntity *);
	void EXPORT ExplodeTouch(CBaseEntity *);
	void EXPORT DangerSoundThink();
	void EXPORT PreDetonate();
	void EXPORT Detonate();
	void EXPORT SG_Detonate();
	void EXPORT Detonate2();
	void EXPORT Detonate3();
	void EXPORT DetonateUse(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	void EXPORT TumbleThink();
	void EXPORT SG_TumbleThink();
	void EXPORT C4Think();
	virtual void BounceSound();
	virtual int BloodColor() { return DONT_BLEED; }
	virtual void Killed(entvars_t *, int);
	virtual int ObjectCaps() { return m_bIsC4 ? FCAP_CONTINUOUS_USE : 0; }
	virtual void Use(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	bool m_bStartDefuse;
	bool m_bIsC4;
	CBaseEntity *m_pBombDefuser;
	float m_flDefuseCountDown;
	float m_flC4Blow;
	float m_flNextFreqInterval;
	float m_flNextBeep;
	float m_flNextFreq;
	char *m_sBeepName;
	float m_fAttenu;
	float m_flNextBlink;
	float m_fNextDefuse;
	bool m_bJustBlew;
	int m_iTeam;
	int m_iCurWave;
	edict_t *m_pentCurBombTarget;
	int m_SGSmoke;
	int m_angle;
	unsigned short m_usEvent;
	bool m_bLightSmoke;
	bool m_bDetonated;
	int m_throwerClasstype;
	BOOL m_fRegisteredSound;
	static TYPEDESCRIPTION m_SaveData[];
};


// constant items
#define ITEM_HEALTHKIT		1
#define ITEM_ANTIDOTE		2
#define ITEM_SECURITY		3
#define ITEM_BATTERY		4


#define WEAPON_NONE 0
#define WEAPON_SUIT 31
#define WEAPON_ALLWEAPONS (~(1 << WEAPON_SUIT))
#define WEAPON_NOCLIP -1
#define MAX_NORMAL_BATTERY 100

// Weapon IDs index separate inventory masks.
#define WEAPON_P228                       1
#define WEAPON_SCOUT                      2
#define WEAPON_XM1014                     3
#define WEAPON_MAC10                      4
#define WEAPON_AUG                        5
#define WEAPON_ELITE                      6
#define WEAPON_FIVESEVEN                  7
#define WEAPON_UMP45                      8
#define WEAPON_SG550                      9
#define WEAPON_USP                        10
#define WEAPON_GLOCK18                    11
#define WEAPON_MP5NAVY                    12
#define WEAPON_AWP                        13
#define WEAPON_M249                       14
#define WEAPON_M3                         15
#define WEAPON_M4A1                       16
#define WEAPON_TMP                        17
#define WEAPON_G3SG1                      18
#define WEAPON_DEAGLE                     19
#define WEAPON_SG552                      20
#define WEAPON_AK47                       21
#define WEAPON_P90                        22
#define WEAPON_M60                        23
#define WEAPON_FAMAS                      24
#define WEAPON_GALIL                      25
#define WEAPON_SHIELDGUN                  26

// Accessory IDs index separate inventory masks.
#define ACCESSORY_FLASHBANG               4
#define ACCESSORY_HEGRENADE               5
#define ACCESSORY_C4                      6
#define ACCESSORY_SMOKEGRENADE            7
#define ACCESSORY_KNIFE                   9
#define ACCESSORY_RADIO                   11
#define ACCESSORY_HOLSTER                 17
#define ACCESSORY_CAMERA                  18
#define ACCESSORY_RADIOCONTROLLEDBOMB     20
#define ACCESSORY_LAWS                    21
#define ACCESSORY_BRIEFCASE               22
#define ACCESSORY_MEDKIT                  23
#define ACCESSORY_SYRINGE                 24
#define ACCESSORY_ZIPLINE                 25
#define ACCESSORY_FIBEROPTICCAMERA        26
#define ACCESSORY_BLOWTORCH               27

#define WPNSTATE_USP_SILENCED       (1 << 0)
#define WPNSTATE_GLOCK18_BURST_MODE (1 << 1)
#define WPNSTATE_M4A1_SILENCED      (1 << 2)
#define WPNSTATE_ELITE_LEFT         (1 << 3)
#define WPNSTATE_FAMAS_BURST_MODE   (1 << 4)
#define WPNSTATE_SHIELD_DRAWN       (1 << 5)

typedef enum
{
	BULLET_NONE = 0,
	BULLET_PLAYER_9MM = 1,
	BULLET_PLAYER_MP5 = 2,
	BULLET_PLAYER_357 = 3,
	BULLET_PLAYER_BUCKSHOT = 4,
	BULLET_PLAYER_CROWBAR = 5,
	BULLET_MONSTER_9MM = 6,
	BULLET_MONSTER_MP5 = 7,
	BULLET_MONSTER_12MM = 8,
	BULLET_PLAYER_45ACP = 9,
	BULLET_PLAYER_338MAG = 10,
	BULLET_PLAYER_762MM = 11,
	BULLET_PLAYER_556MM = 12,
	BULLET_PLAYER_50AE = 13,
	BULLET_PLAYER_57MM = 14,
	BULLET_PLAYER_357SIG = 15,
	BULLET_PLAYER_BLOWTORCH = 16,
} Bullet;


#define ITEM_FLAG_SELECTONEMPTY		1
#define ITEM_FLAG_NOAUTORELOAD		2
#define ITEM_FLAG_NOAUTOSWITCHEMPTY	4
#define ITEM_FLAG_LIMITINWORLD		8
#define ITEM_FLAG_EXHAUSTIBLE		16 // A player can totally exhaust their ammo supply and lose this weapon
#define ITEM_FLAG_NOAUTOSWITCHTO	32

#define WEAPON_IS_ONTARGET 0x40

typedef struct
{
	int iSlot;
	int iPosition;
	const char *pszAmmo1;
	int iMaxAmmo1;
	const char *pszAmmo2;
	int iMaxAmmo2;
	const char *pszName;
	int iMaxClip;
	int iId;
	int iFlags;
	int iWeight;
	BOOL bIsAccessory;
} ItemInfo;

typedef struct
{
	const char *pszName;
	int iId;
} AmmoInfo;

class CBasePlayerItem : public CBaseAnimating
{
public:
	virtual void SetObjectCollisionBox();
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
	virtual int AddToPlayer(CBasePlayer *);
	virtual int AddDuplicate(CBasePlayerItem *) { return 0; }
	void EXPORT DestroyItem();
	void EXPORT DefaultTouch(CBaseEntity *);
	void EXPORT FallThink();
	void EXPORT Materialize();
	void EXPORT AttemptToMaterialize();
	virtual CBaseEntity *Respawn();
	void FallInit();
	void CheckRespawn();
	virtual int GetItemInfo(ItemInfo *) { return 0; }
	virtual BOOL CanDeploy() { return TRUE; }
	virtual BOOL CanDrop() { return TRUE; }
	virtual BOOL Deploy();
	virtual BOOL IsWeapon() { return FALSE; }
	virtual BOOL CanHolster() { return TRUE; }
	virtual void Holster(int skiplocal = 0);
	virtual void UpdateItemInfo() {}
	virtual void ItemPreFrame() {}
	virtual void ItemPostFrame() {}
	virtual void Drop();
	virtual void Kill();
	virtual void AttachToPlayer(CBasePlayer *);
	virtual int PrimaryAmmoIndex() { return -1; }
	virtual int SecondaryAmmoIndex() { return -1; }
	virtual int UpdateClientData(CBasePlayer *) { return 0; }
	virtual CBasePlayerItem *GetWeaponPtr() { return NULL; }
	virtual float GetMaxSpeed() { return 225.0f; }
	virtual int iItemSlot() { return 0; }
	int iItemPosition()
	{
		if ( !m_bIsAccessory )
			return ItemInfoArray[m_iId].iPosition;
		return ItemInfoArray[m_iId + 32].iPosition;
	}
	const char *pszAmmo1()
	{
		if ( !m_bIsAccessory )
			return ItemInfoArray[m_iId].pszAmmo1;
		return ItemInfoArray[m_iId + 32].pszAmmo1;
	}
	int iMaxAmmo1()
	{
		if ( !m_bIsAccessory )
			return ItemInfoArray[m_iId].iMaxAmmo1;
		return ItemInfoArray[m_iId + 32].iMaxAmmo1;
	}
	const char *pszAmmo2()
	{
		if ( !m_bIsAccessory )
			return ItemInfoArray[m_iId].pszAmmo2;
		return ItemInfoArray[m_iId + 32].pszAmmo2;
	}
	int iMaxAmmo2()
	{
		if ( !m_bIsAccessory )
			return ItemInfoArray[m_iId].iMaxAmmo2;
		return ItemInfoArray[m_iId + 32].iMaxAmmo2;
	}
	const char *pszName()
	{
		if ( !m_bIsAccessory )
			return ItemInfoArray[m_iId].pszName;
		return ItemInfoArray[m_iId + 32].pszName;
	}
	int iMaxClip()
	{
		if ( !m_bIsAccessory )
			return ItemInfoArray[m_iId].iMaxClip;
		return ItemInfoArray[m_iId + 32].iMaxClip;
	}
	int iWeight()
	{
		if ( !m_bIsAccessory )
			return ItemInfoArray[m_iId].iWeight;
		return ItemInfoArray[m_iId + 32].iWeight;
	}
	int iFlags()
	{
		if ( !m_bIsAccessory )
			return ItemInfoArray[m_iId].iFlags;
		return ItemInfoArray[m_iId + 32].iFlags;
	}

	static ItemInfo ItemInfoArray[MAX_WEAPONS];
	static AmmoInfo AmmoInfoArray[MAX_AMMO_TYPES];
	CBasePlayer *m_pPlayer;
	CBasePlayerItem *m_pNext;
	int m_iId;
	BOOL m_bIsAccessory;
	static TYPEDESCRIPTION m_SaveData[];
};

class CBasePlayerWeapon : public CBasePlayerItem
{
public:
	virtual void Spawn();
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
	virtual int AddToPlayer(CBasePlayer *);
	virtual int AddDuplicate(CBasePlayerItem *);
	virtual int ExtractAmmo(CBasePlayerWeapon *);
	virtual int ExtractClipAmmo(CBasePlayerWeapon *);
	virtual int AddWeapon() { ExtractAmmo( this ); return TRUE; }
	BOOL AddPrimaryAmmo(int, char *, int, int);
	BOOL AddSecondaryAmmo(int, char *, int);
	virtual void UpdateItemInfo() {}
	virtual BOOL PlayEmptySound();
	virtual void ResetEmptySound();
	virtual void SendWeaponAnim(int anim, int skiplocal = 0);
	virtual BOOL CanDeploy();
	virtual BOOL IsUseable();
	BOOL DefaultDeploy(char *, char *, int, char *, int skiplocal = 0);
	BOOL DefaultReload(int, int, float);
	virtual void ItemPostFrame();
	virtual void PrimaryAttack() {}
	virtual void SecondaryAttack() {}
	virtual void Reload() {}
	virtual void WeaponIdle() {}
	virtual int UpdateClientData(CBasePlayer *);
	virtual void RetireWeapon();
	virtual BOOL ShouldWeaponIdle() { return FALSE; }
	virtual void Holster(int skiplocal = 0);
	virtual BOOL UseDecrement() { return FALSE; }
	virtual BOOL IsWeapon() { return TRUE; }
	virtual int PrimaryAmmoIndex();
	virtual int SecondaryAmmoIndex();
	virtual CBasePlayerItem *GetWeaponPtr() { return this; }
	void FireRemaining(int &, float &, BOOL);
	void KickBack(float, float, float, float, float, float, int);
	void EjectBrassLate();
	void MakeBeam();
	void BeamUpdate();
	void ReloadSound();
	virtual unsigned short GetWeaponState() const { return m_WeaponState; }
	virtual void SetWeaponState(unsigned short state) { m_WeaponState = state; }

	float m_flNextPrimaryAttack;
	float m_flNextSecondaryAttack;
	float m_flTimeWeaponIdle;
	int m_iPrimaryAmmoType;
	int m_iSecondaryAmmoType;
	int m_iClip;
	int m_iDefaultAmmo;
	int m_iClientClip;
	int m_iClientWeaponState;
	int m_fInReload;
	int m_fInSpecialReload;
	int m_iShellId;
	bool m_bDelayFire;
	int m_iDirection;
	bool m_bSecondarySilencerOn;
	float m_flAccuracy;
	float m_flLastFire;
	int m_iShotsFired;
	Vector m_vVecAiming;
	string_t model_name;
	float m_flGlock18Shoot;
	int m_iGlock18ShotsFired;
	float m_flFamasShoot;
	int m_iFamasShotsFired;
	float m_fBurstSpread;
	int m_iWeaponState;
	float m_flNextReload;
	float m_flDecreaseShotsFired;
	int m_iPlayEmptySound;
	int m_fFireOnEmpty;
	unsigned short m_usFireGlock18;
	unsigned short m_usFireFamas;
	static TYPEDESCRIPTION m_SaveData[];
	unsigned short m_WeaponState;
};

class CBasePlayerAmmo : public CBaseEntity
{
public:
	CBasePlayerAmmo() { m_numclips = 1; }
	virtual void Spawn();
	virtual void KeyValue(KeyValueData *);
	void EXPORT DefaultTouch(CBaseEntity *);
	virtual BOOL AddAmmo(CBaseEntity *) { return TRUE; }
	virtual CBaseEntity *Respawn();
	void EXPORT Materialize();
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	static TYPEDESCRIPTION m_SaveData[];
	int m_numclips;
};

extern DLL_GLOBAL	short	g_sModelIndexLaser;// holds the index for the laser beam
extern DLL_GLOBAL	const char *g_pModelNameLaser;

extern DLL_GLOBAL	short	g_sModelIndexLaserDot;// holds the index for the laser beam dot
extern DLL_GLOBAL	short	g_sModelIndexFireball;// holds the index for the fireball
extern DLL_GLOBAL	short	g_sModelIndexSmoke;// holds the index for the smoke cloud
extern DLL_GLOBAL	short	g_sModelIndexWExplosion;// holds the index for the underwater explosion
extern DLL_GLOBAL	short	g_sModelIndexBubbles;// holds the index for the bubbles model
extern DLL_GLOBAL	short	g_sModelIndexBloodDrop;// holds the sprite index for blood drops
extern DLL_GLOBAL	short	g_sModelIndexBloodSpray;// holds the sprite index for blood spray (bigger)

extern void ClearMultiDamage(void);
extern void ApplyMultiDamage(entvars_t* pevInflictor, entvars_t* pevAttacker );
extern void AddMultiDamage( entvars_t *pevInflictor, CBaseEntity *pEntity, float flDamage, int bitsDamageType);

extern void DecalGunshot( TraceResult *pTrace, int iBulletType );
extern void SpawnBlood(Vector vecSpot, int bloodColor, float flDamage);
extern int DamageDecal( CBaseEntity *pEntity, int bitsDamageType );
extern void RadiusDamage( Vector vecSrc, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, float flRadius, int iClassIgnore, int bitsDamageType );

typedef struct
{
	CBaseEntity *pEntity;
	float amount;
	int type;
} MULTIDAMAGE;

extern MULTIDAMAGE gMultiDamage;


#define LOUD_GUN_VOLUME			2250
#define NORMAL_GUN_VOLUME		1500
#define QUIET_GUN_VOLUME		500

#define	BRIGHT_GUN_FLASH		512
#define NORMAL_GUN_FLASH		256
#define	DIM_GUN_FLASH			128

#define BIG_EXPLOSION_VOLUME	2048
#define NORMAL_EXPLOSION_VOLUME	1024
#define SMALL_EXPLOSION_VOLUME	512

#define	WEAPON_ACTIVITY_VOLUME	64

#define VECTOR_CONE_1DEGREES	Vector( 0.00873, 0.00873, 0.00873 )
#define VECTOR_CONE_2DEGREES	Vector( 0.01745, 0.01745, 0.01745 )
#define VECTOR_CONE_3DEGREES	Vector( 0.02618, 0.02618, 0.02618 )
#define VECTOR_CONE_4DEGREES	Vector( 0.03490, 0.03490, 0.03490 )
#define VECTOR_CONE_5DEGREES	Vector( 0.04362, 0.04362, 0.04362 )
#define VECTOR_CONE_6DEGREES	Vector( 0.05234, 0.05234, 0.05234 )
#define VECTOR_CONE_7DEGREES	Vector( 0.06105, 0.06105, 0.06105 )
#define VECTOR_CONE_8DEGREES	Vector( 0.06976, 0.06976, 0.06976 )
#define VECTOR_CONE_9DEGREES	Vector( 0.07846, 0.07846, 0.07846 )
#define VECTOR_CONE_10DEGREES	Vector( 0.08716, 0.08716, 0.08716 )
#define VECTOR_CONE_15DEGREES	Vector( 0.13053, 0.13053, 0.13053 )
#define VECTOR_CONE_20DEGREES	Vector( 0.17365, 0.17365, 0.17365 )

class CWeaponBox : public CBaseEntity
{
public:
	virtual void Precache();
	virtual void Spawn();
	virtual void Touch(CBaseEntity *);
	virtual void KeyValue(KeyValueData *);
	BOOL IsEmpty();
	int GiveAmmo(int, char *, int, int *pIndex = NULL);
	virtual void SetObjectCollisionBox();
	void EXPORT Kill();
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
	BOOL HasWeapon(CBasePlayerItem *);
	BOOL PackWeapon(CBasePlayerItem *);
	BOOL PackAmmo(int, int);

	static TYPEDESCRIPTION m_SaveData[];
	CBasePlayerItem *m_rgpPlayerItems[MAX_ITEM_TYPES];
	int m_rgiszAmmo[MAX_AMMO_TYPES];
	int m_rgAmmo[MAX_AMMO_TYPES];
	int m_cAmmoTypes;
};

#ifdef CLIENT_DLL
bool bIsMultiplayer ( void );
void LoadVModel ( char *szViewModel, CBasePlayer *m_pPlayer );
#endif

class CUSP : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 2; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	void USPFire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	void MakeBeam();
	void BeamUpdate();
	virtual float GetMaxSpeed() { return 225.0f; }
	virtual BOOL UseDecrement() { return TRUE; }

	int m_iShell;
	unsigned short m_usFireUSP;
};

class CMP5N : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	void MP5NFire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 225.0f; }
	virtual void Holster(int skiplocal = 0);
	virtual BOOL UseDecrement() { return TRUE; }

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	int m_iShell;
	int iShellOn;
	unsigned short m_usFireMP5N;
};

class CSG552 : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	void SG552Fire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual float GetMaxSpeed();
	virtual void WeaponIdle();
	virtual BOOL UseDecrement() { return TRUE; }

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	int m_iShell;
	int iShellOn;
	unsigned short m_usFireSG552;
};

class CAK47 : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	void AK47Fire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 199.0f; }
	virtual BOOL UseDecrement() { return TRUE; }

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	int m_iShell;
	int iShellOn;
	unsigned short m_usFireAK47;
};

class CLaws : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 5; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void SetWeaponState(unsigned short state);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	void LawsFire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Holster(int skiplocal = 0);
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 199.0f; }

	unsigned short m_usFireLaws;
};

class CLawsRocket : public CGrenade
{
public:
	virtual void Spawn();
	virtual void Precache();
	void EXPORT FollowThink();
	void EXPORT IgniteThink();
	void EXPORT RocketTouch(CBaseEntity *);
	static CLawsRocket *CreateLawsRocket(Vector, Vector, CBaseEntity *, CLaws *);

	static TYPEDESCRIPTION m_SaveData[];
	int m_iTrail;
	float m_flIgniteTime;
	CLaws *m_pLauncher;
};

class CAUG : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	void AUGFire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual float GetMaxSpeed() { return 216.0f; }
	virtual void WeaponIdle();
	virtual BOOL UseDecrement() { return TRUE; }

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	int m_iShell;
	int iShellOn;
	unsigned short m_usFireAug;
};

class CAWP : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	void AWPFire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed();
	virtual BOOL UseDecrement() { return TRUE; }

	int m_iShell;
	unsigned short m_usFireAWP;
};

class CC4 : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 5; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual BOOL Deploy();
	virtual void Holster(int skiplocal = 0);
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 225.0f; }
	virtual void KeyValue(KeyValueData *);
	virtual void Use(CBaseEntity *, CBaseEntity *, USE_TYPE, float);

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	BOOL m_bStartedArming;
	BOOL m_bBombPlacedAnimation;
	float m_fArmedTime;
};

class CBomb : public CGrenade
{
public:
	virtual void Spawn();
	virtual void Precache();
	void FollowThink();
	void IgniteThink();
	void EXPORT BombThink();
	void EXPORT BombTouch(CBaseEntity *);
	static CBomb *CreateBomb(Vector, Vector, CBaseEntity *);

	static TYPEDESCRIPTION m_SaveData[];
};

class CRadioControlledBomb : public CBasePlayerWeapon
{
public:
	CRadioControlledBomb();
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 5; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	virtual BOOL Deploy();
	virtual void Holster(int skiplocal = 0);
	virtual void WeaponIdle();
	virtual float GetMaxSpeed();
	void ClearBombArray();
	BOOL BombArrayIsEmpty();
	BOOL AddToBombArray(CBomb *);
	virtual void KeyValue(KeyValueData *);
	virtual void Use(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	BOOL PlantBomb();
	void DetonateBombs();
	virtual void SetWeaponState(unsigned short state);

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	CBomb *m_BombList[20];
};

class CDEAGLE : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 2; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	void DEAGLEFire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	void MakeBeam();
	void BeamUpdate();
	virtual float GetMaxSpeed() { return 225.0f; }
	virtual BOOL UseDecrement() { return TRUE; }

	int m_iShell;
	unsigned short m_usFireDeagle;
};

class CFlashbang : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 4; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual BOOL Deploy();
	virtual BOOL CanHolster();
	virtual void Holster(int skiplocal = 0);
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 225.0f; }
	virtual BOOL CanDrop() { return FALSE; }
	virtual BOOL CanDeploy();
	virtual BOOL UseDecrement() { return TRUE; }
};

class CG3SG1 : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	void G3SG1Fire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed();
	virtual BOOL UseDecrement() { return TRUE; }

	int m_iShell;
	unsigned short m_usFireG3SG1;
};

class CGLOCK18 : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 2; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	void GLOCK18Fire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 225.0f; }
	virtual BOOL UseDecrement() { return TRUE; }

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	int m_iShell;
	bool m_bBurstFire;
};

class CHolster : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 6; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	virtual BOOL Deploy();
	virtual void Holster(int skiplocal = 0);
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 225.0f; }
};

class CCamera : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 5; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	virtual BOOL Deploy();
	virtual void Holster(int skiplocal = 0);
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed();
	virtual void SetWeaponState(unsigned short state);

	unsigned short m_usFireCamera;
};

class CBriefcase : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 5; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void SetWeaponState(unsigned short state);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	virtual BOOL Deploy();
	virtual void Holster(int skiplocal = 0);
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed();

	unsigned short m_usFireBriefcase;
};

class CRadio : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 5; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	virtual BOOL Deploy();
	virtual void Holster(int skiplocal = 0);
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed();
	virtual void SetWeaponState(unsigned short state);

	unsigned short m_usFireRadio;
};

class CFiberOpticCamera : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 5; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	virtual BOOL Deploy();
	virtual void Holster(int skiplocal = 0);
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed();
	virtual void SetWeaponState(unsigned short state);

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	BOOL m_bIsZoomed;
	unsigned short m_usFireFiberOpticCamera;
};

class CBlowtorch : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 5; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	Vector Use();
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void Holster(int skiplocal = 0);
	virtual void WeaponIdle();
	virtual float GetMaxSpeed();
	virtual void SetWeaponState(unsigned short state);
	virtual void Restart();

	unsigned short m_usFireBlowtorch;
	unsigned short m_usIdleBlowtorch;
	unsigned short m_usHolsterBlowtorch;
	BOOL m_playFireSound;
};

class CSyringe : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 5; }
	virtual int GetItemInfo(ItemInfo *);
	CBaseEntity *FindInjectionTarget();
	void Inject(CBaseEntity *);
	virtual void PrimaryAttack();
	virtual BOOL Deploy();
	virtual void Holster(int skiplocal = 0);
	virtual void WeaponIdle();
	virtual float GetMaxSpeed();
	virtual BOOL CanDrop() { return FALSE; }
	virtual void SetWeaponState(unsigned short state);

	unsigned short m_usFireSyringe;
};

class CZipline : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 5; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	virtual BOOL Deploy();
	virtual void Holster(int skiplocal = 0);
	virtual void WeaponIdle();
	virtual float GetMaxSpeed();
	virtual BOOL CanDrop() { return FALSE; }
	virtual BOOL UseDecrement() { return TRUE; }
	CBaseEntity *FindZipLineEntity();
	virtual void SetWeaponState(unsigned short state);

	unsigned short m_usFireZipline;
};

class CMedkit : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 5; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual BOOL Deploy();
	virtual BOOL CanHolster();
	virtual void Holster(int skiplocal = 0);
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 225.0f; }
	virtual BOOL CanDrop() { return FALSE; }
	virtual BOOL CanDeploy();

	unsigned short m_usFireMedkit;
};

class CHEGrenade : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 4; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual BOOL Deploy();
	virtual BOOL CanHolster();
	virtual void Holster(int skiplocal = 0);
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 225.0f; }
	virtual BOOL CanDrop() { return FALSE; }
	virtual BOOL CanDeploy();
	virtual BOOL UseDecrement() { return TRUE; }

	unsigned short m_usCreateExplosion;
};

class CKnife : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 3; }
	void EXPORT SwingAgain();
	void EXPORT Smack();
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	void WeaponAnimation(int);
	int Stab(int);
	int Swing(int);
	virtual BOOL Deploy();
	virtual void Holster(int skiplocal = 0);
	virtual float GetMaxSpeed() { return 225.0f; }
	virtual BOOL CanDrop() { return FALSE; }
	virtual BOOL UseDecrement() { return TRUE; }
	virtual void WeaponIdle();
	virtual void SetWeaponState(unsigned short state);

	TraceResult m_trHit;
	unsigned short m_usKnife;
};

class CM249 : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	void M249Fire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 198.0f; }
	virtual BOOL UseDecrement() { return TRUE; }

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	int m_iShell;
	int iShellOn;
	unsigned short m_usFireM249;
};

class CM60 : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	void M60Fire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 198.0f; }
	virtual BOOL UseDecrement() { return TRUE; }

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	int m_iShell;
	int iShellOn;
	unsigned short m_usFireM60;
};

class CM3 : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 207.0f; }
	virtual void Holster(int skiplocal = 0);
	virtual BOOL UseDecrement() { return TRUE; }

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	int m_iShell;
	float m_flPumpTime;
	unsigned short m_usFireM3;
};

class CM4A1 : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	void M4A1Fire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed();
	virtual BOOL UseDecrement() { return TRUE; }

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	int m_iShell;
	int iShellOn;
	unsigned short m_usFireM4A1;
};

class CMAC10 : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	void MAC10Fire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 225.0f; }
	virtual BOOL UseDecrement() { return TRUE; }

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	int m_iShell;
	int iShellOn;
	unsigned short m_usFireMAC10;
};

class CP228 : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 2; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	void P228Fire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	void MakeBeam();
	void BeamUpdate();
	virtual float GetMaxSpeed() { return 225.0f; }
	virtual BOOL UseDecrement() { return TRUE; }

	int m_iShell;
	unsigned short m_usFireP228;
};

class CP90 : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	void P90Fire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 221.0f; }
	virtual BOOL UseDecrement() { return TRUE; }

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	int m_iShell;
	int iShellOn;
	unsigned short m_usFireP90;
};

class CSCOUT : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	void SCOUTFire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed();
	virtual BOOL UseDecrement() { return TRUE; }

	int m_iShell;
	unsigned short m_usFireScout;
};

class CSmokeGrenade : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 4; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual BOOL Deploy();
	virtual BOOL CanHolster();
	virtual void Holster(int skiplocal = 0);
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 225.0f; }
	virtual BOOL CanDrop() { return FALSE; }
	virtual BOOL CanDeploy();
	virtual BOOL UseDecrement() { return TRUE; }

	unsigned short m_usCreateSmoke;
};

class CTMP : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	void TMPFire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 225.0f; }
	virtual BOOL UseDecrement() { return TRUE; }

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	int m_iShell;
	int iShellOn;
	unsigned short m_usFireTMP;
};

class CXM1014 : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 216.0f; }
	virtual BOOL UseDecrement() { return TRUE; }

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	int m_iShell;
	float m_flPumpTime;
	unsigned short m_usFireXM1014;
};

class CELITE : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 2; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	void ELITEFire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 225.0f; }
	virtual BOOL UseDecrement() { return TRUE; }

	int m_iShell;
	unsigned short m_usFireELITE_LEFT;
	unsigned short m_usFireELITE_RIGHT;
};

class CFiveSeven : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 2; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	void FiveSevenFire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	void MakeBeam();
	void BeamUpdate();
	virtual float GetMaxSpeed() { return 225.0f; }
	virtual BOOL UseDecrement() { return TRUE; }

	int m_iShell;
	unsigned short m_usFireFiveSeven;
};

class CUMP45 : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	void UMP45Fire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 225.0f; }
	virtual BOOL UseDecrement() { return TRUE; }

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	int m_iShell;
	int iShellOn;
	unsigned short m_usFireUMP45;
};

class CSG550 : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	void SG550Fire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed();
	virtual BOOL UseDecrement() { return TRUE; }

	int m_iShell;
	unsigned short m_usFireSG550;
};

class CGalil : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	void GalilFire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	virtual float GetMaxSpeed() { return 216.0f; }
	virtual BOOL UseDecrement() { return TRUE; }

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	int m_iShell;
	int iShellOn;
	unsigned short m_usFireGalil;
};

class CFamas : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	void FamasFire(float, float, BOOL, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual float GetMaxSpeed() { return 216.0f; }
	virtual void WeaponIdle();
	virtual BOOL UseDecrement() { return TRUE; }

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	int m_iShell;
	int iShellOn;
};

class CShieldGun : public CBasePlayerWeapon
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual int iItemSlot() { return 1; }
	virtual int GetItemInfo(ItemInfo *);
	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	void ShieldGunFire(float, float, BOOL);
	virtual BOOL Deploy();
	virtual void Reload();
	virtual void WeaponIdle();
	void MakeBeam();
	void BeamUpdate();
	virtual float GetMaxSpeed() { return m_fMaxSpeed; }
	virtual void Holster(int skiplocal = 0);
	virtual BOOL UseDecrement() { return TRUE; }

#ifndef CLIENT_DLL
	static TYPEDESCRIPTION m_SaveData[];
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
#endif

	int m_iShell;
	unsigned short m_usFireShieldGun;
	BOOL m_bShieldDrawn;
	float m_fMaxSpeed;
};

#endif // WEAPONS_H
