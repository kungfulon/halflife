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

// Include before the SDK min/max macros. The original records the STL
// allocator, and include order affects Scout's local function numbering.
#include <vector>
#include "extdll.h"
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

#define CT_HANDGRENADE (1<<1)
#define CT_GRENADELAUNCHER (1<<2)

#define		CT_AE_RELOAD		( 2 )
#define		CT_AE_KICK			( 3 )
#define		CT_AE_BURST1		( 4 )
#define		CT_AE_BURST2		( 5 )
#define		CT_AE_BURST3		( 6 )
#define		CT_AE_GREN_TOSS		( 7 )
#define		CT_AE_GREN_LAUNCH	( 8 )
#define		CT_AE_GREN_DROP		( 9 )
#define		CT_AE_CAUGHT_ENEMY	( 10)
#define		CT_AE_DROP_GUN		( 11)
#define CT_AE_LASER_ON 13
#define CT_AE_LASER_OFF 14

int g_fCTQuestion;

extern DLL_GLOBAL int g_iSkillLevel;

enum
{
	SCHED_CT_SUPPRESS = LAST_COMMON_SCHEDULE + 1,
	SCHED_CT_ESTABLISH_LINE_OF_FIRE,
	SCHED_CT_COVER_AND_RELOAD,
	SCHED_CT_SWEEP,
	SCHED_CT_FOUND_ENEMY,
	SCHED_CT_REPEL,
	SCHED_CT_REPEL_ATTACK,
	SCHED_CT_REPEL_LAND,
	SCHED_CT_WAIT_FACE_ENEMY,
	SCHED_CT_TAKECOVER_FAILED,
	SCHED_CT_ELOF_FAIL,
	SCHED_CT_IN_SMOKE,
	SCHED_CT_FLASHED,
	SCHED_CT_SNIPER_ATTACK,
	SCHED_CT_SNIPER_TAKESHOT,
	SCHED_CT_SPECIAL_COVER_NODE,
	SCHED_CT_DUCK_NODE_ATTACK,
	SCHED_CT_CLOSEIN,
	SCHED_TAKE_COVER_LIGHT_DAMAGE,
	SCHED_TAKE_COVER_HEAVY_DAMAGE,
	SCHED_CT_CORNER_NODE_ATTACK,
	SCHED_CT_FIRE_PAUSE,
	SCHED_CT_CANT_FOLLOW,
	SCHED_CT_WAIT_CROUCHED,
	LAST_CUSTOM_SCHEDULE,
};

enum
{
	ACT_CT_CORNER_FIRE1 = ACT_LASTACTIVITY + 1,
	ACT_CT_CORNER_FIRE2,
	ACT_CT_CHOKING,
	ACT_CT_FLASHED,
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
	BEHAVIOR_MP5,
};

enum
{
	TASK_CT_FACE_TOSS_DIR = LAST_COMMON_TASK + 1,
	TASK_CT_SPEAK_SENTENCE,
	TASK_CT_CHECK_FIRE,
	TASK_MOVE_TO_SPECIAL_COVER_NODE,
	TASK_MOVE_TO_PREFERED_RANGE,
	TASK_WANDER,
};

enum
{
	CT_SWAT = 0,
	CT_GIGN,
	CT_GSG9,
	CT_SPETSNAZ,
	CT_SAS,
};

class CCounterTerrorist : public CSquadMonster
{
public:
	CCounterTerrorist() :
		justShotFlag( FALSE ),
		m_ctType( CT_SWAT ),
		m_ctBehavior( -1 ),
		m_fPreferedRange( 64 ),
		taskFailCount( 0 ),
		m_flStareTime( 0 ),
		m_canWander( FALSE )
	{
		m_classtype = CLASS_COUNTERTERRORIST;
		m_bFollowStuck = FALSE;
		m_wanderTime = gpGlobals->time + RANDOM_FLOAT( 5, 10 );
	}
	virtual void Spawn();
	virtual void SpawnInit();
	virtual int GetWeaponEffectSchedule();
	virtual BOOL IsPlayerHidden();
	virtual void KeyValue(KeyValueData *);
	virtual int LookupActivity(int);
	virtual int LookupActivityHeaviest(int);
	virtual void Touch(CBaseEntity *);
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
	BOOL CanFollow();
	BOOL IsFollowing() { return m_hTargetEnt != NULL && m_hTargetEnt->IsPlayer(); }
	virtual void StopFollowing(BOOL clearSchedule = TRUE);
	void StartFollowing(CBaseEntity *);
	void DeclineFollowing() {}
	void LimitFollowers(CBaseEntity *, int);
	void EXPORT FollowerUse(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	Schedule_t *HandleFollowing();
	void HandleSpeaking(int);
	Schedule_t *HandleIdleHeadWatch();
	void IdleHeadTurn(Vector &);
	virtual void PlayScriptedSentence(const char *, float, float, float, BOOL, CBaseEntity *);
	void Talk(float);
	BOOL IsTalking();
	void ResetHeadWatch();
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
	virtual int CanPlaySequence(BOOL, int);
	virtual void TraceAttack(entvars_t *, float, Vector, TraceResult *, int);
	virtual int TakeDamage(entvars_t *, entvars_t *, float, int);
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
	int SetActivitySniperBase(Activity);
	int SetActivityShotgunBase(Activity);
	int SetActivityGrenadeBase(Activity);
	int SetActivityAutomaticBase(Activity);
	int SetActivityLAWBase(Activity);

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
	BOOL justShotFlag;
	float m_blastRadius;
	float m_blastDamage;
	int m_ctType;
	int m_ctBehavior;
	float m_fPreferedRange;
	float taskFailCount;
	EHANDLE m_hTalkTarget;
	CSprite *m_pLaserGlow;
	float m_glowBrightness;
	CBeam *m_pBeam;
	float m_laserBrightness;
	float m_flStopTalkTime;
	float m_flStareTime;
	float m_wanderTime;
	Vector m_wanderOrigin;
	BOOL m_canWander;
	unsigned short m_usFireM60;
	unsigned short m_usFireUSP;
	unsigned short m_usFireAK47;
	unsigned short m_usFireM4A1;
	unsigned short m_usFireScout;
	unsigned short m_usFireMAC10;
	unsigned short m_usFireShotgun;
	unsigned short m_usFireMP5;
	static const char *pTerroristSentences[10];
};

LINK_ENTITY_TO_CLASS( monster_ct, CCounterTerrorist );

TYPEDESCRIPTION CCounterTerrorist::m_SaveData[] =
{
	DEFINE_FIELD( CCounterTerrorist, m_flNextGrenadeCheck, FIELD_TIME ),
	DEFINE_FIELD( CCounterTerrorist, m_flNextPainTime, FIELD_TIME ),
	DEFINE_FIELD( CCounterTerrorist, m_vecTossVelocity, FIELD_VECTOR ),
	DEFINE_FIELD( CCounterTerrorist, m_fThrowGrenade, FIELD_BOOLEAN ),
	DEFINE_FIELD( CCounterTerrorist, m_bStanding, FIELD_BOOLEAN ),
	DEFINE_FIELD( CCounterTerrorist, m_fFirstEncounter, FIELD_BOOLEAN ),
	DEFINE_FIELD( CCounterTerrorist, m_cClipSize, FIELD_INTEGER ),
	DEFINE_FIELD( CCounterTerrorist, m_voicePitch, FIELD_INTEGER ),
	DEFINE_FIELD( CCounterTerrorist, m_iSentence, FIELD_INTEGER ),
	DEFINE_FIELD( CCounterTerrorist, m_blastRadius, FIELD_FLOAT ),
	DEFINE_FIELD( CCounterTerrorist, m_blastDamage, FIELD_FLOAT ),
	DEFINE_FIELD( CCounterTerrorist, m_ctType, FIELD_INTEGER ),
	DEFINE_FIELD( CCounterTerrorist, m_ctBehavior, FIELD_INTEGER ),
	DEFINE_ARRAY( CCounterTerrorist, scheduleTable, FIELD_VECTOR, 73 ),
	DEFINE_FIELD( CCounterTerrorist, m_flLastEnemySightTime, FIELD_TIME ),
	DEFINE_FIELD( CCounterTerrorist, m_iBrassShell, FIELD_INTEGER ),
	DEFINE_FIELD( CCounterTerrorist, m_iShotgunShell, FIELD_INTEGER ),
	DEFINE_FIELD( CCounterTerrorist, justShotFlag, FIELD_BOOLEAN ),
	DEFINE_FIELD( CCounterTerrorist, m_fPreferedRange, FIELD_FLOAT ),
	DEFINE_FIELD( CCounterTerrorist, m_pLaserGlow, FIELD_CLASSPTR ),
	DEFINE_FIELD( CCounterTerrorist, m_glowBrightness, FIELD_FLOAT ),
	DEFINE_FIELD( CCounterTerrorist, m_pBeam, FIELD_CLASSPTR ),
	DEFINE_FIELD( CCounterTerrorist, m_laserBrightness, FIELD_FLOAT ),
	DEFINE_FIELD( CCounterTerrorist, m_flStopTalkTime, FIELD_TIME ),
	DEFINE_FIELD( CCounterTerrorist, m_flStareTime, FIELD_TIME ),
	DEFINE_FIELD( CCounterTerrorist, m_wanderTime, FIELD_TIME ),
	DEFINE_FIELD( CCounterTerrorist, m_wanderOrigin, FIELD_VECTOR ),
	DEFINE_FIELD( CCounterTerrorist, m_canWander, FIELD_BOOLEAN ),
};

IMPLEMENT_SAVERESTORE( CCounterTerrorist, CSquadMonster )

const char *CCounterTerrorist::pTerroristSentences[] =
{
	"CT_GREN",
	"CT_ENEMY",
	"CT_THROW",
	"CT_TAUNT",
	"CT_IDLE",
	"CT_QUEST",
	"CT_ANSWER",
	"CT_CLEAR",
	"CT_CHECK",
	"CT_ALLY"
};

void CCounterTerrorist::SpeakSentence( void )
{
	if ( m_iSentence == -1 )
		return;
	if ( FOkToSpeak() )
	{
		SayNamedSentence( pTerroristSentences[m_iSentence], 0.8, ATTN_NORM, 0, m_voicePitch );
		JustSpoke();
	}
}

void CCounterTerrorist::KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq( pkvd->szKeyName, "behavior" ) )
	{
		SetBehaviorType( atoi( pkvd->szValue ) );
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

BOOL CCounterTerrorist::IsPlayerHidden()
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

void CCounterTerrorist::GibMonster ( void )
{
	Vector	vecGunPos;
	Vector	vecGunAngles;

	if ( GetBodygroup( 2 ) != 2 )
	{
		GetAttachment( 0, vecGunPos, vecGunAngles );

		CBaseEntity *pGun;
		if (FBitSet( pev->weapons, CT_GRENADELAUNCHER ))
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

int CCounterTerrorist::ISoundMask( void )
{
	return bits_SOUND_COMBAT | bits_SOUND_WORLD | bits_SOUND_DANGER;
}

BOOL CCounterTerrorist::FOkToSpeak( void )
{
	if ( gpGlobals->time <= CTalkMonster::g_talkWaitTime )
		return FALSE;

	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex( 1 ) );
	if ( gpGlobals->time > 2 && pPlayer && pPlayer->m_chatterTime > gpGlobals->time )
		return FALSE;

	if ( (pev->spawnflags & SF_MONSTER_GAG) && m_MonsterState != MONSTERSTATE_COMBAT )
		return FALSE;

	return TRUE;
}

void CCounterTerrorist::IdleHeadTurn( Vector &vecFriend )
{
	if ( m_afCapability & bits_CAP_TURN_HEAD )
	{
		float yaw = VecToYaw( vecFriend - pev->origin ) - pev->angles.y;
		if ( yaw > 180 )
			yaw -= 360;
		if ( yaw < -180 )
			yaw += 360;
		SetBoneController( 0, yaw );
	}
}

void CCounterTerrorist::PlayScriptedSentence( const char *pszSentence, float duration, float volume, float attenuation, BOOL bConcurrent, CBaseEntity *pListener )
{
	if ( !IsAlive() || pev->deadflag == DEAD_DYING )
		return;

	JustSpoke( duration + 2 );
	PlaySentence( pszSentence, duration, volume, attenuation );

	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex( 1 ) );
	if ( pPlayer )
		pPlayer->m_chatterTime = gpGlobals->time + duration;

	m_hTalkTarget = pListener;
	if ( m_hTalkTarget )
		IdleHeadTurn( m_hTalkTarget->pev->origin );
	Talk( duration );
}

void CCounterTerrorist::Talk( float flDuration )
{
	m_flStopTalkTime = gpGlobals->time + flDuration;
}

BOOL CCounterTerrorist::IsTalking( void )
{
	if ( m_flStopTalkTime > gpGlobals->time )
		return TRUE;

	return FALSE;
}

void CCounterTerrorist::ResetHeadWatch( void )
{
	SetBoneController( 0, 0 );
	m_hTalkTarget = NULL;
}

void CCounterTerrorist::JustSpoke( float nextSpeakTime )
{
	if ( nextSpeakTime == -1 )
		CTalkMonster::g_talkWaitTime = gpGlobals->time + RANDOM_FLOAT( 1.5, 2.0 );
	else
		CTalkMonster::g_talkWaitTime = gpGlobals->time + nextSpeakTime;
	m_iSentence = -1;
}

void CCounterTerrorist::Touch( CBaseEntity *pOther )
{
	m_wanderTime = 0;
}

void CCounterTerrorist::PrescheduleThink ( void )
{
	if ( m_flStopTalkTime && gpGlobals->time > m_flStopTalkTime )
	{
		m_flStopTalkTime = 0;
		ResetHeadWatch();
	}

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

int CCounterTerrorist::CanPlaySequence( BOOL fDisregardMonsterState, int interruptLevel )
{
	if ( m_ctBehavior == BEHAVIOR_SNIPERRIFLE )
		LaserGlowOff();

	return CSquadMonster::CanPlaySequence( fDisregardMonsterState, interruptLevel );
}

BOOL CCounterTerrorist::FCanCheckAttacks( void )
{
	return !HasConditions( bits_COND_ENEMY_TOOFAR );
}

BOOL CCounterTerrorist::CheckMeleeAttack1 ( float flDot, float flDist )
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

	if ( flDist <= 64 && flDot >= 0.7 )
		return TRUE;
	return FALSE;
}

BOOL CCounterTerrorist::CheckRangeAttack1 ( float flDot, float flDist )
{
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

BOOL CCounterTerrorist::CheckRangeAttack2 ( float flDot, float flDist )
{
	if (! FBitSet(pev->weapons, (CT_HANDGRENADE | CT_GRENADELAUNCHER)))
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

	if (FBitSet( pev->weapons, CT_HANDGRENADE))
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

	if ( InSquad() )
	{
		if (SquadMemberInRange( vecTarget, 256 ))
		{

			m_flNextGrenadeCheck = gpGlobals->time + 1;
			m_fThrowGrenade = FALSE;
		}
	}

	if ( ( vecTarget - pev->origin ).Length2D() <= 256 )
	{

		m_flNextGrenadeCheck = gpGlobals->time + 1;
		m_fThrowGrenade = FALSE;
		return m_fThrowGrenade;
	}

	if (FBitSet( pev->weapons, CT_HANDGRENADE))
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

void CCounterTerrorist::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType)
{

	if (ptr->iHitgroup == 11)
	{

		if (GetBodygroup( 1 ) == 0 && (bitsDamageType & (DMG_BULLET | DMG_SLASH | DMG_BLAST | DMG_CLUB)))
		{

			flDamage -= 20;
			if (flDamage <= 0)
			{
				UTIL_Ricochet( ptr->vecEndPos, 1.0 );
				flDamage = 0.01;
			}
		}

		ptr->iHitgroup = HITGROUP_HEAD;
	}
	CSquadMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}

int CCounterTerrorist::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	Forget( bits_MEMORY_INCOVER );

	CBaseEntity *pAttacker = CBaseEntity::Instance( pevAttacker );
	if ( pAttacker && pAttacker->IsPlayer() )
	{
		SayNamedSentence( "CT_SHOT", 0.8, ATTN_NORM, 0, m_voicePitch );
		JustSpoke( 1 );
		m_flNextPainTime = gpGlobals->time + 2;
	}

	return CSquadMonster::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

void CCounterTerrorist::SetYawSpeed( void )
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

void CCounterTerrorist :: IdleSound( void )
{
	if ( RANDOM_LONG( 0, 99 ) > 75 )
		return;

	if (FOkToSpeak() && (g_fCTQuestion || RANDOM_LONG(0,1)))
	{
		if (!g_fCTQuestion)
		{
			// ask question or make statement
			switch (RANDOM_LONG(0,2))
			{
			case 0: // check in
				SayNamedSentence( "CT_CHECK", 0.8, ATTN_NORM, 0, m_voicePitch );
				g_fCTQuestion = 1;
				break;
			case 1: // question
				SayNamedSentence( "CT_QUEST", 0.8, ATTN_NORM, 0, m_voicePitch );
				g_fCTQuestion = 2;
				break;
			case 2: // statement
				SayNamedSentence( "CT_IDLE", 0.8, ATTN_NORM, 0, m_voicePitch );
				break;
			}
		}
		else
		{
			switch (g_fCTQuestion)
			{
			case 1: // check in
				SayNamedSentence( "CT_CLEAR", 0.8, ATTN_NORM, 0, m_voicePitch );
				break;
			case 2: // question
				SayNamedSentence( "CT_ANSWER", 0.8, ATTN_NORM, 0, m_voicePitch );
				break;
			}
			g_fCTQuestion = 0;
		}
		JustSpoke( 5 );
	}
}

void CCounterTerrorist::CheckAmmo( void )
{
	if ( m_cAmmoLoaded <= 0 )
		SetConditions( bits_COND_NO_AMMO_LOADED );
}

int CCounterTerrorist::Classify( void )
{
	return m_classtype;
}

CBaseEntity *CCounterTerrorist::Kick( void )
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

Vector CCounterTerrorist::GetGunPosition( void )
{
	if ( m_bStanding )
		return pev->origin + Vector( 0, 0, 60 );
	else
		return pev->origin + Vector( 0, 0, 36 );
}

void CCounterTerrorist::ShootSMG( void )
{
	if ( !m_hEnemy )
		return;

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir = ShootAtEnemy( vecShootOrigin );

	UTIL_MakeVectors( pev->angles );

	if ( m_weaponAccuracy.Length() > 0 )
		FireBullets( 1, vecShootOrigin, vecShootDir, m_weaponAccuracy, 2048, BULLET_MONSTER_MP5, 4, 4 );
	else
		FireBullets( 1, vecShootOrigin, vecShootDir, VECTOR_CONE_10DEGREES, 2048, BULLET_MONSTER_MP5, 4, 4 );

	pev->effects |= EF_MUZZLEFLASH;
	m_cAmmoLoaded--;

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );

	{
		Vector vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40, 90 ) +
			gpGlobals->v_up * RANDOM_FLOAT( 75, 200 ) + gpGlobals->v_forward * RANDOM_FLOAT( -40, 40 );
		EjectBrass( vecShootOrigin + vecShootDir * 10, vecShellVelocity, pev->angles.y, m_iBrassShell, TE_BOUNCE_SHELL );
		EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/mac10-1.wav", 0.75, ATTN_NORM );
	}
}

void CCounterTerrorist::ShootAssaultRifle( void )
{
	if ( !m_hEnemy )
		return;

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir = ShootAtEnemy( vecShootOrigin );

	UTIL_MakeVectors( pev->angles );

	if ( m_weaponAccuracy.Length() > 0 )
		FireBullets( 1, vecShootOrigin, vecShootDir, m_weaponAccuracy, 2048, BULLET_MONSTER_MP5, 4, 12 );
	else
		FireBullets( 1, vecShootOrigin, vecShootDir, VECTOR_CONE_10DEGREES, 2048, BULLET_MONSTER_MP5, 4, 12 );

	pev->effects |= EF_MUZZLEFLASH;
	m_cAmmoLoaded--;

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );

	if ( m_ctType == CT_SPETSNAZ )
	{
		Vector vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40, 90 ) +
			gpGlobals->v_up * RANDOM_FLOAT( 75, 200 ) + gpGlobals->v_forward * RANDOM_FLOAT( -40, 40 );
		EjectBrass( vecShootOrigin + vecShootDir * 8, vecShellVelocity, pev->angles.y, m_iBrassShell, TE_BOUNCE_SHELL );
		if ( RANDOM_LONG( 0, 1 ) )
			EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/ak47-1.wav", 0.75, ATTN_NORM );
		else
			EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/ak47-2.wav", 0.75, ATTN_NORM );
	}
	else
	{
		Vector vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40, 90 ) +
			gpGlobals->v_up * RANDOM_FLOAT( 75, 200 ) + gpGlobals->v_forward * RANDOM_FLOAT( -40, 40 );
		EjectBrass( vecShootOrigin - vecShootDir * 24, vecShellVelocity, pev->angles.y, m_iBrassShell, TE_BOUNCE_SHELL );
		if ( RANDOM_LONG( 0, 99 ) > 50 )
			EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/m4a1_unsil-1.wav", 0.75, ATTN_NORM );
		else
			EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/m4a1_unsil-2.wav", 0.75, ATTN_NORM );
	}
}

void CCounterTerrorist::ShootMP5( void )
{
	if ( !m_hEnemy )
		return;

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir = ShootAtEnemy( vecShootOrigin );

	UTIL_MakeVectors( pev->angles );

	if ( m_weaponAccuracy.Length() > 0 )
		FireBullets( 1, vecShootOrigin, vecShootDir, m_weaponAccuracy, 2048, BULLET_MONSTER_MP5, 4, 10 );
	else
		FireBullets( 1, vecShootOrigin, vecShootDir, VECTOR_CONE_10DEGREES, 2048, BULLET_MONSTER_MP5, 4, 10 );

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

void CCounterTerrorist::ShootMachineGun( void )
{
	if ( !m_hEnemy )
		return;

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir = ShootAtEnemy( vecShootOrigin );

	UTIL_MakeVectors( pev->angles );

	if ( m_weaponAccuracy.Length() > 0 )
		FireBullets( 1, vecShootOrigin, vecShootDir, m_weaponAccuracy, 2048, BULLET_MONSTER_MP5, 8, 15 );
	else
		FireBullets( 1, vecShootOrigin, vecShootDir, VECTOR_CONE_10DEGREES, 2048, BULLET_MONSTER_MP5, 8, 15 );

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

void CCounterTerrorist::ShootPistol( void )
{
	if ( !m_hEnemy )
		return;

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir = ShootAtEnemy( vecShootOrigin );

	UTIL_MakeVectors( pev->angles );

	if ( m_weaponAccuracy.Length() > 0 )
		FireBullets( 1, vecShootOrigin, vecShootDir, m_weaponAccuracy, 1024, BULLET_MONSTER_MP5, 0, 5 );
	else
		FireBullets( 1, vecShootOrigin, vecShootDir, VECTOR_CONE_10DEGREES, 1024, BULLET_MONSTER_MP5, 0, 5 );

	m_cAmmoLoaded--;
	pev->effects |= EF_MUZZLEFLASH;

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );

	{
		Vector vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40, 90 ) +
			gpGlobals->v_up * RANDOM_FLOAT( 75, 200 ) + gpGlobals->v_forward * RANDOM_FLOAT( -40, 40 );
		EjectBrass( vecShootOrigin + vecShootDir * 13, vecShellVelocity, pev->angles.y, m_iBrassShell, TE_BOUNCE_SHELL );
		EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/usp_unsil-1.wav", 0.75, ATTN_NORM );
	}
}

void CCounterTerrorist::ShootShotgun( void )
{
	if ( !m_hEnemy )
		return;

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir = ShootAtEnemy( vecShootOrigin );

	UTIL_MakeVectors( pev->angles );

	Vector vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40, 90 ) +
		gpGlobals->v_up * RANDOM_FLOAT( 75, 200 ) + gpGlobals->v_forward * RANDOM_FLOAT( -40, 40 );
	EjectBrass( vecShootOrigin - vecShootDir * 24, vecShellVelocity, pev->angles.y, m_iShotgunShell, TE_BOUNCE_SHOTSHELL );

	if ( m_weaponAccuracy.Length() > 0 )
		FireBullets( 8, vecShootOrigin, vecShootDir, m_weaponAccuracy, 2048, BULLET_PLAYER_BUCKSHOT, 0, 10 );
	else
		FireBullets( 8, vecShootOrigin, vecShootDir, VECTOR_CONE_15DEGREES, 2048, BULLET_PLAYER_BUCKSHOT, 0, 10 );

	pev->effects |= EF_MUZZLEFLASH;
	m_cAmmoLoaded--;

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );

	{
		Vector vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40, 90 ) +
			gpGlobals->v_up * RANDOM_FLOAT( 75, 200 ) + gpGlobals->v_forward * RANDOM_FLOAT( -40, 40 );
		EjectBrass( vecShootOrigin + vecShootDir * 8, vecShellVelocity, pev->angles.y, m_iShotgunShell, TE_BOUNCE_SHOTSHELL );
		EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/xm1014-1.wav", 0.75, ATTN_NORM );
	}
}

void CCounterTerrorist::ShootSniperRifle( void )
{
	if ( !m_hEnemy )
		return;

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir = ShootAtEnemy( vecShootOrigin );

	UTIL_MakeVectors( pev->angles );

	if ( m_weaponAccuracy.Length() > 0 )
		FireBullets( 1, vecShootOrigin, vecShootDir, m_weaponAccuracy, 4096, BULLET_MONSTER_MP5, 0, 45 );
	else
		FireBullets( 1, vecShootOrigin, vecShootDir, VECTOR_CONE_5DEGREES, 4096, BULLET_MONSTER_MP5, 0, 45 );

	pev->effects |= EF_MUZZLEFLASH;

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );

	{
		Vector vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40, 90 ) +
			gpGlobals->v_up * RANDOM_FLOAT( 75, 200 ) + gpGlobals->v_forward * RANDOM_FLOAT( -40, 40 );
		EjectBrass( vecShootOrigin + vecShootDir * 8, vecShellVelocity, pev->angles.y, m_iBrassShell, TE_BOUNCE_SHELL );
		EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/scout_fire-1.wav", 1.0, ATTN_NORM );
	}
}

void CCounterTerrorist::ShootLAW( void )
{
	if ( !m_hEnemy )
		return;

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

void CCounterTerrorist::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	Vector vecShootDir;
	Vector vecShootOrigin;

	switch ( pEvent->event )
	{
	case CT_AE_LASER_ON:
		break;

	case CT_AE_LASER_OFF:
		LaserGlowOff();
		break;

	case CT_AE_DROP_GUN:
		{
			Vector vecGunPos;
			Vector vecGunAngles;

			GetAttachment( 0, vecGunPos, vecGunAngles );
			SetBodygroup( 2, 8 );
			if ( m_dropItem )
			{
				if ( RANDOM_FLOAT( 0, 1 ) < m_dropChance )
					DropItem( (char *)STRING( m_dropItem ), vecGunPos, vecGunAngles );
			}
		}
		break;

	case CT_AE_RELOAD:
		switch ( m_ctBehavior )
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

	case CT_AE_GREN_TOSS:
		UTIL_MakeVectors( pev->angles );
		CGrenade::ShootTimed( pev, GetGunPosition(), m_vecTossVelocity, 3.5, 100, 0 );

		m_fThrowGrenade = FALSE;
		m_flNextGrenadeCheck = gpGlobals->time + 6;
		break;

	case CT_AE_GREN_LAUNCH:
		EMIT_SOUND( edict(), CHAN_WEAPON, "weapons/glauncher.wav", 0.8, ATTN_NORM );
		CGrenade::ShootContact( pev, GetGunPosition(), m_vecTossVelocity );
		m_fThrowGrenade = FALSE;
		if ( g_iSkillLevel == SKILL_HARD )
			m_flNextGrenadeCheck = gpGlobals->time + RANDOM_FLOAT( 2, 5 );
		else
			m_flNextGrenadeCheck = gpGlobals->time + 6;
		break;

	case CT_AE_GREN_DROP:
		UTIL_MakeVectors( pev->angles );
		CGrenade::ShootTimed( pev, pev->origin + gpGlobals->v_forward * 17 - gpGlobals->v_right * 27 + gpGlobals->v_up * 6,
			g_vecZero, 3, 35, 0 );
		break;

	case CT_AE_BURST1:
	case CT_AE_BURST2:
	case CT_AE_BURST3:
		justShotFlag = TRUE;
		switch ( m_ctBehavior )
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

	case CT_AE_KICK:
		{
			CBaseEntity *pHurt = Kick();
			if ( pHurt )
			{
				EMIT_SOUND( edict(), CHAN_BODY, "weapons/knife_slash1.wav", 1, ATTN_NORM );

				UTIL_MakeVectors( pev->angles );
				pHurt->pev->punchangle.x = 5;
				pHurt->pev->velocity = pHurt->pev->velocity + gpGlobals->v_forward * 100 + gpGlobals->v_up * 50;
				pHurt->TakeDamage( pev, pev, gSkillData.hgruntDmgKick, DMG_CLUB );
			}
		}
		break;

	case CT_AE_CAUGHT_ENEMY:
		if ( FOkToSpeak() )
		{
			SayNamedSentence( "CT_ENEMY", 0.8, ATTN_NORM, 0, m_voicePitch );
			JustSpoke();
		}
		// The original also passes this event to the base monster.
	default:
		CSquadMonster::HandleAnimEvent( pEvent );
		break;
	}
}

void CCounterTerrorist::SpawnInit( void )
{
	if ( !pev->model )
		SET_MODEL( edict(), "models/hgrunt.mdl" );
	else
		SET_MODEL( edict(), STRING( pev->model ) );
}

void CCounterTerrorist::Spawn( void )
{
	Precache();
	SpawnInit();

	m_ctBehavior = GetBehaviorType();
	UTIL_SetSize( pev, Vector( -16, -16, 0 ), Vector( 16, 16, 72 ) );
	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_STEP;
	m_bloodColor = BLOOD_COLOR_RED;
	pev->effects = 0;
	pev->health = gSkillData.hgruntHealth * m_healthMultiplier;
	m_flFieldOfView = 0.1;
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
	SetupBehaviors( m_ctBehavior );

	CTalkMonster::g_talkWaitTime = 0;
	MonsterInit();

	if ( m_ctBehavior == BEHAVIOR_SNIPERRIFLE || m_ctBehavior == BEHAVIOR_LAW )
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

	SetUse( &CCounterTerrorist::FollowerUse );
}

void CCounterTerrorist::SetupWeapons( void )
{
	m_cClipSize = 36;
	m_cAmmoLoaded = m_cClipSize;

	if ( pev->weapons & 64 )
	{
		SetBodygroup( 2, 8 );
		m_cClipSize = m_cAmmoLoaded = 0;
		return;
	}

	if ( m_ctBehavior != -1 )
	{
		switch ( m_ctBehavior )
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
			SetBodygroup( 2, 6 );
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
			SetBodygroup( 2, 7 );
			break;
		case BEHAVIOR_GRENADER:
			m_cClipSize = 16;
			pev->weapons = 2;
			SetBodygroup( 2, 5 );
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
		m_cAmmoLoaded = m_cClipSize;
	}
}

void CCounterTerrorist::SetupLaserGlow( void )
{
	if ( !m_pBeam )
	{
		m_pBeam = CBeam::BeamCreate( "sprites/laserbeam.spr", 3 );
		m_pBeam->pev->spawnflags |= SF_BEAM_TEMPORARY;
		m_pBeam->SetFlags( 0x80 );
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

void CCounterTerrorist::LaserGlowOn( void )
{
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

	if ( m_pLaserGlow )
	{
		if ( m_glowBrightness != 255 )
			m_glowBrightness = 255;
		m_pLaserGlow->SetBrightness( m_glowBrightness );
	}
}

void CCounterTerrorist::LaserGlowOff( void )
{
	UTIL_Remove( m_pBeam );
	m_pBeam = NULL;
	UTIL_Remove( m_pLaserGlow );
	m_pLaserGlow = NULL;
}

void CCounterTerrorist::SetupBehaviors( int type )
{
	if ( type == BEHAVIOR_SHOTGUN )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 0.9;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_CT_COVER_AND_RELOAD].percentChance = 1;
		scheduleTable[SCHED_CT_ESTABLISH_LINE_OF_FIRE].percentChance = 0;
		scheduleTable[SCHED_CT_CLOSEIN].percentChance = 0.4;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 0.9;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0.3;
		scheduleTable[SCHED_CT_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_CT_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_CT_SPECIAL_COVER_NODE].percentChance = 0.2;
		scheduleTable[SCHED_STANDOFF].percentChance = 0.1;
		scheduleTable[SCHED_CT_FIRE_PAUSE].percentChance = 0.4;
		m_fPreferedRange = 128;
	}
	else if ( type == BEHAVIOR_ASSAULTRIFLE )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 0.9;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_CT_COVER_AND_RELOAD].percentChance = 1;
		scheduleTable[SCHED_CT_ESTABLISH_LINE_OF_FIRE].percentChance = 0.8;
		scheduleTable[SCHED_CT_CLOSEIN].percentChance = 0.05;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 0.9;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0.3;
		scheduleTable[SCHED_CT_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_CT_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_CT_SPECIAL_COVER_NODE].percentChance = 0.4;
		scheduleTable[SCHED_STANDOFF].percentChance = 0.1;
		scheduleTable[SCHED_CT_FIRE_PAUSE].percentChance = 0.6;
		m_fPreferedRange = 256;
	}
	else if ( type == BEHAVIOR_MACHINEGUN )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 0.9;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_CT_COVER_AND_RELOAD].percentChance = 0;
		scheduleTable[SCHED_CT_ESTABLISH_LINE_OF_FIRE].percentChance = 0.5;
		scheduleTable[SCHED_CT_CLOSEIN].percentChance = 0;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 0.95;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0;
		scheduleTable[SCHED_CT_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_CT_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_CT_SPECIAL_COVER_NODE].percentChance = 0.1;
		scheduleTable[SCHED_STANDOFF].percentChance = 0.1;
		scheduleTable[SCHED_CT_FIRE_PAUSE].percentChance = 0.1;
	}
	else if ( type == BEHAVIOR_SMG )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 0.8;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_CT_COVER_AND_RELOAD].percentChance = 1;
		scheduleTable[SCHED_CT_ESTABLISH_LINE_OF_FIRE].percentChance = 0.8;
		scheduleTable[SCHED_CT_CLOSEIN].percentChance = 0.1;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 0.9;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0.1;
		scheduleTable[SCHED_CT_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_CT_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_CT_SPECIAL_COVER_NODE].percentChance = 0.3;
		scheduleTable[SCHED_STANDOFF].percentChance = 0.1;
		scheduleTable[SCHED_CT_FIRE_PAUSE].percentChance = 0.1;
		m_fPreferedRange = 192;
	}
	else if ( type == BEHAVIOR_MP5 )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 0.8;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_CT_COVER_AND_RELOAD].percentChance = 1;
		scheduleTable[SCHED_CT_ESTABLISH_LINE_OF_FIRE].percentChance = 0.8;
		scheduleTable[SCHED_CT_CLOSEIN].percentChance = 0.1;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 0.9;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0.3;
		scheduleTable[SCHED_CT_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_CT_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_CT_SPECIAL_COVER_NODE].percentChance = 0.4;
		scheduleTable[SCHED_STANDOFF].percentChance = 0.1;
		scheduleTable[SCHED_CT_FIRE_PAUSE].percentChance = 0.6;
		m_fPreferedRange = 256;
	}
	else if ( type == BEHAVIOR_LAW )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 0.9;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_CT_COVER_AND_RELOAD].percentChance = 1;
		scheduleTable[SCHED_CT_ESTABLISH_LINE_OF_FIRE].percentChance = 0.9;
		scheduleTable[SCHED_CT_CLOSEIN].percentChance = 0;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 1;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0;
		scheduleTable[SCHED_CT_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_CT_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_CT_SPECIAL_COVER_NODE].percentChance = 0;
		scheduleTable[SCHED_STANDOFF].percentChance = 0.1;
		scheduleTable[SCHED_CT_FIRE_PAUSE].percentChance = 0;
	}
	else if ( type == BEHAVIOR_PISTOL )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 0.9;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_CT_COVER_AND_RELOAD].percentChance = 1;
		scheduleTable[SCHED_CT_ESTABLISH_LINE_OF_FIRE].percentChance = 0.9;
		scheduleTable[SCHED_CT_CLOSEIN].percentChance = 0.1;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 1;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0.2;
		scheduleTable[SCHED_CT_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_CT_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_CT_SPECIAL_COVER_NODE].percentChance = 1;
		scheduleTable[SCHED_STANDOFF].percentChance = 0.1;
		scheduleTable[SCHED_CT_FIRE_PAUSE].percentChance = 0.4;
		m_fPreferedRange = 192;
	}
	else if ( type == BEHAVIOR_GRENADER )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0.1;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 0.9;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_CT_COVER_AND_RELOAD].percentChance = 1;
		scheduleTable[SCHED_CT_ESTABLISH_LINE_OF_FIRE].percentChance = 0;
		scheduleTable[SCHED_CT_CLOSEIN].percentChance = 0;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 0.1;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 1;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0;
		scheduleTable[SCHED_CT_SNIPER_ATTACK].percentChance = 0;
		scheduleTable[SCHED_CT_SNIPER_TAKESHOT].percentChance = 0;
		scheduleTable[SCHED_CT_SPECIAL_COVER_NODE].percentChance = 0;
		scheduleTable[SCHED_STANDOFF].percentChance = 0.2;
		scheduleTable[SCHED_CT_FIRE_PAUSE].percentChance = 0.5;
	}
	else if ( type == BEHAVIOR_SNIPERRIFLE )
	{
		scheduleTable[SCHED_TAKE_COVER_FROM_ENEMY].percentChance = 0;
		scheduleTable[SCHED_SMALL_FLINCH].percentChance = 1;
		scheduleTable[SCHED_TAKE_COVER_LIGHT_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_TAKE_COVER_HEAVY_DAMAGE].percentChance = 0;
		scheduleTable[SCHED_CT_COVER_AND_RELOAD].percentChance = 0;
		scheduleTable[SCHED_CT_ESTABLISH_LINE_OF_FIRE].percentChance = 0.5;
		scheduleTable[SCHED_CT_CLOSEIN].percentChance = 0;
		scheduleTable[SCHED_RANGE_ATTACK1].percentChance = 0;
		scheduleTable[SCHED_RANGE_ATTACK2].percentChance = 0;
		scheduleTable[SCHED_MELEE_ATTACK1].percentChance = 0.2;
		scheduleTable[SCHED_CT_SNIPER_ATTACK].percentChance = 1;
		scheduleTable[SCHED_CT_SNIPER_TAKESHOT].percentChance = 0.5;
		scheduleTable[SCHED_CT_SPECIAL_COVER_NODE].percentChance = 0;
		scheduleTable[SCHED_STANDOFF].percentChance = 0;
		scheduleTable[SCHED_CT_FIRE_PAUSE].percentChance = 0;
	}
}

void CCounterTerrorist::Precache( void )
{
	PRECACHE_SOUND( "weapons/reload_shotgun.wav" );
	PRECACHE_SOUND( "weapons/pistol_reload.wav" );
	PRECACHE_SOUND( "weapons/reload_mp5.wav" );
	PRECACHE_SOUND( "weapons/glauncher.wav" );
	PRECACHE_SOUND( "weapons/sbarrel1.wav" );
	PRECACHE_SOUND( "weapons/knife_slash1.wav" );
	m_voicePitch = 100;
	m_iBrassShell = PRECACHE_MODEL( "models/shell.mdl" );
	m_iShotgunShell = PRECACHE_MODEL( "models/shotgunshell.mdl" );
	PRECACHE_MODEL( "sprites/laserbeam.spr" );
	PRECACHE_MODEL( "sprites/flare3.spr" );
	m_usFireM60 = PRECACHE_EVENT( 1, "events/m60.sc" );
	m_usFireUSP = PRECACHE_EVENT( 1, "events/usp.sc" );
	m_usFireAK47 = PRECACHE_EVENT( 1, "events/ak47.sc" );
	m_usFireM4A1 = PRECACHE_EVENT( 1, "events/m4a1.sc" );
	m_usFireScout = PRECACHE_EVENT( 1, "events/scout.sc" );
	m_usFireMAC10 = PRECACHE_EVENT( 1, "events/mac10.sc" );
	m_usFireShotgun = PRECACHE_EVENT( 1, "events/xm1014.sc" );
	m_usFireMP5 = PRECACHE_EVENT( 1, "events/mp5n.sc" );
}

void CCounterTerrorist::UseTarget( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( m_useTarget )
		FireTargets( STRING( m_useTarget ), pActivator, this, useType, value );
}

void CCounterTerrorist::StartTask( Task_t *pTask )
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

	case TASK_TLK_IDEALYAW:
		if ( m_hTalkTarget != NULL && m_cantMove != 2 )
		{
			pev->yaw_speed = 60;
			float yaw = VecToYaw(m_hTalkTarget->pev->origin - pev->origin) - pev->angles.y;

			if (yaw > 180) yaw -= 360;
			if (yaw < -180) yaw += 360;

			if (yaw < 0)
			{
				pev->ideal_yaw = ( yaw + 45.0f < 0 ? yaw + 45.0f : 0.0f ) + pev->angles.y;
			}
			else
			{
				pev->ideal_yaw = ( yaw - 45.0f > 0 ? yaw - 45.0f : 0.0f ) + pev->angles.y;
			}
		}
		TaskComplete();
		break;

	case TASK_TLK_EYECONTACT:
		break;

	case TASK_CT_CHECK_FIRE:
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

	case TASK_CT_SPEAK_SENTENCE:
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

	case TASK_CT_FACE_TOSS_DIR:
		break;

	case TASK_FACE_IDEAL:
	case TASK_FACE_ENEMY:
		if ( m_cantMove > 1 )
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

void CCounterTerrorist::RunTask( Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_TLK_EYECONTACT:
		if ( IsTalking() && m_hTalkTarget != NULL )
			IdleHeadTurn( m_hTalkTarget->pev->origin );
		else
			TaskComplete();
		break;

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

			if ( distance < m_fPreferedRange )
			{
				TaskComplete();
				RouteClear();
			}
			if ( m_movementActivity != ACT_RUN )
				m_movementActivity = ACT_RUN;
		}
		break;

	case TASK_CT_FACE_TOSS_DIR:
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

void CCounterTerrorist::PainSound( void )
{
	if ( gpGlobals->time > m_flNextPainTime )
	{
		SayNamedSentence( "CT_WOUND", 0.8, ATTN_NORM, 0, m_voicePitch );
		m_flNextPainTime = gpGlobals->time + 1;
	}
}

void CCounterTerrorist::DeathSound( void )
{
	if ( !FOkToSpeak() )
		EMIT_SOUND_DYN( edict(), CHAN_VOICE, "common/null.wav", 0.5, ATTN_NORM, 0, m_voicePitch );
	SayNamedSentence( "CT_DEATH", 0.8, ATTN_NORM, 0, m_voicePitch );
	SetUse( NULL );
}

Task_t tlCTFail[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_ACTIVITY,                       (float)ACT_IDLE },
	{ TASK_WAIT,                               2 },
	{ TASK_WAIT_PVS,                           0 },
};

Schedule_t slCTFail[] =
{
	{
		tlCTFail, ARRAYSIZE( tlCTFail ),
		bits_COND_CAN_RANGE_ATTACK1 |
		bits_COND_CAN_MELEE_ATTACK1 |
		bits_COND_CAN_RANGE_ATTACK2 |
		bits_COND_CAN_MELEE_ATTACK2,
		0,
		"CT Fail"
	},
};

Task_t tlCTCombatFail[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_ACTIVITY,                       (float)ACT_IDLE },
	{ TASK_WAIT_FACE_ENEMY,                    2 },
	{ TASK_WAIT_PVS,                           0 },
};

Schedule_t slCTCombatFail[] =
{
	{
		tlCTCombatFail, ARRAYSIZE( tlCTCombatFail ),
		bits_COND_CAN_RANGE_ATTACK1 |
		bits_COND_CAN_RANGE_ATTACK2,
		0,
		"CT Combat Fail"
	},
};

Task_t tlCTVictoryDance[] =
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

Schedule_t slCTVictoryDance[] =
{
	{
		tlCTVictoryDance, ARRAYSIZE( tlCTVictoryDance ),
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_NEW_ENEMY,
		0,
		"CTVictoryDance"
	},
};

Task_t tlCTEstablishLineOfFire[] =
{
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_CT_ELOF_FAIL },
	{ TASK_GET_PATH_TO_ENEMY,                  0 },
	{ TASK_CT_SPEAK_SENTENCE,                  0 },
	{ TASK_RUN_PATH,                           0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
};

Schedule_t slCTEstablishLineOfFire[] =
{
	{
		tlCTEstablishLineOfFire, ARRAYSIZE( tlCTEstablishLineOfFire ),
		bits_COND_CAN_RANGE_ATTACK1 |
		bits_COND_CAN_MELEE_ATTACK1 |
		bits_COND_CAN_RANGE_ATTACK2 |
		bits_COND_CAN_MELEE_ATTACK2 |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND |
		bits_COND_ENEMY_DEAD,
		bits_SOUND_DANGER,
		"CTEstablishLineOfFire"
	},
};

Task_t tlCTFoundEnemy[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_IDLE_STAND },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_PLAY_SEQUENCE_FACE_ENEMY,           (float)ACT_SIGNAL1 },
};

Schedule_t slCTFoundEnemy[] =
{
	{
		tlCTFoundEnemy, ARRAYSIZE( tlCTFoundEnemy ),
		bits_COND_HEAR_SOUND,
		bits_SOUND_DANGER,
		"CTFoundEnemy"
	},
};

Task_t tlCTCombatFace1[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_ACTIVITY,                       (float)ACT_IDLE },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_WAIT,                               1.5 },
	{ TASK_SET_SCHEDULE,                       (float)SCHED_CT_SWEEP },
};

Schedule_t slCTCombatFace[] =
{
	{
		tlCTCombatFace1, ARRAYSIZE( tlCTCombatFace1 ),
		bits_COND_CAN_RANGE_ATTACK1 |
		bits_COND_CAN_RANGE_ATTACK2 |
		bits_COND_NEW_ENEMY |
		bits_COND_ENEMY_DEAD,
		0,
		"Combat Face"
	},
};

Task_t tlCTSignalSuppress[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_IDEAL,                         0 },
	{ TASK_PLAY_SEQUENCE_FACE_ENEMY,           (float)ACT_SIGNAL2 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_CT_CHECK_FIRE,                      0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_CT_CHECK_FIRE,                      0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_CT_CHECK_FIRE,                      0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_CT_CHECK_FIRE,                      0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_CT_CHECK_FIRE,                      0 },
	{ TASK_RANGE_ATTACK1,                      0 },
};

Schedule_t slCTSignalSuppress[] =
{
	{
		tlCTSignalSuppress, ARRAYSIZE( tlCTSignalSuppress ),
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_HEAR_SOUND |
		bits_COND_ENEMY_DEAD,
		bits_SOUND_DANGER,
		"SignalSuppress"
	},
};

Task_t tlCTSuppress[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_CT_CHECK_FIRE,                      0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_CT_CHECK_FIRE,                      0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_CT_CHECK_FIRE,                      0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_CT_CHECK_FIRE,                      0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_CT_CHECK_FIRE,                      0 },
	{ TASK_RANGE_ATTACK1,                      0 },
};

Schedule_t slCTSuppress[] =
{
	{
		tlCTSuppress, ARRAYSIZE( tlCTSuppress ),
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

Task_t tlCTWaitInCover[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_ACTIVITY,                       (float)ACT_IDLE },
	{ TASK_FACE_ENEMY,                         0 },
};

Schedule_t slCTWaitInCover[] =
{
	{
		tlCTWaitInCover, ARRAYSIZE( tlCTWaitInCover ),
		bits_COND_CAN_RANGE_ATTACK1 |
		bits_COND_CAN_MELEE_ATTACK1 |
		bits_COND_CAN_RANGE_ATTACK2 |
		bits_COND_CAN_MELEE_ATTACK2 |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND,
		bits_SOUND_DANGER,
		"CTWaitInCover"
	},
};

Task_t tlCTWaitCrouched[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_ACTIVITY,                       (float)ACT_IDLE },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_WAIT,                               0.5 },
};

Schedule_t slCTWaitCrouched[] =
{
	{
		tlCTWaitCrouched, ARRAYSIZE( tlCTWaitCrouched ),
		0,
		0,
		"Wait Crouched"
	},
};

Task_t tlCTTakeCover1[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_CT_TAKECOVER_FAILED },
	{ TASK_FIND_COVER_FROM_ENEMY,              0 },
	{ TASK_RUN_PATH,                           0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
	{ TASK_REMEMBER,                           bits_MEMORY_INCOVER },
	{ TASK_SET_SCHEDULE,                       (float)SCHED_CT_WAIT_FACE_ENEMY },
};

Schedule_t slCTTakeCover[] =
{
	{
		tlCTTakeCover1, ARRAYSIZE( tlCTTakeCover1 ),
		0,
		0,
		"TakeCover"
	},
};

Task_t tlCTGrenadeCover1[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_CT_TAKECOVER_FAILED },
	{ TASK_FIND_COVER_FROM_ENEMY,              99 },
	{ TASK_FIND_FAR_NODE_COVER_FROM_ENEMY,     384 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_SPECIAL_ATTACK1 },
	{ TASK_CLEAR_MOVE_WAIT,                    0 },
	{ TASK_RUN_PATH,                           0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
	{ TASK_SET_SCHEDULE,                       (float)SCHED_CT_WAIT_FACE_ENEMY },
};

Schedule_t slCTGrenadeCover[] =
{
	{
		tlCTGrenadeCover1, ARRAYSIZE( tlCTGrenadeCover1 ),
		0,
		0,
		"GrenadeCover"
	},
};

Task_t tlCTTossGrenadeCover1[] =
{
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_RANGE_ATTACK2,                      0 },
	{ TASK_SET_SCHEDULE,                       (float)SCHED_TAKE_COVER_FROM_ENEMY },
};

Schedule_t slCTTossGrenadeCover[] =
{
	{
		tlCTTossGrenadeCover1, ARRAYSIZE( tlCTTossGrenadeCover1 ),
		0,
		0,
		"TossGrenadeCover"
	},
};

Task_t tlCTTakeCoverFromBestSound[] =
{
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_COWER },
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FIND_COVER_FROM_BEST_SOUND,         0 },
	{ TASK_RUN_PATH,                           0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
	{ TASK_REMEMBER,                           bits_MEMORY_INCOVER },
	{ TASK_TURN_LEFT,                          179 },
};

Schedule_t slCTTakeCoverFromBestSound[] =
{
	{
		tlCTTakeCoverFromBestSound, ARRAYSIZE( tlCTTakeCoverFromBestSound ),
		0,
		0,
		"CTTakeCoverFromBestSound"
	},
};

Task_t tlCTHideReload[] =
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

Schedule_t slCTHideReload[] =
{
	{
		tlCTHideReload, ARRAYSIZE( tlCTHideReload ),
		bits_COND_HEAVY_DAMAGE |
		bits_COND_HEAR_SOUND,
		bits_SOUND_DANGER,
		"CTHideReload"
	},
};

Task_t tlCTSweep[] =
{
	{ TASK_TURN_LEFT,                          179 },
	{ TASK_WAIT,                               1 },
	{ TASK_TURN_LEFT,                          179 },
	{ TASK_WAIT,                               1 },
};

Schedule_t slCTSweep[] =
{
	{
		tlCTSweep, ARRAYSIZE( tlCTSweep ),
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_CAN_RANGE_ATTACK1 |
		bits_COND_CAN_RANGE_ATTACK2 |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND,
		bits_SOUND_WORLD | bits_SOUND_PLAYER | bits_SOUND_DANGER,
		"CT Sweep"
	},
};

Task_t tlCTRangeAttackMG1[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_PLAY_SEQUENCE_FACE_ENEMY,           (float)ACT_CROUCH },
	{ TASK_CT_CHECK_FIRE,                      0 },
	{ TASK_RANGE_ATTACK1,                      0 },
};

Schedule_t slCTRangeAttackMG1[] =
{
	{
		tlCTRangeAttackMG1, ARRAYSIZE( tlCTRangeAttackMG1 ),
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

Task_t tlCTRangeAttackMG2[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_CT_CHECK_FIRE,                      0 },
	{ TASK_RANGE_ATTACK1,                      0 },
};

Schedule_t slCTRangeAttackMG2[] =
{
	{
		tlCTRangeAttackMG2, ARRAYSIZE( tlCTRangeAttackMG2 ),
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

Task_t tlCTRangeAttack1A[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_PLAY_SEQUENCE_FACE_ENEMY,           (float)ACT_CROUCH },
	{ TASK_CT_CHECK_FIRE,                      0 },
	{ TASK_RANGE_ATTACK1,                      0 },
};

Schedule_t slCTRangeAttack1A[] =
{
	{
		tlCTRangeAttack1A, ARRAYSIZE( tlCTRangeAttack1A ),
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

Task_t tlCTRangeAttack1B[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_CT_CHECK_FIRE,                      0 },
	{ TASK_RANGE_ATTACK1,                      0 },
};

Schedule_t slCTRangeAttack1B[] =
{
	{
		tlCTRangeAttack1B, ARRAYSIZE( tlCTRangeAttack1B ),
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

Task_t tlCTRangeAttack1C[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_CT_CHECK_FIRE,                      0 },
	{ TASK_RANGE_ATTACK1,                      0 },
};

Schedule_t slCTRangeAttack1C[] =
{
	{
		tlCTRangeAttack1C, ARRAYSIZE( tlCTRangeAttack1C ),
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

Task_t tlCTRangeAttack2[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_CT_FACE_TOSS_DIR,                   0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_RANGE_ATTACK2 },
	{ TASK_SET_SCHEDULE,                       (float)SCHED_CT_WAIT_FACE_ENEMY },
};

Schedule_t slCTRangeAttack2[] =
{
	{
		tlCTRangeAttack2, ARRAYSIZE( tlCTRangeAttack2 ),
		0,
		0,
		"RangeAttack2"
	},
};

Task_t tlCTRepel[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_IDEAL,                         0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_GLIDE },
};

Schedule_t slCTRepel[] =
{
	{
		tlCTRepel, ARRAYSIZE( tlCTRepel ),
		bits_COND_SEE_ENEMY |
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND,
		bits_SOUND_COMBAT | bits_SOUND_PLAYER | bits_SOUND_DANGER,
		"Repel"
	},
};

Task_t tlCTRepelAttack[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_FLY },
};

Schedule_t slCTRepelAttack[] =
{
	{
		tlCTRepelAttack, ARRAYSIZE( tlCTRepelAttack ),
		bits_COND_ENEMY_OCCLUDED,
		0,
		"Repel Attack"
	},
};

Task_t tlCTRepelLand[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_LAND },
	{ TASK_GET_PATH_TO_LASTPOSITION,           0 },
	{ TASK_RUN_PATH,                           0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
	{ TASK_CLEAR_LASTPOSITION,                 0 },
};

Schedule_t slCTRepelLand[] =
{
	{
		tlCTRepelLand, ARRAYSIZE( tlCTRepelLand ),
		bits_COND_SEE_ENEMY |
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND,
		bits_SOUND_COMBAT | bits_SOUND_PLAYER | bits_SOUND_DANGER,
		"Repel Land"
	},
};

Task_t tlCTInSmokeSchedule[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_COWER },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_CT_CHOKING },
};

Schedule_t slCTInSmoke[] =
{
	{
		tlCTInSmokeSchedule, ARRAYSIZE( tlCTInSmokeSchedule ),
		bits_COND_HEAVY_DAMAGE,
		0,
		"CTInSmoke"
	},
};

Task_t tlCTFlashedSchedule[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_COWER },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_CT_FLASHED },
};

Schedule_t slCTFlashed[] =
{
	{
		tlCTFlashedSchedule, ARRAYSIZE( tlCTFlashedSchedule ),
		bits_COND_HEAVY_DAMAGE,
		0,
		"CTFlashed"
	},
};

Task_t tlCTSniperAttack[] =
{
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_FAIL },
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_ARM },
	{ TASK_CT_CHECK_FIRE,                      0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_DISARM },
};

Schedule_t slCTSniperAttack[] =
{
	{
		tlCTSniperAttack, ARRAYSIZE( tlCTSniperAttack ),
		bits_COND_ENEMY_OCCLUDED |
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_NEW_ENEMY |
		bits_COND_ENEMY_DEAD,
		0,
		"Sniper Attack"
	},
};

Task_t tlCTSniperTakeShot[] =
{
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_FAIL },
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_RANGE_ATTACK1,                      0 },
};

Schedule_t slCTSniperTakeShot[] =
{
	{
		tlCTSniperTakeShot, ARRAYSIZE( tlCTSniperTakeShot ),
		bits_COND_NEW_ENEMY |
		bits_COND_ENEMY_DEAD,
		0,
		"Sniper Take Shot"
	},
};

Task_t tlCTDuckCoverNode[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_CT_TAKECOVER_FAILED },
	{ TASK_MOVE_TO_SPECIAL_COVER_NODE,         0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
	{ TASK_REMEMBER,                           bits_MEMORY_INCOVER },
	{ TASK_SET_SCHEDULE,                       (float)SCHED_CT_DUCK_NODE_ATTACK },
};

Schedule_t slCTDuckCoverNode[] =
{
	{
		tlCTDuckCoverNode, ARRAYSIZE( tlCTDuckCoverNode ),
		0,
		0,
		"DuckCoverNode"
	},
};

Task_t tlCTDuckNodeAttack[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_PLAY_SEQUENCE_FACE_ENEMY,           (float)ACT_CROUCH },
	{ TASK_WAIT,                               1 },
	{ TASK_PLAY_SEQUENCE_FACE_ENEMY,           (float)ACT_STAND },
	{ TASK_CT_CHECK_FIRE,                      0 },
	{ TASK_RANGE_ATTACK1,                      0 },
	{ TASK_WAIT,                               0.5 },
};

Schedule_t slCTDuckNodeAttack[] =
{
	{
		tlCTDuckNodeAttack, ARRAYSIZE( tlCTDuckNodeAttack ),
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

Task_t tlCTCloseIn[] =
{
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_CT_ELOF_FAIL },
	{ TASK_MOVE_TO_PREFERED_RANGE,             0 },
};

Schedule_t slCTCloseIn[] =
{
	{
		tlCTCloseIn, ARRAYSIZE( tlCTCloseIn ),
		bits_COND_CAN_MELEE_ATTACK1 |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND |
		bits_COND_ENEMY_DEAD,
		0,
		"CloseIn"
	},
};

Task_t tlCTCornerCoverNode[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_CT_TAKECOVER_FAILED },
	{ TASK_MOVE_TO_SPECIAL_COVER_NODE,         0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
	{ TASK_REMEMBER,                           bits_MEMORY_INCOVER },
	{ TASK_SET_SCHEDULE,                       (float)SCHED_CT_CORNER_NODE_ATTACK },
};

Schedule_t slCTCornerCoverNode[] =
{
	{
		tlCTCornerCoverNode, ARRAYSIZE( tlCTCornerCoverNode ),
		0,
		0,
		"CornerCoverNode"
	},
};

Task_t tlCTCornerNodeAttack[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_FACE_ENEMY,                         0 },
	{ TASK_WAIT,                               0.5 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_CT_CORNER_FIRE1 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_CT_CORNER_FIRE2 },
	{ TASK_PLAY_SEQUENCE,                      (float)ACT_IDLE },
};

Schedule_t slCTCornerNodeAttack[] =
{
	{
		tlCTCornerNodeAttack, ARRAYSIZE( tlCTCornerNodeAttack ),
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

Task_t tlCTFiringPause[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_ACTIVITY,                       (float)ACT_IDLE },
	{ TASK_WAIT_RANDOM,                        0.6 },
};

Schedule_t slCTFiringPause[] =
{
	{
		tlCTFiringPause, ARRAYSIZE( tlCTFiringPause ),
		bits_COND_NO_AMMO_LOADED |
		bits_COND_ENEMY_OCCLUDED |
		bits_COND_ENEMY_DEAD |
		bits_COND_SPECIAL1,
		0,
		"Fire Pause"
	},
};

Task_t tlCTFollow[] =
{
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_CT_CANT_FOLLOW },
	{ TASK_MOVE_TO_TARGET_RANGE,               64 },
};

Schedule_t slCTFollow[] =
{
	{
		tlCTFollow, ARRAYSIZE( tlCTFollow ),
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND,
		bits_SOUND_COMBAT | bits_SOUND_DANGER,
		"Follow"
	},
};

Task_t tlCTStopFollowing[] =
{
	{ TASK_CT_FACE_TOSS_DIR,                   0 },
};

Schedule_t slCTStopFollowing[] =
{
	{
		tlCTStopFollowing, ARRAYSIZE( tlCTStopFollowing ),
		0,
		0,
		"StopFollowing"
	},
};

Task_t tlCTFaceTarget[] =
{
	{ TASK_SET_ACTIVITY,                       (float)ACT_IDLE },
	{ TASK_FACE_TARGET,                        0 },
	{ TASK_SET_ACTIVITY,                       (float)ACT_IDLE },
	{ TASK_SET_SCHEDULE,                       (float)SCHED_TARGET_CHASE },
};

Schedule_t slCTFaceTarget[] =
{
	{
		tlCTFaceTarget, ARRAYSIZE( tlCTFaceTarget ),
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_PROVOKED |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND |
		bits_COND_SPECIAL1,
		bits_SOUND_DANGER,
		"FaceTarget"
	},
};

Task_t tlCTMoveAwayFollow[] =
{
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_TARGET_FACE },
	{ TASK_STORE_LASTPOSITION,                 0 },
	{ TASK_MOVE_AWAY_PATH,                     100 },
	{ TASK_WALK_PATH_FOR_UNITS,                100 },
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_SCHEDULE,                       (float)SCHED_TARGET_FACE },
};

Schedule_t slCTMoveAwayFollow[] =
{
	{
		tlCTMoveAwayFollow, ARRAYSIZE( tlCTMoveAwayFollow ),
		0,
		0,
		"MoveAwayFollow"
	},
};

Task_t tlCTIdleEyecontact[] =
{
	{ TASK_TLK_IDEALYAW,                       0 },
	{ TASK_FACE_IDEAL,                         0 },
	{ TASK_TLK_EYECONTACT,                     0 },
};

Schedule_t slCTIdleEyecontact[] =
{
	{
		tlCTIdleEyecontact, ARRAYSIZE( tlCTIdleEyecontact ),
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_NEW_ENEMY |
		bits_COND_SPECIAL1,
		0,
		"CTIdleEyecontact"
	},
};

Task_t tlCTWander[] =
{
	{ TASK_STOP_MOVING,                        0 },
	{ TASK_SET_FAIL_SCHEDULE,                  (float)SCHED_IDLE_STAND },
	{ TASK_WANDER,                             0 },
	{ TASK_WAIT_FOR_MOVEMENT,                  0 },
};

Schedule_t slCTWander[] =
{
	{
		tlCTWander, ARRAYSIZE( tlCTWander ),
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

DEFINE_CUSTOM_SCHEDULES( CCounterTerrorist )
{
	slCTFail,
	slCTCombatFail,
	slCTVictoryDance,
	slCTEstablishLineOfFire,
	slCTFoundEnemy,
	slCTCombatFace,
	slCTSignalSuppress,
	slCTSuppress,
	slCTWaitInCover,
	slCTTakeCover,
	slCTGrenadeCover,
	slCTTossGrenadeCover,
	slCTTakeCoverFromBestSound,
	slCTHideReload,
	slCTSweep,
	slCTRangeAttack1A,
	slCTRangeAttack1B,
	slCTRangeAttack1C,
	slCTRangeAttack2,
	slCTRepel,
	slCTRepelAttack,
	slCTRepelLand,
	slCTInSmoke,
	slCTFlashed,
	slCTSniperAttack,
	slCTSniperTakeShot,
	slCTDuckCoverNode,
	slCTDuckNodeAttack,
	slCTCloseIn,
	slCTRangeAttackMG1,
	slCTRangeAttackMG2,
	slCTCornerNodeAttack,
	slCTCornerCoverNode,
	slCTFiringPause,
	slCTMoveAwayFollow,
	slCTFollow,
	slCTStopFollowing,
	slCTFaceTarget,
	slCTWaitCrouched,
	slCTIdleEyecontact,
	slCTWander,
};

IMPLEMENT_CUSTOM_SCHEDULES( CCounterTerrorist, CSquadMonster );

int CCounterTerrorist::LookupActivity( int activity )
{
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	if ( activity != ACT_IDLE )
		return ::LookupActivity( pmodel, pev, activity );

	switch ( m_ctBehavior )
	{
	case BEHAVIOR_PISTOL:
	case BEHAVIOR_SMG:
	case BEHAVIOR_GRENADER:
		if ( m_MonsterState != MONSTERSTATE_COMBAT )
			return LookupSequence( "pistol_idle1" );
		else
			return LookupSequence( "pistol_combatidle" );
	case BEHAVIOR_LAW:
		return LookupSequence( "LAW_fire_idle" );
	default:
		if ( m_MonsterState == MONSTERSTATE_COMBAT )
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

int CCounterTerrorist::LookupActivityHeaviest( int activity )
{
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	if ( activity != ACT_IDLE )
		return ::LookupActivity( pmodel, pev, activity );

	switch ( m_ctBehavior )
	{
	case BEHAVIOR_PISTOL:
	case BEHAVIOR_SMG:
	case BEHAVIOR_GRENADER:
		return LookupSequence( "pistol_idle1" );
	case BEHAVIOR_LAW:
		return LookupSequence( "LAW_fire_idle" );
	default:
		if ( m_MonsterState == MONSTERSTATE_COMBAT )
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

int CCounterTerrorist::SetActivityPistolBase( Activity NewActivity )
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
		if ( m_MonsterState == MONSTERSTATE_COMBAT )
			iSequence = LookupSequence( "pistol_180L" );
		else
			iSequence = LookupSequence( "pistol_idle1" );
		break;

	case ACT_TURN_RIGHT:
		if ( m_MonsterState == MONSTERSTATE_COMBAT )
			iSequence = LookupSequence( "pistol_180R" );
		else
			iSequence = LookupSequence( "pistol_idle1" );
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
		iSequence = LookupSequence( "pistol_reload" );
		break;

	case ACT_RANGE_ATTACK1:
		if ( m_ctBehavior == BEHAVIOR_SMG )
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
		else if ( m_MonsterState != MONSTERSTATE_COMBAT )
			iSequence = LookupSequence( "pistol_idle1" );
		else if ( m_bStanding )
			iSequence = LookupSequence( "pistol_combatidlle" );
		else
			iSequence = LookupSequence( "pistol_crouching_wait" );
		break;
	}

	return iSequence;
}

int CCounterTerrorist::SetActivitySniperBase( Activity NewActivity )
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

int CCounterTerrorist::SetActivityShotgunBase( Activity NewActivity )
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

int CCounterTerrorist::SetActivityGrenadeBase( Activity NewActivity )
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

int CCounterTerrorist::SetActivityAutomaticBase( Activity NewActivity )
{
	int iSequence = ACTIVITY_NOT_AVAILABLE;
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	switch ( (int)NewActivity )
	{
	case ACT_RANGE_ATTACK1:
		if ( m_ctBehavior == BEHAVIOR_MACHINEGUN )
			iSequence = LookupSequence( "machinegun_fire" );
		else if ( m_bStanding )
			iSequence = LookupSequence( "standing_mp5" );
		else
			iSequence = LookupSequence( "crouching_mp5" );
		break;
	case ACT_RELOAD:
		iSequence = LookupSequence( "reload_mp5" );
		break;
	}

	return iSequence;
}

int CCounterTerrorist::SetActivityLAWBase( Activity NewActivity )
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

	case ACT_WALK:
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

void CCounterTerrorist::SetActivity( Activity NewActivity )
{
	int iSequence = ACTIVITY_NOT_AVAILABLE;
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	switch ( m_ctBehavior )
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
		case ACT_CT_CORNER_FIRE1:
			iSequence = LookupSequence( "pistol_popout_right01" );
			break;
		case ACT_CT_CORNER_FIRE2:
			iSequence = LookupSequence( "pistol_popout_right02" );
			break;
		case ACT_STAND:
			iSequence = LookupSequence( "crouching_2_stand" );
			break;
		case ACT_CT_FLASHED:
			iSequence = LookupSequence( "stunned01" );
			break;
		case ACT_CT_CHOKING:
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

int CCounterTerrorist::GetWeaponEffectSchedule()
{
	if ( m_iWeaponEffectType == ACCESSORY_SMOKEGRENADE && m_bWeaponEffectActive )
	{
		m_iWeaponEffectType = 0;
		m_bWeaponEffectActive = FALSE;
		if ( FOkToSpeak() )
		{
			SayNamedSentence( "CT_INSMOKE", 0.8, ATTN_NORM, 0, m_voicePitch );
			JustSpoke( 6 );
		}
		int iPercent = RANDOM_LONG( 0, 99 );
		if ( iPercent < 60 )
			return SCHED_CT_IN_SMOKE;
		else if ( iPercent < 90 )
			return SCHED_SMALL_FLINCH;
	}
	if ( m_iWeaponEffectType == ACCESSORY_FLASHBANG && m_bWeaponEffectActive )
	{
		m_iWeaponEffectType = 0;
		m_bWeaponEffectActive = FALSE;
		if ( FOkToSpeak() )
		{
			SayNamedSentence( "CT_FLASHED", 0.8, ATTN_NORM, 0, m_voicePitch );
			JustSpoke();
		}
		return SCHED_CT_FLASHED;
	}
	return -1;
}

int CCounterTerrorist::GetFlyingSchedule()
{
	if ( pev->movetype == MOVETYPE_FLY && m_MonsterState != MONSTERSTATE_PRONE )
	{
		if ( pev->flags & FL_ONGROUND )
		{
			pev->takedamage = DAMAGE_YES;
			pev->movetype = MOVETYPE_STEP;
			return SCHED_CT_REPEL_LAND;
		}
		else
		{
			pev->takedamage = DAMAGE_NO;
			return m_MonsterState == MONSTERSTATE_COMBAT ? SCHED_CT_REPEL_ATTACK : SCHED_CT_REPEL;
		}
	}
	return -1;
}

int CCounterTerrorist::GetHearingSchedule()
{
	if ( HasConditions( bits_COND_HEAR_SOUND ) )
	{
		CSound *pSound = PBestSound();
		if ( pSound )
		{
			if ( pSound->m_iType & bits_SOUND_DANGER )
				return SCHED_TAKE_COVER_FROM_BEST_SOUND;
			if ( !HasConditions( bits_COND_SEE_ENEMY ) &&
				 (pSound->m_iType & (bits_SOUND_COMBAT | bits_SOUND_PLAYER)) )
				MakeIdealYaw( pSound->m_vecOrigin );
		}
	}
	return -1;
}

int CCounterTerrorist::GetForcedTargetSchedule()
{
	if ( m_forcedTarget )
	{
		CheckAmmo();
		if ( HasConditions( bits_COND_NO_AMMO_LOADED ) )
			return SCHED_RELOAD;
		if ( RANDOM_LONG( 0, 100 ) > 30 )
			return SCHED_FORCED_TARGET;
		return SCHED_CT_WAIT_FACE_ENEMY;
	}
	return -1;
}

void CCounterTerrorist::HandleSpeaking( int schedule )
{
	if ( !FOkToSpeak() )
		return;
	switch ( schedule )
	{
	case SCHED_STANDOFF:
		if ( RANDOM_LONG( 0, 99 ) > 50 )
		{
			SayNamedSentence( "CT_TAUNT", 0.8, ATTN_NORM, 0, m_voicePitch );
			JustSpoke( 7 );
		}
		break;
	case SCHED_RANGE_ATTACK1:
		if ( RANDOM_LONG( 0, 99 ) > 50 )
		{
			SayNamedSentence( "CT_ATTACK", 0.8, ATTN_NORM, 0, m_voicePitch );
			JustSpoke();
		}
		break;
	case SCHED_RANGE_ATTACK2:
		SayNamedSentence( "CT_THROW", 0.8, ATTN_NORM, 0, m_voicePitch );
		JustSpoke();
		break;
	case SCHED_TAKE_COVER_FROM_BEST_SOUND:
		SayNamedSentence( "CT_GREN", 0.8, ATTN_NORM, 0, m_voicePitch );
		JustSpoke();
		break;
	case SCHED_TAKE_COVER_FROM_ENEMY:
		if ( RANDOM_LONG( 0, 1 ) )
		{
			SayNamedSentence( "CT_COVER", 0.8, ATTN_NORM, 0, m_voicePitch );
			JustSpoke( 5 );
		}
		break;
	case SCHED_CT_CLOSEIN:
		if ( RANDOM_LONG( 0, 1 ) )
		{
			SayNamedSentence( "CT_CHARGE", 0.8, ATTN_NORM, 0, m_voicePitch );
			JustSpoke( 5 );
		}
		break;
	case SCHED_CT_ESTABLISH_LINE_OF_FIRE:
		if ( RANDOM_LONG( 0, 1 ) )
		{
			SayNamedSentence( "CT_MOVING", 0.8, ATTN_NORM, 0, m_voicePitch );
			JustSpoke( 5 );
		}
		break;
	}

	if ( m_hEnemy && m_hEnemy->IsPlayer() && RANDOM_LONG( 0, 99 ) > 75 )
	{
		SayNamedSentence( "CT_MAD", 0.8, ATTN_NORM, 0, m_voicePitch );
		JustSpoke( 6 );
	}
}

Schedule_t *CCounterTerrorist::HandleFollowing()
{
	if ( !m_hEnemy && IsFollowing() )
	{
		if ( !m_hTargetEnt->IsAlive() )
			StopFollowing( FALSE );
		else
			return GetScheduleOfType( SCHED_TARGET_FACE );
	}
	return NULL;
}

Schedule_t *CCounterTerrorist::GetSchedule()
{
	Schedule_t *sched = NULL;
	m_iSentence = -1;
	float distToEnemy = 0;

	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex( 1 ) );
	if ( IsTalking() )
		return GetScheduleOfType( SCHED_IDLE_STAND );

	int flying = GetFlyingSchedule();
	if ( flying != -1 )
		return GetScheduleOfType( flying );

	if ( m_ctBehavior == BEHAVIOR_SNIPERRIFLE )
		LaserGlowOff();

	if ( m_hEnemy )
	{
		distToEnemy = (pev->origin - m_hEnemy->pev->origin).Length2D();
		m_IdealMonsterState = MONSTERSTATE_COMBAT;
	}

	ClearScheduleTableFlags();
	ActivateTableEntry( GetForcedTargetSchedule() );
	ActivateTableEntry( GetWeaponEffectSchedule() );
	ActivateTableEntry( GetFlyingSchedule() );
	ActivateTableEntry( GetHearingSchedule() );

	if ( m_MonsterState != MONSTERSTATE_COMBAT )
	{
		Schedule_t *sched = HandleFollowing();
		if ( sched )
			return sched;

		if ( m_pCine && m_MonsterState == MONSTERSTATE_IDLE )
		{
			m_IdealMonsterState = MONSTERSTATE_SCRIPT;
			return GetScheduleOfType( SCHED_AISCRIPT );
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
	else if ( m_MonsterState == MONSTERSTATE_COMBAT )
	{
		if ( HasConditions( bits_COND_ENEMY_DEAD ) )
		{
			if ( RANDOM_LONG( 0, 99 ) > 66 )
			{
				if ( FOkToSpeak() )
				{
					SayNamedSentence( "CT_KILL", 0.8, ATTN_NORM, 0, m_voicePitch );
					JustSpoke( 3 );
				}
			}
		}

		if ( m_cantMove )
			ActivateTableEntry( SCHED_CT_WAIT_FACE_ENEMY );

		if ( HasConditions( bits_COND_ENEMY_DEAD ) )
			return CSquadMonster::GetSchedule();

		if ( HasConditions( bits_COND_NO_AMMO_LOADED ) )
		{
			ActivateTableEntry( SCHED_CT_COVER_AND_RELOAD );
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
			if ( FOkToSpeak() )
			{
				SayNamedSentence( "CT_ENEMY", 0.8, ATTN_NORM, 0, m_voicePitch );
				JustSpoke();
			}
			ActivateTableEntry( SCHED_CT_ESTABLISH_LINE_OF_FIRE );
			if ( distToEnemy > m_fPreferedRange )
				ActivateTableEntry( SCHED_CT_CLOSEIN );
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
					return GetScheduleOfType( SCHED_CT_FOUND_ENEMY );
				}
			}

			if ( distToEnemy < 128 || m_ctBehavior != BEHAVIOR_GRENADER )
				ActivateTableEntry( SCHED_RANGE_ATTACK1 );

			if ( justShotFlag )
				ActivateTableEntry( SCHED_CT_FIRE_PAUSE );
			justShotFlag = FALSE;

			ActivateTableEntry( SCHED_CT_SNIPER_ATTACK );
			ActivateTableEntry( SCHED_TAKE_COVER_FROM_ENEMY );
			if ( distToEnemy > m_fPreferedRange )
				ActivateTableEntry( SCHED_CT_CLOSEIN );
		}

		if ( HasConditions( bits_COND_CAN_RANGE_ATTACK2 ) )
			ActivateTableEntry( SCHED_RANGE_ATTACK2 );

		if ( HasConditions( bits_COND_ENEMY_OCCLUDED ) )
		{
			ActivateTableEntry( SCHED_CT_SNIPER_TAKESHOT );
			if ( HasConditions( bits_COND_CAN_RANGE_ATTACK2 ) )
				ActivateTableEntry( SCHED_RANGE_ATTACK2 );

			ActivateTableEntry( SCHED_CT_ESTABLISH_LINE_OF_FIRE );
			ActivateTableEntry( SCHED_CT_CLOSEIN );
			ActivateTableEntry( SCHED_STANDOFF );
		}

		if ( !HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) &&
			 (!HasConditions( bits_COND_CAN_MELEE_ATTACK1 ) || scheduleTable[SCHED_MELEE_ATTACK1].percentChance == 0) )
		{
			ActivateTableEntry( SCHED_CT_ESTABLISH_LINE_OF_FIRE );
			if ( distToEnemy > m_fPreferedRange )
				ActivateTableEntry( SCHED_CT_CLOSEIN );
		}

		m_pSpecialCoverNode = HasValidSpecialCoverNode();
		if ( m_pSpecialCoverNode )
		{
			if ( (pev->origin - m_pSpecialCoverNode->m_vecOrigin).Length2D() * 0.75 < distToEnemy )
				ActivateTableEntry( SCHED_CT_SPECIAL_COVER_NODE );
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

Schedule_t *CCounterTerrorist::HandleIdleHeadWatch()
{
	if ( m_flStareTime > gpGlobals->time )
		return NULL;

	if ( HasConditions( bits_COND_SEE_CLIENT ) && RANDOM_LONG( 0, 99 ) > 80 )
	{
		CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex( 1 ) );
		if ( pPlayer && (pPlayer->pev->origin - pev->origin).Length2D() < 256 )
		{
			m_hTalkTarget = pPlayer;
			m_flStopTalkTime = gpGlobals->time + RANDOM_FLOAT( 4, 6 );
			m_flStareTime = gpGlobals->time + 12;
			return slCTIdleEyecontact;
		}
	}
	return NULL;
}

Schedule_t *CCounterTerrorist::GetScheduleOfType( int Type )
{
	if ( Type == SCHED_MELEE_ATTACK1 )
		taskFailCount = 0;

	switch ( Type )
	{
	case SCHED_TARGET_CHASE:
		return slCTFollow;

	case SCHED_CT_CANT_FOLLOW:
		m_bFollowStuck = TRUE;
		return slCTStopFollowing;

	case SCHED_TARGET_FACE:
		return slCTFaceTarget;

	case SCHED_CT_WAIT_CROUCHED:
		return slCTWaitCrouched;

	case SCHED_CT_FIRE_PAUSE:
		return slCTFiringPause;

	case SCHED_CT_CLOSEIN:
		return slCTCloseIn;

	case SCHED_CT_CORNER_NODE_ATTACK:
		return slCTCornerNodeAttack;

	case SCHED_CT_DUCK_NODE_ATTACK:
		return slCTDuckNodeAttack;

	case SCHED_CT_SPECIAL_COVER_NODE:
		if ( m_pSpecialCoverNode->m_nodeType & 1 )
		{
			m_bStanding = TRUE;
			return slCTDuckCoverNode;
		}
		else if ( m_pSpecialCoverNode->m_nodeType & (2 | 4) )
		{
			m_bStanding = TRUE;
			return slCTCornerCoverNode;
		}
		return slCTCornerCoverNode;

	case SCHED_CT_SNIPER_TAKESHOT:
		if ( m_hEnemy )
		{
			LaserGlowOff();
			m_hEnemy = NULL;
		}
		return slCTSniperTakeShot;

	case SCHED_TAKE_COVER_FROM_ENEMY:
	case SCHED_TAKE_COVER_LIGHT_DAMAGE:
	case SCHED_TAKE_COVER_HEAVY_DAMAGE:
		return slCTTakeCover;

	case SCHED_TAKE_COVER_FROM_BEST_SOUND:
		return slCTTakeCoverFromBestSound;

	case SCHED_CT_TAKECOVER_FAILED:
		if ( m_ctBehavior == BEHAVIOR_SNIPERRIFLE )
		{
			if ( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) && scheduleTable[SCHED_CT_SNIPER_ATTACK].percentChance > 0 )
				return GetScheduleOfType( SCHED_CT_SNIPER_ATTACK );
		}
		else
		{
			if ( HasConditions( bits_COND_CAN_MELEE_ATTACK1 ) && scheduleTable[SCHED_MELEE_ATTACK1].percentChance > 0 )
				return GetScheduleOfType( SCHED_MELEE_ATTACK1 );
			if ( HasConditions( bits_COND_CAN_RANGE_ATTACK2 ) && scheduleTable[SCHED_RANGE_ATTACK2].percentChance > 0 )
				return GetScheduleOfType( SCHED_RANGE_ATTACK2 );
			if ( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) && scheduleTable[SCHED_RANGE_ATTACK1].percentChance > 0 )
				return GetScheduleOfType( SCHED_RANGE_ATTACK1 );
			if ( scheduleTable[SCHED_CT_ESTABLISH_LINE_OF_FIRE].percentChance > 0 )
				return GetScheduleOfType( SCHED_CT_ESTABLISH_LINE_OF_FIRE );
			if ( scheduleTable[SCHED_CT_CLOSEIN].percentChance > 0 )
				return GetScheduleOfType( SCHED_CT_CLOSEIN );
		}
		return GetScheduleOfType( SCHED_CT_WAIT_FACE_ENEMY );

	case SCHED_CT_ELOF_FAIL:
		taskFailCount++;
		m_bStanding = TRUE;

		if ( m_ctBehavior == BEHAVIOR_SNIPERRIFLE )
		{
			if ( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) && scheduleTable[SCHED_CT_SNIPER_ATTACK].percentChance > 0 )
				return GetScheduleOfType( SCHED_CT_SNIPER_ATTACK );
		}
		else
		{
			if ( HasConditions( bits_COND_CAN_MELEE_ATTACK1 ) && scheduleTable[SCHED_MELEE_ATTACK1].percentChance > 0 )
				return GetScheduleOfType( SCHED_MELEE_ATTACK1 );
			if ( HasConditions( bits_COND_CAN_RANGE_ATTACK2 ) && scheduleTable[SCHED_RANGE_ATTACK2].percentChance > 0 )
				return GetScheduleOfType( SCHED_RANGE_ATTACK2 );
			if ( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) && scheduleTable[SCHED_RANGE_ATTACK1].percentChance > 0 )
				return GetScheduleOfType( SCHED_RANGE_ATTACK1 );
		}
		if ( taskFailCount > 1 )
		{
			return GetScheduleOfType( SCHED_CT_WAIT_CROUCHED );
		}
		return GetScheduleOfType( SCHED_TAKE_COVER_FROM_ENEMY );

	case SCHED_CT_ESTABLISH_LINE_OF_FIRE:
		if ( m_ctBehavior == BEHAVIOR_SNIPERRIFLE )
			LaserGlowOff();
		return slCTEstablishLineOfFire;

	case SCHED_CT_SNIPER_ATTACK:
		taskFailCount = 0;
		m_bStanding = TRUE;
		return slCTSniperAttack;

	case SCHED_RANGE_ATTACK1:
		taskFailCount = 0;
		if ( m_ctBehavior == BEHAVIOR_PISTOL )
			return slCTRangeAttack1C;

		if ( RANDOM_LONG( 0, 99 ) < 50 && m_ctBehavior != BEHAVIOR_MACHINEGUN )
			return slCTRangeAttack1C;

		if ( m_ctBehavior == BEHAVIOR_MACHINEGUN )
		{
			m_bStanding = TRUE;
			return slCTRangeAttackMG2;
		}

		if ( RANDOM_LONG( 0, 9 ) < 5 )
			m_bStanding = RANDOM_LONG( 0, 1 );
		return m_bStanding ? slCTRangeAttack1B : slCTRangeAttack1A;

	case SCHED_RANGE_ATTACK2:
		return slCTRangeAttack2;

	case SCHED_COMBAT_FACE:
		return slCTCombatFace;

	case SCHED_CT_WAIT_FACE_ENEMY:
		return slCTWaitInCover;

	case SCHED_CT_SWEEP:
		return slCTSweep;

	case SCHED_CT_COVER_AND_RELOAD:
		return slCTHideReload;

	case SCHED_CT_FOUND_ENEMY:
		return slCTFoundEnemy;

	case SCHED_VICTORY_DANCE:
		if ( InSquad() && !IsLeader() )
			return slCTFail;
		return slCTVictoryDance;

	case SCHED_CT_SUPPRESS:
		if ( m_hEnemy->IsPlayer() && m_fFirstEncounter )
		{
			m_fFirstEncounter = FALSE;
			return slCTSignalSuppress;
		}
		return slCTSuppress;

	case SCHED_FAIL:
		if ( m_hEnemy )
			return slCTCombatFail;
		return slCTFail;

	case SCHED_CT_REPEL:
		if ( pev->velocity.z > -128 )
			pev->velocity.z -= 32;
		return slCTRepel;

	case SCHED_CT_REPEL_ATTACK:
		if ( pev->velocity.z > -128 )
			pev->velocity.z -= 32;
		return slCTRepelAttack;

	case SCHED_CT_REPEL_LAND:
		return slCTRepelLand;

	case SCHED_CT_IN_SMOKE:
		return slCTInSmoke;

	case SCHED_CT_FLASHED:
		return slCTFlashed;

	case SCHED_WANDER:
		return slCTWander;

	case SCHED_IDLE_STAND:
		if ( !IsTalking() )
		{
			Schedule_t *sched = HandleIdleHeadWatch();
			if ( sched )
				return sched;
			else
				return CSquadMonster::GetScheduleOfType( Type );
		}
		else
			return slCTIdleEyecontact;
	}
	return CSquadMonster::GetScheduleOfType( Type );
}

class CCounterTerroristRepel : public CBaseMonster
{
public:
	CCounterTerroristRepel() : m_iSkin( 0 ), m_iHead( 0 ), m_classname( 0 ) {}
	virtual void Spawn();
	virtual void Precache();
	void EXPORT RepelUse(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	virtual void KeyValue(KeyValueData *);
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	int m_iSpriteTexture;
	static TYPEDESCRIPTION m_SaveData[];
	int m_iSkin;
	int m_iHead;
	int m_classname;
};

LINK_ENTITY_TO_CLASS( monster_counter_terrorist_repel, CCounterTerroristRepel );
LINK_ENTITY_TO_CLASS( monster_ct_repel, CCounterTerroristRepel );

TYPEDESCRIPTION CCounterTerroristRepel::m_SaveData[] =
{
	DEFINE_FIELD( CCounterTerroristRepel, m_iSkin, FIELD_INTEGER ),
	DEFINE_FIELD( CCounterTerroristRepel, m_iHead, FIELD_INTEGER ),
	DEFINE_FIELD( CCounterTerroristRepel, m_classname, FIELD_STRING ),
};

IMPLEMENT_SAVERESTORE( CCounterTerroristRepel, CBaseMonster )

void CCounterTerroristRepel::Spawn( void )
{
	Precache( );
	pev->solid = SOLID_NOT;

	SetUse( &CCounterTerroristRepel::RepelUse );
}

void CCounterTerroristRepel::KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq( pkvd->szKeyName, "repelskin" ) )
	{
		m_iSkin = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "repelhead" ) )
	{
		m_iHead = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "monstertype" ) )
	{
		m_classname = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseMonster::KeyValue( pkvd );
}

void CCounterTerroristRepel::Precache( void )
{
	if ( !m_classname )
		m_classname = ALLOC_STRING( "monster_ct_sas_mp5" );
	UTIL_PrecacheOther( STRING( m_classname ) );
	PRECACHE_SOUND( "common/body_zipdrop.wav" );
	PRECACHE_SOUND( "common/body_ziploop.wav" );
	m_iSpriteTexture = PRECACHE_MODEL( "sprites/rope.spr" );
}

void CCounterTerroristRepel::RepelUse ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	TraceResult tr;
	UTIL_TraceLine( pev->origin, pev->origin + Vector( 0, 0, -4096.0), dont_ignore_monsters, ENT(pev), &tr);

	CBaseEntity *pEntity;
	edict_t *pent = CREATE_NAMED_ENTITY( m_classname );
	if ( FNullEnt( pent ) )
	{
		ALERT( at_console, "NULL Ent in Create!\n" );
		return;
	}

	pEntity = Instance( pent );
	CCounterTerrorist *pCT = (CCounterTerrorist *)pEntity->MyMonsterPointer();
	pEntity->pev->owner = NULL;
	pEntity->pev->origin = pev->origin;
	pEntity->pev->angles = pev->angles;
	pCT->m_head = m_iHead;
	DispatchSpawn( pEntity->edict() );

	pCT->pev->health = 200;
	pCT->pev->movetype = MOVETYPE_FLY;
	pCT->pev->velocity = Vector( 0, 0, RANDOM_FLOAT( -196, -128 ) );
	pCT->pev->skin = m_iSkin;
	pCT->SetActivity( ACT_GLIDE );

	pCT->m_vecLastPosition = tr.vecEndPos;

	CBeam *pBeam = CBeam::BeamCreate( "sprites/rope.spr", 10 );
	pBeam->PointEntInit( pev->origin + Vector(0,0,112), pCT->entindex() );
	pBeam->SetFlags( BEAM_FSOLID );
	pBeam->SetColor( 255, 255, 255 );
	pBeam->SetThink( &CBeam::SUB_Remove );
	pBeam->pev->nextthink = gpGlobals->time + -4096.0 * tr.flFraction / pCT->pev->velocity.z + 0.5;

	UTIL_Remove( this );
}

class CDeadCT : public CBaseMonster
{
public:
	virtual void Spawn();
	virtual int Classify() { return CLASS_HUMAN_MILITARY; }
	virtual void KeyValue(KeyValueData *);

	int m_iPose;
	static char *m_szPoses[3];
};

LINK_ENTITY_TO_CLASS( monster_ct_dead, CDeadCT );

char *CDeadCT::m_szPoses[] =
{
	"deadstomach",
	"deadside",
	"deadsitting"
};

void CDeadCT::KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "pose"))
	{
		m_iPose = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else
		CBaseMonster::KeyValue( pkvd );
}

void CDeadCT::Spawn( void )
{
	PRECACHE_MODEL("models/hgrunt.mdl");
	SET_MODEL(ENT(pev), "models/hgrunt.mdl");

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

	switch( pev->body )
	{
	case 0:
		pev->body = 0;
		pev->skin = 0;
		SetBodygroup( 1, 0 );
		SetBodygroup( 2, 0 );
		break;
	case 1:
		pev->body = 0;
		pev->skin = 0;
		SetBodygroup( 1, 1 );
		SetBodygroup( 2, 0 );
		break;
	case 2:
		pev->body = 0;
		pev->skin = 0;
		SetBodygroup( 1, 0 );
		SetBodygroup( 2, 8 );
		break;
	case 3:
		pev->body = 0;
		pev->skin = 0;
		SetBodygroup( 1, 1 );
		SetBodygroup( 2, 8 );
		break;
	}

	MonsterInitDead();
}

void CCounterTerrorist::InitScheduleTable( void )
{
	for ( int i = 0; i < LAST_CUSTOM_SCHEDULE; i++ )
	{
		scheduleTable[i].activeFlag = 0;
		scheduleTable[i].percentChance = 1;
	}
}

void CCounterTerrorist::ClearScheduleTableFlags( void )
{
	for ( int i = 0; i < LAST_CUSTOM_SCHEDULE; i++ )
		scheduleTable[i].activeFlag = 0;
}

bool CCounterTerrorist::ValidateActivation( int entry )
{
	switch ( entry )
	{
	case SCHED_TAKE_COVER_FROM_ENEMY:
	case SCHED_CT_ESTABLISH_LINE_OF_FIRE:
	case SCHED_CT_SPECIAL_COVER_NODE:
	case SCHED_CT_CLOSEIN:
		if ( m_cantMove )
			return false;
		break;
	}

	return true;
}

void CCounterTerrorist::ActivateTableEntry( int entry )
{
	if ( !ValidateActivation( entry ) )
		return;

	// The original check includes the sentinel index. Callers supply a schedule.
	if ( entry < 0 || entry > LAST_CUSTOM_SCHEDULE )
		return;

	scheduleTable[entry].activeFlag = 1;
}

int CCounterTerrorist::GetScheduleFromTable( void )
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

int CCounterTerrorist::GetBehaviorType( void )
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
	if ( strstr( STRING( pev->classname ), "grenader" ) )
		return BEHAVIOR_GRENADER;
	if ( strstr( STRING( pev->classname ), "mp5" ) )
		return BEHAVIOR_MP5;

	if ( m_behaviorType == 1 )
		return BEHAVIOR_SNIPERRIFLE;
	return BEHAVIOR_MP5;
}

void CCounterTerrorist::StopFollowing( BOOL clearSchedule )
{
	if ( IsFollowing() )
	{
		if ( m_movementGoal == MOVEGOAL_TARGETENT )
			RouteClear();
		m_hTargetEnt = NULL;
		if ( clearSchedule )
			ClearSchedule();
		if ( m_hEnemy != NULL )
			m_IdealMonsterState = MONSTERSTATE_COMBAT;
	}
}

void CCounterTerrorist::StartFollowing( CBaseEntity *pLeader )
{
	if ( m_hEnemy != NULL )
		m_IdealMonsterState = MONSTERSTATE_ALERT;
	m_hTargetEnt = pLeader;
	// Equivalent to ClearConditions. This form recovers Scout's clone names.
	m_afConditions &= ~bits_COND_SPECIAL1;
	ClearSchedule();
}

BOOL CCounterTerrorist::CanFollow()
{
	if ( !IsAlive() )
		return FALSE;
	return !IsFollowing();
}

void CCounterTerrorist::FollowerUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( m_MonsterState == MONSTERSTATE_SCRIPT )
		return;

	CBaseEntity *pPlayer = CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex( 1 ) );
	if ( !pPlayer )
		return;

	if ( m_useTarget )
	{
		if ( !FStrEq( STRING( m_useTarget ), "none" ) )
			FireTargets( STRING( m_useTarget ), pActivator, this, useType, value );
		return;
	}

	if ( pev->spawnflags & SF_MONSTER_PREDISASTER )
	{
		DeclineFollowing();
		return;
	}
	if ( CanFollow() )
	{
		if ( m_afMemory & bits_MEMORY_PROVOKED )
			ALERT( at_console, "I'm not following you, you evil person!\n" );
		else
		{
			LimitFollowers( pPlayer, 1 );
			StartFollowing( pPlayer );
			SayNamedSentence( "CT_OK", 0.8, ATTN_NORM, 0, m_voicePitch );
		}
	}
	else
	{
		StopFollowing( TRUE );
		SayNamedSentence( "CT_WAIT", 0.8, ATTN_NORM, 0, m_voicePitch );
	}
}

void CCounterTerrorist::LimitFollowers( CBaseEntity *pPlayer, int maxFollowers )
{
}

class CCounterTerroristSwat : public CCounterTerrorist
{
public:
	virtual void Precache();
	virtual void SpawnInit();
};

LINK_ENTITY_TO_CLASS( monster_counter_terrorist_swat, CCounterTerroristSwat );
LINK_ENTITY_TO_CLASS( monster_ct_swat, CCounterTerroristSwat );
LINK_ENTITY_TO_CLASS( monster_ct_swat_pistol, CCounterTerroristSwat );
LINK_ENTITY_TO_CLASS( monster_ct_swat_shotgun, CCounterTerroristSwat );
LINK_ENTITY_TO_CLASS( monster_ct_swat_assaultrifle, CCounterTerroristSwat );
LINK_ENTITY_TO_CLASS( monster_ct_swat_machinegun, CCounterTerroristSwat );
LINK_ENTITY_TO_CLASS( monster_ct_swat_sniperrifle, CCounterTerroristSwat );
LINK_ENTITY_TO_CLASS( monster_ct_swat_law, CCounterTerroristSwat );
LINK_ENTITY_TO_CLASS( monster_ct_swat_smg, CCounterTerroristSwat );
LINK_ENTITY_TO_CLASS( monster_ct_swat_grenader, CCounterTerroristSwat );
LINK_ENTITY_TO_CLASS( monster_ct_swat_mp5, CCounterTerroristSwat );

void CCounterTerroristSwat::Precache( void )
{
	if ( !pev->model )
		PRECACHE_MODEL( "models/seal.mdl" );
	else
		PRECACHE_MODEL( (char *)STRING( pev->model ) );

	CCounterTerrorist::Precache();
}

class CCounterTerroristGIGN : public CCounterTerrorist
{
public:
	virtual void Precache();
	virtual void SpawnInit();
};

LINK_ENTITY_TO_CLASS( monster_counter_terrorist_gign, CCounterTerroristGIGN );
LINK_ENTITY_TO_CLASS( monster_ct_gign, CCounterTerroristGIGN );
LINK_ENTITY_TO_CLASS( monster_ct_gign_pistol, CCounterTerroristGIGN );
LINK_ENTITY_TO_CLASS( monster_ct_gign_shotgun, CCounterTerroristGIGN );
LINK_ENTITY_TO_CLASS( monster_ct_gign_assaultrifle, CCounterTerroristGIGN );
LINK_ENTITY_TO_CLASS( monster_ct_gign_machinegun, CCounterTerroristGIGN );
LINK_ENTITY_TO_CLASS( monster_ct_gign_sniperrifle, CCounterTerroristGIGN );
LINK_ENTITY_TO_CLASS( monster_ct_gign_law, CCounterTerroristGIGN );
LINK_ENTITY_TO_CLASS( monster_ct_gign_smg, CCounterTerroristGIGN );
LINK_ENTITY_TO_CLASS( monster_ct_gign_grenader, CCounterTerroristGIGN );
LINK_ENTITY_TO_CLASS( monster_ct_gign_mp5, CCounterTerroristGIGN );

void CCounterTerroristGIGN::Precache( void )
{
	if ( !pev->model )
		PRECACHE_MODEL( "models/gign.mdl" );
	else
		PRECACHE_MODEL( (char *)STRING( pev->model ) );

	CCounterTerrorist::Precache();
}

class CCounterTerroristGSG9 : public CCounterTerrorist
{
public:
	virtual void Precache();
	virtual void SpawnInit();
};

LINK_ENTITY_TO_CLASS( monster_counter_terrorist_gsg9, CCounterTerroristGSG9 );
LINK_ENTITY_TO_CLASS( monster_ct_gsg9, CCounterTerroristGSG9 );
LINK_ENTITY_TO_CLASS( monster_ct_gsg9_pistol, CCounterTerroristGSG9 );
LINK_ENTITY_TO_CLASS( monster_ct_gsg9_shotgun, CCounterTerroristGSG9 );
LINK_ENTITY_TO_CLASS( monster_ct_gsg9_assaultrifle, CCounterTerroristGSG9 );
LINK_ENTITY_TO_CLASS( monster_ct_gsg9_machinegun, CCounterTerroristGSG9 );
LINK_ENTITY_TO_CLASS( monster_ct_gsg9_sniperrifle, CCounterTerroristGSG9 );
LINK_ENTITY_TO_CLASS( monster_ct_gsg9_law, CCounterTerroristGSG9 );
LINK_ENTITY_TO_CLASS( monster_ct_gsg9_smg, CCounterTerroristGSG9 );
LINK_ENTITY_TO_CLASS( monster_ct_gsg9_grenader, CCounterTerroristGSG9 );
LINK_ENTITY_TO_CLASS( monster_ct_gsg9_mp5, CCounterTerroristGSG9 );

void CCounterTerroristGSG9::Precache( void )
{
	if ( !pev->model )
		PRECACHE_MODEL( "models/gsg9.mdl" );
	else
		PRECACHE_MODEL( (char *)STRING( pev->model ) );

	CCounterTerrorist::Precache();
}

class CCounterTerroristSpetsnaz : public CCounterTerrorist
{
public:
	virtual void Precache();
	virtual void SpawnInit();
};

LINK_ENTITY_TO_CLASS( monster_counter_terrorist_spetsnaz, CCounterTerroristSpetsnaz );
LINK_ENTITY_TO_CLASS( monster_ct_spetsnaz, CCounterTerroristSpetsnaz );
LINK_ENTITY_TO_CLASS( monster_ct_spetsnaz_pistol, CCounterTerroristSpetsnaz );
LINK_ENTITY_TO_CLASS( monster_ct_spetsnaz_shotgun, CCounterTerroristSpetsnaz );
LINK_ENTITY_TO_CLASS( monster_ct_spetsnaz_assaultrifle, CCounterTerroristSpetsnaz );
LINK_ENTITY_TO_CLASS( monster_ct_spetsnaz_machinegun, CCounterTerroristSpetsnaz );
LINK_ENTITY_TO_CLASS( monster_ct_spetsnaz_sniperrifle, CCounterTerroristSpetsnaz );
LINK_ENTITY_TO_CLASS( monster_ct_spetsnaz_law, CCounterTerroristSpetsnaz );
LINK_ENTITY_TO_CLASS( monster_ct_spetsnaz_smg, CCounterTerroristSpetsnaz );
LINK_ENTITY_TO_CLASS( monster_ct_spetsnaz_grenader, CCounterTerroristSpetsnaz );
LINK_ENTITY_TO_CLASS( monster_ct_spetsnaz_mp5, CCounterTerroristSpetsnaz );

void CCounterTerroristSpetsnaz::Precache( void )
{
	if ( !pev->model )
		PRECACHE_MODEL( "models/spetsnaz.mdl" );
	else
		PRECACHE_MODEL( (char *)STRING( pev->model ) );

	CCounterTerrorist::Precache();
}

class CCounterTerroristSAS : public CCounterTerrorist
{
public:
	virtual void Precache();
	virtual void SpawnInit();
};

LINK_ENTITY_TO_CLASS( monster_counter_terrorist_sas, CCounterTerroristSAS );
LINK_ENTITY_TO_CLASS( monster_ct_sas, CCounterTerroristSAS );
LINK_ENTITY_TO_CLASS( monster_ct_sas_pistol, CCounterTerroristSAS );
LINK_ENTITY_TO_CLASS( monster_ct_sas_shotgun, CCounterTerroristSAS );
LINK_ENTITY_TO_CLASS( monster_ct_sas_assaultrifle, CCounterTerroristSAS );
LINK_ENTITY_TO_CLASS( monster_ct_sas_machinegun, CCounterTerroristSAS );
LINK_ENTITY_TO_CLASS( monster_ct_sas_sniperrifle, CCounterTerroristSAS );
LINK_ENTITY_TO_CLASS( monster_ct_sas_law, CCounterTerroristSAS );
LINK_ENTITY_TO_CLASS( monster_ct_sas_smg, CCounterTerroristSAS );
LINK_ENTITY_TO_CLASS( monster_ct_sas_grenader, CCounterTerroristSAS );
LINK_ENTITY_TO_CLASS( monster_ct_sas_mp5, CCounterTerroristSAS );

void CCounterTerroristSAS::Precache( void )
{
	if ( !pev->model )
		PRECACHE_MODEL( "models/sas.mdl" );
	else
		PRECACHE_MODEL( (char *)STRING( pev->model ) );

	CCounterTerrorist::Precache();
}

// The grouping of these overrides is inferred from Scout emission order.
void CCounterTerroristGSG9::SpawnInit( void )
{
	if ( !pev->model )
		SET_MODEL( ENT(pev), "models/gsg9.mdl" );
	else
		SET_MODEL( ENT(pev), STRING( pev->model ) );

	m_ctType = CT_GSG9;
	if ( !m_language )
		m_language = ALLOC_STRING( "GE" );
}

void CCounterTerroristGIGN::SpawnInit( void )
{
	if ( !pev->model )
		SET_MODEL( ENT(pev), "models/gign.mdl" );
	else
		SET_MODEL( ENT(pev), STRING( pev->model ) );

	m_ctType = CT_GIGN;
	if ( !m_language )
		m_language = ALLOC_STRING( "FR" );
}

void CCounterTerroristSwat::SpawnInit( void )
{
	if ( !pev->model )
		SET_MODEL( ENT(pev), "models/seal.mdl" );
	else
		SET_MODEL( ENT(pev), STRING( pev->model ) );

	m_ctType = CT_SWAT;
	if ( !m_language )
		m_language = ALLOC_STRING( "AM" );
}

void CCounterTerroristSAS::SpawnInit( void )
{
	if ( !pev->model )
		SET_MODEL( ENT(pev), "models/sas.mdl" );
	else
		SET_MODEL( ENT(pev), STRING( pev->model ) );

	m_ctType = CT_SAS;
	if ( !m_language )
		m_language = ALLOC_STRING( "BR" );
}

void CCounterTerroristSpetsnaz::SpawnInit( void )
{
	if ( !pev->model )
		SET_MODEL( ENT(pev), "models/spetsnaz.mdl" );
	else
		SET_MODEL( ENT(pev), STRING( pev->model ) );

	m_ctType = CT_SPETSNAZ;
	if ( !m_language )
		m_language = ALLOC_STRING( "RU" );
}
