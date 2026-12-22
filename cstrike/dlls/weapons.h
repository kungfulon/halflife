#ifndef WEAPONS_H
#define WEAPONS_H

#include "weapontype.h"

#define LOUD_GUN_VOLUME			1000
#define NORMAL_GUN_VOLUME		600
#define QUIET_GUN_VOLUME		200
#define	BRIGHT_GUN_FLASH		512
#define NORMAL_GUN_FLASH		256
#define	DIM_GUN_FLASH			128

#define MAX_WEAPONS 32
#define WEAPON_NOCLIP -1
#define WEAPON_IS_ONTARGET 0x40
#define ITEM_HEALTHKIT		1
#define ITEM_ANTIDOTE		2
#define ITEM_SECURITY		3
#define ITEM_BATTERY		4
#define MAX_NORMAL_BATTERY	100
#define ITEM_FLAG_NOAUTOSWITCHTO	32
#define ITEM_FLAG_SELECTONEMPTY 1
#define ITEM_FLAG_NOAUTORELOAD 2
#define ITEM_FLAG_NOAUTOSWITCHEMPTY 4
#define ITEM_FLAG_LIMITINWORLD 8
#define ITEM_FLAG_EXHAUSTIBLE 16

#define WPNSTATE_USP_SILENCED       (1 << 0)
#define WPNSTATE_GLOCK18_BURST_MODE (1 << 1)
#define WPNSTATE_M4A1_SILENCED      (1 << 2)
#define WPNSTATE_ELITE_LEFT         (1 << 3)
#define WPNSTATE_FAMAS_BURST_MODE   (1 << 4)
#define WPNSTATE_SHIELD_DRAWN       (1 << 5)

// Names used by the shared bot code.
#define WPNSTATE_M4A1_SILENCER_ON WPNSTATE_M4A1_SILENCED
#define WPNSTATE_USP_SILENCER_ON  WPNSTATE_USP_SILENCED

extern DLL_GLOBAL	short	g_sModelIndexLaser;
extern DLL_GLOBAL	short	g_sModelIndexLaserDot;
extern DLL_GLOBAL	short	g_sModelIndexFireball;
extern DLL_GLOBAL	short	g_sModelIndexSmoke;
extern DLL_GLOBAL	short	g_sModelIndexWExplosion;
extern DLL_GLOBAL	short	g_sModelIndexBubbles;
extern DLL_GLOBAL	short	g_sModelIndexBloodDrop;
extern DLL_GLOBAL	short	g_sModelIndexBloodSpray;

extern DLL_GLOBAL short g_sModelIndexSmokePuff;
extern DLL_GLOBAL short g_sModelIndexFireball2;
extern DLL_GLOBAL short g_sModelIndexFireball3;
extern DLL_GLOBAL short g_sModelIndexFireball4;
extern DLL_GLOBAL short g_sModelIndexRadio;
extern DLL_GLOBAL short g_sModelIndexCTGhost;
extern DLL_GLOBAL short g_sModelIndexTGhost;
extern DLL_GLOBAL short g_sModelIndexC4Glow;

typedef struct
{
	CBaseEntity *pEntity;
	float amount;
	int type;
} MULTIDAMAGE;

extern MULTIDAMAGE gMultiDamage;
void W_Precache( void );
int MaxAmmoCarry( int );
void ClearMultiDamage( void );
void ApplyMultiDamage( entvars_t *pevInflictor, entvars_t *pevAttacker );
void AddMultiDamage( entvars_t *pevInflictor, CBaseEntity *pEntity, float flDamage, int bitsDamageType );
float TEXTURETYPE_PlaySound( TraceResult *ptr, Vector vecSrc, Vector vecEnd, int iBulletType );
void DecalGunshot( TraceResult *pTrace, int iBulletType, bool ClientOnly, entvars_t *pShooter, bool bHitMetal );

// The prediction code counts down its local timers each frame.
#ifdef CLIENT_WEAPONS
#define UTIL_WeaponTimeBase() 0.0f
#endif

enum shieldgun_e
{
	SHIELDGUN_IDLE = 0,
	SHIELDGUN_SHOOT1 = 1,
	SHIELDGUN_SHOOT2 = 2,
	SHIELDGUN_SHOOT_EMPTY = 3,
	SHIELDGUN_RELOAD = 4,
	SHIELDGUN_DRAW = 5,
	SHIELDGUN_DRAWN_IDLE = 6,
	SHIELDGUN_UP = 7,
	SHIELDGUN_DOWN = 8,
};

enum grenade_e
{
	GRENADE_IDLE = 0,
	GRENADE_PINPULL = 1,
	GRENADE_THROW = 2,
	GRENADE_DRAW = 3,
	GRENADE_SHIELD_IDLE = 4,
	GRENADE_SHIELD_UP = 5,
	GRENADE_SHIELD_DOWN = 6,
};

class CGrenade : public CBaseMonster
{
public:
	typedef enum
	{
		SATCHEL_DETONATE = 0,
		SATCHEL_RELEASE = 1,
	} SATCHELCODE;

	bool m_bStartDefuse;
	bool m_bIsC4;
	EHANDLE m_pBombDefuser;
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
	Vector m_vSmokeDetonate;
	int m_iBounceCount;
	BOOL m_fRegisteredSound;
	static TYPEDESCRIPTION m_SaveData[];

	virtual void Spawn( void );
	static CGrenade *ShootTimed( entvars_t *, Vector, Vector, float );
	static CGrenade *ShootTimed2( entvars_t *, Vector, Vector, float, int, unsigned short );
	static CGrenade *ShootContact( entvars_t *, Vector, Vector );
	static CGrenade *ShootSmokeGrenade( entvars_t *, Vector, Vector, float, unsigned short );
	static CGrenade *ShootSatchelCharge( entvars_t *, Vector, Vector );
	static void UseSatchelCharges( entvars_t *, SATCHELCODE );
	void Explode( Vector, Vector );
	void Explode( TraceResult *, int );
	void Explode2( TraceResult *, int );
	void Explode3( TraceResult *, int );
	void SG_Explode( TraceResult *, int );
	void EXPORT Smoke( void );
	void EXPORT Smoke2( void );
	void EXPORT Smoke3_A( void );
	void EXPORT Smoke3_B( void );
	void EXPORT Smoke3_C( void );
	void EXPORT SG_Smoke( void );
	void EXPORT BounceTouch( CBaseEntity * );
	void EXPORT SlideTouch( CBaseEntity * );
	void EXPORT C4Touch( CBaseEntity * );
	void EXPORT ExplodeTouch( CBaseEntity * );
	void EXPORT DangerSoundThink( void );
	void EXPORT PreDetonate( void );
	void EXPORT Detonate( void );
	void EXPORT SG_Detonate( void );
	void EXPORT Detonate2( void );
	void EXPORT Detonate3( void );
	void EXPORT DetonateUse( CBaseEntity *, CBaseEntity *, USE_TYPE, float );
	void EXPORT TumbleThink( void );
	void EXPORT SG_TumbleThink( void );
	void EXPORT C4Think( void );
	virtual void BounceSound( void );
	virtual int BloodColor( void ) { return -1; }
	virtual void Killed( entvars_t *, int );
	virtual int ObjectCaps( void ) { return m_bIsC4 ? FCAP_CONTINUOUS_USE : 0; }
	virtual void Use( CBaseEntity *, CBaseEntity *, USE_TYPE, float );
	virtual int Save( CSave & );
	virtual int Restore( CRestore & );
};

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
} Bullet;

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
} ItemInfo;

typedef struct
{
	const char *pszName;
	int iId;
} AmmoInfo;

class CBasePlayerItem : public CBaseAnimating
{
public:
	static TYPEDESCRIPTION m_SaveData[];
	static ItemInfo ItemInfoArray[32];
	static AmmoInfo AmmoInfoArray[32];
	CBasePlayer *m_pPlayer;
	CBasePlayerItem *m_pNext;
	int m_iId;

	virtual void SetObjectCollisionBox( void );
	virtual int Save( CSave & );
	virtual int Restore( CRestore & );
	virtual int AddToPlayer( CBasePlayer * );
	virtual int AddDuplicate( CBasePlayerItem *pItem ) { return 0; }
	void EXPORT DestroyItem( void );
	void EXPORT DefaultTouch( CBaseEntity * );
	void EXPORT FallThink( void );
	void EXPORT Materialize( void );
	void EXPORT AttemptToMaterialize( void );
	virtual CBaseEntity *Respawn( void );
	void FallInit( void );
	void CheckRespawn( void );
	virtual int GetItemInfo( ItemInfo *p ) { return 0; }
	virtual BOOL CanDeploy( void ) { return TRUE; }
	virtual BOOL CanDrop( void ) { return TRUE; }
	virtual BOOL Deploy( void );
	virtual BOOL IsWeapon( void ) { return FALSE; }
	virtual BOOL CanHolster( void ) { return TRUE; }
	virtual void Holster( int skiplocal = 0 );
	virtual void UpdateItemInfo( void ) { }
	virtual void ItemPreFrame( void ) { }
	virtual void ItemPostFrame( void ) { }
	virtual void Drop( void );
	virtual void Kill( void );
	virtual void AttachToPlayer( CBasePlayer * );
	virtual int PrimaryAmmoIndex( void ) { return -1; }
	virtual int SecondaryAmmoIndex( void ) { return -1; }
	virtual int UpdateClientData( CBasePlayer *pPlayer ) { return 0; }
	virtual CBasePlayerItem *GetWeaponPtr( void ) { return NULL; }
	virtual float GetMaxSpeed( void ) { return 260.0f; }
	virtual int iItemSlot( void ) { return 0; }
	int iItemPosition( void );
	const char *pszAmmo1( void ) { return ItemInfoArray[m_iId].pszAmmo1; }
	int iMaxAmmo1( void ) { return ItemInfoArray[m_iId].iMaxAmmo1; }
	const char *pszAmmo2( void ) { return ItemInfoArray[m_iId].pszAmmo2; }
	int iMaxAmmo2( void ) { return ItemInfoArray[m_iId].iMaxAmmo2; }
	const char *pszName( void ) { return ItemInfoArray[m_iId].pszName; }
	int iMaxClip( void ) { return ItemInfoArray[m_iId].iMaxClip; }
	int iWeight( void ) { return ItemInfoArray[m_iId].iWeight; }
	int iFlags( void ) { return ItemInfoArray[m_iId].iFlags; }
};

class CBasePlayerWeapon : public CBasePlayerItem
{
public:
	static TYPEDESCRIPTION m_SaveData[];
	int m_iPlayEmptySound;
	int m_fFireOnEmpty;
	float m_flNextPrimaryAttack;
	float m_flNextSecondaryAttack;
	float m_flTimeWeaponIdle;
	int m_iPrimaryAmmoType;
	int m_iSecondaryAmmoType;
	int m_iClip;
	int m_iClientClip;
	int m_iClientWeaponState;
	int m_fInReload;
	int m_fInSpecialReload;
	int m_iDefaultAmmo;
	int m_iShellId;
	float m_fMaxSpeed;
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
	unsigned short m_usFireGlock18;
	unsigned short m_usFireFamas;
	float m_flPrevPrimaryAttack;
	float m_flLastFireTime;

	virtual int Save( CSave & );
	virtual int Restore( CRestore & );
	virtual int AddToPlayer( CBasePlayer * );
	virtual int AddDuplicate( CBasePlayerItem * );
	virtual int ExtractAmmo( CBasePlayerWeapon * );
	virtual int ExtractClipAmmo( CBasePlayerWeapon * );
	virtual int AddWeapon( void )
	{
		ExtractAmmo( this );
		return TRUE;
	}
	BOOL AddPrimaryAmmo( int, char *, int, int );
	BOOL AddSecondaryAmmo( int, char *, int );
	virtual void UpdateItemInfo( void ) { }
	virtual BOOL PlayEmptySound( void );
	virtual void ResetEmptySound( void );
	virtual void SendWeaponAnim( int iAnim, int skiplocal = 1 );
	virtual BOOL CanDeploy( void );
	virtual BOOL IsUseable( void );
	BOOL DefaultDeploy( char *szViewModel, char *szWeaponModel, int iAnim, char *szAnimExt, int skiplocal = 0 );
	int DefaultReload( int, int, float );
	virtual void ItemPostFrame( void );
	virtual void PrimaryAttack( void ) { }
	virtual void SecondaryAttack( void ) { }
	virtual void Reload( void ) { }
	virtual void WeaponIdle( void ) { }
	virtual int UpdateClientData( CBasePlayer * );
	virtual void RetireWeapon( void );
	virtual BOOL ShouldWeaponIdle( void ) { return FALSE; }
	virtual void Holster( int skiplocal = 0 );
	virtual BOOL UseDecrement( void ) { return FALSE; }
	virtual BOOL IsWeapon( void ) { return TRUE; }
	virtual int PrimaryAmmoIndex( void );
	virtual int SecondaryAmmoIndex( void );
	virtual CBasePlayerItem *GetWeaponPtr( void ) { return this; }
	void FireRemaining( int &, float &, BOOL );
	void KickBack( float, float, float, float, float, float, int );
	void EjectBrassLate( void );
	void MakeBeam( void );
	void BeamUpdate( void );
	void ReloadSound( void );
	float GetNextAttackDelay( float );
	bool HasSecondaryAttack( void );
	BOOL IsPistol( void )
	{
		return m_iId == WEAPON_P228 || m_iId == WEAPON_ELITE || m_iId == WEAPON_FIVESEVEN ||
			m_iId == WEAPON_USP || m_iId == WEAPON_GLOCK18 || m_iId == WEAPON_DEAGLE;
	}
	void SetPlayerShieldAnim( void );
	void ResetPlayerShieldAnim( void );
	bool ShieldSecondaryFire( int, int );
	void HandleInfiniteAmmo( void );
};

class CBasePlayerAmmo : public CBaseEntity
{
public:
	virtual void Spawn( void );
	void EXPORT DefaultTouch( CBaseEntity * );
	virtual BOOL AddAmmo( CBaseEntity *pOther ) { return TRUE; }
	virtual CBaseEntity *Respawn( void );
	void EXPORT Materialize( void );
};

class CUSP : public CBasePlayerWeapon
{
public:
	int m_iShell;

private:
	unsigned short m_usFireUSP;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 2; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	void USPFire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	void MakeBeam( void );
	void BeamUpdate( void );
	virtual float GetMaxSpeed( void ) { return m_fMaxSpeed; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
	virtual BOOL IsPistol( void ) { return TRUE; }
};

class CMP5N : public CBasePlayerWeapon
{
public:
	int m_iShell;
	int iShellOn;

private:
	unsigned short m_usFireMP5N;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	void MP5NFire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void ) { return 250.0; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
};

class CSG552 : public CBasePlayerWeapon
{
public:
	int m_iShell;
	int iShellOn;

private:
	unsigned short m_usFireSG552;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	void SG552Fire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual float GetMaxSpeed( void );
	virtual void WeaponIdle( void );
	virtual BOOL UseDecrement( void ) { return TRUE; }
};

class CAK47 : public CBasePlayerWeapon
{
public:
	int m_iShell;
	int iShellOn;

private:
	unsigned short m_usFireAK47;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	void AK47Fire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void ) { return 221.0; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
};

class CAUG : public CBasePlayerWeapon
{
public:
	int m_iShell;
	int iShellOn;

private:
	unsigned short m_usFireAug;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	void AUGFire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual float GetMaxSpeed( void ) { return 240.0; }
	virtual void WeaponIdle( void );
	virtual BOOL UseDecrement( void ) { return TRUE; }
};

class CAWP : public CBasePlayerWeapon
{
public:
	int m_iShell;

private:
	unsigned short m_usFireAWP;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	void AWPFire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void );
	virtual BOOL UseDecrement( void ) { return TRUE; }
};

class CC4 : public CBasePlayerWeapon
{
public:
	bool m_bStartedArming;
	bool m_bBombPlacedAnimation;
	float m_fArmedTime;

private:
	bool m_bHasShield;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 5; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual BOOL Deploy( void );
	virtual void Holster( int skiplocal = 0 );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void ) { return 250.0; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
	virtual void KeyValue( KeyValueData * );
	virtual void Use( CBaseEntity *, CBaseEntity *, USE_TYPE, float );
};

class CDEAGLE : public CBasePlayerWeapon
{
public:
	int m_iShell;

private:
	unsigned short m_usFireDeagle;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 2; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	void DEAGLEFire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	void MakeBeam( void );
	void BeamUpdate( void );
	virtual float GetMaxSpeed( void ) { return m_fMaxSpeed; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
	virtual BOOL IsPistol( void ) { return TRUE; }
};

class CFlashbang : public CBasePlayerWeapon
{
public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 4; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	virtual BOOL Deploy( void );
	virtual void Holster( int skiplocal = 0 );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void ) { return m_fMaxSpeed; }
	virtual BOOL CanDrop( void ) { return FALSE; }
	virtual BOOL CanDeploy( void );
	virtual BOOL UseDecrement( void ) { return TRUE; }
	virtual BOOL IsPistol( void ) { return TRUE; }
	bool ShieldSecondaryFire( int, int );
	void SetPlayerShieldAnim( void );
	void ResetPlayerShieldAnim( void );
};

class CG3SG1 : public CBasePlayerWeapon
{
public:
	int m_iShell;

private:
	unsigned short m_usFireG3SG1;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	void G3SG1Fire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void );
	virtual BOOL UseDecrement( void ) { return TRUE; }
};

class CGLOCK18 : public CBasePlayerWeapon
{
public:
	int m_iShell;
	bool m_bBurstFire;

	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 2; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	void GLOCK18Fire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void ) { return m_fMaxSpeed; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
	virtual BOOL IsPistol( void ) { return TRUE; }
};

class CHEGrenade : public CBasePlayerWeapon
{
public:
	unsigned short m_usCreateExplosion;

	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 4; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	virtual BOOL Deploy( void );
	virtual void Holster( int skiplocal = 0 );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void ) { return m_fMaxSpeed; }
	virtual BOOL CanDrop( void ) { return FALSE; }
	virtual BOOL CanDeploy( void );
	virtual BOOL UseDecrement( void ) { return TRUE; }
	bool ShieldSecondaryFire( int, int );
	void SetPlayerShieldAnim( void );
	void ResetPlayerShieldAnim( void );
};

class CKnife : public CBasePlayerWeapon
{
public:
	TraceResult m_trHit;
	unsigned short m_usKnife;

	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 3; }
	void EXPORT SwingAgain( void );
	void EXPORT Smack( void );
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	void WeaponAnimation( int );
	int Stab( int );
	int Swing( int );
	virtual BOOL Deploy( void );
	virtual void Holster( int skiplocal = 0 );
	virtual float GetMaxSpeed( void ) { return m_fMaxSpeed; }
	virtual BOOL CanDrop( void ) { return FALSE; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
	bool ShieldSecondaryFire( int, int );
	void SetPlayerShieldAnim( void );
	void ResetPlayerShieldAnim( void );
	virtual void WeaponIdle( void );
};

class CM249 : public CBasePlayerWeapon
{
public:
	int m_iShell;
	int iShellOn;

private:
	unsigned short m_usFireM249;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	void M249Fire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void ) { return 220.0; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
};

class CM3 : public CBasePlayerWeapon
{
public:
	int m_iShell;
	float m_flPumpTime;

private:
	unsigned short m_usFireM3;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void ) { return 230.0; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
	virtual BOOL PlayEmptySound( void );
};

class CM4A1 : public CBasePlayerWeapon
{
public:
	int m_iShell;
	int iShellOn;

private:
	unsigned short m_usFireM4A1;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	void M4A1Fire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void );
	virtual BOOL UseDecrement( void ) { return TRUE; }
};

class CMAC10 : public CBasePlayerWeapon
{
public:
	int m_iShell;
	int iShellOn;

private:
	unsigned short m_usFireMAC10;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	void MAC10Fire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void ) { return 250.0; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
};

class CP228 : public CBasePlayerWeapon
{
public:
	int m_iShell;

private:
	unsigned short m_usFireP228;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 2; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	void P228Fire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	void MakeBeam( void );
	void BeamUpdate( void );
	virtual float GetMaxSpeed( void ) { return m_fMaxSpeed; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
	virtual BOOL IsPistol( void ) { return TRUE; }
};

class CP90 : public CBasePlayerWeapon
{
public:
	int m_iShell;
	int iShellOn;

private:
	unsigned short m_usFireP90;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	void P90Fire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void ) { return 245.0; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
};

class CSCOUT : public CBasePlayerWeapon
{
public:
	int m_iShell;

private:
	unsigned short m_usFireScout;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	void SCOUTFire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void );
	virtual BOOL UseDecrement( void ) { return TRUE; }
};

class CSmokeGrenade : public CBasePlayerWeapon
{
public:
	unsigned short m_usCreateSmoke;

	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 4; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	virtual BOOL Deploy( void );
	virtual void Holster( int skiplocal = 0 );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void ) { return m_fMaxSpeed; }
	virtual BOOL CanDrop( void ) { return FALSE; }
	virtual BOOL CanDeploy( void );
	virtual BOOL UseDecrement( void ) { return TRUE; }
	bool ShieldSecondaryFire( int, int );
	void SetPlayerShieldAnim( void );
	void ResetPlayerShieldAnim( void );
};

class CTMP : public CBasePlayerWeapon
{
public:
	int m_iShell;
	int iShellOn;

private:
	unsigned short m_usFireTMP;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	void TMPFire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void ) { return 250.0; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
};

class CXM1014 : public CBasePlayerWeapon
{
public:
	int m_iShell;
	float m_flPumpTime;

private:
	unsigned short m_usFireXM1014;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void ) { return 240.0; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
	virtual BOOL PlayEmptySound( void );
};

class CELITE : public CBasePlayerWeapon
{
public:
	int m_iShell;

private:
	unsigned short m_usFireELITE_LEFT;
	unsigned short m_usFireELITE_RIGHT;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 2; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	void ELITEFire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void ) { return 250.0; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
	virtual BOOL IsPistol( void ) { return TRUE; }
};

class CFiveSeven : public CBasePlayerWeapon
{
public:
	int m_iShell;

private:
	unsigned short m_usFireFiveSeven;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 2; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	void FiveSevenFire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	void MakeBeam( void );
	void BeamUpdate( void );
	virtual float GetMaxSpeed( void ) { return m_fMaxSpeed; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
	virtual BOOL IsPistol( void ) { return TRUE; }
};

class CUMP45 : public CBasePlayerWeapon
{
public:
	int m_iShell;
	int iShellOn;

private:
	unsigned short m_usFireUMP45;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	void UMP45Fire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void ) { return 250.0; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
};

class CSG550 : public CBasePlayerWeapon
{
public:
	int m_iShell;

private:
	unsigned short m_usFireSG550;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	void SG550Fire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void );
	virtual BOOL UseDecrement( void ) { return TRUE; }
};

class CGalil : public CBasePlayerWeapon
{
public:
	int m_iShell;
	int iShellOn;

private:
	unsigned short m_usFireGalil;

public:
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	void GalilFire( float, float, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual void WeaponIdle( void );
	virtual float GetMaxSpeed( void ) { return 240.0; }
	virtual BOOL UseDecrement( void ) { return TRUE; }
};

class CFamas : public CBasePlayerWeapon
{
public:
	int m_iShell;
	int iShellOn;

	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int iItemSlot( void ) { return 1; }
	virtual int GetItemInfo( ItemInfo * );
	virtual void PrimaryAttack( void );
	virtual void SecondaryAttack( void );
	void FamasFire( float, float, BOOL, BOOL );
	virtual BOOL Deploy( void );
	virtual void Reload( void );
	virtual float GetMaxSpeed( void ) { return 240.0; }
	virtual void WeaponIdle( void );
	virtual BOOL UseDecrement( void ) { return TRUE; }
};

extern int gmsgWeapPickup;
extern int gmsgBarTime;
extern BOOL UTIL_GetNextBestWeapon( CBasePlayer *pPlayer, CBasePlayerItem *pCurrentWeapon );

#ifdef CSTRIKE_DLL
// Prediction only needs the CWeaponBox forward declaration in cbase.h.
class CWeaponBox : public CBaseEntity
{
public:
	static TYPEDESCRIPTION m_SaveData[4];
	CBasePlayerItem *m_rgpPlayerItems[6];
	int m_rgiszAmmo[32];
	int m_rgAmmo[32];
	int m_cAmmoTypes;
	bool m_bIsBomb;

private:
	virtual void Precache( void );
	virtual void Spawn( void );
	virtual void Touch(CBaseEntity *);
	virtual void KeyValue(KeyValueData *);
	BOOL IsEmpty( void );
	int GiveAmmo(int, char *, int, int * = NULL);
	virtual void SetObjectCollisionBox( void );

public:
	void EXPORT Kill( void );
	void EXPORT BombThink( void );
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
	BOOL HasWeapon(CBasePlayerItem *);
	BOOL PackWeapon(CBasePlayerItem *);
	BOOL PackAmmo(int, int);
};

#include "effects.h"
#endif // CSTRIKE_DLL

#endif // WEAPONS_H
