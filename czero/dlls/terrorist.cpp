/***
*
*	Copyright (c) 1996-2001, Valve LLC. All rights reserved.
*
*	This product contains software technology licensed from Id
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
*	All Rights Reserved.
*
*   This source code contains proprietary and confidential information of
*   Valve LLC and its suppliers.  Access to this code is restricted to
*   persons who have executed a written SDK license with Valve.  Any access,
*   use or distribution of this code by or to any unlicensed person is illegal.
*
****/

#include "extdll.h"
#include "../../common/compiler.h"
#include "plane.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "animation.h"
#include "squadmonster.h"
#include "weapons.h"
#include "player.h"
#include "talkmonster.h"
#include "soundent.h"
#include "effects.h"
#include "customentity.h"
#include "nodes.h"
#include "triggers.h"
#include "explode.h"

#define TERRORIST_HANDGRENADE (1<<1)
#define TERRORIST_GRENADELAUNCHER (1<<2)

#define		TERRORIST_AE_RELOAD		( 2 )
#define		TERRORIST_AE_KICK			( 3 )
#define		TERRORIST_AE_BURST1		( 4 )
#define		TERRORIST_AE_BURST2		( 5 )
#define		TERRORIST_AE_BURST3		( 6 )
#define		TERRORIST_AE_GREN_TOSS		( 7 )
#define		TERRORIST_AE_GREN_LAUNCH	( 8 )
#define		TERRORIST_AE_GREN_DROP		( 9 )
#define		TERRORIST_AE_CAUGHT_ENEMY	( 10)
#define		TERRORIST_AE_DROP_GUN		( 11)
#define TERRORIST_AE_LASER_ON 13
#define TERRORIST_AE_LASER_OFF 14

// This small helper is inferred from Scout's function order. The
// scripted line reserves two more seconds than its playback time.
inline float TerroristSpeechDelay( float duration )
{
	return duration + 2;
}

int g_fTerroristQuestion;

extern DLL_GLOBAL int g_iSkillLevel;

enum
{
	EASY_HEAD = 0,
	MEDIUM_HEAD,
	HARD_HEAD,
};

enum
{
	SCHED_TERRORIST_SUPPRESS = LAST_COMMON_SCHEDULE + 1,
	SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE,
	SCHED_TERRORIST_COVER_AND_RELOAD,
	SCHED_TERRORIST_SWEEP,
	SCHED_TERRORIST_FOUND_ENEMY,
	SCHED_TERRORIST_REPEL,
	SCHED_TERRORIST_REPEL_ATTACK,
	SCHED_TERRORIST_REPEL_LAND,
	SCHED_TERRORIST_WAIT_FACE_ENEMY,
	SCHED_TERRORIST_TAKECOVER_FAILED,
	SCHED_TERRORIST_ELOF_FAIL,
	SCHED_TERRORIST_IN_SMOKE,
	SCHED_KAMAKAZI_BLOWUP,
	SCHED_TERRORIST_SNIPER_ATTACK,
	SCHED_TERRORIST_SNIPER_TAKESHOT,
	SCHED_TERRORIST_SPECIAL_COVER_NODE,
	SCHED_TERRORIST_DUCK_NODE_ATTACK,
	SCHED_TERRORIST_CLOSEIN,
	SCHED_TAKE_COVER_LIGHT_DAMAGE,
	SCHED_TAKE_COVER_HEAVY_DAMAGE,
	SCHED_TERRORIST_CORNER_NODE_ATTACK,
	SCHED_TERRORIST_FIRE_PAUSE,
	SCHED_TERRORIST_ALERT_SPEAK,
	SCHED_TERRORIST_INVESTIGATE,
	SCHED_TERRORIST_FLASHED,
	SCHED_TERRORIST_WAIT_CROUCHED,
	LAST_CUSTOM_SCHEDULE,
};

enum
{
	ACT_TERRORIST_CORNER_FIRE1 = ACT_LASTACTIVITY + 1,
	ACT_TERRORIST_CORNER_FIRE2,
	ACT_TERRORIST_KAMAKAZI_EXPLODE,
	ACT_TERRORIST_CHOKING,
	ACT_TERRORIST_LOOKAROUND,
	ACT_TERRORIST_FLASHED,
};

enum
{
	BEHAVIOR_PISTOL = 0,
	BEHAVIOR_SHOTGUN,
	BEHAVIOR_ASSAULTRIFLE,
	BEHAVIOR_MACHINEGUN,
	BEHAVIOR_SNIPERRIFLE,
	BEHAVIOR_LAW,
	BEHAVIOR_SMG,
	BEHAVIOR_GRENADER,
	BEHAVIOR_MELEE,
	BEHAVIOR_SUICIDAL,
	BEHAVIOR_MP5,
};

enum
{
	TASK_TERRORIST_FACE_TOSS_DIR = LAST_COMMON_TASK + 1,
	TASK_TERRORIST_SPEAK_SENTENCE,
	TASK_TERRORIST_CHECK_FIRE,
	TASK_MOVE_TO_SPECIAL_COVER_NODE,
	TASK_MOVE_TO_PREFERED_RANGE,
	TASK_WANDER,
};

enum
{
	TERRORIST_ARCTIC = 0,
	TERRORIST_DESERT,
	TERRORIST_URBAN,
	TERRORIST_JUNGLE,
	TERRORIST_RUSSIAN,
	TERRORIST_ASIAN,
};

class CTerrorist : public CSquadMonster
{
public:
	CTerrorist() :
		m_bStanding( TRUE ),
		suicideFlag( FALSE ),
		justShotFlag( FALSE ),
		m_blastRadius( 256 ),
		m_blastDamage( 200 ),
		m_terroristType( TERRORIST_ARCTIC ),
		m_terroristBehavior( -1 ),
		m_fPreferedRange( 64 ),
		m_flashbangOnly( FALSE ),
		m_heGrenadeOnly( FALSE ),
		taskFailCount( 0 ),
		lawDelayTime( 0 ),
		m_alertRadius( 256 ),
		m_canWander( FALSE ),
		stealthDeath( TRUE ),
		heardCombat( FALSE )
	{
		m_classtype = CLASS_TERRORIST;
		m_wanderTime = gpGlobals->time + RANDOM_FLOAT( 5, 10 );
	}
	virtual void Spawn();
	virtual void SpawnInit();
	virtual int GetWeaponEffectSchedule();
	virtual BOOL IsPlayerHidden();
	virtual void KeyValue(KeyValueData *);
	virtual int LookupActivity(int);
	virtual int LookupActivityHeaviest(int);
	virtual int ObjectCaps() { return CSquadMonster::ObjectCaps() | FCAP_IMPULSE_USE; }
	void EXPORT UseTarget(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	virtual void Precache();
	virtual void SetYawSpeed();
	virtual int Classify();
	virtual int ISoundMask();
	virtual void HandleAnimEvent(MonsterEvent_t *);
	virtual BOOL FCanCheckAttacks();
	virtual BOOL CheckMeleeAttack1(float, float);
	virtual BOOL CheckRangeAttack1(float, float);
	virtual BOOL CheckRangeAttack2(float, float);
	virtual void CheckAmmo();
	virtual void SetActivity(Activity);
	virtual void StartTask(Task_t *);
	virtual void RunTask(Task_t *);
	virtual void DeathSound();
	virtual void PainSound();
	virtual void IdleSound();
	virtual Vector GetGunPosition();
	void ShootAssaultRifle();
	void ShootSMG();
	void ShootShotgun();
	void ShootSniperRifle();
	void ShootMachineGun();
	void ShootMP5();
	void ShootPistol();
	void ShootLAW();
	virtual void PrescheduleThink();
	virtual void GibMonster();
	void SpeakSentence();
	void SetupWeapons();
	void HandleSpeaking(int);
	virtual int CanPlaySequence(BOOL, int);
	virtual void PlayScriptedSentence(const char *, float, float, float, BOOL, CBaseEntity *);
	void SetupLaserGlow();
	void LaserGlowOn();
	void LaserGlowOff();
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
	CBaseEntity *Kick();
	virtual Schedule_t *GetSchedule();
	virtual Schedule_t *GetScheduleOfType(int);
	int GetBehaviorTypeSchedule();
	int GetFlyingSchedule();
	int GetHearingSchedule();
	int GetForcedTargetSchedule();
	void SetupBehaviors(int);
	virtual void TraceAttack(entvars_t *, float, Vector, TraceResult *, int);
	virtual int TakeDamage(entvars_t *, entvars_t *, float, int);
	virtual int IRelationship(CBaseEntity *);
	BOOL FOkToSpeak();
	void JustSpoke(float nextSpeakTime = -1);
	CUSTOM_SCHEDULES;
	void InitScheduleTable();
	void ClearScheduleTableFlags();
	int GetScheduleFromTable();
	int GetBehaviorType();
	void ActivateTableEntry(int);
	bool ValidateActivation(int);
	int SetActivityPistolBase(Activity);
	int SetActivityMeleeBase(Activity);
	int SetActivitySniperBase(Activity);
	int SetActivityKamakaziBase(Activity);
	int SetActivityShotgunBase(Activity);
	int SetActivityGrenadeBase(Activity);
	int SetActivityAutomaticBase(Activity);
	int SetActivityLAWBase(Activity);
	void SetHead(int);

	static TYPEDESCRIPTION m_SaveData[];
	ScheduleEntry scheduleTable[LAST_CUSTOM_SCHEDULE];
	float m_flNextGrenadeCheck;
	float m_flNextPainTime;
	float m_flLastEnemySightTime;
	Vector m_vecTossVelocity;
	BOOL m_fThrowGrenade;
	BOOL m_bStanding;
	BOOL m_fFirstEncounter;
	int m_cClipSize;
	int m_voicePitch;
	int m_iBrassShell;
	int m_iShotgunShell;
	int m_iSentence;
	BOOL suicideFlag;
	BOOL justShotFlag;
	float m_blastRadius;
	float m_blastDamage;
	int m_terroristType;
	int m_terroristBehavior;
	float m_fPreferedRange;
	CSprite *m_pLaserGlow;
	float m_glowBrightness;
	CBeam *m_pBeam;
	float m_laserBrightness;
	BOOL m_flashbangOnly;
	BOOL m_heGrenadeOnly;
	float taskFailCount;
	float lawDelayTime;
	float m_alertRadius;
	float m_wanderTime;
	Vector m_wanderOrigin;
	BOOL m_canWander;
	unsigned short m_usFireGlock;
	unsigned short m_usFireM60;
	unsigned short m_usFireAK47;
	unsigned short m_usFireAWP;
	unsigned short m_usFireTMP;
	unsigned short m_usFireShotgun;
	unsigned short m_usFireMP5;
	BOOL stealthDeath;
	BOOL heardCombat;
	static const char *pTerroristSentences[12];
};

LINK_ENTITY_TO_CLASS( monster_terrorist, CTerrorist );
LINK_ENTITY_TO_CLASS( monster_t, CTerrorist );

TYPEDESCRIPTION CTerrorist::m_SaveData[] =
{
	DEFINE_FIELD( CTerrorist, m_flNextGrenadeCheck, FIELD_TIME ),
	DEFINE_FIELD( CTerrorist, m_flNextPainTime, FIELD_TIME ),
	DEFINE_FIELD( CTerrorist, m_flLastEnemySightTime, FIELD_TIME ),
	DEFINE_FIELD( CTerrorist, m_vecTossVelocity, FIELD_VECTOR ),
	DEFINE_FIELD( CTerrorist, m_fThrowGrenade, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTerrorist, m_bStanding, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTerrorist, m_fFirstEncounter, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTerrorist, m_cClipSize, FIELD_INTEGER ),
	DEFINE_FIELD( CTerrorist, m_voicePitch, FIELD_INTEGER ),
	DEFINE_FIELD( CTerrorist, m_iBrassShell, FIELD_INTEGER ),
	DEFINE_FIELD( CTerrorist, m_iShotgunShell, FIELD_INTEGER ),
	DEFINE_FIELD( CTerrorist, m_iSentence, FIELD_INTEGER ),
	DEFINE_FIELD( CTerrorist, suicideFlag, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTerrorist, justShotFlag, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTerrorist, m_blastRadius, FIELD_FLOAT ),
	DEFINE_FIELD( CTerrorist, m_blastDamage, FIELD_FLOAT ),
	DEFINE_FIELD( CTerrorist, m_terroristType, FIELD_INTEGER ),
	DEFINE_FIELD( CTerrorist, m_terroristBehavior, FIELD_INTEGER ),
	DEFINE_FIELD( CTerrorist, m_fPreferedRange, FIELD_FLOAT ),
	DEFINE_ARRAY( CTerrorist, scheduleTable, FIELD_VECTOR, 75 ),
	DEFINE_FIELD( CTerrorist, m_pLaserGlow, FIELD_CLASSPTR ),
	DEFINE_FIELD( CTerrorist, m_glowBrightness, FIELD_FLOAT ),
	DEFINE_FIELD( CTerrorist, m_pBeam, FIELD_CLASSPTR ),
	DEFINE_FIELD( CTerrorist, m_laserBrightness, FIELD_FLOAT ),
	DEFINE_FIELD( CTerrorist, m_flashbangOnly, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTerrorist, m_heGrenadeOnly, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTerrorist, taskFailCount, FIELD_INTEGER ),
	DEFINE_FIELD( CTerrorist, stealthDeath, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTerrorist, m_alertRadius, FIELD_FLOAT ),
	DEFINE_FIELD( CTerrorist, m_wanderTime, FIELD_TIME ),
	DEFINE_FIELD( CTerrorist, m_wanderOrigin, FIELD_VECTOR ),
	DEFINE_FIELD( CTerrorist, m_canWander, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTerrorist, heardCombat, FIELD_BOOLEAN ),
};

IMPLEMENT_SAVERESTORE( CTerrorist, CSquadMonster )

const char *CTerrorist::pTerroristSentences[] =
{
	"T_GREN",
	"T_ENEMY",
	"T_THROW",
	"T_TAUNT",
	"T_IDLE",
	"T_QUEST",
	"T_ANSWER",
	"T_CLEAR",
	"T_CHECK",
	"T_ALERT",
	"T_RELAX",
	"T_HUNT"
};

void CTerrorist::SpeakSentence( void )
{
	if ( m_iSentence != -1 && FOkToSpeak() )
	{
		SayNamedSentence( pTerroristSentences[m_iSentence], 0.8, ATTN_NORM, 0, m_voicePitch );
		JustSpoke();
	}
}

void CTerrorist::PlayScriptedSentence( const char *pszSentence, float duration, float volume, float attenuation, BOOL bConcurrent, CBaseEntity *pListener )
{
	if ( !IsAlive() || pev->deadflag == DEAD_DYING )
		return;

	JustSpoke( TerroristSpeechDelay( duration ) );
	PlaySentence( pszSentence, duration, volume, attenuation );
}

void CTerrorist::KeyValue( KeyValueData *pkvd )
{
	if ( !strcmp( pkvd->szKeyName, "behavior" ) )
	{
		SetBehaviorType( atoi( pkvd->szValue ) );
		pkvd->fHandled = TRUE;
	}
	else if ( !strcmp( pkvd->szKeyName, "blastradius" ) )
	{
		m_blastRadius = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( !strcmp( pkvd->szKeyName, "blastdamage" ) )
	{
		m_blastDamage = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "flashbangonly" ) )
	{
		m_flashbangOnly = atoi( pkvd->szValue ) != 0;
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "hegrenadeonly" ) )
	{
		m_heGrenadeOnly = atoi( pkvd->szValue ) != 0;
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "alertradius" ) )
	{
		m_alertRadius = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	if ( FStrEq( pkvd->szKeyName, "wander" ) )
	{
		m_canWander = atoi( pkvd->szValue ) ? TRUE : FALSE;
		pkvd->fHandled = TRUE;
	}
	else
		CSquadMonster::KeyValue( pkvd );
}

BOOL CTerrorist::IsPlayerHidden()
{
	if ( m_MonsterState == MONSTERSTATE_COMBAT || m_MonsterState == MONSTERSTATE_ALERT )
		return FALSE;

	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );

	if ( !pPlayer->m_stealthTrigger )
		return FALSE;

	if ( pPlayer->m_stealthTrigger->IsPlayerHidden() )
		return TRUE;

	pPlayer->m_stealthTrigger = NULL;
	return FALSE;
}

int CTerrorist::IRelationship( CBaseEntity *pTarget )
{
	if ( FClassnameIs( pTarget->pev, "player" ) )
	{
		CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex( 1 ) );
		if ( pPlayer->m_iIncognito )
			return R_NO;
	}

	return CSquadMonster::IRelationship( pTarget );
}

void CTerrorist::GibMonster ( void )
{
	if ( m_terroristBehavior == BEHAVIOR_SNIPERRIFLE )
		LaserGlowOff();

	Vector	vecGunPos;
	Vector	vecGunAngles;

	if ( GetBodygroup( 2 ) != 2 )
	{
		GetAttachment( 0, vecGunPos, vecGunAngles );

		CBaseEntity *pGun;
		if (FBitSet( pev->weapons, TERRORIST_GRENADELAUNCHER ))
		{
			pGun = DropItem( "ammo_ARgrenades", vecGunPos, vecGunAngles );
			if ( pGun )
			{
				pGun->pev->velocity = Vector (RANDOM_FLOAT(-100,100), RANDOM_FLOAT(-100,100), RANDOM_FLOAT(200,300));
				pGun->pev->avelocity = Vector ( 0, RANDOM_FLOAT( 200, 400 ), 0 );
			}
		}
	}

	CBaseMonster::GibMonster();
}

int CTerrorist::ISoundMask( void )
{
	return bits_SOUND_COMBAT | bits_SOUND_WORLD | bits_SOUND_PLAYER | bits_SOUND_DANGER;
}

BOOL CTerrorist::FOkToSpeak( void )
{
	if ( gpGlobals->time <= CTalkMonster::g_talkWaitTime )
		return FALSE;

	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex( 1 ) );
	if ( gpGlobals->time >= 2 && pPlayer && pPlayer->m_chatterTime > gpGlobals->time )
		return FALSE;

	if ( (pev->spawnflags & SF_MONSTER_GAG) && m_MonsterState != MONSTERSTATE_COMBAT )
		return FALSE;

	// The original single-player path assumes a player is available at slot 1.
	if ( !pPlayer->FVisible( this ) )
		return FALSE;

	return TRUE;
}

void CTerrorist::JustSpoke( float nextSpeakTime )
{
	if ( nextSpeakTime == -1 )
		CTalkMonster::g_talkWaitTime = gpGlobals->time + RANDOM_FLOAT( 8, 15 );
	else
		CTalkMonster::g_talkWaitTime = gpGlobals->time + nextSpeakTime;
	m_iSentence = -1;
}

void CTerrorist::PrescheduleThink ( void )
{
	if ( InSquad() && m_hEnemy != NULL )
	{
		if ( HasConditions ( bits_COND_SEE_ENEMY ) )
		{

			MySquadLeader()->m_flLastEnemySightTime = gpGlobals->time;
		}
		else
		{
			if ( gpGlobals->time - MySquadLeader()->m_flLastEnemySightTime > 5 )
			{

				MySquadLeader()->m_fEnemyEluded = TRUE;
			}
		}
	}
}

BOOL CTerrorist::FCanCheckAttacks( void )
{
	return !HasConditions( bits_COND_ENEMY_TOOFAR );
}

BOOL CTerrorist::CheckMeleeAttack1 ( float flDot, float flDist )
{
	CBaseMonster *pEnemy;

	if ( m_hEnemy != NULL )
	{
		pEnemy = m_hEnemy->MyMonsterPointer();

		if ( !pEnemy )
		{
			return FALSE;
		}
	}

	// This path needs a current enemy even though the pointer check above is conditional.
	flDist = (pev->origin - m_hEnemy->pev->origin).Length2D();
	if ( flDist <= 80 && flDot >= 0.7 )
		return TRUE;
	return FALSE;
}

BOOL CTerrorist::CheckRangeAttack1 ( float flDot, float flDist )
{
	if ( m_terroristBehavior == BEHAVIOR_MELEE )
		return FALSE;

	if ( !HasConditions( bits_COND_ENEMY_OCCLUDED ) && flDist <= 2048 && flDot >= 0.5 && NoFriendlyFire() )
	{
		TraceResult	tr;

		Vector vecSrc = GetGunPosition();

		UTIL_TraceLine( vecSrc, m_hEnemy->BodyTarget(vecSrc), ignore_monsters, ignore_glass, ENT(pev), &tr);

		if ( tr.flFraction == 1.0 )
		{
			return TRUE;
		}
	}

	return FALSE;
}

BOOL CTerrorist::CheckRangeAttack2 ( float flDot, float flDist )
{
	if (! FBitSet(pev->weapons, (TERRORIST_HANDGRENADE | TERRORIST_GRENADELAUNCHER)))
	{
		return FALSE;
	}

	if ( m_flGroundSpeed != 0 )
	{
		m_fThrowGrenade = FALSE;
		return m_fThrowGrenade;
	}

	if (gpGlobals->time < m_flNextGrenadeCheck )
	{
		return m_fThrowGrenade;
	}

	if ( !FBitSet ( m_hEnemy->pev->flags, FL_ONGROUND ) && m_hEnemy->pev->waterlevel == 0 && m_vecEnemyLKP.z > pev->absmax.z  )
	{

		m_fThrowGrenade = FALSE;
		return m_fThrowGrenade;
	}

	Vector vecTarget;

	if (FBitSet( pev->weapons, TERRORIST_HANDGRENADE))
	{

		if (RANDOM_LONG(0,1))
		{

			vecTarget = Vector( m_hEnemy->pev->origin.x, m_hEnemy->pev->origin.y, m_hEnemy->pev->absmin.z );
		}
		else
		{

			vecTarget = m_vecEnemyLKP;
		}

	}
	else
	{

		vecTarget = m_vecEnemyLKP + (m_hEnemy->BodyTarget( pev->origin ) - m_hEnemy->pev->origin);

		if (HasConditions( bits_COND_SEE_ENEMY))
			vecTarget = vecTarget + ((vecTarget - pev->origin).Length() / gSkillData.hgruntGrenadeSpeed) * m_hEnemy->pev->velocity;
	}

	if ( ( vecTarget - pev->origin ).Length2D() <= 128 )
	{

		m_flNextGrenadeCheck = gpGlobals->time + 1;
		m_fThrowGrenade = FALSE;
		return m_fThrowGrenade;
	}

	if (FBitSet( pev->weapons, TERRORIST_HANDGRENADE))
	{
		Vector vecToss = VecCheckToss( pev, GetGunPosition(), vecTarget, 0.5 );

		if ( vecToss != g_vecZero )
		{
			m_vecTossVelocity = vecToss;

			m_fThrowGrenade = TRUE;

			m_flNextGrenadeCheck = gpGlobals->time;
		}
		else
		{

			m_fThrowGrenade = FALSE;

			m_flNextGrenadeCheck = gpGlobals->time + 1;
		}
	}
	else
	{
		Vector vecToss = VecCheckThrow( pev, GetGunPosition(), vecTarget, gSkillData.hgruntGrenadeSpeed, 0.5 );

		if ( vecToss != g_vecZero )
		{
			m_vecTossVelocity = vecToss;

			m_fThrowGrenade = TRUE;

			m_flNextGrenadeCheck = gpGlobals->time + 0.3;
		}
		else
		{

			m_fThrowGrenade = FALSE;

			m_flNextGrenadeCheck = gpGlobals->time + 1;
		}
	}

	return m_fThrowGrenade;
}

int CTerrorist::CanPlaySequence( BOOL fDisregardMonsterState, int interruptLevel )
{
	if ( m_terroristBehavior == BEHAVIOR_SNIPERRIFLE )
		LaserGlowOff();

	return CSquadMonster::CanPlaySequence( fDisregardMonsterState, interruptLevel );
}

void CTerrorist::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType)
{

	CSquadMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}

int CTerrorist::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	Forget( bits_MEMORY_INCOVER );

	if ( FStrEq( STRING( pevAttacker->classname ), "player" ) && !m_hEnemy )
	{
		CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex( 1 ) );
		if ( FStrEq( STRING( pPlayer->GetActiveWeaponClassname() ), "weapon_knife" ) )
		{
			stealthDeath = TRUE;
			flDamage = 105;
		}
	}

	if ( !m_hEnemy )
		m_hEnemy = CBaseEntity::Instance( pevAttacker );

	return CSquadMonster::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

void CTerrorist::SetYawSpeed( void )
{
	int ys;
	switch ( (int)m_Activity )
	{
	case ACT_IDLE:
		ys = 150;
		break;
	case ACT_RUN:
		ys = 150;
		break;
	case ACT_WALK:
		ys = 180;
		break;
	case ACT_RANGE_ATTACK1:
	case ACT_RANGE_ATTACK2:
	case ACT_MELEE_ATTACK1:
	case ACT_MELEE_ATTACK2:
		ys = 120;
		break;
	case ACT_TURN_LEFT:
	case ACT_TURN_RIGHT:
		ys = 180;
		break;
	case ACT_GLIDE:
	case ACT_FLY:
		ys = 30;
		break;
	default:
		ys = 90;
		break;
	}
	pev->yaw_speed = ys;
}

void CTerrorist :: IdleSound( void )
{
	if ( RANDOM_LONG( 0, 99 ) > 50 )
		return;

	if (FOkToSpeak() && (g_fTerroristQuestion || RANDOM_LONG(0,1)))
	{
		if (!g_fTerroristQuestion)
		{
			// ask question or make statement
			switch (RANDOM_LONG(0,2))
			{
			case 0: // check in
				SayNamedSentence( "T_CHECK", 0.8, ATTN_NORM, 0, m_voicePitch );
				g_fTerroristQuestion = 1;
				break;
			case 1: // question
				SayNamedSentence( "T_QUEST", 0.8, ATTN_NORM, 0, m_voicePitch );
				g_fTerroristQuestion = 2;
				break;
			case 2: // statement
				SayNamedSentence( "T_IDLE", 0.8, ATTN_NORM, 0, m_voicePitch );
				break;
			}
		}
		else
		{
			switch (g_fTerroristQuestion)
			{
			case 1: // check in
				SayNamedSentence( "T_CLEAR", 0.8, ATTN_NORM, 0, m_voicePitch );
				break;
			case 2: // question
				SayNamedSentence( "T_ANSWER", 0.8, ATTN_NORM, 0, m_voicePitch );
				break;
			}
			g_fTerroristQuestion = 0;
		}
		JustSpoke();
	}
}

void CTerrorist::CheckAmmo( void )
{
	if ( m_cAmmoLoaded <= 0 )
		SetConditions( bits_COND_NO_AMMO_LOADED );
}

int CTerrorist::Classify( void )
{
	return m_classtype;
}

CBaseEntity *CTerrorist::Kick( void )
{
	TraceResult tr;
	Vector vecStart, vecEnd;

	UTIL_MakeVectors( pev->angles );
	vecStart = pev->origin;
	vecStart.z += pev->size.z * 0.75f;
	if ( !m_hEnemy )
	{
		vecEnd = vecStart + gpGlobals->v_forward * 128;
	}
	else
	{
		Vector eorg = m_hEnemy->pev->origin;
		eorg.z -= pev->size.z * 0.25f;
		vecEnd = eorg - vecStart;
		vecEnd = vecStart + vecEnd.Normalize() * 128;
	}

	UTIL_TraceHull( vecStart, vecEnd, dont_ignore_monsters, head_hull, ENT(pev), &tr );

	if ( tr.pHit )
	{
		CBaseEntity *pEntity = CBaseEntity::Instance( tr.pHit );
		return pEntity;
	}

	return NULL;
}

Vector CTerrorist::GetGunPosition( void )
{
	if ( m_bStanding )
		return pev->origin + Vector( 0, 0, 60 );
	else
		return pev->origin + Vector( 0, 0, 36 );
}

void CTerrorist::ShootSMG( void )
{
	if ( !m_hEnemy )
		return;

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir = ShootAtEnemy( vecShootOrigin );

	UTIL_MakeVectors( pev->angles );

	int dmg = 4;
	if ( m_hEnemy->IsPlayer() )
	{
		if ( g_iSkillLevel == SKILL_EASY )
			dmg = 1;
		else if ( g_iSkillLevel == SKILL_HARD )
			dmg = 4;
		else if ( g_iSkillLevel == 0 )
			dmg = 35;
		else
			dmg = 2;
	}

	if ( m_weaponAccuracy.Length() > 0 )
		FireBullets( 1, vecShootOrigin, vecShootDir, m_weaponAccuracy, 2048, BULLET_MONSTER_MP5, 4, dmg );
	else
		FireBullets( 1, vecShootOrigin, vecShootDir, VECTOR_CONE_10DEGREES, 2048, BULLET_MONSTER_MP5, 4, dmg );

	pev->effects |= EF_MUZZLEFLASH;
	m_cAmmoLoaded--;

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );

	{
		Vector vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40, 90 ) +
			gpGlobals->v_up * RANDOM_FLOAT( 75, 200 ) + gpGlobals->v_forward * RANDOM_FLOAT( -40, 40 );
		EjectBrass( vecShootOrigin + vecShootDir * 10, vecShellVelocity, pev->angles.y, m_iBrassShell, TE_BOUNCE_SHELL );
		if ( RANDOM_LONG( 0, 1 ) )
			EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/tmp-1.wav", 0.75, ATTN_NORM );
		else
			EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/tmp-2.wav", 0.75, ATTN_NORM );
	}
}

void CTerrorist::ShootAssaultRifle( void )
{
	if ( !m_hEnemy )
		return;

	int dmg = 12;
	if ( m_hEnemy->IsPlayer() )
	{
		if ( g_iSkillLevel == SKILL_EASY )
			dmg = 5;
		else if ( g_iSkillLevel == SKILL_HARD )
			dmg = 12;
		else if ( g_iSkillLevel == 0 )
			dmg = 50;
		else
			dmg = 8;
	}

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir = ShootAtEnemy( vecShootOrigin );

	UTIL_MakeVectors( pev->angles );

	if ( m_weaponAccuracy.Length() > 0 )
		FireBullets( 1, vecShootOrigin, vecShootDir, m_weaponAccuracy, 2048, BULLET_MONSTER_MP5, 4, dmg );
	else
		FireBullets( 1, vecShootOrigin, vecShootDir, VECTOR_CONE_10DEGREES, 2048, BULLET_MONSTER_MP5, 4, dmg );

	pev->effects |= EF_MUZZLEFLASH;
	m_cAmmoLoaded--;

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );

	{
		Vector vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40, 90 ) +
			gpGlobals->v_up * RANDOM_FLOAT( 75, 200 ) + gpGlobals->v_forward * RANDOM_FLOAT( -40, 40 );
		EjectBrass( vecShootOrigin + vecShootDir * 8, vecShellVelocity, pev->angles.y, m_iBrassShell, TE_BOUNCE_SHELL );
		if ( RANDOM_LONG( 0, 1 ) )
			EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/ak47-1.wav", 0.75, ATTN_NORM );
		else
			EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/ak47-2.wav", 0.75, ATTN_NORM );
	}
}

void CTerrorist::ShootMP5( void )
{
	if ( !m_hEnemy )
		return;

	int dmg = 10;
	if ( m_hEnemy->IsPlayer() )
	{
		if ( g_iSkillLevel == SKILL_EASY )
			dmg = 3;
		else if ( g_iSkillLevel == SKILL_HARD )
			dmg = 10;
		else if ( g_iSkillLevel == 0 )
			dmg = 50;
		else
			dmg = 6;
	}

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir = ShootAtEnemy( vecShootOrigin );

	UTIL_MakeVectors( pev->angles );

	if ( m_weaponAccuracy.Length() > 0 )
		FireBullets( 1, vecShootOrigin, vecShootDir, m_weaponAccuracy, 2048, BULLET_MONSTER_MP5, 6, dmg );
	else
		FireBullets( 1, vecShootOrigin, vecShootDir, VECTOR_CONE_10DEGREES, 2048, BULLET_MONSTER_MP5, 6, dmg );

	pev->effects |= EF_MUZZLEFLASH;
	m_cAmmoLoaded--;

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );

	{
		Vector vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40, 90 ) +
			gpGlobals->v_up * RANDOM_FLOAT( 75, 200 ) + gpGlobals->v_forward * RANDOM_FLOAT( -40, 40 );
		EjectBrass( vecShootOrigin + vecShootDir * 8, vecShellVelocity, pev->angles.y, m_iBrassShell, TE_BOUNCE_SHELL );
		if ( RANDOM_LONG( 0, 1 ) )
			EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/mp5-1.wav", 0.75, ATTN_NORM );
		else
			EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/mp5-2.wav", 0.75, ATTN_NORM );
	}
}

void CTerrorist::ShootMachineGun( void )
{
	if ( !m_hEnemy )
		return;

	int dmg = 15;
	if ( m_hEnemy->IsPlayer() )
	{
		if ( g_iSkillLevel == SKILL_EASY )
			dmg = 8;
		else if ( g_iSkillLevel == SKILL_HARD )
			dmg = 15;
		else if ( g_iSkillLevel == 0 )
			dmg = 50;
		else
			dmg = 11;
	}

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir = ShootAtEnemy( vecShootOrigin );

	UTIL_MakeVectors( pev->angles );

	if ( m_weaponAccuracy.Length() > 0 )
		FireBullets( 1, vecShootOrigin, vecShootDir, m_weaponAccuracy, 2048, BULLET_MONSTER_MP5, 8, dmg );
	else
		FireBullets( 1, vecShootOrigin, vecShootDir, VECTOR_CONE_10DEGREES, 2048, BULLET_MONSTER_MP5, 8, dmg );

	pev->effects |= EF_MUZZLEFLASH;

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );

	{
		Vector vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40, 90 ) +
			gpGlobals->v_up * RANDOM_FLOAT( 75, 200 ) + gpGlobals->v_forward * RANDOM_FLOAT( -40, 40 );
		EjectBrass( vecShootOrigin + vecShootDir * 8, vecShellVelocity, pev->angles.y, m_iBrassShell, TE_BOUNCE_SHELL );
		if ( RANDOM_LONG( 0, 1 ) )
			EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/m60-1.wav", 0.75, ATTN_NORM );
		else
			EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/m60-2.wav", 0.75, ATTN_NORM );
	}
}

void CTerrorist::ShootLAW( void )
{
	if ( !m_hEnemy )
		return;

	lawDelayTime = gpGlobals->time + 5;

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir = ShootAtEnemy( vecShootOrigin );
	Vector shootAngles = UTIL_VecToAngles( vecShootDir );
	shootAngles.x = -shootAngles.x;
	UTIL_MakeVectors( shootAngles );

	float x = RANDOM_FLOAT( -0.5, 0.5 ) + RANDOM_FLOAT( -0.5, 0.5 );
	float y = RANDOM_FLOAT( -0.5, 0.5 ) + RANDOM_FLOAT( -0.5, 0.5 );
	Vector vecRight = gpGlobals->v_right;
	Vector vecUp = gpGlobals->v_up;
	Vector vecDir = vecShootDir + x * m_weaponAccuracy.x * vecRight + y * m_weaponAccuracy.y * vecUp;
	vecDir = UTIL_VecToAngles( vecDir );
	vecDir.x = -vecDir.x;

	CLawsRocket *pRocket = CLawsRocket::CreateLawsRocket( vecShootOrigin, vecDir, this, NULL );
	unsigned short m_usFireLaws = PRECACHE_EVENT( 1, "events/laws.sc" );
	PLAYBACK_EVENT( 0, edict(), m_usFireLaws );

	shootAngles.x = -shootAngles.x;
	SetBlending( 0, shootAngles.x );
	m_cAmmoLoaded--;
}

void CTerrorist::ShootPistol( void )
{
	if ( !m_hEnemy )
		return;

	int dmg = 5;
	if ( m_hEnemy->IsPlayer() )
	{
		if ( g_iSkillLevel == SKILL_EASY )
			dmg = 1;
		else if ( g_iSkillLevel == SKILL_HARD )
			dmg = 5;
		else if ( g_iSkillLevel == 0 )
			dmg = 35;
		else
			dmg = 2;
	}

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir = ShootAtEnemy( vecShootOrigin );

	UTIL_MakeVectors( pev->angles );

	if ( RANDOM_LONG( 0, 99 ) < 15 && m_cAmmoLoaded >= 3 )
	{
		if ( m_weaponAccuracy.Length() > 0 )
			FireBullets( 3, vecShootOrigin, vecShootDir, m_weaponAccuracy, 1024, BULLET_MONSTER_MP5, 0, dmg );
		else
			FireBullets( 3, vecShootOrigin, vecShootDir, VECTOR_CONE_10DEGREES, 1024, BULLET_MONSTER_MP5, 0, dmg );
		m_cAmmoLoaded -= 3;
		EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/glock18-1.wav", 0.75, ATTN_NORM );
	}
	else
	{
		if ( m_weaponAccuracy.Length() > 0 )
			FireBullets( 1, vecShootOrigin, vecShootDir, m_weaponAccuracy, 1024, BULLET_MONSTER_MP5, 0, dmg );
		else
			FireBullets( 1, vecShootOrigin, vecShootDir, VECTOR_CONE_10DEGREES, 1024, BULLET_MONSTER_MP5, 0, dmg );
		m_cAmmoLoaded--;
		EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/glock18-2.wav", 0.75, ATTN_NORM );
	}

	pev->effects |= EF_MUZZLEFLASH;
	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );

	{
		Vector vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40, 90 ) +
			gpGlobals->v_up * RANDOM_FLOAT( 75, 200 ) + gpGlobals->v_forward * RANDOM_FLOAT( -40, 40 );
		EjectBrass( vecShootOrigin + vecShootDir * 13, vecShellVelocity, pev->angles.y, m_iBrassShell, TE_BOUNCE_SHELL );
	}
}

void CTerrorist::ShootShotgun( void )
{
	if ( !m_hEnemy )
		return;

	int dmg = 10;
	if ( m_hEnemy->IsPlayer() )
	{
		if ( g_iSkillLevel == SKILL_EASY )
			dmg = 3;
		else if ( g_iSkillLevel == SKILL_HARD )
			dmg = 10;
		else if ( g_iSkillLevel == 0 )
			dmg = 20;
		else
			dmg = 5;
	}

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir = ShootAtEnemy( vecShootOrigin );

	UTIL_MakeVectors( pev->angles );

	if ( m_weaponAccuracy.Length() > 0 )
		FireBullets( 5, vecShootOrigin, vecShootDir, m_weaponAccuracy, 2048, BULLET_PLAYER_BUCKSHOT, 0, dmg );
	else
		FireBullets( 5, vecShootOrigin, vecShootDir, VECTOR_CONE_15DEGREES, 2048, BULLET_PLAYER_BUCKSHOT, 0, dmg );

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );
	pev->effects |= EF_MUZZLEFLASH;
	m_cAmmoLoaded--;

	{
		Vector vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40, 90 ) +
			gpGlobals->v_up * RANDOM_FLOAT( 75, 200 ) + gpGlobals->v_forward * RANDOM_FLOAT( -40, 40 );
		EjectBrass( vecShootOrigin + vecShootDir * 8, vecShellVelocity, pev->angles.y, m_iShotgunShell, TE_BOUNCE_SHOTSHELL );
		EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/sbarrel1.wav", 0.75, ATTN_NORM );
	}
}

void CTerrorist::ShootSniperRifle( void )
{
	if ( !m_hEnemy )
		return;

	int dmg = 45;
	if ( m_hEnemy->IsPlayer() )
	{
		if ( g_iSkillLevel == SKILL_EASY )
			dmg = 18;
		else if ( g_iSkillLevel == SKILL_HARD )
			dmg = 45;
		else if ( g_iSkillLevel == 0 )
			dmg = 115;
		else
			dmg = 25;
	}

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir = ShootAtEnemy( vecShootOrigin );

	UTIL_MakeVectors( pev->angles );

	if ( m_weaponAccuracy.Length() > 0 )
		FireBullets( 1, vecShootOrigin, vecShootDir, m_weaponAccuracy, 4096, BULLET_MONSTER_MP5, 0, dmg );
	else
		FireBullets( 1, vecShootOrigin, vecShootDir, VECTOR_CONE_5DEGREES, 4096, BULLET_MONSTER_MP5, 0, dmg );

	pev->effects |= EF_MUZZLEFLASH;

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );

	{
		Vector vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40, 90 ) +
			gpGlobals->v_up * RANDOM_FLOAT( 75, 200 ) + gpGlobals->v_forward * RANDOM_FLOAT( -40, 40 );
		EjectBrass( vecShootOrigin + vecShootDir * 8, vecShellVelocity, pev->angles.y, m_iBrassShell, TE_BOUNCE_SHELL );
		EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/awp1.wav", 1.0, ATTN_NONE );
	}
}

void CTerrorist::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	Vector vecShootDir;
	Vector vecShootOrigin;

	switch ( pEvent->event )
	{
	case TERRORIST_AE_LASER_ON:
		break;

	case TERRORIST_AE_LASER_OFF:
		LaserGlowOff();
		break;

	case TERRORIST_AE_DROP_GUN:
		{
			Vector vecGunPos;
			Vector vecGunAngles;

			GetAttachment( 0, vecGunPos, vecGunAngles );
			SetBodygroup( 2, 9 );
			if ( m_dropItem )
			{
				if ( RANDOM_FLOAT( 0, 1 ) < m_dropChance )
					DropItem( (char *)STRING( m_dropItem ), vecGunPos, vecGunAngles );
			}
		}
		break;

	case TERRORIST_AE_RELOAD:
		switch ( m_terroristBehavior )
		{
		case BEHAVIOR_MP5:
		case BEHAVIOR_ASSAULTRIFLE:
		case BEHAVIOR_SNIPERRIFLE:
			EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/reload_mp5.wav", 0.75, ATTN_NORM );
			break;
		case BEHAVIOR_SHOTGUN:
			EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/reload_shotgun.wav", 0.75, ATTN_NORM );
			break;
		case BEHAVIOR_PISTOL:
		case BEHAVIOR_SMG:
			EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/pistol_reload.wav", 0.75, ATTN_NORM );
			break;
		}
		m_cAmmoLoaded = m_cClipSize;
		ClearConditions( bits_COND_NO_AMMO_LOADED );
		break;

	case TERRORIST_AE_GREN_TOSS:
		UTIL_MakeVectors( pev->angles );
		if ( m_flashbangOnly )
			CGrenade::ShootTimed( pev, GetGunPosition(), m_vecTossVelocity, 3.5, 0, m_classtype );
		else if ( m_heGrenadeOnly )
			CGrenade::ShootTimed( pev, GetGunPosition(), m_vecTossVelocity, 3.5, 85, 0 );
		else if ( RANDOM_LONG( 0, 99 ) > 40 )
			CGrenade::ShootTimed( pev, GetGunPosition(), m_vecTossVelocity, 3.5, 85, 0 );
		else
			CGrenade::ShootTimed( pev, GetGunPosition(), m_vecTossVelocity, 3.5, 0, m_classtype );

		m_fThrowGrenade = FALSE;
		m_flNextGrenadeCheck = gpGlobals->time + 6;
		break;

	case TERRORIST_AE_GREN_LAUNCH:
		EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/glauncher.wav", 0.8, ATTN_NORM );
		CGrenade::ShootContact( pev, GetGunPosition(), m_vecTossVelocity );
		m_fThrowGrenade = FALSE;
		if ( g_iSkillLevel == SKILL_HARD )
			m_flNextGrenadeCheck = gpGlobals->time + RANDOM_FLOAT( 2, 5 );
		else
			m_flNextGrenadeCheck = gpGlobals->time + 6;
		break;

	case TERRORIST_AE_GREN_DROP:
		UTIL_MakeVectors( pev->angles );
		CGrenade::ShootTimed( pev, pev->origin + gpGlobals->v_forward * 17 - gpGlobals->v_right * 27 + gpGlobals->v_up * 6,
			g_vecZero, 3, 35, 0 );
		break;

	case TERRORIST_AE_BURST1:
	case TERRORIST_AE_BURST2:
	case TERRORIST_AE_BURST3:
		justShotFlag = TRUE;
		switch ( m_terroristBehavior )
		{
		case BEHAVIOR_ASSAULTRIFLE:
			ShootAssaultRifle();
			break;
		case BEHAVIOR_SHOTGUN:
			ShootShotgun();
			break;
		case BEHAVIOR_SNIPERRIFLE:
			ShootSniperRifle();
			break;
		case BEHAVIOR_MACHINEGUN:
			ShootMachineGun();
			break;
		case BEHAVIOR_MP5:
			ShootMP5();
			break;
		case BEHAVIOR_PISTOL:
		case BEHAVIOR_GRENADER:
			ShootPistol();
			break;
		case BEHAVIOR_SMG:
			ShootSMG();
			break;
		case BEHAVIOR_LAW:
			ShootLAW();
			break;
		default:
			ShootAssaultRifle();
			break;
		}
		CSoundEnt::InsertSound( bits_SOUND_COMBAT, pev->origin, 384, 0.3 );
		break;

	case TERRORIST_AE_KICK:
		{
			CBaseEntity *pHurt = Kick();
			if ( pHurt )
			{
				int dmg;
				if ( g_iSkillLevel == SKILL_EASY )
					dmg = 15;
				else if ( g_iSkillLevel == SKILL_HARD )
					dmg = 35;
				else
					dmg = 25;

				// The extra easy-skill test is inferred. Scout folds it away
				// and keeps both the full and half damage amounts in registers.
				if ( (m_terroristBehavior != BEHAVIOR_MELEE && g_iSkillLevel == SKILL_EASY) ||
					 m_terroristBehavior != BEHAVIOR_MELEE )
				{
					EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/knife_slash1.wav", 0.75, ATTN_NORM );
					dmg /= 2;
				}

				UTIL_MakeVectors( pev->angles );
				pHurt->pev->punchangle.x = 5;
				pHurt->pev->velocity = pHurt->pev->velocity + gpGlobals->v_forward * 100 + gpGlobals->v_up * 50;
				pHurt->TakeDamage( pev, pev, dmg, DMG_CLUB );
			}
		}
		break;

	case TERRORIST_AE_CAUGHT_ENEMY:
		if ( FOkToSpeak() )
		{
			SayNamedSentence( "T_ENEMY", 0.8, ATTN_NORM, 0, m_voicePitch );
			JustSpoke();
		}
		// The original also passes this event to the base monster.
	default:
		CSquadMonster::HandleAnimEvent( pEvent );
		break;
	}
}

void CTerrorist::SpawnInit( void )
{
	if ( !pev->model )
		SET_MODEL( edict(), "models/hgrunt.mdl" );
	else
		SET_MODEL( edict(), STRING( pev->model ) );
}

void CTerrorist::Spawn( void )
{
	Precache();
	SpawnInit();

	m_terroristBehavior = GetBehaviorType();
	UTIL_SetSize( pev, Vector( -16, -16, 0 ), Vector( 16, 16, 72 ) );
	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_STEP;
	m_bloodColor = BLOOD_COLOR_RED;
	pev->effects = 0;
	pev->health = gSkillData.hgruntHealth * m_healthMultiplier;
	m_flFieldOfView = VIEW_FIELD_WIDE;
	m_MonsterState = MONSTERSTATE_NONE;

	m_flNextGrenadeCheck = gpGlobals->time + 1;
	m_flNextPainTime = gpGlobals->time;
	m_iSentence = -1;
	m_afCapability = bits_CAP_SQUAD | bits_CAP_TURN_HEAD | bits_CAP_DOORS_GROUP;
	m_fEnemyEluded = FALSE;
	m_fFirstEncounter = TRUE;
	m_HackedGunPos = Vector( 0, 0, 55 );

	SetupWeapons();
	InitScheduleTable();
	SetupBehaviors( m_terroristBehavior );

	CTalkMonster::g_talkWaitTime = 0;
	MonsterInit();

	if ( m_terroristBehavior == BEHAVIOR_SNIPERRIFLE || m_terroristBehavior == BEHAVIOR_LAW )
	{
		if ( !m_customRange )
			m_flDistTooFar = 2048;
		m_flDistLook = 4096;
		m_flFieldOfView = VIEW_FIELD_WIDE;
		SetupLaserGlow();
	}

	if ( m_invulnerable )
		pev->takedamage = DAMAGE_NO;
	if ( m_head > 0 )
		SetBodygroup( 1, m_head );

	SetUse( &CTerrorist::UseTarget );
}

void CTerrorist::SetupWeapons( void )
{
	m_cClipSize = 36;
	m_cAmmoLoaded = m_cClipSize;

	if ( m_terroristBehavior != -1 )
	{
		switch ( m_terroristBehavior )
		{
		case BEHAVIOR_PISTOL:
			m_cClipSize = 16;
			SetBodygroup( 2, 5 );
			break;
		case BEHAVIOR_SHOTGUN:
			pev->weapons = 8;
			m_cClipSize = 8;
			SetBodygroup( 2, 1 );
			break;
		case BEHAVIOR_ASSAULTRIFLE:
			pev->weapons = 1;
			m_cClipSize = 30;
			SetBodygroup( 2, 4 );
			break;
		case BEHAVIOR_MACHINEGUN:
			SetBodygroup( 2, 7 );
			break;
		case BEHAVIOR_SNIPERRIFLE:
			pev->weapons = 16;
			SetBodygroup( 2, 3 );
			break;
		case BEHAVIOR_LAW:
			m_cClipSize = 1;
			SetBodygroup( 2, 2 );
			break;
		case BEHAVIOR_SMG:
			m_cClipSize = 45;
			pev->weapons = 1;
			SetBodygroup( 2, 8 );
			break;
		case BEHAVIOR_GRENADER:
			m_cClipSize = 16;
			pev->weapons = 2;
			SetBodygroup( 2, 5 );
			break;
		case BEHAVIOR_SUICIDAL:
			SetBodygroup( 2, 9 );
			SetBodygroup( 3, 1 );
			break;
		case BEHAVIOR_MELEE:
			SetBodygroup( 2, 6 );
			break;

		case BEHAVIOR_MP5:
			SetBodygroup( 2, 0 );
			break;
		default:
			SetBodygroup( 2, 0 );
			break;
		}
		m_cAmmoLoaded = m_cClipSize;
	}
	else if ( !pev->weapons )
	{
		pev->weapons = 1 | 2;
		SetBodygroup( 2, 1 );
	}
	else
	{
		if ( pev->weapons & 1 )
			SetBodygroup( 2, 0 );
		if ( pev->weapons & 8 )
		{
			SetBodygroup( 2, 1 );
			m_cClipSize = 8;
		}
		if ( pev->weapons & 32 )
			SetBodygroup( 2, 2 );
		if ( pev->weapons & 16 )
			SetBodygroup( 2, 3 );
		if ( pev->weapons & 64 )
		{
			SetBodygroup( 2, 9 );
			m_cClipSize = 0;
		}
		m_cAmmoLoaded = m_cClipSize;
	}
}

void CTerrorist::SetupLaserGlow( void )
{
	if ( !m_pBeam )
	{
		m_pBeam = CBeam::BeamCreate( "sprites/laserbeam.spr", 3 );
		m_pBeam->SetFlags( 0x80 );
		m_pBeam->pev->spawnflags |= SF_BEAM_TEMPORARY;
		m_pBeam->SetColor( 255, 0, 0 );
		m_pBeam->SetBrightness( 0 );
		m_pBeam->SetTransparency( kRenderGlow, 255, 0, 0, 0, kRenderFxNoDissipation );
		m_laserBrightness = 0;
	}

	if ( !m_pLaserGlow )
	{
		m_pLaserGlow = CSprite::SpriteCreate( "sprites/flare3.spr", pev->origin, FALSE );
		m_pLaserGlow->SetTransparency( kRenderGlow, 255, 0, 0, 0, kRenderFxNoDissipation );
		m_pLaserGlow->SetAttachment( edict(), 2 );
		m_pLaserGlow->SetBrightness( 0 );
		m_glowBrightness = 0;
	}
}

void CTerrorist::LaserGlowOn( void )
{
	if ( !m_pBeam || !m_pLaserGlow )
		SetupLaserGlow();

	if ( m_pBeam )
	{
		if ( !m_hEnemy )
			return;
		m_pBeam->EntsInit( entindex(), m_hEnemy->entindex() );
		m_pBeam->SetStartAttachment( 2 );
		if ( m_laserBrightness != 64 )
			m_laserBrightness = 64;
		m_pBeam->SetBrightness( m_laserBrightness );
	}

	if ( m_pLaserGlow && m_hEnemy->IsPlayer() )
	{
		if ( m_glowBrightness != 255 )
			m_glowBrightness = 255;
		m_pLaserGlow->SetBrightness( m_glowBrightness );
	}
}

void CTerrorist::LaserGlowOff( void )
{
	if ( m_pBeam )
	{
		UTIL_Remove( m_pBeam );
		m_pBeam = NULL;
	}
	if ( m_pLaserGlow )
	{
		UTIL_Remove( m_pLaserGlow );
		m_pLaserGlow = NULL;
	}
}

void CTerrorist::SetHead( int headType )
{
	int randnum = RANDOM_LONG( 0, 99 );

	if ( headType == EASY_HEAD )
	{
		if ( randnum > 50 )
			SetBodygroup( 1, 3 );
		else
			SetBodygroup( 1, 4 );
	}
	else if ( headType == MEDIUM_HEAD )
	{
		if ( randnum > 50 )
			SetBodygroup( 1, 1 );
		else
			SetBodygroup( 1, 2 );
	}
	else if ( headType == HARD_HEAD )
		SetBodygroup( 1, 0 );
}

void CTerrorist::SetupBehaviors( int type )
{
	int tier = (int)CVAR_GET_FLOAT( "maptier" );

	if ( type == BEHAVIOR_SHOTGUN )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 0.9;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_COVER_AND_RELOAD].percentChance = 1;
		scheduleTable[SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_CLOSEIN].percentChance = 0.4;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 0.9;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0.3;
		scheduleTable[SCHED_TERRORIST_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SPECIAL_COVER_NODE].percentChance = 0.2;
		scheduleTable[SCHED_STANDOFF].percentChance = 0.1;
		scheduleTable[SCHED_TERRORIST_FIRE_PAUSE].percentChance = 0.4;
		m_fPreferedRange = 128;

		if ( tier <= 2 )
			SetHead( MEDIUM_HEAD );
		else
			SetHead( EASY_HEAD );
	}
	else if ( type == BEHAVIOR_ASSAULTRIFLE )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 0.9;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_COVER_AND_RELOAD].percentChance = 1;
		scheduleTable[SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE].percentChance = 0.8;
		scheduleTable[SCHED_TERRORIST_CLOSEIN].percentChance = 0.05;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 0.9;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0.2;
		scheduleTable[SCHED_TERRORIST_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SPECIAL_COVER_NODE].percentChance = 0.3;
		scheduleTable[SCHED_STANDOFF].percentChance = 0.1;
		scheduleTable[SCHED_TERRORIST_FIRE_PAUSE].percentChance = 0.6;
		m_fPreferedRange = 256;

		if ( tier <= 3 )
			SetHead( HARD_HEAD );
		else if ( tier == 4 )
			SetHead( MEDIUM_HEAD );
		else
			SetHead( EASY_HEAD );
	}
	else if ( type == BEHAVIOR_MACHINEGUN )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 0.9;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_COVER_AND_RELOAD].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE].percentChance = 0.5;
		scheduleTable[SCHED_TERRORIST_CLOSEIN].percentChance = 0;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 0.95;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SPECIAL_COVER_NODE].percentChance = 0.1;
		scheduleTable[SCHED_STANDOFF].percentChance = 0.1;
		scheduleTable[SCHED_TERRORIST_FIRE_PAUSE].percentChance = 0.1;

		if ( tier <= 4 )
			SetHead( HARD_HEAD );
		else if ( tier == 5 )
			SetHead( MEDIUM_HEAD );
		else
			SetHead( EASY_HEAD );
	}
	else if ( type == BEHAVIOR_SMG )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 0.9;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_COVER_AND_RELOAD].percentChance = 1;
		scheduleTable[SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE].percentChance = 0.8;
		scheduleTable[SCHED_TERRORIST_CLOSEIN].percentChance = 0.1;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 0.9;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0.1;
		scheduleTable[SCHED_TERRORIST_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SPECIAL_COVER_NODE].percentChance = 0.3;
		scheduleTable[SCHED_STANDOFF].percentChance = 0.1;
		scheduleTable[SCHED_TERRORIST_FIRE_PAUSE].percentChance = 0.1;
		m_fPreferedRange = 192;

		if ( tier <= 2 )
			SetHead( HARD_HEAD );
		else if ( tier == 3 )
			SetHead( MEDIUM_HEAD );
		else
			SetHead( EASY_HEAD );
	}
	else if ( type == BEHAVIOR_MP5 )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 0.9;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_COVER_AND_RELOAD].percentChance = 1;
		scheduleTable[SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE].percentChance = 0.8;
		scheduleTable[SCHED_TERRORIST_CLOSEIN].percentChance = 0.1;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 0.9;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0.1;
		scheduleTable[SCHED_TERRORIST_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SPECIAL_COVER_NODE].percentChance = 0.4;
		scheduleTable[SCHED_STANDOFF].percentChance = 0.1;
		scheduleTable[SCHED_TERRORIST_FIRE_PAUSE].percentChance = 0.6;
		m_fPreferedRange = 256;

		if ( tier <= 2 )
			SetHead( HARD_HEAD );
		else if ( tier == 3 )
			SetHead( MEDIUM_HEAD );
		else
			SetHead( EASY_HEAD );
	}
	else if ( type == BEHAVIOR_PISTOL )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 0.8;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_COVER_AND_RELOAD].percentChance = 1;
		scheduleTable[SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE].percentChance = 0.9;
		scheduleTable[SCHED_TERRORIST_CLOSEIN].percentChance = 0.1;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 1;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0.2;
		scheduleTable[SCHED_TERRORIST_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SPECIAL_COVER_NODE].percentChance = 0.5;
		scheduleTable[SCHED_STANDOFF].percentChance = 0.1;
		scheduleTable[SCHED_TERRORIST_FIRE_PAUSE].percentChance = 0.4;
		m_fPreferedRange = 192;
		SetHead( EASY_HEAD );
	}
	else if ( type == BEHAVIOR_MELEE )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 1;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_COVER_AND_RELOAD].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_CLOSEIN].percentChance = 0.8;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 0;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 1;
		scheduleTable[SCHED_TERRORIST_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SPECIAL_COVER_NODE].percentChance = 0;
		scheduleTable[SCHED_STANDOFF].percentChance = 0.3;
		scheduleTable[SCHED_TERRORIST_FIRE_PAUSE].percentChance = 0;
		SetHead( EASY_HEAD );
	}
	else if ( type == BEHAVIOR_GRENADER )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0.1;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 0.8;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0.1;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0.2;
		scheduleTable[SCHED_TERRORIST_COVER_AND_RELOAD].percentChance = 1;
		scheduleTable[SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_CLOSEIN].percentChance = 0;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 0.1;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 1;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SPECIAL_COVER_NODE].percentChance = 0;
		scheduleTable[SCHED_STANDOFF].percentChance = 0.2;
		scheduleTable[SCHED_TERRORIST_FIRE_PAUSE].percentChance = 0.5;
		SetHead( HARD_HEAD );
	}
	else if ( type == BEHAVIOR_LAW )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0.1;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 0.9;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_COVER_AND_RELOAD].percentChance = 1;
		scheduleTable[SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE].percentChance = 0.9;
		scheduleTable[SCHED_TERRORIST_CLOSEIN].percentChance = 0;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 1;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SPECIAL_COVER_NODE].percentChance = 0;
		scheduleTable[SCHED_STANDOFF].percentChance = 0.1;
		scheduleTable[SCHED_TERRORIST_FIRE_PAUSE].percentChance = 0;
		SetHead( HARD_HEAD );
	}
	else if ( type == BEHAVIOR_SNIPERRIFLE )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 1;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0.1;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0.2;
		scheduleTable[SCHED_TERRORIST_COVER_AND_RELOAD].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE].percentChance = 0.5;
		scheduleTable[SCHED_TERRORIST_CLOSEIN].percentChance = 0;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 0;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0.2;
		scheduleTable[SCHED_TERRORIST_SNIPER_ATTACK].percentChance = 1;
		scheduleTable[SCHED_TERRORIST_SNIPER_TAKESHOT].percentChance = 0.5;
		scheduleTable[SCHED_TERRORIST_SPECIAL_COVER_NODE].percentChance = 0;
		scheduleTable[SCHED_STANDOFF].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_FIRE_PAUSE].percentChance = 0;
		SetHead( HARD_HEAD );
	}
	else if ( type == BEHAVIOR_SUICIDAL )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_COVER_AND_RELOAD].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE].percentChance = 0.1;
		scheduleTable[SCHED_TERRORIST_CLOSEIN].percentChance = 1;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 0;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_SPECIAL_COVER_NODE].percentChance = 0;
		scheduleTable[SCHED_KAMAKAZI_BLOWUP].percentChance = 1;
		scheduleTable[SCHED_STANDOFF].percentChance = 0;
		scheduleTable[SCHED_TERRORIST_FIRE_PAUSE].percentChance = 0;
		SetHead( HARD_HEAD );
	}
}

void CTerrorist::Precache( void )
{
	PRECACHE_SOUND( "weapons/reload_shotgun.wav" );
	PRECACHE_SOUND( "weapons/pistol_reload.wav" );
	PRECACHE_SOUND( "weapons/reload_mp5.wav" );
	PRECACHE_SOUND( "weapons/glauncher.wav" );
	PRECACHE_SOUND( "weapons/sbarrel1.wav" );
	PRECACHE_SOUND( "weapons/machete_slash1.wav" );
	PRECACHE_SOUND( "weapons/machete_slash2.wav" );
	PRECACHE_SOUND( "weapons/knife_slash1.wav" );
	PRECACHE_SOUND( "weapons/melee_whoosh1.wav" );
	PRECACHE_SOUND( "weapons/melee_whoosh2.wav" );
	m_voicePitch = 100;
	m_iBrassShell = PRECACHE_MODEL( "models/shell.mdl" );
	m_iShotgunShell = PRECACHE_MODEL( "models/shotgunshell.mdl" );
	PRECACHE_MODEL( "sprites/laserbeam.spr" );
	PRECACHE_MODEL( "sprites/flare3.spr" );
	m_usFireM60 = PRECACHE_EVENT( 1, "events/m60.sc" );
	m_usFireTMP = PRECACHE_EVENT( 1, "events/tmp.sc" );
	m_usFireGlock = PRECACHE_EVENT( 1, "events/glock1.sc" );
	m_usFireAK47 = PRECACHE_EVENT( 1, "events/ak47.sc" );
	m_usFireAWP = PRECACHE_EVENT( 1, "events/awp.sc" );
	m_usFireMP5 = PRECACHE_EVENT( 1, "events/mp5n.sc" );
	m_usFireShotgun = PRECACHE_EVENT( 1, "events/m3.sc" );
}

void CTerrorist::UseTarget( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( m_useTarget )
		FireTargets( STRING( m_useTarget ), pActivator, this, useType, value );
}

void CTerrorist::StartTask( Task_t *pTask )
{
	m_iTaskStatus = TASKSTATUS_RUNNING;
	switch ( pTask->iTask )
	{
	case TASK_MOVE_TO_PREFERED_RANGE:
		if ( m_cantMove )
		{
			TaskComplete();
			break;
		}
		if ( (m_hEnemy->pev->origin - pev->origin).Length2D() < 64 )
		{
			TaskComplete();
			break;
		}
		m_vecMoveGoal = m_hEnemy->pev->origin;
		if ( !MoveToEnemy( ACT_RUN, 0 ) )
			TaskFail();
		break;

	case TASK_TERRORIST_CHECK_FIRE:
		if ( !NoFriendlyFire() )
			SetConditions( bits_COND_SPECIAL1 );
		TaskComplete();
		break;

	case TASK_WANDER:
		if ( MoveToLocation( ACT_WALK, 0, m_wanderOrigin ) )
			TaskComplete();
		else
			TaskFail();
		break;

	case TASK_MOVE_TO_SPECIAL_COVER_NODE:
		if ( m_pSpecialCoverNode )
		{
			if ( FValidateCover( m_pSpecialCoverNode->m_vecOrigin ) )
			{
				if ( MoveToLocation( ACT_RUN, 0, m_pSpecialCoverNode->m_vecOrigin ) )
					TaskComplete();
				else
				{
					ALERT( at_console, "FAILED MOVING TO LOCATION.\n" );
					TaskFail();
				}
			}
			else
				TaskFail();
		}
		else
			TaskFail();
		break;

	case TASK_TERRORIST_SPEAK_SENTENCE:
		SpeakSentence();
		TaskComplete();
		break;

	case TASK_WALK_PATH:
	case TASK_RUN_PATH:
		Forget( bits_MEMORY_INCOVER );
		CSquadMonster::StartTask( pTask );
		break;

	case TASK_RELOAD:
		m_IdealActivity = ACT_RELOAD;
		break;

	case TASK_TERRORIST_FACE_TOSS_DIR:
		break;

	case TASK_FACE_IDEAL:
	case TASK_FACE_ENEMY:
		if ( m_cantMove > 1 && m_MonsterState != MONSTERSTATE_DEAD )
		{
			TaskComplete();
			break;
		}
		CSquadMonster::StartTask( pTask );
		if ( pev->movetype == MOVETYPE_FLY )
			m_IdealActivity = ACT_GLIDE;
		break;

	default:
		CSquadMonster::StartTask( pTask );
		break;
	}
}

void CTerrorist::RunTask( Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_MOVE_TO_PREFERED_RANGE:
		{
			if ( m_cantMove )
			{
				TaskComplete();
				break;
			}
			if ( m_hEnemy == NULL )
			{
				TaskFail();
				break;
			}

			float distance = (m_vecMoveGoal - pev->origin).Length2D();
			if ( distance < m_fPreferedRange ||
				 (m_vecMoveGoal - m_hEnemy->pev->origin).Length() > m_fPreferedRange * 0.5 )
			{
				m_vecMoveGoal = m_hEnemy->pev->origin;
				distance = (m_vecMoveGoal - pev->origin).Length2D();
				FRefreshRoute();
			}

			if ( (m_terroristBehavior == BEHAVIOR_MELEE || m_terroristBehavior == BEHAVIOR_SUICIDAL) &&
				 FOkToSpeak() && distance < 312 )
			{
				SayNamedSentence( "T_MELEE", 1.0, ATTN_NORM, 0, m_voicePitch );
				JustSpoke( 10 );
			}

			if ( distance < m_fPreferedRange )
			{
				TaskComplete();
				RouteClear();
			}
			if ( m_movementActivity != ACT_RUN )
				m_movementActivity = ACT_RUN;
		}
		break;

	case TASK_TERRORIST_FACE_TOSS_DIR:
		MakeIdealYaw( pev->origin + m_vecTossVelocity * 64 );
		ChangeYaw( pev->yaw_speed );
		if ( FacingIdeal() )
			m_iTaskStatus = TASKSTATUS_COMPLETE;
		break;

	default:
		CSquadMonster::RunTask( pTask );
		break;
	}
}

void CTerrorist::PainSound( void )
{
	if ( gpGlobals->time > m_flNextPainTime )
	{
		SayNamedSentence( "T_WOUND", 0.8, ATTN_NORM, 0, m_voicePitch );
		m_flNextPainTime = gpGlobals->time + 1;
	}
}

void CTerrorist::DeathSound( void )
{
	if ( !FOkToSpeak() )
		EMIT_SOUND_DYN( edict(), CHAN_VOICE, "common/null.wav", 0.5, ATTN_NORM, 0, m_voicePitch );
	SayNamedSentence( "T_DEATH", 0.85, ATTN_NORM, 0, m_voicePitch );
}

Task_t tlTerroristFail[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_ACTIVITY,                       (float)ACT_IDLE },
	{ TASK_WAIT,                               2 },
	{ TASK_WAIT_PVS,                           0 },
};

Schedule_t slTerroristFail[] =
{
	{
		tlTerroristFail, ARRAYSIZE( tlTerroristFail ),
		bits_COND_CAN_RANGE_ATTACK1 |
		bits_COND_CAN_MELEE_ATTACK1 |
		bits_COND_CAN_RANGE_ATTACK2 |
		bits_COND_CAN_MELEE_ATTACK2,
		0,
		"Terrorist Fail"
	},
};

Task_t tlTerroristCombatFail[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_ACTIVITY,                       (float)ACT_IDLE },
	{ TASK_WAIT_FACE_ENEMY,                    2 },
	{ TASK_WAIT_PVS,                           0 },
};

Schedule_t slTerroristCombatFail[] =
{
	{
		tlTerroristCombatFail, ARRAYSIZE( tlTerroristCombatFail ),
		bits_COND_CAN_RANGE_ATTACK1 |
		bits_COND_CAN_RANGE_ATTACK2,
		0,
		"Terrorist Combat Fail"
	},
};

Task_t tlTerroristVictoryDance[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_WAIT,                               1.5 },
	{ TASK_GET_PATH_TO_ENEMY_CORPSE,           0 },
	{ TASK_WALK_PATH,                          0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_VICTORY_DANCE },
};

Schedule_t slTerroristVictoryDance[] =
{
	{
		tlTerroristVictoryDance, ARRAYSIZE( tlTerroristVictoryDance ),
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_NEW_ENEMY,
		0,
		"TerroristVictoryDance"
	},
};

Task_t tlTerroristEstablishLineOfFire[] =
{
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_TERRORIST_ELOF_FAIL },
	{ TASK_GET_PATH_TO_ENEMY,                  0 },
	{ TASK_TERRORIST_SPEAK_SENTENCE,           0 },
	{ TASK_RUN_PATH,                           0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
};

Schedule_t slTerroristEstablishLineOfFire[] =
{
	{
		tlTerroristEstablishLineOfFire, ARRAYSIZE( tlTerroristEstablishLineOfFire ),
		bits_COND_CAN_RANGE_ATTACK1 |
		bits_COND_CAN_MELEE_ATTACK1 |
		bits_COND_CAN_RANGE_ATTACK2 |
		bits_COND_CAN_MELEE_ATTACK2 |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND |
		bits_COND_ENEMY_DEAD,
		bits_SOUND_DANGER,
		"TerroristEstablishLineOfFire"
	},
};

Task_t tlTerroristFoundEnemy[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_IDLE_STAND },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_PLAY_SEQUENCE_FACE_ENEMY,           (float)ACT_SIGNAL1 },
};

Schedule_t slTerroristFoundEnemy[] =
{
	{
		tlTerroristFoundEnemy, ARRAYSIZE( tlTerroristFoundEnemy ),
		bits_COND_HEAR_SOUND,
		bits_SOUND_DANGER,
		"TerroristFoundEnemy"
	},
};

Task_t tlTerroristCombatFace1[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_ACTIVITY,                       (float)ACT_IDLE },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_WAIT,                               1.5 },
	{ TASK_SET_SCHEDULE,                       (float)SCHED_TERRORIST_SWEEP },
};

Schedule_t slTerroristCombatFace[] =
{
	{
		tlTerroristCombatFace1, ARRAYSIZE( tlTerroristCombatFace1 ),
		bits_COND_CAN_RANGE_ATTACK1 |
		bits_COND_CAN_RANGE_ATTACK2 |
		bits_COND_NEW_ENEMY |
		bits_COND_ENEMY_DEAD,
		0,
		"Combat Face"
	},
};

Task_t tlTerroristSignalSuppress[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_IDEAL,                         0 },
	{ TASK_PLAY_SEQUENCE_FACE_ENEMY,           (float)ACT_SIGNAL2 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_TERRORIST_CHECK_FIRE,               0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_TERRORIST_CHECK_FIRE,               0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_TERRORIST_CHECK_FIRE,               0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_TERRORIST_CHECK_FIRE,               0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_TERRORIST_CHECK_FIRE,               0 },
	{ TASK_RANGE_ATTACK1,                      0 },
};

Schedule_t slTerroristSignalSuppress[] =
{
	{
		tlTerroristSignalSuppress, ARRAYSIZE( tlTerroristSignalSuppress ),
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_HEAR_SOUND |
		bits_COND_ENEMY_DEAD,
		bits_SOUND_DANGER,
		"SignalSuppress"
	},
};

Task_t tlTerroristSuppress[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_TERRORIST_CHECK_FIRE,               0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_TERRORIST_CHECK_FIRE,               0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_TERRORIST_CHECK_FIRE,               0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_TERRORIST_CHECK_FIRE,               0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_TERRORIST_CHECK_FIRE,               0 },
	{ TASK_RANGE_ATTACK1,                      0 },
};

Schedule_t slTerroristSuppress[] =
{
	{
		tlTerroristSuppress, ARRAYSIZE( tlTerroristSuppress ),
		bits_COND_NO_AMMO_LOADED |
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_HEAR_SOUND |
		bits_COND_ENEMY_DEAD |
		bits_COND_SPECIAL1,
		bits_SOUND_DANGER,
		"Suppress"
	},
};

Task_t tlTerroristWaitInCover[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_ACTIVITY,                       (float)ACT_IDLE },
	{ TASK_FACE_ENEMY,                         0 },
};

Schedule_t slTerroristWaitInCover[] =
{
	{
		tlTerroristWaitInCover, ARRAYSIZE( tlTerroristWaitInCover ),
		bits_COND_CAN_RANGE_ATTACK1 |
		bits_COND_CAN_MELEE_ATTACK1 |
		bits_COND_CAN_RANGE_ATTACK2 |
		bits_COND_CAN_MELEE_ATTACK2 |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND,
		bits_SOUND_DANGER,
		"TerroristWaitInCover"
	},
};

Task_t tlTerroristTakeCover1[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_TERRORIST_TAKECOVER_FAILED },
	{ TASK_FIND_COVER_FROM_ENEMY,              0 },
	{ TASK_RUN_PATH,                           0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
	{ TASK_REMEMBER,                           bits_MEMORY_INCOVER },
	{ TASK_SET_SCHEDULE,                       (float)SCHED_TERRORIST_WAIT_FACE_ENEMY },
};

Schedule_t slTerroristTakeCover[] =
{
	{
		tlTerroristTakeCover1, ARRAYSIZE( tlTerroristTakeCover1 ),
		0,
		0,
		"TakeCover"
	},
};

Task_t tlTerroristGrenadeCover1[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_TERRORIST_TAKECOVER_FAILED },
	{ TASK_FIND_COVER_FROM_ENEMY,              99 },
	{ TASK_FIND_FAR_NODE_COVER_FROM_ENEMY,     384 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_SPECIAL_ATTACK1 },
	{ TASK_CLEAR_MOVE_WAIT,                    0 },
	{ TASK_RUN_PATH,                           0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
	{ TASK_SET_SCHEDULE,                       (float)SCHED_TERRORIST_WAIT_FACE_ENEMY },
};

Schedule_t slTerroristGrenadeCover[] =
{
	{
		tlTerroristGrenadeCover1, ARRAYSIZE( tlTerroristGrenadeCover1 ),
		0,
		0,
		"GrenadeCover"
	},
};

Task_t tlTerroristTossGrenadeCover1[] =
{
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_RANGE_ATTACK2,                      0 },
	{ TASK_SET_SCHEDULE,                       (float)SCHED_TAKE_COVER_FROM_ENEMY },
};

Schedule_t slTerroristTossGrenadeCover[] =
{
	{
		tlTerroristTossGrenadeCover1, ARRAYSIZE( tlTerroristTossGrenadeCover1 ),
		0,
		0,
		"TossGrenadeCover"
	},
};

Task_t tlTerroristTakeCoverFromBestSound[] =
{
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_COWER },
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FIND_COVER_FROM_BEST_SOUND,         0 },
	{ TASK_RUN_PATH,                           0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
	{ TASK_REMEMBER,                           bits_MEMORY_INCOVER },
	{ TASK_TURN_LEFT,                          179 },
};

Schedule_t slTerroristTakeCoverFromBestSound[] =
{
	{
		tlTerroristTakeCoverFromBestSound, ARRAYSIZE( tlTerroristTakeCoverFromBestSound ),
		0,
		0,
		"TerroristTakeCoverFromBestSound"
	},
};

Task_t tlTerroristHideReload[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_RELOAD },
	{ TASK_FIND_COVER_FROM_ENEMY,              0 },
	{ TASK_RUN_PATH,                           0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
	{ TASK_REMEMBER,                           bits_MEMORY_INCOVER },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_RELOAD },
};

Schedule_t slTerroristHideReload[] =
{
	{
		tlTerroristHideReload, ARRAYSIZE( tlTerroristHideReload ),
		bits_COND_HEAVY_DAMAGE |
		bits_COND_HEAR_SOUND,
		bits_SOUND_DANGER,
		"TerroristHideReload"
	},
};

Task_t tlTerroristSweep[] =
{
	{ TASK_TURN_LEFT,                          179 },
	{ TASK_WAIT,                               1 },
	{ TASK_TURN_LEFT,                          179 },
	{ TASK_WAIT,                               1 },
};

Schedule_t slTerroristSweep[] =
{
	{
		tlTerroristSweep, ARRAYSIZE( tlTerroristSweep ),
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_CAN_RANGE_ATTACK1 |
		bits_COND_CAN_RANGE_ATTACK2 |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND,
		bits_SOUND_WORLD | bits_SOUND_PLAYER | bits_SOUND_DANGER,
		"Terrorist Sweep"
	},
};

Task_t tlTerroristRangeAttackMG1[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_PLAY_SEQUENCE_FACE_ENEMY,           (float)ACT_CROUCH },
	{ TASK_TERRORIST_CHECK_FIRE,               0 },
	{ TASK_RANGE_ATTACK1,                      0 },
};

Schedule_t slTerroristRangeAttackMG1[] =
{
	{
		tlTerroristRangeAttackMG1, ARRAYSIZE( tlTerroristRangeAttackMG1 ),
		bits_COND_ENEMY_OCCLUDED |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND |
		bits_COND_ENEMY_DEAD |
		bits_COND_SPECIAL1,
		bits_SOUND_DANGER,
		"MachineGun Attack1"
	},
};

Task_t tlTerroristRangeAttackMG2[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_TERRORIST_CHECK_FIRE,               0 },
	{ TASK_RANGE_ATTACK1,                      0 },
};

Schedule_t slTerroristRangeAttackMG2[] =
{
	{
		tlTerroristRangeAttackMG2, ARRAYSIZE( tlTerroristRangeAttackMG2 ),
		bits_COND_ENEMY_OCCLUDED |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND |
		bits_COND_ENEMY_DEAD |
		bits_COND_SPECIAL1,
		bits_SOUND_DANGER,
		"MachineGun Attack2"
	},
};

Task_t tlTerroristRangeAttack1A[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_PLAY_SEQUENCE_FACE_ENEMY,           (float)ACT_CROUCH },
	{ TASK_TERRORIST_CHECK_FIRE,               0 },
	{ TASK_RANGE_ATTACK1,                      0 },
};

Schedule_t slTerroristRangeAttack1A[] =
{
	{
		tlTerroristRangeAttack1A, ARRAYSIZE( tlTerroristRangeAttack1A ),
		bits_COND_NO_AMMO_LOADED |
		bits_COND_ENEMY_OCCLUDED |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND |
		bits_COND_ENEMY_DEAD |
		bits_COND_SPECIAL1,
		bits_SOUND_DANGER,
		"Range Attack1A"
	},
};

Task_t tlTerroristRangeAttack1B[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_TERRORIST_CHECK_FIRE,               0 },
	{ TASK_RANGE_ATTACK1,                      0 },
};

Schedule_t slTerroristRangeAttack1B[] =
{
	{
		tlTerroristRangeAttack1B, ARRAYSIZE( tlTerroristRangeAttack1B ),
		bits_COND_NO_AMMO_LOADED |
		bits_COND_ENEMY_OCCLUDED |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND |
		bits_COND_ENEMY_DEAD |
		bits_COND_SPECIAL1,
		bits_SOUND_DANGER,
		"Range Attack1B"
	},
};

Task_t tlTerroristRangeAttack1C[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_TERRORIST_CHECK_FIRE,               0 },
	{ TASK_RANGE_ATTACK1,                      0 },
};

Schedule_t slTerroristRangeAttack1C[] =
{
	{
		tlTerroristRangeAttack1C, ARRAYSIZE( tlTerroristRangeAttack1C ),
		bits_COND_NO_AMMO_LOADED |
		bits_COND_ENEMY_OCCLUDED |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND |
		bits_COND_ENEMY_DEAD |
		bits_COND_SPECIAL1,
		bits_SOUND_DANGER,
		"Range Attack1C"
	},
};

Task_t tlTerroristRangeAttack2[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_TERRORIST_FACE_TOSS_DIR,            0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_RANGE_ATTACK2 },
	{ TASK_SET_SCHEDULE,                       (float)SCHED_TERRORIST_WAIT_FACE_ENEMY },
};

Schedule_t slTerroristRangeAttack2[] =
{
	{
		tlTerroristRangeAttack2, ARRAYSIZE( tlTerroristRangeAttack2 ),
		0,
		0,
		"RangeAttack2"
	},
};

Task_t tlTerroristRepel[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_IDEAL,                         0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_GLIDE },
};

Schedule_t slTerroristRepel[] =
{
	{
		tlTerroristRepel, ARRAYSIZE( tlTerroristRepel ),
		bits_COND_SEE_ENEMY |
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND,
		bits_SOUND_COMBAT | bits_SOUND_PLAYER | bits_SOUND_DANGER,
		"Repel"
	},
};

Task_t tlTerroristRepelAttack[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_FLY },
};

Schedule_t slTerroristRepelAttack[] =
{
	{
		tlTerroristRepelAttack, ARRAYSIZE( tlTerroristRepelAttack ),
		bits_COND_ENEMY_OCCLUDED,
		0,
		"Repel Attack"
	},
};

Task_t tlTerroristRepelLand[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_LAND },
	{ TASK_GET_PATH_TO_LASTPOSITION,           0 },
	{ TASK_RUN_PATH,                           0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
	{ TASK_CLEAR_LASTPOSITION,                 0 },
};

Schedule_t slTerroristRepelLand[] =
{
	{
		tlTerroristRepelLand, ARRAYSIZE( tlTerroristRepelLand ),
		bits_COND_SEE_ENEMY |
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND,
		bits_SOUND_COMBAT | bits_SOUND_PLAYER | bits_SOUND_DANGER,
		"Repel Land"
	},
};

Task_t tlTerroristInSmokeSchedule[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_COWER },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_TERRORIST_CHOKING },
};

Schedule_t slTerroristInSmoke[] =
{
	{
		tlTerroristInSmokeSchedule, ARRAYSIZE( tlTerroristInSmokeSchedule ),
		bits_COND_HEAVY_DAMAGE,
		0,
		"TerroristInSmoke"
	},
};

Task_t tlTerroristFlashedSchedule[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_COWER },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_TERRORIST_FLASHED },
};

Schedule_t slTerroristFlashed[] =
{
	{
		tlTerroristFlashedSchedule, ARRAYSIZE( tlTerroristFlashedSchedule ),
		bits_COND_HEAVY_DAMAGE,
		0,
		"TerroristFlashed"
	},
};

Task_t tlTerroristKamakaziBlowup[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_TERRORIST_KAMAKAZI_EXPLODE },
};

Schedule_t slTerroristKamakaziBlowup[] =
{
	{
		tlTerroristKamakaziBlowup, ARRAYSIZE( tlTerroristKamakaziBlowup ),
		0,
		0,
		"KamakaziTerroristBlowup"
	},
};

Task_t tlTerroristSniperAttack[] =
{
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_FAIL },
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_ARM },
	{ TASK_TERRORIST_CHECK_FIRE,               0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_DISARM },
	{ TASK_FACE_ENEMY,                         0 },
};

Schedule_t slTerroristSniperAttack[] =
{
	{
		tlTerroristSniperAttack, ARRAYSIZE( tlTerroristSniperAttack ),
		bits_COND_NO_AMMO_LOADED |
		bits_COND_ENEMY_OCCLUDED |
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_NEW_ENEMY |
		bits_COND_ENEMY_DEAD,
		0,
		"Sniper Attack"
	},
};

Task_t tlTerroristSniperTakeShot[] =
{
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_FAIL },
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_RANGE_ATTACK1,                      0 },
};

Schedule_t slTerroristSniperTakeShot[] =
{
	{
		tlTerroristSniperTakeShot, ARRAYSIZE( tlTerroristSniperTakeShot ),
		bits_COND_NO_AMMO_LOADED |
		bits_COND_NEW_ENEMY |
		bits_COND_ENEMY_DEAD,
		0,
		"Sniper Take Shot"
	},
};

Task_t tlTerroristDuckCoverNode[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_TERRORIST_TAKECOVER_FAILED },
	{ TASK_MOVE_TO_SPECIAL_COVER_NODE,         0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
	{ TASK_REMEMBER,                           bits_MEMORY_INCOVER },
	{ TASK_SET_SCHEDULE,                       (float)SCHED_TERRORIST_DUCK_NODE_ATTACK },
};

Schedule_t slTerroristDuckCoverNode[] =
{
	{
		tlTerroristDuckCoverNode, ARRAYSIZE( tlTerroristDuckCoverNode ),
		0,
		0,
		"DuckCoverNode"
	},
};

Task_t tlTerroristDuckNodeAttack[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_PLAY_SEQUENCE_FACE_ENEMY,           (float)ACT_CROUCH },
	{ TASK_WAIT,                               1 },
	{ TASK_PLAY_SEQUENCE_FACE_ENEMY,           (float)ACT_STAND },
	{ TASK_TERRORIST_CHECK_FIRE,               0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_WAIT,                               0.5 },
};

Schedule_t slTerroristDuckNodeAttack[] =
{
	{
		tlTerroristDuckNodeAttack, ARRAYSIZE( tlTerroristDuckNodeAttack ),
		bits_COND_NO_AMMO_LOADED |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND |
		bits_COND_ENEMY_DEAD |
		bits_COND_SPECIAL1,
		bits_SOUND_DANGER,
		"DuckNodeAttack"
	},
};

Task_t tlTerroristCloseIn[] =
{
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_TERRORIST_ELOF_FAIL },
	{ TASK_MOVE_TO_PREFERED_RANGE,             0 },
};

Schedule_t slTerroristCloseIn[] =
{
	{
		tlTerroristCloseIn, ARRAYSIZE( tlTerroristCloseIn ),
		bits_COND_CAN_MELEE_ATTACK1 |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND |
		bits_COND_ENEMY_DEAD,
		0,
		"CloseInTerrorist"
	},
};

Task_t tlTerroristCornerCoverNode[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_TERRORIST_TAKECOVER_FAILED },
	{ TASK_MOVE_TO_SPECIAL_COVER_NODE,         0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
	{ TASK_REMEMBER,                           bits_MEMORY_INCOVER },
	{ TASK_SET_SCHEDULE,                       (float)SCHED_TERRORIST_CORNER_NODE_ATTACK },
};

Schedule_t slTerroristCornerCoverNode[] =
{
	{
		tlTerroristCornerCoverNode, ARRAYSIZE( tlTerroristCornerCoverNode ),
		0,
		0,
		"CornerCoverNode"
	},
};

Task_t tlTerroristCornerNodeAttack[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_WAIT,                               0.5 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_TERRORIST_CORNER_FIRE1 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_TERRORIST_CORNER_FIRE2 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_IDLE },
};

Schedule_t slTerroristCornerNodeAttack[] =
{
	{
		tlTerroristCornerNodeAttack, ARRAYSIZE( tlTerroristCornerNodeAttack ),
		bits_COND_NO_AMMO_LOADED |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND |
		bits_COND_ENEMY_DEAD |
		bits_COND_SPECIAL1,
		bits_SOUND_DANGER,
		"CornerNodeAttack"
	},
};

Task_t tlTerroristFiringPause[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_ACTIVITY,                       (float)ACT_IDLE },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_WAIT_RANDOM,                        0.6 },
};

Schedule_t slTerroristFiringPause[] =
{
	{
		tlTerroristFiringPause, ARRAYSIZE( tlTerroristFiringPause ),
		bits_COND_NO_AMMO_LOADED |
		bits_COND_ENEMY_OCCLUDED |
		bits_COND_ENEMY_DEAD |
		bits_COND_SPECIAL1,
		0,
		"Fire Pause"
	},
};

Task_t tlTerroristAlertSpeak[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_IDEAL,                         0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_TERRORIST_LOOKAROUND },
};

Schedule_t slTerroristAlertSpeak[] =
{
	{
		tlTerroristAlertSpeak, ARRAYSIZE( tlTerroristAlertSpeak ),
		bits_COND_NEW_ENEMY,
		0,
		"Alert Speak"
	},
};

Task_t tlTerroristInvestigate[] =
{
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_TARGET_FACE },
	{ TASK_GET_PATH_TO_SPOT,                   0 },
	{ TASK_WALK_PATH,                          0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
};

Schedule_t slTerroristInvestigate[] =
{
	{
		tlTerroristInvestigate, ARRAYSIZE( tlTerroristInvestigate ),
		0,
		0,
		"Investigate"
	},
};

Task_t tlTerroristWaitCrouched[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_ACTIVITY,                       (float)ACT_IDLE },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_WAIT,                               0.5 },
};

Schedule_t slTerroristWaitCrouched[] =
{
	{
		tlTerroristWaitCrouched, ARRAYSIZE( tlTerroristWaitCrouched ),
		0,
		0,
		"Wait Crouched"
	},
};

Task_t tlTerroristWander[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_IDLE_STAND },
	{ TASK_WANDER,                             0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
};

Schedule_t slTerroristWander[] =
{
	{
		tlTerroristWander, ARRAYSIZE( tlTerroristWander ),
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_PROVOKED |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND |
		bits_COND_SPECIAL1,
		bits_SOUND_DANGER,
		"Wander"
	},
};

DEFINE_CUSTOM_SCHEDULES( CTerrorist )
{
	slTerroristFail,
	slTerroristCombatFail,
	slTerroristVictoryDance,
	slTerroristEstablishLineOfFire,
	slTerroristFoundEnemy,
	slTerroristCombatFace,
	slTerroristSignalSuppress,
	slTerroristSuppress,
	slTerroristWaitInCover,
	slTerroristTakeCover,
	slTerroristGrenadeCover,
	slTerroristTossGrenadeCover,
	slTerroristTakeCoverFromBestSound,
	slTerroristHideReload,
	slTerroristSweep,
	slTerroristRangeAttack1A,
	slTerroristRangeAttack1B,
	slTerroristRangeAttack1C,
	slTerroristRangeAttack2,
	slTerroristRepel,
	slTerroristRepelAttack,
	slTerroristRepelLand,
	slTerroristInSmoke,
	slTerroristFlashed,
	slTerroristKamakaziBlowup,
	slTerroristSniperAttack,
	slTerroristSniperTakeShot,
	slTerroristDuckCoverNode,
	slTerroristDuckNodeAttack,
	slTerroristCloseIn,
	slTerroristRangeAttackMG1,
	slTerroristRangeAttackMG2,
	slTerroristCornerNodeAttack,
	slTerroristCornerCoverNode,
	slTerroristFiringPause,
	slTerroristAlertSpeak,
	slTerroristInvestigate,
	slTerroristWaitCrouched,
	slTerroristWander,
};

IMPLEMENT_CUSTOM_SCHEDULES( CTerrorist, CSquadMonster );

int CTerrorist::LookupActivity( int activity )
{
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	if ( activity != ACT_IDLE )
		return ::LookupActivity( pmodel, pev, activity );

	switch ( m_terroristBehavior )
	{
	case BEHAVIOR_PISTOL:
	case BEHAVIOR_SMG:
	case BEHAVIOR_GRENADER:
		if ( m_MonsterState != MONSTERSTATE_COMBAT && !heardCombat )
			return LookupSequence( "pistol_idle1" );
		else
			return LookupSequence( "pistol_combatidlle" );
	case BEHAVIOR_MELEE:
		if ( m_MonsterState != MONSTERSTATE_COMBAT && !heardCombat )
			return LookupSequence( "machete_idle1" );
		else
			return LookupSequence( "machete_combatidle" );
	case BEHAVIOR_SUICIDAL:
		return LookupSequence( "machete_idle1" );
	case BEHAVIOR_LAW:
		return LookupSequence( "LAW_fire_idle" );
	default:
		if ( m_MonsterState == MONSTERSTATE_COMBAT || heardCombat )
		{
			if ( m_bStanding )
				return LookupSequence( "combatidle" );
			else
				return LookupSequence( "crouching_wait" );
		}
		break;
	}

	return ::LookupActivity( pmodel, pev, activity );
}

int CTerrorist::LookupActivityHeaviest( int activity )
{
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	if ( activity != ACT_IDLE )
		return ::LookupActivity( pmodel, pev, activity );

	switch ( m_terroristBehavior )
	{
	case BEHAVIOR_PISTOL:
	case BEHAVIOR_SMG:
	case BEHAVIOR_GRENADER:
		if ( m_MonsterState != MONSTERSTATE_COMBAT && !heardCombat )
			return LookupSequence( "pistol_idle1" );
		else
			return LookupSequence( "pistol_combatidlle" );
	case BEHAVIOR_MELEE:
		if ( m_MonsterState != MONSTERSTATE_COMBAT && !heardCombat )
			return LookupSequence( "machete_idle1" );
		else
			return LookupSequence( "machete_combatidle" );
	case BEHAVIOR_SUICIDAL:
		return LookupSequence( "machete_idle1" );
	case BEHAVIOR_LAW:
		return LookupSequence( "LAW_fire_idle" );
	default:
		if ( m_MonsterState == MONSTERSTATE_COMBAT || heardCombat )
		{
			if ( m_bStanding )
				return LookupSequence( "combatidle" );
			else
				return LookupSequence( "crouching_wait" );
		}
		break;
	}

	return ::LookupActivityHeaviest( pmodel, pev, activity );
}

int CTerrorist::SetActivityPistolBase( Activity NewActivity )
{
	int iSequence = ACTIVITY_NOT_AVAILABLE;
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	switch ( NewActivity )
	{
	case ACT_CROUCH:
		iSequence = LookupSequence( "pistol_crouching_wait" );
		break;

	case ACT_COWER:
		iSequence = LookupSequence( "pistol_cower" );
		break;

	case ACT_STRAFE_LEFT:
		iSequence = LookupSequence( "pistol_strafefire_L" );
		break;

	case ACT_STRAFE_RIGHT:
		iSequence = LookupSequence( "pistol_strafefire_R" );
		break;

	case ACT_TURN_LEFT:
		iSequence = LookupSequence( "pistol_180L" );
		break;

	case ACT_TURN_RIGHT:
		iSequence = LookupSequence( "pistol_180R" );
		break;

	case ACT_SMALL_FLINCH:
		iSequence = LookupSequence( "pistol_smflinch" );
		break;

	case ACT_FLINCH_LEFTARM:
		iSequence = LookupSequence( "pistol_leftarmflinch" );
		break;

	case ACT_FLINCH_RIGHTARM:
		iSequence = LookupSequence( "pistol_rightarmflinch" );
		break;

	case ACT_FLINCH_LEFTLEG:
		iSequence = LookupSequence( "pistol_leftlegsmflinch" );
		break;

	case ACT_FLINCH_RIGHTLEG:
		iSequence = LookupSequence( "pistol_rightlegsmflinch" );
		break;

	case ACT_RELOAD:
		if ( m_bStanding )
			iSequence = LookupSequence( "pistol_reload" );
		else
			iSequence = LookupSequence( "crouch_pistol_reload" );
		break;

	case ACT_RANGE_ATTACK1:
		if ( m_terroristBehavior == BEHAVIOR_SMG )
		{
			if ( m_bStanding )
				iSequence = LookupSequence( "shootcycle_tmp" );
			else
				iSequence = LookupSequence( "crouching_tmp" );
		}
		else
		{
			if ( m_bStanding )
				iSequence = LookupSequence( "pistol_standing" );
			else
				iSequence = LookupSequence( "pistol_crouching" );
		}
		break;

	case ACT_DIESIMPLE:
		if ( m_deathAnim )
			iSequence = LookupSequence( STRING( m_deathAnim ) );
		else
			iSequence = LookupSequence( "pistol_die-simple" );
		break;

	case ACT_DIEBACKWARD:
		if ( m_deathAnim )
			iSequence = LookupSequence( STRING( m_deathAnim ) );
		else
			iSequence = LookupSequence( "pistol_dieback1" );
		break;

	case ACT_DIEFORWARD:
	case ACT_DIE_BACKSHOT:
		if ( m_deathAnim )
			iSequence = LookupSequence( STRING( m_deathAnim ) );
		else
			iSequence = LookupSequence( "pistol_dieforward" );
		break;

	case ACT_DIEVIOLENT:
	case ACT_DIE_HEADSHOT:
		if ( m_deathAnim )
			iSequence = LookupSequence( STRING( m_deathAnim ) );
		else
			iSequence = LookupSequence( "pistol_headshot" );
		break;

	case ACT_DIE_CHESTSHOT:
	case ACT_DIE_GUTSHOT:
		if ( m_deathAnim )
			iSequence = LookupSequence( STRING( m_deathAnim ) );
		else
			iSequence = LookupSequence( "pistol_diegutshot" );
		break;

	case ACT_RUN:
		if ( pev->health <= pev->max_health * 0.2f )
			iSequence = LookupSequence( "pistol_run" );
		else if ( m_MonsterState == MONSTERSTATE_COMBAT )
			iSequence = LookupSequence( "combat_run_pistol" );
		else
			iSequence = LookupSequence( "pistol_run" );
		break;

	case ACT_WALK:
		if ( pev->health <= pev->max_health * 0.2f )
			iSequence = LookupSequence( "pistol_walk" );
		else if ( m_MonsterState == MONSTERSTATE_COMBAT )
			iSequence = LookupSequence( "combat_walk_pistol" );
		else
			iSequence = LookupSequence( "pistol_walk" );
		break;

	case ACT_MELEE_ATTACK1:
		iSequence = LookupSequence( "pistol_melee" );
		break;

	case ACT_IDLE:
		if ( m_idleAnim )
			iSequence = LookupSequence( STRING( m_idleAnim ) );
		else if ( m_MonsterState != MONSTERSTATE_COMBAT && !heardCombat )
			iSequence = LookupSequence( "pistol_idle1" );
		else if ( m_bStanding )
			iSequence = LookupSequence( "pistol_combatidlle" );
		else
			iSequence = LookupSequence( "pistol_crouching_wait" );
		break;
	}

	return iSequence;
}

int CTerrorist::SetActivityMeleeBase( Activity NewActivity )
{
	int iSequence = ACTIVITY_NOT_AVAILABLE;
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	switch ( NewActivity )
	{
	case ACT_COWER:
		iSequence = LookupSequence( "machete_cower" );
		break;

	case ACT_STRAFE_LEFT:
		iSequence = LookupSequence( "machete_strafefire_L" );
		break;

	case ACT_STRAFE_RIGHT:
		iSequence = LookupSequence( "machete_strafefire_R" );
		break;

	case ACT_TURN_LEFT:
		iSequence = LookupSequence( "machete_180L" );
		break;

	case ACT_TURN_RIGHT:
		iSequence = LookupSequence( "machete_180R" );
		break;

	case ACT_SMALL_FLINCH:
		iSequence = LookupSequence( "machete_smflinch" );
		break;

	case ACT_FLINCH_LEFTARM:
		iSequence = LookupSequence( "machete_leftarmflinch" );
		break;

	case ACT_FLINCH_RIGHTARM:
		iSequence = LookupSequence( "machete_rightarmflinch" );
		break;

	case ACT_FLINCH_LEFTLEG:
		iSequence = LookupSequence( "machete_leftlegsmflinch" );
		break;

	case ACT_FLINCH_RIGHTLEG:
		iSequence = LookupSequence( "machete_rightlegsmflinch" );
		break;

	case ACT_DIESIMPLE:
		if ( m_deathAnim )
			iSequence = LookupSequence( STRING( m_deathAnim ) );
		else
			iSequence = LookupSequence( "machete_die-simple" );
		break;

	case ACT_DIEBACKWARD:
		if ( m_deathAnim )
			iSequence = LookupSequence( STRING( m_deathAnim ) );
		else
			iSequence = LookupSequence( "machete_dieback1" );
		break;

	case ACT_DIEFORWARD:
	case ACT_DIE_BACKSHOT:
		if ( m_deathAnim )
			iSequence = LookupSequence( STRING( m_deathAnim ) );
		else
			iSequence = LookupSequence( "machete_dieforward" );
		break;

	case ACT_DIEVIOLENT:
	case ACT_DIE_HEADSHOT:
		if ( m_deathAnim )
			iSequence = LookupSequence( STRING( m_deathAnim ) );
		else
			iSequence = LookupSequence( "machete_headshot" );
		break;

	case ACT_DIE_CHESTSHOT:
	case ACT_DIE_GUTSHOT:
		if ( m_deathAnim )
			iSequence = LookupSequence( STRING( m_deathAnim ) );
		else
			iSequence = LookupSequence( "machete_diegutshot" );
		break;

	case ACT_RUN:
		iSequence = LookupSequence( "machete_run" );
		break;

	case ACT_WALK:
		iSequence = LookupSequence( "machete_patrol_street" );
		break;

	case ACT_MELEE_ATTACK1:
		switch ( RANDOM_LONG( 0, 5 ) )
		{
		case 0: iSequence = LookupSequence( "machete_melee" ); break;
		case 1: iSequence = LookupSequence( "machete_melee2" ); break;
		case 2: iSequence = LookupSequence( "machete_melee3" ); break;
		case 3: iSequence = LookupSequence( "machete_melee4" ); break;
		case 4: iSequence = LookupSequence( "machete_melee5" ); break;
		case 5: iSequence = LookupSequence( "machete_melee6" ); break;
		default: iSequence = LookupSequence( "machete_melee" ); break;
		}
		break;

	case ACT_IDLE:
		if ( m_idleAnim )
			iSequence = LookupSequence( STRING( m_idleAnim ) );
		else if ( m_MonsterState != MONSTERSTATE_COMBAT && !heardCombat )
			iSequence = LookupSequence( "machete_idle1" );
		else
			iSequence = LookupSequence( "machete_combatidle" );
		break;
	}

	return iSequence;
}

int CTerrorist::SetActivitySniperBase( Activity NewActivity )
{
	int iSequence = ACTIVITY_NOT_AVAILABLE;
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	switch ( (int)NewActivity )
	{
	case ACT_ARM:
		iSequence = LookupSequence( "laser_on_stand" );
		LaserGlowOn();
		break;
	case ACT_DISARM:
		iSequence = LookupSequence( "laser_off_stand" );
		LaserGlowOff();
		break;
	case ACT_DIESIMPLE:
	case ACT_DIEBACKWARD:
	case ACT_DIEFORWARD:
	case ACT_DIEVIOLENT:
	case ACT_DIE_HEADSHOT:
	case ACT_DIE_CHESTSHOT:
	case ACT_DIE_GUTSHOT:
	case ACT_DIE_BACKSHOT:
		LaserGlowOff();
		if ( m_pBeam )
		{
			UTIL_Remove( m_pBeam );
			m_pBeam = NULL;
		}
		if ( m_pLaserGlow )
		{
			UTIL_Remove( m_pLaserGlow );
			m_pLaserGlow = NULL;
		}
		break;

	case ACT_RANGE_ATTACK1:
		if ( m_bStanding )
			iSequence = LookupSequence( "sniper-fire" );
		else
			iSequence = LookupSequence( "sniper_crouch-fire" );
		break;
	}

	return iSequence;
}

int CTerrorist::SetActivityKamakaziBase( Activity NewActivity )
{
	int iSequence = ACTIVITY_NOT_AVAILABLE;
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	switch ( (int)NewActivity )
	{
	case ACT_RUN:
		iSequence = LookupSequence( "pistol_run" );
		break;
	case ACT_TERRORIST_KAMAKAZI_EXPLODE:
		if ( suicideFlag )
			iSequence = LookupSequence( "kamakazi" );
		break;
	case ACT_TURN_LEFT:
		iSequence = LookupSequence( "machete_180L" );
		break;
	case ACT_TURN_RIGHT:
		iSequence = LookupSequence( "machete_180R" );
		break;
	case ACT_IDLE:
		iSequence = LookupSequence( "machete_idle1" );
		break;
	}

	return iSequence;
}

int CTerrorist::SetActivityShotgunBase( Activity NewActivity )
{
	int iSequence = ACTIVITY_NOT_AVAILABLE;
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	switch ( (int)NewActivity )
	{
	case ACT_RANGE_ATTACK1:
		if ( m_bStanding )
			iSequence = LookupSequence( "standing_shotgun" );
		else
			iSequence = LookupSequence( "crouching_shotgun" );
		break;
	case ACT_RELOAD:
		if ( m_bStanding )
			iSequence = LookupSequence( "reload_shotgun" );
		else
			iSequence = LookupSequence( "crouch_reload_shotgun" );
		break;
	}

	return iSequence;
}

int CTerrorist::SetActivityGrenadeBase( Activity NewActivity )
{
	int iSequence = ACTIVITY_NOT_AVAILABLE;
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	switch ( (int)NewActivity )
	{
	case ACT_RANGE_ATTACK2:
		if ( pev->weapons & 2 )
			iSequence = LookupSequence( "throwgrenade" );
		else
			iSequence = LookupSequence( "launchgrenade" );
		break;
	}

	return iSequence;
}

int CTerrorist::SetActivityAutomaticBase( Activity NewActivity )
{
	int iSequence = ACTIVITY_NOT_AVAILABLE;
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	switch ( (int)NewActivity )
	{
	case ACT_RANGE_ATTACK1:
		if ( m_terroristBehavior == BEHAVIOR_MACHINEGUN )
			iSequence = LookupSequence( "machinegun_fire" );
		else if ( m_bStanding )
			iSequence = LookupSequence( "standing_mp5" );
		else
			iSequence = LookupSequence( "crouching_mp5" );
		break;
	case ACT_RELOAD:
		if ( m_bStanding )
			iSequence = LookupSequence( "reload_mp5" );
		else
			iSequence = LookupSequence( "crouch_reload_mp5" );
		break;
	}

	return iSequence;
}

int CTerrorist::SetActivityLAWBase( Activity NewActivity )
{
	int iSequence = ACTIVITY_NOT_AVAILABLE;
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	switch ( (int)NewActivity )
	{
	case ACT_TURN_LEFT:
		iSequence = LookupSequence( "law_180L" );
		break;

	case ACT_TURN_RIGHT:
		iSequence = LookupSequence( "law_180R" );
		break;

	case ACT_RANGE_ATTACK1:
		iSequence = LookupSequence( "LAW_fire" );
		break;

	case ACT_RELOAD:
		iSequence = LookupSequence( "law_reload" );
		break;

	case ACT_RUN:
		iSequence = LookupSequence( "law_run" );
		break;

	case ACT_IDLE:
		if ( m_idleAnim )
			iSequence = LookupSequence( STRING( m_idleAnim ) );
		else
			iSequence = LookupSequence( "LAW_fire_idle" );
		break;
	}

	return iSequence;
}

void CTerrorist::SetActivity( Activity NewActivity )
{
	int iSequence = ACTIVITY_NOT_AVAILABLE;
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	switch ( m_terroristBehavior )
	{
	case BEHAVIOR_ASSAULTRIFLE:
	case BEHAVIOR_MACHINEGUN:
	case BEHAVIOR_MP5:
		iSequence = SetActivityAutomaticBase( NewActivity );
		break;
	case BEHAVIOR_SMG:
	case BEHAVIOR_PISTOL:
		iSequence = SetActivityPistolBase( NewActivity );
		break;
	case BEHAVIOR_MELEE:
		iSequence = SetActivityMeleeBase( NewActivity );
		break;
	case BEHAVIOR_SUICIDAL:
		iSequence = SetActivityKamakaziBase( NewActivity );
		break;
	case BEHAVIOR_GRENADER:
		iSequence = SetActivityPistolBase( NewActivity );
		if ( iSequence == ACTIVITY_NOT_AVAILABLE )
			iSequence = SetActivityGrenadeBase( NewActivity );
		break;
	case BEHAVIOR_SHOTGUN:
		iSequence = SetActivityShotgunBase( NewActivity );
		break;
	case BEHAVIOR_SNIPERRIFLE:
		iSequence = SetActivitySniperBase( NewActivity );
		break;
	case BEHAVIOR_LAW:
		iSequence = SetActivityLAWBase( NewActivity );
		break;
	}

	if ( iSequence == ACTIVITY_NOT_AVAILABLE )
	{
		switch ( (int)NewActivity )
		{
		case ACT_TERRORIST_LOOKAROUND:
			iSequence = LookupSequence( "patrol_idle" );
			break;
		case ACT_TERRORIST_CORNER_FIRE1:
			iSequence = LookupSequence( "pistol_popout_right01" );
			break;
		case ACT_TERRORIST_CORNER_FIRE2:
			iSequence = LookupSequence( "pistol_popout_right02" );
			break;
		case ACT_STAND:
			iSequence = LookupSequence( "crouching_2_stand" );
			break;
		case ACT_TERRORIST_FLASHED:
			iSequence = LookupSequence( "stunned01" );
			break;
		case ACT_TERRORIST_CHOKING:
			iSequence = LookupSequence( "choking" );
			break;
		case ACT_DIESIMPLE:
		case ACT_DIEBACKWARD:
		case ACT_DIEFORWARD:
		case ACT_DIEVIOLENT:
		case ACT_DIE_HEADSHOT:
		case ACT_DIE_CHESTSHOT:
		case ACT_DIE_GUTSHOT:
		case ACT_DIE_BACKSHOT:
			if ( m_deathAnim )
				iSequence = LookupSequence( STRING( m_deathAnim ) );
			else if ( stealthDeath )
			{
				iSequence = LookupSequence( "death02" );
				stealthDeath = FALSE;
			}
			break;
		case ACT_RUN:
			if ( pev->health <= pev->max_health * 0.2f )
				iSequence = LookupActivity( ACT_RUN_HURT );
			else if ( m_MonsterState == MONSTERSTATE_COMBAT )
				iSequence = LookupSequence( "combat_run_primary" );
			break;
		case ACT_WALK:
			if ( pev->health <= pev->max_health * 0.2f )
				iSequence = LookupActivity( ACT_WALK_HURT );
			else if ( m_MonsterState == MONSTERSTATE_COMBAT )
				iSequence = LookupSequence( "combat_walk_primary" );
			break;
		case ACT_IDLE:
			if ( m_idleAnim )
				iSequence = LookupSequence( STRING( m_idleAnim ) );
			else if ( m_MonsterState == MONSTERSTATE_COMBAT )
			{
				if ( m_bStanding )
					iSequence = LookupSequence( "combatidle" );
				else
					iSequence = LookupSequence( "crouching_wait" );
			}
			break;
		}
	}
	if ( iSequence == ACTIVITY_NOT_AVAILABLE )
		iSequence = LookupActivity( NewActivity );

	m_Activity = NewActivity;

	if ( iSequence > ACTIVITY_NOT_AVAILABLE )
	{
		if ( pev->sequence != iSequence || m_fSequenceLoops )
			pev->frame = 0;

		pev->sequence = iSequence;
		ResetSequenceInfo();
		SetYawSpeed();
	}
	else
	{
		ALERT( at_console, "%s has no sequence for act:%d\n", STRING( pev->classname ), NewActivity );
		pev->sequence = 0;
	}
}

int CTerrorist::GetWeaponEffectSchedule()
{
	if ( m_iWeaponEffectType == ACCESSORY_SMOKEGRENADE && m_bWeaponEffectActive )
	{
		m_iWeaponEffectType = 0;
		m_bWeaponEffectActive = FALSE;
		if ( FOkToSpeak() )
		{
			SayNamedSentence( "T_INSMOKE", 0.8, ATTN_NORM, 0, m_voicePitch );
			JustSpoke();
		}
		int iPercent = RANDOM_LONG( 0, 99 );
		if ( iPercent < 70 )
			return SCHED_TERRORIST_IN_SMOKE;
		else if ( iPercent < 90 )
			return SCHED_SMALL_FLINCH;
	}
	if ( m_iWeaponEffectType == ACCESSORY_FLASHBANG && m_bWeaponEffectActive )
	{
		m_iWeaponEffectType = 0;
		m_bWeaponEffectActive = FALSE;
		if ( FOkToSpeak() )
		{
			SayNamedSentence( "T_FLASHED", 0.8, ATTN_NORM, 0, m_voicePitch );
			JustSpoke();
		}
		return SCHED_TERRORIST_FLASHED;
	}
	return -1;
}

int CTerrorist::GetBehaviorTypeSchedule()
{
	if ( m_terroristBehavior == BEHAVIOR_SUICIDAL )
	{
		if ( suicideFlag )
		{
			TakeDamage( pev, pev, pev->health + 50, DMG_GENERIC );
			ExplosionCreate( pev->origin, pev->angles, edict(), 100, TRUE );
			return -1;
		}

		if ( HasConditions( bits_COND_SEE_ENEMY ) && m_hEnemy )
		{
			if ( (pev->origin - m_hEnemy->pev->origin).Length2D() < 64 )
			{
				suicideFlag = TRUE;
				return SCHED_KAMAKAZI_BLOWUP;
			}
			return SCHED_TERRORIST_CLOSEIN;
		}
	}
	return -1;
}

int CTerrorist::GetFlyingSchedule()
{
	if ( pev->movetype == MOVETYPE_FLY && m_MonsterState != MONSTERSTATE_PRONE )
	{
		if ( pev->flags & FL_ONGROUND )
		{
			pev->movetype = MOVETYPE_STEP;
			return SCHED_TERRORIST_REPEL_LAND;
		}
		else
		{
			return m_MonsterState == MONSTERSTATE_COMBAT ? SCHED_TERRORIST_REPEL_ATTACK : SCHED_TERRORIST_REPEL;
		}
	}
	return -1;
}

int CTerrorist::GetHearingSchedule()
{
	if ( HasConditions( bits_COND_HEAR_SOUND ) )
	{
		CSound *pSound = PBestSound();
		if ( pSound )
		{
			if ( pSound->m_iType == bits_SOUND_COMBAT )
				heardCombat = TRUE;
			if ( pSound->m_iType & bits_SOUND_DANGER )
				return SCHED_TAKE_COVER_FROM_BEST_SOUND;
			if ( !HasConditions( bits_COND_SEE_ENEMY ) &&
				 ((pSound->m_iType & bits_SOUND_COMBAT) || (pSound->m_iType & bits_SOUND_PLAYER)) && m_cantMove <= 1 )
				MakeIdealYaw( pSound->m_vecOrigin );
		}
	}
	return -1;
}

int CTerrorist::GetForcedTargetSchedule()
{
	if ( m_forcedTarget )
	{
		CheckAmmo();
		if ( HasConditions( bits_COND_NO_AMMO_LOADED ) )
			return SCHED_RELOAD;
		if ( RANDOM_LONG( 0, 100 ) > 30 )
			return SCHED_FORCED_TARGET;
		return SCHED_TERRORIST_WAIT_FACE_ENEMY;
	}
	return -1;
}

void CTerrorist::HandleSpeaking( int schedule )
{
	if ( !FOkToSpeak() )
		return;
	switch ( schedule )
	{
	case SCHED_STANDOFF:
		SayNamedSentence( "T_TAUNT", 0.8, ATTN_NORM, 0, m_voicePitch );
		JustSpoke();
		break;
	case SCHED_RANGE_ATTACK2:
		SayNamedSentence( "T_THROW", 0.8, ATTN_NORM, 0, m_voicePitch );
		JustSpoke();
		break;
	case SCHED_TAKE_COVER_FROM_BEST_SOUND:
		SayNamedSentence( "T_GREN", 0.8, ATTN_NORM, 0, m_voicePitch );
		JustSpoke();
		break;
	case SCHED_TERRORIST_CLOSEIN:
		// The original passes zero for both bounds, suppressing this callout.
		if ( RANDOM_LONG( 0, 0 ) )
		{
			SayNamedSentence( "T_CHARGE", 0.8, ATTN_NORM, 0, m_voicePitch );
			JustSpoke();
		}
		break;
	case SCHED_RANGE_ATTACK1:
		if ( RANDOM_LONG( 0, 99 ) < 35 )
		{
			SayNamedSentence( "T_ATTACK", 0.8, ATTN_NORM, 0, m_voicePitch );
			JustSpoke();
		}
		break;
	}
}

Schedule_t *CTerrorist::GetSchedule()
{
	Schedule_t *sched = NULL;
	m_iSentence = -1;
	float distToEnemy = 0;
	if ( m_hEnemy )
		distToEnemy = (pev->origin - m_hEnemy->pev->origin).Length2D();

	if ( m_terroristBehavior == BEHAVIOR_SNIPERRIFLE )
		LaserGlowOff();

	ClearScheduleTableFlags();
	ActivateTableEntry( GetForcedTargetSchedule() );
	ActivateTableEntry( GetWeaponEffectSchedule() );
	ActivateTableEntry( GetBehaviorTypeSchedule() );
	ActivateTableEntry( GetFlyingSchedule() );
	ActivateTableEntry( GetHearingSchedule() );

	if ( m_MonsterState == MONSTERSTATE_IDLE )
	{
		if ( m_alertClearTime && gpGlobals->time > m_alertClearTime && m_alertable )
		{
			SayNamedSentence( "T_RELAX", 0.8, ATTN_NORM, 0, m_voicePitch );
			JustSpoke( 3 );
			m_alertClearTime = 0;
			m_alertLevel--;

			if ( m_pGoalEnt && !m_cantMove && FStrEq( STRING( m_pGoalEnt->pev->classname ), "path_corner" ) )
			{
				MakeIdealYaw( m_pGoalEnt->pev->origin );
				m_movementGoal = MOVEGOAL_PATHCORNER;
				if ( !FRefreshRoute() )
					ALERT( at_aiconsole, "Can't Create Route!\n" );
				return GetScheduleOfType( SCHED_IDLE_WALK );
			}
		}
		else if ( m_pGoalEnt && !m_cantMove && FStrEq( STRING( m_pGoalEnt->pev->classname ), "path_corner" ) )
		{
			if ( !m_alertable )
			{
				MakeIdealYaw( m_pGoalEnt->pev->origin );
				m_movementGoal = MOVEGOAL_PATHCORNER;
				if ( !FRefreshRoute() )
					ALERT( at_aiconsole, "Can't Create Route!\n" );
				return GetScheduleOfType( SCHED_IDLE_WALK );
			}
			else if ( gpGlobals->time > m_alertClearTime )
			{
				MakeIdealYaw( m_pGoalEnt->pev->origin );
				m_movementGoal = MOVEGOAL_PATHCORNER;
				if ( !FRefreshRoute() )
					ALERT( at_aiconsole, "Can't Create Route!\n" );
				return GetScheduleOfType( SCHED_IDLE_WALK );
			}
		}

		if ( !m_hEnemy && gpGlobals->time > m_wanderTime && m_canWander && !m_cantMove )
		{
			float randdist = RANDOM_FLOAT( 64, 256 );
			m_vecMoveGoal.x += RANDOM_LONG( -randdist, randdist );
			m_vecMoveGoal.y += RANDOM_LONG( -randdist, randdist );
			m_vecMoveGoal.z = pev->origin.z;
			m_wanderOrigin = m_vecMoveGoal;
			m_wanderTime = gpGlobals->time + RANDOM_FLOAT( 8, 15 );
			return GetScheduleOfType( SCHED_WANDER );
		}
	}

	if ( m_MonsterState == MONSTERSTATE_ALERT )
	{
		if ( m_hEnemy && (pev->origin - m_hEnemy->pev->origin).Length2D() > m_alertRadius && m_alertable )
		{
			if ( m_alertLevel <= 1 )
			{
				MakeIdealYaw( m_hEnemy->pev->origin );
				m_hEnemy = NULL;
				SetState( MONSTERSTATE_IDLE );
				SayNamedSentence( "T_ALERT", 0.8, ATTN_NORM, 0, m_voicePitch );
				JustSpoke( 2 );
				float alertTime = 5;
				if ( g_iSkillLevel == SKILL_MEDIUM )
					alertTime = 3.5;
				else if ( g_iSkillLevel == 0 || g_iSkillLevel == SKILL_HARD )
					alertTime = 2;
				m_alertClearTime = gpGlobals->time + alertTime;
				return GetScheduleOfType( SCHED_TERRORIST_ALERT_SPEAK );
			}
		}
		else if ( m_hEnemy && distToEnemy <= m_alertRadius && m_alertable )
			m_alertLevel = 2;
	}

	if ( m_MonsterState == MONSTERSTATE_COMBAT )
	{
		if ( m_cantMove )
			ActivateTableEntry( SCHED_TERRORIST_WAIT_FACE_ENEMY );

		if ( HasConditions( bits_COND_ENEMY_DEAD ) )
			return CSquadMonster::GetSchedule();

		if ( HasConditions( bits_COND_NO_AMMO_LOADED ) )
		{
			ActivateTableEntry( SCHED_TERRORIST_COVER_AND_RELOAD );
			int schedInt = GetScheduleFromTable();
			HandleSpeaking( schedInt );
			if ( schedInt != -1 )
			{
				Schedule_t *sched = GetScheduleOfType( schedInt );
				ALERT( at_aiconsole, "%s Playing Schedule: %s\n", STRING( pev->classname ), sched->pName );
				return sched;
			}
		}

		if ( HasConditions( bits_COND_NEW_ENEMY ) )
		{
			if ( !m_alertable && (m_terroristBehavior == BEHAVIOR_MELEE || m_terroristBehavior == BEHAVIOR_SUICIDAL) && FOkToSpeak() )
			{
				// The original still tests speech availability here, without a callout.
			}
			else if ( m_alertable && FOkToSpeak() )
			{
				SayNamedSentence( "T_ENEMY", 0.8, ATTN_NORM, 0, m_voicePitch );
				JustSpoke( 3 );
			}
			ActivateTableEntry( SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE );
			if ( distToEnemy > m_fPreferedRange )
				ActivateTableEntry( SCHED_TERRORIST_CLOSEIN );
			ActivateTableEntry( SCHED_TAKE_COVER_FROM_ENEMY );
		}

		if ( HasConditions( bits_COND_LIGHT_DAMAGE ) )
		{
			ActivateTableEntry( SCHED_SMALL_FLINCH );
			ActivateTableEntry( SCHED_TAKE_COVER_LIGHT_DAMAGE );
		}

		if ( HasConditions( bits_COND_HEAVY_DAMAGE ) )
		{
			ActivateTableEntry( SCHED_SMALL_FLINCH );
			ActivateTableEntry( SCHED_TAKE_COVER_HEAVY_DAMAGE );
		}

		if ( HasConditions( bits_COND_CAN_MELEE_ATTACK1 ) )
			ActivateTableEntry( SCHED_MELEE_ATTACK1 );

		if ( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) )
		{
			if ( InSquad() )
			{
				if ( MySquadLeader()->m_fEnemyEluded && !HasConditions( bits_COND_ENEMY_FACING_ME ) )
				{
					MySquadLeader()->m_fEnemyEluded = FALSE;
					return GetScheduleOfType( SCHED_TERRORIST_FOUND_ENEMY );
				}
			}

			if ( justShotFlag )
				ActivateTableEntry( SCHED_TERRORIST_FIRE_PAUSE );
			justShotFlag = FALSE;

			ActivateTableEntry( SCHED_TERRORIST_SNIPER_ATTACK );
			ActivateTableEntry( SCHED_TAKE_COVER_FROM_ENEMY );
			if ( distToEnemy > m_fPreferedRange )
				ActivateTableEntry( SCHED_TERRORIST_CLOSEIN );

			if ( m_terroristBehavior == BEHAVIOR_LAW && gpGlobals->time >= lawDelayTime )
				ActivateTableEntry( SCHED_RANGE_ATTACK1 );
			// LAW and grenadier are 5 and 7. The original clears their one
			// differing bit for the long-range exclusion. The hint is inferred.
			else if ( m_terroristBehavior != BEHAVIOR_LAW &&
					  (distToEnemy < 128 ||
					   HLSDK_LIKELY( (m_terroristBehavior & ~(BEHAVIOR_GRENADER ^ BEHAVIOR_LAW)) != BEHAVIOR_LAW )) )
				ActivateTableEntry( SCHED_RANGE_ATTACK1 );
		}

		if ( HasConditions( bits_COND_CAN_RANGE_ATTACK2 ) )
			ActivateTableEntry( SCHED_RANGE_ATTACK2 );

		if ( HasConditions( bits_COND_ENEMY_OCCLUDED ) )
		{
			if ( m_hEnemy->IsPlayer() )
				shotPlayerRecently = FALSE;

			ActivateTableEntry( SCHED_TERRORIST_SNIPER_TAKESHOT );
			if ( HasConditions( bits_COND_CAN_RANGE_ATTACK2 ) )
				ActivateTableEntry( SCHED_RANGE_ATTACK2 );

			ActivateTableEntry( SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE );
			ActivateTableEntry( SCHED_TERRORIST_CLOSEIN );
			ActivateTableEntry( SCHED_STANDOFF );
		}

		if ( !HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) &&
			 (!HasConditions( bits_COND_CAN_MELEE_ATTACK1 ) || scheduleTable[SCHED_MELEE_ATTACK1].percentChance == 0) )
		{
			ActivateTableEntry( SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE );
			if ( distToEnemy > m_fPreferedRange )
				ActivateTableEntry( SCHED_TERRORIST_CLOSEIN );
		}

		m_pSpecialCoverNode = HasValidSpecialCoverNode();
		if ( m_pSpecialCoverNode )
		{
			if ( (pev->origin - m_pSpecialCoverNode->m_vecOrigin).Length2D() * 0.75 < distToEnemy )
				ActivateTableEntry( SCHED_TERRORIST_SPECIAL_COVER_NODE );
		}
	}

	int schedInt = GetScheduleFromTable();
	HandleSpeaking( schedInt );
	if ( schedInt != -1 )
	{
		Schedule_t *sched = GetScheduleOfType( schedInt );
		ALERT( at_aiconsole, "%s Playing Schedule: %s\n", STRING( pev->classname ), sched->pName );
		return sched;
	}
	return CSquadMonster::GetSchedule();
}

Schedule_t *CTerrorist::GetScheduleOfType( int Type )
{
	if ( Type == SCHED_MELEE_ATTACK1 )
		taskFailCount = 0;

	switch ( Type )
	{
	case SCHED_WANDER:
		return slTerroristWander;

	case SCHED_TERRORIST_FIRE_PAUSE:
		return slTerroristFiringPause;

	case SCHED_TERRORIST_WAIT_CROUCHED:
		return slTerroristWaitCrouched;

	case SCHED_TERRORIST_ALERT_SPEAK:
		return slTerroristAlertSpeak;

	case SCHED_TERRORIST_INVESTIGATE:
		return slTerroristInvestigate;

	case SCHED_TERRORIST_CLOSEIN:
		return slTerroristCloseIn;

	case SCHED_TERRORIST_CORNER_NODE_ATTACK:
		return slTerroristCornerNodeAttack;

	case SCHED_TERRORIST_DUCK_NODE_ATTACK:
		return slTerroristDuckNodeAttack;

	case SCHED_TERRORIST_SPECIAL_COVER_NODE:
		if ( m_pSpecialCoverNode->m_nodeType & 1 )
		{
			m_bStanding = TRUE;
			return slTerroristDuckCoverNode;
		}
		else if ( m_pSpecialCoverNode->m_nodeType & (2 | 4) )
		{
			m_bStanding = TRUE;
			return slTerroristCornerCoverNode;
		}
		return slTerroristCornerCoverNode;

	case SCHED_TERRORIST_SNIPER_TAKESHOT:
		if ( m_hEnemy )
		{
			LaserGlowOff();
			m_hEnemy = NULL;
		}
		return slTerroristSniperTakeShot;

	case SCHED_KAMAKAZI_BLOWUP:
		return slTerroristKamakaziBlowup;

	case SCHED_TAKE_COVER_FROM_ENEMY:
	case SCHED_TAKE_COVER_LIGHT_DAMAGE:
	case SCHED_TAKE_COVER_HEAVY_DAMAGE:
		return slTerroristTakeCover;

	case SCHED_TAKE_COVER_FROM_BEST_SOUND:
		return slTerroristTakeCoverFromBestSound;

	case SCHED_TERRORIST_TAKECOVER_FAILED:
		if ( m_terroristBehavior == BEHAVIOR_SNIPERRIFLE )
		{
			if ( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) && scheduleTable[SCHED_TERRORIST_SNIPER_ATTACK].percentChance > 0 )
				return GetScheduleOfType( SCHED_TERRORIST_SNIPER_ATTACK );
		}
		else
		{
			if ( HasConditions( bits_COND_CAN_MELEE_ATTACK1 ) && scheduleTable[SCHED_MELEE_ATTACK1].percentChance > 0 )
				return GetScheduleOfType( SCHED_MELEE_ATTACK1 );
			if ( HasConditions( bits_COND_CAN_RANGE_ATTACK2 ) && scheduleTable[SCHED_RANGE_ATTACK2].percentChance > 0 )
				return GetScheduleOfType( SCHED_RANGE_ATTACK2 );
			if ( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) && scheduleTable[SCHED_RANGE_ATTACK1].percentChance > 0 && m_terroristBehavior != BEHAVIOR_LAW )
				return GetScheduleOfType( SCHED_RANGE_ATTACK1 );
			if ( scheduleTable[SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE].percentChance > 0 )
				return GetScheduleOfType( SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE );
			if ( scheduleTable[SCHED_TERRORIST_CLOSEIN].percentChance > 0 )
				return GetScheduleOfType( SCHED_TERRORIST_CLOSEIN );
		}
		return GetScheduleOfType( SCHED_TERRORIST_WAIT_FACE_ENEMY );

	case SCHED_TERRORIST_ELOF_FAIL:
		taskFailCount++;
		m_bStanding = TRUE;

		if ( m_terroristBehavior == BEHAVIOR_SNIPERRIFLE )
		{
			if ( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) && scheduleTable[SCHED_TERRORIST_SNIPER_ATTACK].percentChance > 0 )
				return GetScheduleOfType( SCHED_TERRORIST_SNIPER_ATTACK );
		}
		else
		{
			if ( HasConditions( bits_COND_CAN_MELEE_ATTACK1 ) && scheduleTable[SCHED_MELEE_ATTACK1].percentChance > 0 )
				return GetScheduleOfType( SCHED_MELEE_ATTACK1 );
			if ( HasConditions( bits_COND_CAN_RANGE_ATTACK2 ) && scheduleTable[SCHED_RANGE_ATTACK2].percentChance > 0 )
				return GetScheduleOfType( SCHED_RANGE_ATTACK2 );
			if ( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) && scheduleTable[SCHED_RANGE_ATTACK1].percentChance > 0 && m_terroristBehavior != BEHAVIOR_LAW )
				return GetScheduleOfType( SCHED_RANGE_ATTACK1 );
		}
		if ( taskFailCount > 1 )
		{
			if ( RANDOM_LONG( 0, 1 ) && FOkToSpeak() )
			{
				SayNamedSentence( "T_TAUNT", 0.8, ATTN_NORM, 0, m_voicePitch );
				JustSpoke();
			}
			return GetScheduleOfType( SCHED_TERRORIST_WAIT_CROUCHED );
		}
		return GetScheduleOfType( SCHED_TAKE_COVER_FROM_ENEMY );

	case SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE:
		if ( m_terroristBehavior == BEHAVIOR_SNIPERRIFLE )
			LaserGlowOff();
		return slTerroristEstablishLineOfFire;

	case SCHED_TERRORIST_SNIPER_ATTACK:
		taskFailCount = 0;
		m_bStanding = TRUE;
		return slTerroristSniperAttack;

	case SCHED_RANGE_ATTACK1:
		taskFailCount = 0;
		if ( m_terroristBehavior == BEHAVIOR_PISTOL || m_terroristBehavior == BEHAVIOR_LAW )
			return slTerroristRangeAttack1C;

		if ( RANDOM_LONG( 0, 99 ) < 50 && m_terroristBehavior != BEHAVIOR_MACHINEGUN )
			return slTerroristRangeAttack1C;

		if ( m_terroristBehavior == BEHAVIOR_MACHINEGUN )
		{
			m_bStanding = TRUE;
			return slTerroristRangeAttackMG2;
		}

		if ( RANDOM_LONG( 0, 9 ) < 5 )
			m_bStanding = RANDOM_LONG( 0, 1 );
		return m_bStanding ? slTerroristRangeAttack1B : slTerroristRangeAttack1A;

	case SCHED_RANGE_ATTACK2:
		return slTerroristRangeAttack2;

	case SCHED_COMBAT_FACE:
		return slTerroristCombatFace;

	case SCHED_TERRORIST_WAIT_FACE_ENEMY:
		return slTerroristWaitInCover;

	case SCHED_TERRORIST_SWEEP:
		return slTerroristSweep;

	case SCHED_TERRORIST_COVER_AND_RELOAD:
		return slTerroristHideReload;

	case SCHED_TERRORIST_FOUND_ENEMY:
		return slTerroristFoundEnemy;

	case SCHED_VICTORY_DANCE:
		if ( InSquad() && !IsLeader() )
			return slTerroristFail;
		return slTerroristVictoryDance;

	case SCHED_TERRORIST_SUPPRESS:
		if ( m_hEnemy->IsPlayer() && m_fFirstEncounter )
		{
			m_fFirstEncounter = FALSE;
			return slTerroristSignalSuppress;
		}
		return slTerroristSuppress;

	case SCHED_FAIL:
		if ( m_hEnemy )
			return slTerroristCombatFail;
		return slTerroristFail;

	case SCHED_TERRORIST_REPEL:
		if ( pev->velocity.z > -128 )
			pev->velocity.z -= 32;
		return slTerroristRepel;

	case SCHED_TERRORIST_REPEL_ATTACK:
		if ( pev->velocity.z > -128 )
			pev->velocity.z -= 32;
		return slTerroristRepelAttack;

	case SCHED_TERRORIST_REPEL_LAND:
		return slTerroristRepelLand;

	case SCHED_TERRORIST_IN_SMOKE:
		return slTerroristInSmoke;

	case SCHED_TERRORIST_FLASHED:
		return slTerroristFlashed;
	}
	return CSquadMonster::GetScheduleOfType( Type );
}

class CTerroristRepel : public CBaseMonster
{
public:
	virtual void Spawn();
	virtual void Precache();
	void EXPORT RepelUse(CBaseEntity *, CBaseEntity *, USE_TYPE, float);

	int m_iSpriteTexture;
};

LINK_ENTITY_TO_CLASS( monster_terrorist_repel, CTerroristRepel );
LINK_ENTITY_TO_CLASS( monster_t_repel, CTerroristRepel );

void CTerroristRepel::Spawn( void )
{
	Precache( );
	pev->solid = SOLID_NOT;

	SetUse( &CTerroristRepel::RepelUse );
}

void CTerroristRepel::Precache( void )
{
	UTIL_PrecacheOther( "monster_terrorist" );
	m_iSpriteTexture = PRECACHE_MODEL( "sprites/rope.spr" );
}

void CTerroristRepel::RepelUse ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	TraceResult tr;
	UTIL_TraceLine( pev->origin, pev->origin + Vector( 0, 0, -4096.0), dont_ignore_monsters, ENT(pev), &tr);

	CBaseEntity *pEntity = Create( "monster_terrorist", pev->origin, pev->angles );
	CBaseMonster *pTerrorist = pEntity->MyMonsterPointer( );
	pTerrorist->pev->movetype = MOVETYPE_FLY;
	pTerrorist->pev->velocity = Vector( 0, 0, RANDOM_FLOAT( -196, -128 ) );
	pTerrorist->SetActivity( ACT_GLIDE );

	pTerrorist->m_vecLastPosition = tr.vecEndPos;

	CBeam *pBeam = CBeam::BeamCreate( "sprites/rope.spr", 10 );
	pBeam->PointEntInit( pev->origin + Vector(0,0,112), pTerrorist->entindex() );
	pBeam->SetFlags( BEAM_FSOLID );
	pBeam->SetColor( 255, 255, 255 );
	pBeam->SetThink( &CBeam::SUB_Remove );
	pBeam->pev->nextthink = gpGlobals->time + -4096.0 * tr.flFraction / pTerrorist->pev->velocity.z + 0.5;

	UTIL_Remove( this );
}

void CTerrorist::InitScheduleTable( void )
{
	for ( int i = 0; i < LAST_CUSTOM_SCHEDULE; i++ )
	{
		scheduleTable[i].activeFlag = 0;
		scheduleTable[i].percentChance = 1;
	}
}

void CTerrorist::ClearScheduleTableFlags( void )
{
	for ( int i = 0; i < LAST_CUSTOM_SCHEDULE; i++ )
		scheduleTable[i].activeFlag = 0;
}

bool CTerrorist::ValidateActivation( int entry )
{
	switch ( entry )
	{
	case SCHED_TAKE_COVER_FROM_ENEMY:
	case SCHED_TERRORIST_ESTABLISH_LINE_OF_FIRE:
	case SCHED_TERRORIST_SPECIAL_COVER_NODE:
	case SCHED_TERRORIST_CLOSEIN:
		if ( m_cantMove )
			return false;
		break;
	}

	return true;
}

void CTerrorist::ActivateTableEntry( int entry )
{
	if ( !ValidateActivation( entry ) )
		return;

	// The original check includes the sentinel index. Callers supply a schedule.
	if ( entry < 0 || entry > LAST_CUSTOM_SCHEDULE )
		return;

	scheduleTable[entry].activeFlag = 1;
}

int CTerrorist::GetScheduleFromTable( void )
{
	int i, highestChance = -1;
	float sum = 0, roll;
	for ( i = 0; i < LAST_CUSTOM_SCHEDULE; i++ )
	{
		if ( !scheduleTable[i].activeFlag )
			continue;
		if ( scheduleTable[i].percentChance <= 0 )
			continue;

		sum += scheduleTable[i].percentChance;
	}

	for ( i = 0; i < LAST_CUSTOM_SCHEDULE; i++ )
	{
		if ( !scheduleTable[i].activeFlag )
			continue;
		if ( scheduleTable[i].percentChance <= 0 )
			continue;

		scheduleTable[i].normalizedChance = scheduleTable[i].percentChance / sum;
	}

	roll = RANDOM_FLOAT( 0, 1 );
	sum = 0;
	for ( i = 0; i < LAST_CUSTOM_SCHEDULE; i++ )
	{
		if ( !scheduleTable[i].activeFlag )
			continue;
		if ( scheduleTable[i].percentChance <= 0 )
			continue;

		sum += scheduleTable[i].normalizedChance;
		if ( sum > roll )
			return i;
	}

	if ( m_MonsterState != MONSTERSTATE_IDLE )
	{
		if ( pev->targetname )
			ALERT( at_aiconsole, "%s -- %s at (%d, %d, %d), Failed to find valid schedule in the table!\n",
				STRING( pev->classname ), STRING( pev->targetname ), (int)pev->origin.x, (int)pev->origin.y, (int)pev->origin.z );
		else
			ALERT( at_aiconsole, "%s -- (no targetname) at (%d, %d, %d), Failed to find valid schedule in the table!\n",
				STRING( pev->classname ), (int)pev->origin.x, (int)pev->origin.y, (int)pev->origin.z );
	}
	return -1;
}

int CTerrorist::GetBehaviorType( void )
{
	if ( strstr( STRING( pev->classname ), "pistol" ) )
		return BEHAVIOR_PISTOL;
	if ( strstr( STRING( pev->classname ), "shotgun" ) )
		return BEHAVIOR_SHOTGUN;
	if ( strstr( STRING( pev->classname ), "assaultrifle" ) )
		return BEHAVIOR_ASSAULTRIFLE;
	if ( strstr( STRING( pev->classname ), "machinegun" ) )
		return BEHAVIOR_MACHINEGUN;
	if ( strstr( STRING( pev->classname ), "sniperrifle" ) )
		return BEHAVIOR_SNIPERRIFLE;
	if ( strstr( STRING( pev->classname ), "law" ) )
		return BEHAVIOR_LAW;
	if ( strstr( STRING( pev->classname ), "smg" ) )
		return BEHAVIOR_SMG;
	if ( strstr( STRING( pev->classname ), "melee" ) )
		return BEHAVIOR_MELEE;
	if ( strstr( STRING( pev->classname ), "grenader" ) )
		return BEHAVIOR_GRENADER;
	if ( strstr( STRING( pev->classname ), "kamakazi" ) )
		return BEHAVIOR_SUICIDAL;
	if ( strstr( STRING( pev->classname ), "mp5" ) )
		return BEHAVIOR_MP5;

	if ( m_behaviorType == 2 )
		return BEHAVIOR_SNIPERRIFLE;
	if ( m_behaviorType == 1 )
		return BEHAVIOR_SUICIDAL;
	return BEHAVIOR_MP5;
}

class CTerroristArctic : public CTerrorist
{
public:
	virtual void SpawnInit();
	virtual void Precache();
};

LINK_ENTITY_TO_CLASS( monster_terrorist_arctic, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_terrorist_arctic_pistol, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_terrorist_arctic_shotgun, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_terrorist_arctic_assaultrifle, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_terrorist_arctic_machinegun, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_terrorist_arctic_sniperrifle, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_terrorist_arctic_law, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_terrorist_arctic_smg, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_terrorist_arctic_melee, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_terrorist_arctic_grenader, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_terrorist_arctic_kamakazi, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_terrorist_arctic_mp5, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_t_arctic, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_t_arctic_pistol, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_t_arctic_shotgun, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_t_arctic_assaultrifle, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_t_arctic_machinegun, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_t_arctic_sniperrifle, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_t_arctic_law, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_t_arctic_smg, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_t_arctic_melee, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_t_arctic_grenader, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_t_arctic_kamakazi, CTerroristArctic );
LINK_ENTITY_TO_CLASS( monster_t_arctic_mp5, CTerroristArctic );

void CTerroristArctic::SpawnInit( void )
{
	if ( !pev->model )
		SET_MODEL( ENT(pev), "models/arctic.mdl" );
	else
		SET_MODEL( ENT(pev), STRING( pev->model ) );

	m_terroristType = TERRORIST_ARCTIC;
	if ( !m_language )
		m_language = ALLOC_STRING( "RU" );
}

void CTerroristArctic::Precache( void )
{
	if ( !pev->model )
		PRECACHE_MODEL( "models/arctic.mdl" );
	else
		PRECACHE_MODEL( (char *)STRING( pev->model ) );

	CTerrorist::Precache();
}

class CTerroristJungle : public CTerrorist
{
public:
	virtual void SpawnInit();
	virtual void Precache();
};

LINK_ENTITY_TO_CLASS( monster_terrorist_jungle, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_terrorist_jungle_pistol, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_terrorist_jungle_shotgun, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_terrorist_jungle_assaultrifle, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_terrorist_jungle_machinegun, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_terrorist_jungle_sniperrifle, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_terrorist_jungle_law, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_terrorist_jungle_smg, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_terrorist_jungle_melee, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_terrorist_jungle_grenader, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_terrorist_jungle_kamakazi, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_terrorist_jungle_mp5, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_t_jungle, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_t_jungle_pistol, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_t_jungle_shotgun, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_t_jungle_assaultrifle, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_t_jungle_machinegun, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_t_jungle_sniperrifle, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_t_jungle_law, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_t_jungle_smg, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_t_jungle_melee, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_t_jungle_grenader, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_t_jungle_kamakazi, CTerroristJungle );
LINK_ENTITY_TO_CLASS( monster_t_jungle_mp5, CTerroristJungle );

void CTerroristJungle::SpawnInit( void )
{
	if ( !pev->model )
		SET_MODEL( ENT(pev), "models/guerilla.mdl" );
	else
		SET_MODEL( ENT(pev), STRING( pev->model ) );

	m_terroristType = TERRORIST_JUNGLE;
	if ( !m_language )
		m_language = ALLOC_STRING( "SP" );
}

void CTerroristJungle::Precache( void )
{
	if ( !pev->model )
		PRECACHE_MODEL( "models/guerilla.mdl" );
	else
		PRECACHE_MODEL( (char *)STRING( pev->model ) );

	CTerrorist::Precache();
}

class CTerroristUrban : public CTerrorist
{
public:
	virtual void SpawnInit();
	virtual void Precache();
};

LINK_ENTITY_TO_CLASS( monster_terrorist_urban, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_terrorist_urban_pistol, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_terrorist_urban_shotgun, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_terrorist_urban_assaultrifle, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_terrorist_urban_machinegun, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_terrorist_urban_sniperrifle, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_terrorist_urban_law, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_terrorist_urban_smg, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_terrorist_urban_melee, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_terrorist_urban_grenader, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_terrorist_urban_kamakazi, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_terrorist_urban_mp5, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_t_urban, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_t_urban_pistol, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_t_urban_shotgun, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_t_urban_assaultrifle, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_t_urban_machinegun, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_t_urban_sniperrifle, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_t_urban_law, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_t_urban_smg, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_t_urban_melee, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_t_urban_grenader, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_t_urban_kamakazi, CTerroristUrban );
LINK_ENTITY_TO_CLASS( monster_t_urban_mp5, CTerroristUrban );

void CTerroristUrban::SpawnInit( void )
{
	if ( !pev->model )
		SET_MODEL( ENT(pev), "models/militia.mdl" );
	else
		SET_MODEL( ENT(pev), STRING( pev->model ) );

	m_terroristType = TERRORIST_URBAN;
	if ( !m_language )
		m_language = ALLOC_STRING( "AM" );
}

void CTerroristUrban::Precache( void )
{
	if ( !pev->model )
		PRECACHE_MODEL( "models/militia.mdl" );
	else
		PRECACHE_MODEL( (char *)STRING( pev->model ) );

	CTerrorist::Precache();
}

class CTerroristDesert : public CTerrorist
{
public:
	virtual void SpawnInit();
	virtual void Precache();
};

LINK_ENTITY_TO_CLASS( monster_terrorist_desert, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_terrorist_desert_pistol, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_terrorist_desert_shotgun, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_terrorist_desert_assaultrifle, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_terrorist_desert_machinegun, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_terrorist_desert_sniperrifle, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_terrorist_desert_law, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_terrorist_desert_smg, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_terrorist_desert_melee, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_terrorist_desert_grenader, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_terrorist_desert_kamakazi, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_terrorist_desert_mp5, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_t_desert, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_t_desert_pistol, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_t_desert_shotgun, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_t_desert_assaultrifle, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_t_desert_machinegun, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_t_desert_sniperrifle, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_t_desert_law, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_t_desert_smg, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_t_desert_melee, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_t_desert_grenader, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_t_desert_kamakazi, CTerroristDesert );
LINK_ENTITY_TO_CLASS( monster_t_desert_mp5, CTerroristDesert );

void CTerroristDesert::SpawnInit( void )
{
	if ( !pev->model )
		SET_MODEL( ENT(pev), "models/leet.mdl" );
	else
		SET_MODEL( ENT(pev), STRING( pev->model ) );

	m_terroristType = TERRORIST_DESERT;
	if ( !m_language )
		m_language = ALLOC_STRING( "AR" );
}

void CTerroristDesert::Precache( void )
{
	if ( !pev->model )
		PRECACHE_MODEL( "models/leet.mdl" );
	else
		PRECACHE_MODEL( (char *)STRING( pev->model ) );

	CTerrorist::Precache();
}

class CTerroristRussian : public CTerrorist
{
public:
	virtual void SpawnInit();
	virtual void Precache();
};

LINK_ENTITY_TO_CLASS( monster_terrorist_russian, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_terrorist_russian_pistol, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_terrorist_russian_shotgun, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_terrorist_russian_assaultrifle, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_terrorist_russian_machinegun, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_terrorist_russian_sniperrifle, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_terrorist_russian_law, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_terrorist_russian_smg, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_terrorist_russian_melee, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_terrorist_russian_grenader, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_terrorist_russian_kamakazi, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_terrorist_russian_mp5, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_t_russian, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_t_russian_pistol, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_t_russian_shotgun, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_t_russian_assaultrifle, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_t_russian_machinegun, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_t_russian_sniperrifle, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_t_russian_law, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_t_russian_smg, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_t_russian_melee, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_t_russian_grenader, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_t_russian_kamakazi, CTerroristRussian );
LINK_ENTITY_TO_CLASS( monster_t_russian_mp5, CTerroristRussian );

void CTerroristRussian::SpawnInit( void )
{
	if ( !pev->model )
		SET_MODEL( ENT(pev), "models/terror.mdl" );
	else
		SET_MODEL( ENT(pev), STRING( pev->model ) );

	m_terroristType = TERRORIST_RUSSIAN;
	if ( !m_language )
		m_language = ALLOC_STRING( "RU" );
}

void CTerroristRussian::Precache( void )
{
	if ( !pev->model )
		PRECACHE_MODEL( "models/terror.mdl" );
	else
		PRECACHE_MODEL( (char *)STRING( pev->model ) );

	CTerrorist::Precache();
}

class CTerroristAsian : public CTerrorist
{
public:
	virtual void SpawnInit();
	virtual void Precache();
};

LINK_ENTITY_TO_CLASS( monster_terrorist_asian, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_terrorist_asian_pistol, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_terrorist_asian_shotgun, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_terrorist_asian_assaultrifle, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_terrorist_asian_machinegun, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_terrorist_asian_sniperrifle, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_terrorist_asian_law, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_terrorist_asian_smg, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_terrorist_asian_melee, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_terrorist_asian_grenader, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_terrorist_asian_kamakazi, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_terrorist_asian_mp5, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_t_asian, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_t_asian_pistol, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_t_asian_shotgun, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_t_asian_assaultrifle, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_t_asian_machinegun, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_t_asian_sniperrifle, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_t_asian_law, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_t_asian_smg, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_t_asian_melee, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_t_asian_grenader, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_t_asian_kamakazi, CTerroristAsian );
LINK_ENTITY_TO_CLASS( monster_t_asian_mp5, CTerroristAsian );

void CTerroristAsian::SpawnInit( void )
{
	if ( !pev->model )
		SET_MODEL( ENT(pev), "models/asian.mdl" );
	else
		SET_MODEL( ENT(pev), STRING( pev->model ) );

	m_terroristType = TERRORIST_ASIAN;
	if ( !m_language )
		m_language = ALLOC_STRING( "JA" );
}

void CTerroristAsian::Precache( void )
{
	if ( !pev->model )
		PRECACHE_MODEL( "models/asian.mdl" );
	else
		PRECACHE_MODEL( (char *)STRING( pev->model ) );

	CTerrorist::Precache();
}

class CDeadTerrorist : public CBaseMonster
{
public:
	virtual void Spawn();
	virtual int Classify() { return CLASS_HUMAN_MILITARY; }
	virtual void KeyValue(KeyValueData *);

	int m_iPose;
	static char *m_szPoses[3];
};

LINK_ENTITY_TO_CLASS( monster_terrorist_dead, CDeadTerrorist );
LINK_ENTITY_TO_CLASS( monster_t_dead, CDeadTerrorist );

char *CDeadTerrorist::m_szPoses[] =
{
	"deadstomach",
	"deadside",
	"deadsitting"
};

void CDeadTerrorist::KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "pose"))
	{
		m_iPose = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else
		CBaseMonster::KeyValue( pkvd );
}

void CDeadTerrorist::Spawn( void )
{
	PRECACHE_MODEL("models/monster_terrorist_urban_mp5.mdl");
	SET_MODEL(ENT(pev), "models/monster_terrorist_urban_mp5.mdl");

	pev->effects		= 0;
	pev->yaw_speed		= 8;
	pev->sequence		= 0;
	m_bloodColor		= BLOOD_COLOR_RED;

	pev->sequence = LookupSequence( m_szPoses[m_iPose] );

	if (pev->sequence == -1)
	{
		ALERT ( at_console, "Dead terrorist with bad pose\n" );
	}

	pev->health			= 8;

	pev->body = 0;
	pev->skin = 0;
	SetBodygroup( 1, RANDOM_LONG( 0, 5 ) );
	SetBodygroup( 2, RANDOM_LONG( 0, 10 ) );
	MonsterInitDead();
}
