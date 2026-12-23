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
//=========================================================
// Generic Monster - purely for scripted sequence work.
//=========================================================
#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"monsters.h"
#include	"schedule.h"

// For holograms, make them not solid so the player can walk through them
#define	SF_GENERICMONSTER_NOTSOLID					4

//=========================================================
// Monster's Anim Events Go Here
//=========================================================

class CGenericMonster : public CBaseMonster
{
public:
	CGenericMonster() : m_bSetPVSDefault( FALSE ), m_iLightValue( 0 ) {}
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
	virtual void KeyValue(KeyValueData *);
	virtual void Spawn();
	virtual void Precache();
	virtual void SetYawSpeed();
	virtual void SetActivity(Activity);
	virtual int Classify();
	virtual void HandleAnimEvent(MonsterEvent_t *);
	virtual int ISoundMask();
	virtual int ObjectCaps() { return CBaseMonster::ObjectCaps() | FCAP_IMPULSE_USE; }
	void EXPORT UseTarget(CBaseEntity *, CBaseEntity *, USE_TYPE, float);

	static TYPEDESCRIPTION m_SaveData[];
	BOOL m_bSetPVSDefault;
	BOOL m_nopvs;
	int m_iLightValue;
};

LINK_ENTITY_TO_CLASS( monster_generic, CGenericMonster );

TYPEDESCRIPTION CGenericMonster::m_SaveData[] =
{
	DEFINE_FIELD( CGenericMonster, m_bSetPVSDefault, FIELD_BOOLEAN ),
	DEFINE_FIELD( CGenericMonster, m_iLightValue, FIELD_INTEGER ),
	DEFINE_FIELD( CGenericMonster, m_nopvs, FIELD_BOOLEAN ),
};

int CGenericMonster::Save( CSave &save )
{
	if ( !CBaseMonster::Save( save ) )
		return 0;
	return save.WriteFields( "CGenericMonster", this, m_SaveData, ARRAYSIZE(m_SaveData) );
}

int CGenericMonster::Restore( CRestore &restore )
{
	if ( !CBaseMonster::Restore( restore ) )
		return 0;
	int status = restore.ReadFields( "CGenericMonster", this, m_SaveData, ARRAYSIZE(m_SaveData) );

	pev->iuser2 = m_nopvs;
	if ( m_iLightValue )
		pev->iuser4 = m_iLightValue;

	return status;
}

//=========================================================
// Classify - indicates this monster's place in the
// relationship table.
//=========================================================
int	CGenericMonster :: Classify ( void )
{
	return	CLASS_PLAYER_ALLY;
}

//=========================================================
// SetYawSpeed - allows each sequence to have a different
// turn rate associated with it.
//=========================================================
void CGenericMonster :: SetYawSpeed ( void )
{
	int ys;

	switch ( m_Activity )
	{
	case ACT_IDLE:
	default:
		ys = 90;
	}

	pev->yaw_speed = ys;
}

void CGenericMonster::KeyValue( KeyValueData *pkvd )
{
	if ( !m_bSetPVSDefault )
	{
		pev->iuser2 = 0;
		m_nopvs = FALSE;
		m_bSetPVSDefault = TRUE;
	}

	if ( FStrEq( pkvd->szKeyName, "nopvs" ) )
	{
		pev->iuser2 = atoi( pkvd->szValue );
		m_nopvs = pev->iuser2 != 0;
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "customlightmultiplier" ) )
	{
		m_iLightValue = (int)(atof( pkvd->szValue ) * 10);
		pkvd->fHandled = TRUE;
	}
	else
		CBaseMonster::KeyValue( pkvd );
}

void CGenericMonster::SetActivity( Activity NewActivity )
{
	int iSequence;
	void *pmodel = GET_MODEL_PTR( ENT(pev) );

	switch ( NewActivity )
	{
	case ACT_DIESIMPLE:
	case ACT_DIEBACKWARD:
	case ACT_DIEFORWARD:
	case ACT_DIEVIOLENT:
	case ACT_DIE_HEADSHOT:
	case ACT_DIE_CHESTSHOT:
	case ACT_DIE_GUTSHOT:
	case ACT_DIE_BACKSHOT:
		if ( m_deathAnim )
			iSequence = LookupSequence( STRING(m_deathAnim) );
		else
			goto standard;
		break;
	case ACT_IDLE:
		if ( m_idleAnim )
			iSequence = LookupSequence( STRING(m_idleAnim) );
		else
			goto standard;
		break;
	default:
	standard:
		iSequence = LookupActivity( NewActivity );
		break;
	}

	m_Activity = NewActivity;
	if ( iSequence > -1 )
	{
		if ( iSequence != pev->sequence || m_fSequenceLoops )
			pev->frame = 0;
		pev->sequence = iSequence;
		ResetSequenceInfo();
		SetYawSpeed();
	}
	else
	{
		ALERT( at_console, "%s has no sequence for act:%d\n", STRING(pev->classname), NewActivity );
		pev->sequence = 0;
	}
}

// Handle animation events through the base monster.
//=========================================================
void CGenericMonster :: HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case 0:
	default:
		CBaseMonster::HandleAnimEvent( pEvent );
		break;
	}
}

//=========================================================
// ISoundMask - generic monster can't hear.
//=========================================================
int CGenericMonster :: ISoundMask ( void )
{
	return	NULL;
}

//=========================================================
// Spawn
void CGenericMonster :: Spawn()
{
	Precache();

	SET_MODEL( ENT(pev), STRING(pev->model) );

	if ( FStrEq( STRING(pev->model), "models/player.mdl" ) || FStrEq( STRING(pev->model), "models/holo.mdl" ) )
		UTIL_SetSize(pev, VEC_HULL_MIN, VEC_HULL_MAX);
	else
		UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);

	pev->iuser1 = 0;
	pev->flags |= FL_IMMUNE_LAVA;
	pev->solid = SOLID_SLIDEBOX;
	if ( !m_dontFall )
		pev->movetype = MOVETYPE_STEP;
	m_bloodColor = BLOOD_COLOR_RED;
	if ( !pev->health )
		pev->health = 8;
	m_flFieldOfView		= 0.5;// indicates the width of this monster's forward view cone ( as a dotproduct result )
	m_MonsterState		= MONSTERSTATE_NONE;

	MonsterInit();
	SetUse( &CGenericMonster::UseTarget );

	if ( pev->spawnflags & SF_GENERICMONSTER_NOTSOLID )
	{
		pev->solid = SOLID_NOT;
		pev->takedamage = DAMAGE_NO;
	}

	if ( m_iLightValue )
	{
		pev->renderfx = kRenderFxLightMultiplier;
		pev->iuser4 = m_iLightValue;
	}
	if ( pev->rendermode == kRenderNormal && pev->renderamt == 0 )
	{
		pev->renderamt = 255;
		pev->rendermode = kRenderTransAlpha;
	}
	if ( m_invulnerable )
		pev->takedamage = DAMAGE_NO;
}

void CGenericMonster::UseTarget( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( m_useTarget )
		FireTargets( STRING(m_useTarget), pActivator, this, useType, value );
}

void CGenericMonster :: Precache()
{
	PRECACHE_MODEL( (char *)STRING(pev->model) );
}
