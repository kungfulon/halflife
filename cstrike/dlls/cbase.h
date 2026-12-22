#ifndef CBASE_H
#define CBASE_H

#define SF_NORESPAWN (1 << 30)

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
#include "saverestore.h"
#include "monsterevent.h"

#define		FCAP_CUSTOMSAVE				0x00000001
#define		FCAP_ACROSS_TRANSITION		0x00000002		// should transfer between transitions
#define		FCAP_MUST_SPAWN				0x00000004		// Spawn after restore
#define		FCAP_DONT_SAVE				0x80000000		// Don't save this
#define		FCAP_IMPULSE_USE			0x00000008		// can be used by the player
#define		FCAP_CONTINUOUS_USE			0x00000010		// can be used by the player
#define		FCAP_ONOFF_USE				0x00000020		// can be used by the player
#define		FCAP_DIRECTIONAL_USE		0x00000040		// Player sends +/- 1 when using (currently only tracktrains)
#define		FCAP_MASTER					0x00000080		// Can be used to "master" other entities (like multisource)
#define		FCAP_FORCE_TRANSITION		0x00000080		// ALWAYS goes across transitions

#define	CLASS_NONE				0
#define CLASS_MACHINE			1
#define CLASS_PLAYER			2
#define	CLASS_HUMAN_PASSIVE		3
#define CLASS_HUMAN_MILITARY	4
#define CLASS_ALIEN_MILITARY	5
#define CLASS_ALIEN_PASSIVE		6
#define CLASS_ALIEN_MONSTER		7
#define CLASS_ALIEN_PREY		8
#define CLASS_ALIEN_PREDATOR	9
#define CLASS_INSECT			10
#define CLASS_PLAYER_ALLY		11
#define CLASS_PLAYER_BIOWEAPON	12 // hornets and snarks.launched by players
#define CLASS_ALIEN_BIOWEAPON	13 // hornets and snarks.launched by the alien menace
#define	CLASS_BARNACLE			99 // special because no one pays attention to it, and it eats a wide cross-section of creatures.
#define CLASS_VEHICLE			14
#define	GIB_HEALTH_VALUE	-30
#define	bits_CAP_DUCK			( 1 << 0 )// crouch
#define	bits_CAP_JUMP			( 1 << 1 )// jump/leap
#define bits_CAP_STRAFE			( 1 << 2 )// strafe ( walk/run sideways)
#define bits_CAP_SQUAD			( 1 << 3 )// can form squads
#define	bits_CAP_SWIM			( 1 << 4 )// proficiently navigate in water
#define bits_CAP_CLIMB			( 1 << 5 )// climb ladders/ropes
#define bits_CAP_USE			( 1 << 6 )// open doors/push buttons/pull levers
#define bits_CAP_HEAR			( 1 << 7 )// can hear forced sounds
#define bits_CAP_AUTO_DOORS		( 1 << 8 )// can trigger auto doors
#define bits_CAP_OPEN_DOORS		( 1 << 9 )// can open manual doors
#define bits_CAP_TURN_HEAD		( 1 << 10)// can turn head, always bone controller 0
#define bits_CAP_RANGE_ATTACK1	( 1 << 11)// can do a range attack 1
#define bits_CAP_RANGE_ATTACK2	( 1 << 12)// can do a range attack 2
#define bits_CAP_MELEE_ATTACK1	( 1 << 13)// can do a melee attack 1
#define bits_CAP_MELEE_ATTACK2	( 1 << 14)// can do a melee attack 2
#define bits_CAP_FLY			( 1 << 15)// can fly, move all around
#define bits_CAP_DOORS_GROUP    (bits_CAP_USE | bits_CAP_AUTO_DOORS | bits_CAP_OPEN_DOORS)
#define DMG_GENERIC			0			// generic damage was done
#define DMG_CRUSH			(1 << 0)	// crushed by falling or moving object
#define DMG_BULLET			(1 << 1)	// shot
#define DMG_SLASH			(1 << 2)	// cut, clawed, stabbed
#define DMG_BURN			(1 << 3)	// heat burned
#define DMG_FREEZE			(1 << 4)	// frozen
#define DMG_FALL			(1 << 5)	// fell too far
#define DMG_BLAST			(1 << 6)	// explosive blast damage
#define DMG_CLUB			(1 << 7)	// crowbar, punch, headbutt
#define DMG_SHOCK			(1 << 8)	// electric shock
#define DMG_SONIC			(1 << 9)	// sound pulse shockwave
#define DMG_ENERGYBEAM		(1 << 10)	// laser or other high energy beam
#define DMG_NEVERGIB		(1 << 12)	// with this bit OR'd in, no damage type will be able to gib victims upon death
#define DMG_ALWAYSGIB		(1 << 13)	// with this bit OR'd in, any damage type can be made to gib victims upon death.
#define DMG_DROWN			(1 << 14)	// Drowning
#define DMG_TIMEBASED		(~(0x3fff))	// mask for time-based damage
#define DMG_PARALYZE		(1 << 15)	// slows affected creature down
#define DMG_NERVEGAS		(1 << 16)	// nerve toxins, very bad
#define DMG_POISON			(1 << 17)	// blood poisioning
#define DMG_RADIATION		(1 << 18)	// radiation exposure
#define DMG_DROWNRECOVER	(1 << 19)	// drowning recovery
#define DMG_ACID			(1 << 20)	// toxic chemicals or acid burns
#define DMG_SLOWBURN		(1 << 21)	// in an oven
#define DMG_SLOWFREEZE		(1 << 22)	// in a subzero freezer
#define DMG_MORTAR			(1 << 23)	// Hit by air raid (done to distinguish grenade from mortar)
#define DMG_GIB_CORPSE		( DMG_CRUSH | DMG_FALL | DMG_BLAST | DMG_SONIC | DMG_CLUB )
#define DMG_SHOWNHUD		(DMG_POISON | DMG_ACID | DMG_FREEZE | DMG_SLOWFREEZE | DMG_DROWN | DMG_BURN | DMG_SLOWBURN | DMG_NERVEGAS | DMG_RADIATION | DMG_SHOCK)
#define GIB_NORMAL			0// gib if entity was overkilled
#define GIB_NEVER			1// never gib, no matter how much death damage is done ( freezing, etc )
#define GIB_ALWAYS			2// always gib ( Houndeye Shock, Barnacle Bite )

#ifndef CBASE_DLLEXPORT
#ifdef _WIN32
#define CBASE_DLLEXPORT _declspec( dllexport )
#else
#define CBASE_DLLEXPORT __attribute__ ((visibility("default")))
#endif
#endif

#if defined EXPORT
#undef EXPORT
#endif

#define EXPORT CBASE_DLLEXPORT

class CBaseMonster;
class CSquadMonster;
class CBasePlayerWeapon;
class CWeaponBox;
class CGameRules;

typedef enum
{
	USE_OFF = 0,
	USE_ON = 1,
	USE_SET = 2,
	USE_TOGGLE = 3,
} USE_TYPE;

extern "C" CBASE_DLLEXPORT int GetEntityAPI( DLL_FUNCTIONS *pFunctionTable, int interfaceVersion );
int GetEntityAPI2( DLL_FUNCTIONS *pFunctionTable, int *interfaceVersion );

extern int DispatchSpawn( edict_t *pent );
extern void DispatchKeyValue( edict_t *pentKeyvalue, KeyValueData *pkvd );
extern void DispatchTouch( edict_t *pentTouched, edict_t *pentOther );
extern void DispatchUse( edict_t *pentUsed, edict_t *pentOther );
extern void DispatchThink( edict_t *pent );
extern void DispatchBlocked( edict_t *pentBlocked, edict_t *pentOther );
extern void DispatchSave( edict_t *pent, SAVERESTOREDATA *pSaveData );
extern int  DispatchRestore( edict_t *pent, SAVERESTOREDATA *pSaveData, int globalEntity );
extern void	DispatchObjectCollsionBox( edict_t *pent );
extern void SaveWriteFields( SAVERESTOREDATA *pSaveData, const char *pname, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount );
extern void SaveReadFields( SAVERESTOREDATA *pSaveData, const char *pname, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount );
extern void SaveGlobalState( SAVERESTOREDATA *pSaveData );
extern void RestoreGlobalState( SAVERESTOREDATA *pSaveData );
extern void ResetGlobalState( void );

extern void FireTargets( const char *targetName, CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

typedef void (CBaseEntity::*BASEPTR)(void);
typedef void (CBaseEntity::*ENTITYFUNCPTR)(CBaseEntity *pOther );
typedef void (CBaseEntity::*USEPTR)( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

#ifdef CSTRIKE_DLL
#include "UtlVector.h"

struct hash_item_t
{
	entvars_t *pev;
	hash_item_t *next;
	hash_item_t *lastHash;
	int pevIndex;
};

extern CUtlVector<hash_item_t> stringsHashTable;
int CaseInsensitiveHash( const char *string, int iBounds );
void EmptyEntityHashTable( void );
void OnFreeEntPrivateData( edict_t *pEnt );
void printEntities( void );
void loopPerformance( void );

#undef CREATE_NAMED_ENTITY
#undef REMOVE_ENTITY
edict_t *CREATE_NAMED_ENTITY( string_t iClass );
void REMOVE_ENTITY( edict_t *e );
#endif

class EHANDLE
{
	edict_t *m_pent;
	int m_serialnumber;

public:
	edict_t *Get( void );
	edict_t *Set( edict_t * );
	operator int( void );
	operator CBaseEntity*( void );
	CBaseEntity *operator=(CBaseEntity *);
	CBaseEntity *operator->( void );
};

class CBaseEntity
{
public:
	entvars_t *pev;
	CBaseEntity *m_pGoalEnt;
	CBaseEntity *m_pLink;
	static TYPEDESCRIPTION m_SaveData[];
	void (CBaseEntity::*m_pfnThink)( void );
	void (CBaseEntity::*m_pfnTouch)( CBaseEntity * );
	void (CBaseEntity::*m_pfnUse)( CBaseEntity *, CBaseEntity *, USE_TYPE, float );
	void (CBaseEntity::*m_pfnBlocked)( CBaseEntity * );
	int *current_ammo;
	float currentammo;
	int maxammo_buckshot;
	int ammo_buckshot;
	int maxammo_9mm;
	int ammo_9mm;
	int maxammo_556nato;
	int ammo_556nato;
	int maxammo_556natobox;
	int ammo_556natobox;
	int maxammo_762nato;
	int ammo_762nato;
	int maxammo_45acp;
	int ammo_45acp;
	int maxammo_50ae;
	int ammo_50ae;
	int maxammo_338mag;
	int ammo_338mag;
	int maxammo_57mm;
	int ammo_57mm;
	int maxammo_357sig;
	int ammo_357sig;
	float m_flStartThrow;
	float m_flReleaseThrow;
	int m_iSwing;
	bool has_disconnected;

	virtual void Spawn( void ) { }
	virtual void Precache( void ) { }
	virtual void Restart( void ) { }
	virtual void KeyValue( KeyValueData *pkvd ) { pkvd->fHandled = FALSE; }
	virtual int Save( CSave & );
	virtual int Restore( CRestore & );
	virtual int ObjectCaps( void ) { return FCAP_ACROSS_TRANSITION; }
	virtual void Activate( void ) { }
	virtual void SetObjectCollisionBox( void );
	virtual int Classify( void ) { return 0; }
	virtual void DeathNotice( entvars_t *pevChild ) { }
	virtual void TraceAttack( entvars_t *, float, Vector, TraceResult *, int );
	virtual int TakeDamage( entvars_t *, entvars_t *, float, int );
	virtual int TakeHealth( float, int );
	virtual void Killed( entvars_t *, int );
	virtual int BloodColor( void ) { return -1; }
	virtual void TraceBleed( float, Vector, TraceResult *, int );
	virtual BOOL IsTriggered( CBaseEntity *pActivator ) { return TRUE; }
	virtual CBaseMonster *MyMonsterPointer( void ) { return NULL; }
	virtual CSquadMonster *MySquadMonsterPointer( void ) { return NULL; }
	virtual int GetToggleState( void ) { return 0; }
	virtual void AddPoints( int score, BOOL bAllowNegativeScore ) { }
	virtual void AddPointsToTeam( int score, BOOL bAllowNegativeScore ) { }
	virtual BOOL AddPlayerItem( CBasePlayerItem *pItem ) { return FALSE; }
	virtual BOOL RemovePlayerItem( CBasePlayerItem *pItem ) { return FALSE; }
	virtual int GiveAmmo( int iAmount, char *szName, int iMax ) { return -1; }
	virtual float GetDelay( void ) { return 0.0f; }
	virtual int IsMoving( void ) { return pev->velocity != g_vecZero; }
	virtual void OverrideReset( void ) { }
	virtual int DamageDecal( int );
	virtual void SetToggleState( int state ) { }
	virtual void StartSneaking( void ) { }
	virtual void StopSneaking( void ) { }
	virtual BOOL OnControls( entvars_t *pev ) { return FALSE; }
	virtual BOOL IsSneaking( void ) { return FALSE; }
	virtual BOOL IsAlive( void ) { return pev->deadflag == DEAD_NO && pev->health > 0; }
	virtual BOOL IsBSPModel( void )
	{
		return pev->solid == SOLID_BSP || pev->movetype == MOVETYPE_PUSHSTEP;
	}
	virtual BOOL ReflectGauss( void ) { return IsBSPModel() && !pev->takedamage; }
	virtual BOOL HasTarget( string_t targetname )
	{
		return FStrEq( STRING( targetname ), STRING( pev->targetname ) );
	}
	virtual BOOL IsInWorld( void );
	virtual BOOL IsPlayer( void ) { return FALSE; }
	virtual BOOL IsNetClient( void ) { return FALSE; }
	virtual const char *TeamID( void ) { return ""; }
	virtual CBaseEntity *GetNextTarget( void );
	virtual void Think( void )
	{
		if ( m_pfnThink )
			(this->*m_pfnThink)();
	}
	virtual void Touch( CBaseEntity *pOther )
	{
		if ( m_pfnTouch )
			(this->*m_pfnTouch)( pOther );
	}
	virtual void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
	{
		if ( m_pfnUse )
			(this->*m_pfnUse)( pActivator, pCaller, useType, value );
	}
	virtual void Blocked( CBaseEntity *pOther )
	{
		if ( m_pfnBlocked )
			(this->*m_pfnBlocked)( pOther );
	}
	void *operator new( size_t stAllocateBlock, entvars_t *pev )
	{
		return ALLOC_PRIVATE( ENT( pev ), stAllocateBlock );
	}
	void UpdateOnRemove( void );
	void EXPORT SUB_Remove( void );
	void EXPORT SUB_DoNothing( void );
	void EXPORT SUB_StartFadeOut( void );
	void EXPORT SUB_FadeOut( void );
	void EXPORT SUB_CallUseToggle( void ) { this->Use( this, this, USE_TOGGLE, 0 ); }
	int ShouldToggle( USE_TYPE, BOOL );
	void FireBullets( ULONG, Vector, Vector, Vector, float, int, int, int, entvars_t * );
	Vector FireBullets3( Vector, Vector, float, float, int, int, int, float, entvars_t *, bool, int );
	virtual CBaseEntity *Respawn( void ) { return NULL; }
	void SUB_UseTargets( CBaseEntity *, USE_TYPE, float );
	int Intersects( CBaseEntity * );
	void MakeDormant( void );
	int IsDormant( void );
	BOOL IsLockedByMaster( void );
	static CBaseEntity *Instance( edict_t *pent )
	{
		if ( !pent )
			pent = ENT( 0 );
		CBaseEntity *pEnt = (CBaseEntity *)GET_PRIVATE( pent );
		return pEnt;
	}
	static CBaseEntity *Instance( entvars_t *pev ) { return Instance( ENT( pev ) ); }
	static CBaseEntity *Instance( int eoffset ) { return Instance( ENT( eoffset ) ); }
	CBaseMonster *GetMonsterPointer( entvars_t * );
	CBaseMonster *GetMonsterPointer( edict_t * );
	virtual void UpdateOwner( void ) { }
	static CBaseEntity *Create( char *, const Vector &, const Vector &, edict_t * = NULL );
	virtual BOOL FBecomeProne( void ) { return FALSE; }
	edict_t *edict( void ) { return ENT( pev ); }
	EOFFSET eoffset( void ) { return OFFSET( pev ); }
	int entindex( void ) { return ENTINDEX( edict() ); }
	virtual Vector Center( void ) { return ( pev->absmax + pev->absmin ) * 0.5; }
	virtual Vector EyePosition( void ) { return pev->origin + pev->view_ofs; }
	virtual Vector EarPosition( void ) { return pev->origin + pev->view_ofs; }
	virtual Vector BodyTarget( const Vector &posSrc ) { return Center(); }
	virtual int Illumination( void ) { return GETENTITYILLUM( ENT( pev ) ); }
	virtual BOOL FVisible( CBaseEntity * );
	virtual BOOL FVisible( const Vector & );
};

#define SetThink( a ) m_pfnThink = static_cast <void (CBaseEntity::*)(void)> (a)
#define SetTouch( a ) m_pfnTouch = static_cast <void (CBaseEntity::*)(CBaseEntity *)> (a)
#define SetUse( a ) m_pfnUse = static_cast <void (CBaseEntity::*)( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )> (a)
#define SetBlocked( a ) m_pfnBlocked = static_cast <void (CBaseEntity::*)(CBaseEntity *)> (a)

class CPointEntity : public CBaseEntity
{
public:
	void	Spawn( void );
	virtual int	ObjectCaps( void ) { return CBaseEntity :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
private:
};


typedef struct locksounds			// sounds that doors and buttons make when locked/unlocked
{
	string_t	sLockedSound;		// sound a door makes when it's locked
	string_t	sLockedSentence;	// sentence group played when door is locked
	string_t	sUnlockedSound;		// sound a door makes when it's unlocked
	string_t	sUnlockedSentence;	// sentence group played when door is unlocked

	int		iLockedSentence;		// which sentence in sentence group to play next
	int		iUnlockedSentence;		// which sentence in sentence group to play next

	float	flwaitSound;			// time delay between playing consecutive 'locked/unlocked' sounds
	float	flwaitSentence;			// time delay between playing consecutive sentences
	BYTE	bEOFLocked;				// true if hit end of list of locked sentences
	BYTE	bEOFUnlocked;			// true if hit end of list of unlocked sentences
} locksound_t;

void PlayLockSounds(entvars_t *pev, locksound_t *pls, int flocked, int fbutton);

//
// MultiSouce
//

#define MAX_MULTI_TARGETS	16 // maximum number of targets a single multi_manager entity may be assigned.
#define MS_MAX_TARGETS 32

class CMultiSource : public CPointEntity
{
public:
	void Spawn( );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	int	ObjectCaps( void ) { return (CPointEntity::ObjectCaps() | FCAP_MASTER); }
	BOOL IsTriggered( CBaseEntity *pActivator );
	void EXPORT Register( void );
	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );

	static	TYPEDESCRIPTION m_SaveData[];

	EHANDLE		m_rgEntities[MS_MAX_TARGETS];
	int			m_rgTriggered[MS_MAX_TARGETS];

	int			m_iTotal;
	string_t	m_globalstate;
};

class CBaseDelay : public CBaseEntity
{
public:
	float m_flDelay;
	int m_iszKillTarget;
	static TYPEDESCRIPTION m_SaveData[];

	virtual void KeyValue( KeyValueData_s * );
	virtual int Save( CSave & );
	virtual int Restore( CRestore & );
	void SUB_UseTargets( CBaseEntity *, USE_TYPE, float );
	void EXPORT DelayThink( void );
};

class CBaseAnimating : public CBaseDelay
{
public:
	static TYPEDESCRIPTION m_SaveData[];
	float m_flFrameRate;
	float m_flGroundSpeed;
	float m_flLastEventCheck;
	BOOL m_fSequenceFinished;
	BOOL m_fSequenceLoops;

	virtual int Save( CSave & );
	virtual int Restore( CRestore & );
	float StudioFrameAdvance( float = 0.0 );
	BOOL GetSequenceFlags( void );
	int LookupActivity( int );
	int LookupActivityHeaviest( int );
	int LookupSequence( const char * );
	void ResetSequenceInfo( void );
	void DispatchAnimEvents( float = 0.1 );
	virtual void HandleAnimEvent( MonsterEvent_t *pEvent ) { }
	float SetBoneController( int, float );
	void InitBoneControllers( void );
	float SetBlending( int, float );
	void GetBonePosition( int, Vector &, Vector & );
	void GetAutomovement( Vector &, Vector &, float );
	int FindTransition( int, int, int * );
	void GetAttachment( int, Vector &, Vector & );
	void SetBodygroup( int, int );
	int GetBodygroup( int );
	int ExtractBbox( int, float *, float * );
	void SetSequenceBox( void );
};

class CBaseToggle : public CBaseAnimating
{
public:
	TOGGLE_STATE m_toggle_state;
	float m_flActivateFinished;
	float m_flMoveDistance;
	float m_flWait;
	float m_flLip;
	float m_flTWidth;
	float m_flTLength;
	Vector m_vecPosition1;
	Vector m_vecPosition2;
	Vector m_vecAngle1;
	Vector m_vecAngle2;
	int m_cTriggersLeft;
	float m_flHeight;
	EHANDLE m_hActivator;
	void (CBaseToggle::*m_pfnCallWhenMoveDone)( void );
	Vector m_vecFinalDest;
	Vector m_vecFinalAngle;
	int m_bitsDamageInflict;
	static TYPEDESCRIPTION m_SaveData[];
	string_t m_sMaster;

	virtual void KeyValue( KeyValueData_s * );
	virtual int Save( CSave & );
	virtual int Restore( CRestore & );
	virtual int GetToggleState( void ) { return m_toggle_state; }
	virtual float GetDelay( void ) { return m_flWait; }
	void LinearMove( Vector, float );
	void EXPORT LinearMoveDone( void );
	void AngularMove( Vector, float );
	void EXPORT AngularMoveDone( void );
	BOOL IsLockedByMaster( void );
	static float AxisValue( int, const Vector & );
	static void AxisDir( entvars_t * );
	static float AxisDelta( int, const Vector &, const Vector & );
};

#define SF_ITEM_USE_ONLY 256
#define SetMoveDone( a ) m_pfnCallWhenMoveDone = static_cast <void (CBaseToggle::*)(void)> (a)

char *ButtonSound( int sound );				// get string of button sound number


//
// Generic Button
//
class CBaseButton : public CBaseToggle
{
public:
	void Spawn( void );
	virtual void Precache( void );
	void RotSpawn( void );
	virtual void KeyValue( KeyValueData* pkvd);

	void ButtonActivate( );
	void SparkSoundCache( void );

	void EXPORT ButtonShot( void );
	void EXPORT ButtonTouch( CBaseEntity *pOther );
	void EXPORT ButtonSpark ( void );
	void EXPORT TriggerAndWait( void );
	void EXPORT ButtonReturn( void );
	void EXPORT ButtonBackHome( void );
	void EXPORT ButtonUse ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	virtual int		TakeDamage( entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType );
	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );

	enum BUTTON_CODE { BUTTON_NOTHING, BUTTON_ACTIVATE, BUTTON_RETURN };
	BUTTON_CODE	ButtonResponseToTouch( void );

	static	TYPEDESCRIPTION m_SaveData[];
	// Buttons that don't take damage can be IMPULSE used
	virtual int	ObjectCaps( void ) { return (CBaseToggle:: ObjectCaps() & ~FCAP_ACROSS_TRANSITION) | (pev->takedamage?0:FCAP_IMPULSE_USE); }

	BOOL	m_fStayPushed;	// button stays pushed in until touched again?
	BOOL	m_fRotating;		// a rotating button?  default is a sliding button.

	string_t m_strChangeTarget;	// if this field is not null, this is an index into the engine string array.
							// when this button is touched, it's target entity's TARGET field will be set
							// to the button's ChangeTarget. This allows you to make a func_train switch paths, etc.

	locksound_t m_ls;			// door lock sounds

	BYTE	m_bLockedSound;		// ordinals from entity selection
	BYTE	m_bLockedSentence;
	BYTE	m_bUnlockedSound;
	BYTE	m_bUnlockedSentence;
	int		m_sounds;
};

class CWorld : public CBaseEntity
{
public:
	void Spawn( void );
	void Precache( void );
	void KeyValue( KeyValueData *pkvd );
};


template <class T> T * GetClassPtr( T *a )
{
	entvars_t *pev = (entvars_t *)a;

	// allocate entity if necessary
	if (pev == NULL)
		pev = VARS(CREATE_ENTITY());

	// get the private data
	a = (T *)GET_PRIVATE(ENT(pev));

	if (a == NULL)
	{
		// allocate private data
		a = new(pev) T;
		a->pev = pev;
	}
	return a;
}

#ifdef CSTRIKE_DLL
class CClientFog : public CBaseEntity
{
public:
	int m_iStartDist;
	int m_iEndDist;
	float m_fDensity;

	CClientFog( void );
	virtual void Spawn( void );
	virtual void KeyValue(KeyValueData *);
};
#endif

#include "basemonster.h"

#endif // CBASE_H
