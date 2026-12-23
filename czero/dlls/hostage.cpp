#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "hostage_localnav.h"
#include "gamerules.h"
#include "hostage.h"
#include "monsters.h"
#include "animation.h"
#include "game.h"

int g_iHostageNumber;

LINK_ENTITY_TO_CLASS( monster_hostage, CHostage );
LINK_ENTITY_TO_CLASS( hostage_entity, CHostage );

TYPEDESCRIPTION CHostage::m_SaveData[] =
{
	DEFINE_FIELD( CHostage, m_bTouched, FIELD_BOOLEAN ),
	DEFINE_FIELD( CHostage, m_bRescueMe, FIELD_BOOLEAN ),
	DEFINE_FIELD( CHostage, m_rescued, FIELD_BOOLEAN ),
	DEFINE_FIELD( CHostage, m_flFlinchTime, FIELD_FLOAT ),
	DEFINE_FIELD( CHostage, m_flNextChange, FIELD_FLOAT ),
	DEFINE_FIELD( CHostage, m_flMarkPosition, FIELD_FLOAT ),
	DEFINE_FIELD( CHostage, m_State, FIELD_INTEGER ),
	DEFINE_FIELD( CHostage, m_vStart, FIELD_VECTOR ),
	DEFINE_FIELD( CHostage, m_vStartAngles, FIELD_VECTOR ),
	DEFINE_ARRAY( CHostage, m_vPathToFollow, FIELD_VECTOR, 20 ),
	DEFINE_FIELD( CHostage, m_voicePitch, FIELD_INTEGER ),
	DEFINE_FIELD( CHostage, m_target, FIELD_CLASSPTR ),
	DEFINE_FIELD( CHostage, nTargetNode, FIELD_INTEGER ),
	DEFINE_ARRAY( CHostage, vecNodes, FIELD_VECTOR, 100 ),
	DEFINE_FIELD( CHostage, m_hStoppedTargetEnt, FIELD_EHANDLE ),
	DEFINE_FIELD( CHostage, m_flNextFullThink, FIELD_FLOAT ),
	DEFINE_FIELD( CHostage, m_flPathCheckInterval, FIELD_FLOAT ),
	DEFINE_FIELD( CHostage, m_flLastPathCheck, FIELD_FLOAT ),
	DEFINE_FIELD( CHostage, m_nPathNodes, FIELD_INTEGER ),
	DEFINE_FIELD( CHostage, m_fHasPath, FIELD_BOOLEAN ),
	DEFINE_FIELD( CHostage, m_flPathCheckInterval, FIELD_FLOAT ),
	DEFINE_FIELD( CHostage, m_rescueTarget, FIELD_STRING ),
	DEFINE_FIELD( CHostage, m_rescueAnim, FIELD_STRING ),
	DEFINE_FIELD( CHostage, m_noAutoRemove, FIELD_BOOLEAN ),
	DEFINE_FIELD( CHostage, m_iHostageIndex, FIELD_INTEGER ),
	DEFINE_FIELD( CHostage, m_vOldPos, FIELD_VECTOR ),
	DEFINE_FIELD( CHostage, m_flNextRadarTime, FIELD_FLOAT ),
	DEFINE_FIELD( CHostage, m_Activity, FIELD_INTEGER ),
	DEFINE_FIELD( CHostage, m_flPathAcquired, FIELD_FLOAT ),
	DEFINE_FIELD( CHostage, m_flNextPainTime, FIELD_TIME ),
};

void CHostage::Spawn( void )
{
	if ( !FStringNull( pev->model ) )
	{
		if ( strstr( STRING( pev->model ), "us_gal" ) )
			m_femaleFlag = TRUE;
		if ( strstr( STRING( pev->model ), "schoolgirl" ) )
			m_femaleFlag = TRUE;
	}

	Precache();

	pev->classname = MAKE_STRING( "monster_hostage" );
	pev->movetype = MOVETYPE_STEP;
	pev->solid = SOLID_SLIDEBOX;
	pev->takedamage = DAMAGE_YES;
	pev->flags |= FL_MONSTER;
	pev->deadflag = DEAD_NO;
	pev->max_health = 100;
	pev->health = pev->max_health;
	pev->gravity = 1;
	pev->view_ofs = Vector( 0, 0, 12 );
	pev->velocity = Vector( 0, 0, 0 );

	m_flNextPainTime = gpGlobals->time;

	if ( pev->spawnflags & SF_MONSTER_HITMONSTERCLIP )
		pev->flags |= FL_MONSTERCLIP;
	if ( pev->skin < 0 )
		pev->skin = 0;
	if ( m_head > 0 )
		pev->body = m_head;

	if ( pev->model )
		SET_MODEL( edict(), STRING( pev->model ) );
	else
		SET_MODEL( edict(), "models/npc-scientist.mdl" );

	SetActivity( ACT_IDLE );
	m_State = STAND;
	m_flNextChange = 0;
	m_hTargetEnt = NULL;
	m_hStoppedTargetEnt = NULL;
	m_flFlinchTime = 0;
	m_vPathToFollow[0] = Vector( 0, 0, 0 );
	m_bRescueMe = FALSE;
	m_rescued = FALSE;

	UTIL_SetSize( pev, Vector(-10, -10, 0), Vector(10, 10, 62) );
	UTIL_MakeVectors( pev->v_angle );
	SetBoneController( 0, UTIL_VecToYaw( gpGlobals->v_forward ) );

	DROP_TO_FLOOR( edict() );
	MonsterInit();
	SetThink( &CHostage::IdleThink );
	SetUse( &CHostage::FollowUse );
	pev->nextthink = gpGlobals->time + RANDOM_FLOAT( 0.1, 0.2 );
	m_flNextFullThink = gpGlobals->time + RANDOM_FLOAT( 0.1, 0.2 );

	m_vStart = pev->origin;
	m_vStartAngles = pev->angles;
	m_vOldPos = Vector( 9999, 9999, 9999 );
	m_iHostageIndex = ++g_iHostageNumber;
	m_flNextRadarTime = gpGlobals->time + RANDOM_FLOAT( 0, 1 );

	nTargetNode = -1;
	m_fHasPath = FALSE;
	m_flLastPathCheck = -1;
	m_flPathAcquired = -1;
	m_flPathCheckInterval = 0.1;
	m_LocalNav = new CLocalNav( this );

	m_voicePitch = 100;
	if ( !m_language )
		m_language = ALLOC_STRING( "AM" );
}

void CHostage::KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq( pkvd->szKeyName, "rescuetarget" ) )
	{
		m_rescueTarget = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	if ( FStrEq( pkvd->szKeyName, "rescueanim" ) )
	{
		m_rescueAnim = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	if ( FStrEq( pkvd->szKeyName, "noautoremove" ) )
	{
		m_noAutoRemove = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseMonster::KeyValue( pkvd );
}

void CHostage::Restart( void )
{
	CLocalNav::Reset();
}

void CHostage::Precache( void )
{
	if ( pev->model )
		PRECACHE_MODEL( (char *)STRING( pev->model ) );
	else
		PRECACHE_MODEL( "models/npc-scientist.mdl" );
	PRECACHE_MODEL( "sprites/smoke.spr" );
}

int CHostage::Save( CSave &save )
{
	if ( !CBaseMonster::Save( save ) )
		return 0;
	int status = save.WriteFields( "CHostage", this, m_SaveData, ARRAYSIZE( m_SaveData ) );
	return status;
}

int CHostage::Restore( CRestore &restore )
{
	if ( !CBaseMonster::Restore( restore ) )
		return 0;
	int status = restore.ReadFields( "CHostage", this, m_SaveData, ARRAYSIZE( m_SaveData ) );
	m_LocalNav = new CLocalNav( this );
	return status;
}

void CHostage::SetActivity( int act )
{
	int sequence;

	if ( m_Activity == act )
		return;

	sequence = LookupActivity( act );
	if ( sequence == ACTIVITY_NOT_AVAILABLE )
		return;
	if ( sequence != pev->sequence )
	{
		if ( (m_Activity != ACT_WALK && m_Activity != ACT_RUN) || (act != ACT_WALK && act != ACT_RUN) )
			pev->frame = 0;
		pev->sequence = sequence;
	}
	m_Activity = act;
	ResetSequenceInfo();
}

void CHostage::SetYawSpeed( void )
{
	int ys;
	switch ( m_Activity )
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

Schedule_t *CHostage::GetSchedule( void )
{
	return GetScheduleOfType( SCHED_IDLE_STAND );
}

void CHostage::IdleThink( void )
{
	CBaseMonster::MonsterThink();
	CHostageRescue *pSpot = NULL;

	if ( m_rescued )
		return;

	if ( pev->deadflag == DEAD_DEAD )
	{
		UTIL_SetSize( pev, Vector( 0, 0, 0 ), Vector( 0, 0, 0 ) );
		return;
	}

	if ( m_hTargetEnt )
	{
		if ( m_hTargetEnt->pev->deadflag != DEAD_NO )
		{
			m_State = STAND;
			m_hTargetEnt = NULL;
		}
	}

	if ( m_hTargetEnt )
	{
		CBasePlayer *player = GetClassPtr( (CBasePlayer *)m_hTargetEnt->pev );
		if ( player->m_iTeam == CT )
		{
			if ( !((CHalfLifeRules *)g_pGameRules)->m_bMapHasRescueZone )
			{
				pSpot = (CHostageRescue *)UTIL_FindEntityByClassname( pSpot, "info_hostage_rescue" );
				while ( pSpot )
				{
					if ( (pSpot->pev->origin - pev->origin).Length() < 256 )
					{
						m_bRescueMe = TRUE;
						break;
					}
					pSpot = (CHostageRescue *)UTIL_FindEntityByClassname( pSpot, "info_hostage_rescue" );
				}
			}

			if ( m_bRescueMe && !m_rescued )
			{
				if ( m_rescueTarget )
					FireTargets( STRING( m_rescueTarget ), this, this, USE_TOGGLE, 0 );

				// The i386 game assumes a rescue point even if the flag was already set.
				if ( !pSpot->quiet )
					SayNamedSentence( "H_THANK", 1.0, ATTN_NORM, 0, m_voicePitch );

				if ( m_noAutoRemove )
				{
					m_bRescueMe = FALSE;
					m_hTargetEnt = NULL;
				}
				else if ( m_rescueAnim )
				{
					pev->sequence = LookupSequence( STRING( m_rescueAnim ) );
					m_bRescueMe = FALSE;
					m_hTargetEnt = NULL;
				}
				else
				{
					pev->effects |= EF_NODRAW;
					Remove();
				}

				((CHalfLifeRules *)g_pGameRules)->m_iHostagesRescued++;
				m_rescued = TRUE;
				m_idleAnim = 0;
				SetActivity( ACT_IDLE );
				m_IdealMonsterState = MONSTERSTATE_IDLE;
				return;
			}
		}
	}

	DoFollow();

	if ( gpGlobals->time >= m_flFlinchTime )
	{
		if ( pev->velocity.Length() > 160 )
			SetActivity( ACT_RUN );
		else if ( pev->velocity.Length() >= 1 )
			SetActivity( ACT_WALK );
		else
			SetActivity( ACT_IDLE );
	}
}

void CHostage::Remove( void )
{
	pev->movetype = MOVETYPE_NONE;
	pev->solid = SOLID_NOT;
	pev->takedamage = DAMAGE_NO;
	UTIL_SetSize( pev, Vector(0, 0, 0), Vector(0, 0, 0) );
	pev->nextthink = -1;
	m_flNextFullThink = -1;
}

void CHostage::RePosition( void )
{
	pev->health = pev->max_health;
	pev->movetype = MOVETYPE_STEP;
	pev->solid = SOLID_SLIDEBOX;
	pev->takedamage = DAMAGE_YES;
	pev->deadflag = DEAD_NO;
	pev->velocity = Vector( 0, 0, 0 );
	pev->angles = m_vStartAngles;
	pev->effects &= ~EF_NODRAW;
	m_hTargetEnt = NULL;
	m_hStoppedTargetEnt = NULL;
	m_bTouched = FALSE;
	m_bRescueMe = FALSE;
	m_flNextRadarTime = 0;
	m_vOldPos = Vector( 9999, 9999, 9999 );

	UTIL_SetOrigin( pev, m_vStart );
	UTIL_SetSize( pev, Vector(-10, -10, 0), Vector(10, 10, 62) );
	DROP_TO_FLOOR( edict() );
	SetActivity( ACT_IDLE );

	SetThink( &CHostage::IdleThink );
	pev->nextthink = gpGlobals->time + RANDOM_FLOAT( 0.1, 0.2 );
	m_flNextFullThink = gpGlobals->time + RANDOM_FLOAT( 0.1, 0.2 );
	nTargetNode = -1;
	m_fHasPath = FALSE;
	m_flLastPathCheck = -1;
	m_flPathAcquired = -1;
	m_flPathCheckInterval = 0.1;
}

int CHostage::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	float flActualDamage = GetModifiedDamage( flDamage, m_LastHitGroup );
	CBasePlayer *pAttacker = NULL;

	if ( flActualDamage > pev->health )
		flActualDamage = pev->health;
	pev->health -= flActualDamage;

	PlayPainSound();

	if ( pevAttacker )
	{
		CBaseEntity *pAttackingEnt = GetClassPtr( (CBaseEntity *)pevAttacker );
		if ( pAttackingEnt->IsPlayer() )
			pAttacker = GetClassPtr( (CBasePlayer *)pevAttacker );
	}

	if ( pev->health <= 0 )
	{
		pev->health = 0;
		pev->movetype = MOVETYPE_TOSS;
		pev->flags &= ~FL_ONGROUND;
		SetDeathActivity();
		SayNamedSentence( "H_DEATH", 1.0, ATTN_NORM, 0, m_voicePitch );
		pev->takedamage = DAMAGE_NO;
		pev->deadflag = DEAD_DEAD;
		pev->solid = SOLID_NOT;
		pev->nextthink = gpGlobals->time + 3;
		FCheckAITrigger();
		SetThink( &CHostage::Remove );
		return 0;
	}

	SetFlinchActivity();

	if ( pAttacker )
	{
		if ( !(pAttacker->m_flDisplayHistory & (1 << 5)) )
			pAttacker->m_flDisplayHistory |= (1 << 5);
		return 1;
	}

	return 0;
}

float CHostage::GetModifiedDamage( float flDamage, int nHitGroup )
{
	switch ( nHitGroup )
	{
	case HITGROUP_GENERIC: flDamage *= 1.75; break;
	case HITGROUP_HEAD: flDamage *= 2.5; break;
	case HITGROUP_CHEST: flDamage *= 1.5; break;
	case HITGROUP_STOMACH: flDamage *= 1.75; break;
	case HITGROUP_LEFTARM: flDamage *= 0.75; break;
	case HITGROUP_RIGHTARM: flDamage *= 0.75; break;
	case HITGROUP_LEFTLEG: flDamage *= 0.6; break;
	case HITGROUP_RIGHTLEG: flDamage *= 0.6; break;
	default: flDamage *= 1.5; break;
	}
	return flDamage;
}

void CHostage::PlayPainSound( void )
{
	if ( gpGlobals->time > m_flNextPainTime )
	{
		SayNamedSentence( "H_PAIN", 1.0, ATTN_NORM, 0, m_voicePitch );
		m_flNextPainTime = gpGlobals->time + 1;
	}
}

void CHostage::SetFlinchActivity( void )
{
	m_flFlinchTime = gpGlobals->time + 0.75;
	switch ( m_LastHitGroup )
	{
	case HITGROUP_GENERIC:	SetActivity( ACT_SMALL_FLINCH ); break;
	case HITGROUP_HEAD:	SetActivity( ACT_SMALL_FLINCH ); break;
	case HITGROUP_CHEST:	SetActivity( ACT_SMALL_FLINCH ); break;
	case HITGROUP_STOMACH:	SetActivity( ACT_SMALL_FLINCH ); break;
	case HITGROUP_LEFTARM:	SetActivity( ACT_FLINCH_LEFTARM ); break;
	case HITGROUP_RIGHTARM:	SetActivity( ACT_FLINCH_RIGHTARM ); break;
	case HITGROUP_LEFTLEG:	SetActivity( ACT_FLINCH_LEFTLEG ); break;
	case HITGROUP_RIGHTLEG:	SetActivity( ACT_FLINCH_RIGHTLEG ); break;
	default:				SetActivity( ACT_SMALL_FLINCH ); break;
	}
}

void CHostage::SetDeathActivity( void )
{
	switch ( m_LastHitGroup )
	{
	case HITGROUP_GENERIC: SetActivity( ACT_DIE_HEADSHOT ); break;
	case HITGROUP_HEAD: SetActivity( ACT_DIE_HEADSHOT ); break;
	case HITGROUP_CHEST: SetActivity( ACT_DIESIMPLE ); break;
	case HITGROUP_STOMACH: SetActivity( ACT_DIEFORWARD ); break;
	case HITGROUP_LEFTARM: SetActivity( ACT_DIEBACKWARD ); break;
	case HITGROUP_RIGHTARM: SetActivity( ACT_DIESIMPLE ); break;
	case HITGROUP_LEFTLEG: SetActivity( ACT_DIEBACKWARD ); break;
	case HITGROUP_RIGHTLEG: SetActivity( ACT_DIEFORWARD ); break;
	default: SetActivity( ACT_DIE_HEADSHOT ); break;
	}
}

void CHostage::FollowUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( m_rescued )
		return;
	if ( !pActivator || !pActivator->IsPlayer() )
		return;
	if ( !pev->takedamage )
		return;

	CBasePlayer *pPlayer = (CBasePlayer *)pActivator;
	int classname = pPlayer->GetActiveWeaponClassname();
	if ( FStrEq( STRING( classname ), "weapon_syringe" ) && m_healthModifier )
	{
		m_healthModifier = 0;
		return;
	}

	if ( pPlayer->m_iTeam != CT )
	{
		if ( !(pPlayer->m_flDisplayHistory & (1 << 21)) )
			pPlayer->m_flDisplayHistory |= (1 << 21);
		return;
	}

	if ( m_flNextChange > gpGlobals->time )
		return;

	m_flNextChange = gpGlobals->time + 1;
	m_flPathAcquired = gpGlobals->time;

	if ( pActivator != m_hTargetEnt )
	{
		m_State = FOLLOW;
		m_idleAnim = ALLOC_STRING( "default" );
		m_hTargetEnt = pActivator;
		m_hStoppedTargetEnt = NULL;
	}
	else
	{
		if ( m_State == FOLLOW )
		{
			m_State = STAND;
			m_hTargetEnt = NULL;
			m_hStoppedTargetEnt = pActivator;
			SayNamedSentence( "NPC_WAIT", 0.75, ATTN_NORM, 0, m_voicePitch );
		}
		else
			m_State = FOLLOW;
	}

	if ( m_State == FOLLOW )
		SayNamedSentence( "H_HELP", 0.75, ATTN_NORM, 0, m_voicePitch );
}

int CHostage::ObjectCaps( void )
{
	return CBaseMonster::ObjectCaps() | FCAP_ONOFF_USE;
}

void CHostage::Touch( CBaseEntity *pOther )
{
	Vector vecPusherOrig;
	Vector vPush;
	if ( m_rescued )
		return;

	if ( pOther->IsPlayer() == TRUE )
	{
		CBasePlayer *pPlayer = (CBasePlayer *)pOther;
		if ( pPlayer->m_iTeam != CT )
			return;
	}
	else if ( !FClassnameIs( pOther->pev, "monster_hostage" ) )
		return;

	vecPusherOrig = pOther->pev->origin;
	vecPusherOrig.z = pev->origin.z;
	vPush = pev->origin - vecPusherOrig;
	vPush = vPush / vPush.Length();
	pev->velocity.x += vPush.x * 50;
	pev->velocity.y += vPush.y * 50;
	pev->velocity.z += vPush.z * 50;
	UTIL_DrawBeamPoints( pev->origin, pev->origin + pev->velocity.Normalize() * 500, 10, 0, 255, 0 );
}

void CHostage::DoFollow( void )
{
	CBaseEntity *pFollowing;
	Vector vecDest;
	float flRadius;
	float flDistToDest;

	if ( !m_hTargetEnt )
		return;

	pFollowing = GetClassPtr( (CBaseEntity *)m_hTargetEnt->pev );
	m_LocalNav->SetTargetEnt( pFollowing );

	vecDest = pFollowing->pev->origin;
	vecDest.z += pFollowing->pev->mins.z;
	flRadius = 80;
	flDistToDest = (vecDest - pev->origin).Length();

	if ( flDistToDest < flRadius )
	{
		if ( m_fHasPath )
			return;

		if ( m_LocalNav->PathTraversable( pev->origin, vecDest, TRUE ) )
			return;
	}

	if ( pev->flags & FL_ONGROUND )
	{
		if ( gpGlobals->time > m_flLastPathCheck + m_flPathCheckInterval )
		{
			if ( !m_fHasPath || pFollowing->pev->velocity.Length2D() > 1 )
			{
				m_flLastPathCheck = gpGlobals->time;
				m_LocalNav->RequestNav( this );
			}
		}
	}

	if ( m_fHasPath )
	{
		nTargetNode = m_LocalNav->GetFurthestTraversableNode( pev->origin, vecNodes, m_nPathNodes, TRUE );

		if ( nTargetNode == 0 &&
			 (vecNodes[0] - pev->origin).Length2D() < 26 )
			--nTargetNode;

		if ( nTargetNode == -1 )
		{
			m_fHasPath = FALSE;
			m_flPathCheckInterval = 0.1;
		}
	}

	if ( m_flFlinchTime > gpGlobals->time )
		return;

	if ( nTargetNode != -1 )
	{
		if ( pev->flags & FL_ONGROUND )
			PointAt( vecNodes[nTargetNode] );
		if ( IsOnLadder() )
			pev->v_angle.x = -60;
		MoveToward( vecNodes[nTargetNode] );
	}

	if ( pev->flags & FL_ONGROUND )
	{
		if ( m_flPathAcquired != -1 && gpGlobals->time < m_flPathAcquired + 2.0 )
		{
			if ( pev->velocity.Length2D() < 1 || nTargetNode == -1 )
			{
				// This build evaluates movement but leaves Wiggle disabled.
			}
		}
	}
}

void CHostage::PointAt( Vector &vecLoc )
{
	pev->angles.x = 0;
	pev->angles.y = UTIL_VecToAngles( vecLoc - pev->origin ).y;
	pev->angles.z = 0;
}

void CHostage::MoveToward( Vector &vecLoc )
{
	int nFwdMove;
	Vector vecFwd;
	Vector vecbigDest;
	Vector vecMove;

	CBaseEntity *pFollowing = GetClassPtr( (CBaseEntity *)m_hTargetEnt->pev );

	Vector vecAng;
	vecAng.x = 0;
	vecAng.y = UTIL_VecToAngles( vecLoc - pev->origin ).y;
	vecAng.z = 0;
	UTIL_MakeVectorsPrivate( vecAng, vecFwd, NULL, NULL );

	float flDist = std::min( (vecLoc - pev->origin).Length2D(), (vecFwd * CLocalNav::s_flStepSize).Length2D() );
	vecMove = vecFwd * flDist;
	vecbigDest = pev->origin + vecMove;

	nFwdMove = m_LocalNav->PathTraversable( pev->origin, vecbigDest, FALSE );
	if ( nFwdMove )
	{
		float flSpeed;
		Vector vecDest;
		vecDest = pFollowing->pev->origin;
		vecDest.z += pFollowing->pev->mins.z;

		if ( !(pev->flags & FL_ONGROUND) )
			flSpeed = 250;
		else
		{
			float flDist = (vecDest - pev->origin).Length();
			if ( flDist < 110 )
				flSpeed = flDist;
			else if ( flDist < 250 )
				flSpeed = 300;
			else
				flSpeed = 400;
		}

		pev->velocity.x = vecFwd.x * flSpeed;
		pev->velocity.y = vecFwd.y * flSpeed;

		UTIL_DrawBeamPoints( pev->origin, pev->origin + pev->velocity.Normalize() * 500, 10, 255, 0, 0 );

		if ( nFwdMove == 2 )
			pev->velocity.z = 180;
		else if ( nFwdMove == 3 )
		{
			if ( pev->flags & FL_ONGROUND )
				pev->velocity.z = 270;
		}
	}
}

BOOL CHostage::IsOnLadder( void )
{
	return pev->movetype == MOVETYPE_FLY;
}

void CHostage::NavReady( void )
{
	CBaseEntity *pFollowing;
	Vector vecDest;
	float flRadius;
	node_index_t nindexPath;

	if ( !m_hTargetEnt )
		return;

	pFollowing = GetClassPtr( (CBaseEntity *)m_hTargetEnt->pev );
	vecDest = pFollowing->pev->origin;
	if ( !(pFollowing->pev->flags & FL_ONGROUND) )
	{
		TraceResult tr;
		Vector vecDropDest;
		vecDropDest = vecDest;
		vecDropDest.z -= 300;
		UTIL_TraceHull( vecDest, vecDropDest, ignore_monsters, human_hull, pFollowing->edict(), &tr );
		if ( tr.fStartSolid || tr.flFraction == 1 )
			return;
		vecDest = tr.vecEndPos;
	}

	vecDest.z += pFollowing->pev->mins.z;
	m_LocalNav->SetTargetEnt( pFollowing );
	flRadius = 40;
	nindexPath = m_LocalNav->FindPath( pev->origin, vecDest, flRadius, TRUE );

	if ( nindexPath != -1 )
	{
		m_fHasPath = true;
		nTargetNode = -1;
		m_flPathAcquired = gpGlobals->time;
		m_flPathCheckInterval = 0.5;
		m_nPathNodes = m_LocalNav->SetupPathNodes( nindexPath, vecNodes, TRUE );
	}
	else if ( !m_fHasPath )
		m_flPathCheckInterval = std::min( m_flPathCheckInterval + 0.1, 0.5 );
}

void CHostage::Wiggle( void )
{
	TraceResult tr;
	Vector vec( 0, 0, 0 );

	Vector wiggle_directions[8] =
	{
		Vector( 1, 0, 0 ) * 50, Vector( -1, 0, 0 ) * 50, Vector( 0, 1, 0 ) * 50, Vector( 0, -1, 0 ) * 50,
		Vector( 1, 1, 0 ) * 50, Vector( 1, -1, 0 ) * 50, Vector( -1, 1, 0 ) * 50, Vector( -1, -1, 0 ) * 50
	};

	for ( int i = 0; i < 8; ++i )
	{
		Vector dest = pev->origin + wiggle_directions[i];
		if ( !m_LocalNav->PathTraversable( pev->origin, dest, TRUE ) )
			vec = vec - wiggle_directions[i];
	}

	vec = vec + Vector( RANDOM_FLOAT( -3, 3 ), RANDOM_FLOAT( -3, 3 ), 0 );
	pev->velocity = pev->velocity + vec.Normalize() * 100;
	UTIL_DrawBeamPoints( pev->origin, pev->origin + pev->velocity.Normalize() * 500, 10, 0, 0, 255 );
}

void CHostage::PreThink( void )
{
	Vector vecSrc;
	Vector vecDest;
	TraceResult tr;
	float flOrigDist;
	float flRaisedDist;
	float flInterval = gpGlobals->frametime;

	if ( !(pev->flags & FL_ONGROUND) )
		return;
	if ( pev->velocity.Length2D() < 1 )
		return;

	vecSrc = pev->origin;
	vecDest = vecSrc + pev->velocity * flInterval;
	vecDest.z = vecSrc.z;
	TRACE_MONSTER_HULL( edict(), vecSrc, vecDest, dont_ignore_monsters, edict(), &tr );

	if ( tr.fStartSolid )
		return;
	if ( tr.flFraction == 1 )
		return;
	if ( tr.vecPlaneNormal.z > 0.7 )
		return;

	flOrigDist = (tr.vecEndPos - pev->origin).Length2D();

	vecSrc.z += CLocalNav::s_flStepSize;
	vecDest = vecSrc + pev->velocity.Normalize() * 0.1;
	vecDest.z = vecSrc.z;
	TRACE_MONSTER_HULL( edict(), vecSrc, vecDest, dont_ignore_monsters, edict(), &tr );

	if ( tr.fStartSolid )
		return;

	vecSrc = tr.vecEndPos;
	vecDest = vecSrc;
	vecDest.z -= CLocalNav::s_flStepSize;
	TRACE_MONSTER_HULL( edict(), vecSrc, vecDest, dont_ignore_monsters, edict(), &tr );

	if ( tr.vecPlaneNormal.z < 0.7 )
		return;

	flRaisedDist = (tr.vecEndPos - pev->origin).Length2D();

	if ( flRaisedDist > flOrigDist )
	{
		Vector vecNewOrigin;
		vecNewOrigin = pev->origin;
		vecNewOrigin.z = tr.vecEndPos.z;
		UTIL_SetOrigin( pev, vecNewOrigin );
		pev->velocity.z += g_psv_gravity->value * pev->gravity * flInterval;
	}
}
