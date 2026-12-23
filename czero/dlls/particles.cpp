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
#include "util.h"
#include "cbase.h"

enum particle_type
{
	PARTICLE_SPRITE = 0,
	PARTICLE_PLANE = 1,
	PARTICLE_SPHERE = 2,
	PARTICLE_CYLINDER = 3,
	PARTICLE_DISK = 4,
	PARTICLE_CONE = 5,
	PARTICLE_WATERDROP = 6,
};

#define SF_PARTICLE_START_ON 32

extern int gmsgParticle;
extern int gmsgPartState;

class CParticleEmitter : public CBaseEntity
{
public:
	CParticleEmitter();
	virtual void KeyValue(KeyValueData *);
	virtual void Spawn();
	virtual void Precache();
	void EXPORT UseToggle(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	virtual bool UpdateOnClientConnect(edict_t *);
	virtual void Restart();

	int m_iszTargetOrigin;
	int m_iszTargetDirection;
	float m_iSpeed;
	int m_iNoise;
	int m_iCount;
	int m_iCountRand;
	float m_iFrequency;
	int m_iTexture;
	int m_iszTextureName;
	float m_flGravity;
	particle_type m_eType;
	float m_iScale;
	float m_iScaleSpeed;
	float m_fBrightness;
	float m_iFadeSpeed;
	float m_iLife;
	int m_iszVisPoint;
	int m_iOn;
	int m_iAttachmentPoint;
};

LINK_ENTITY_TO_CLASS( env_particle, CParticleEmitter );

CParticleEmitter::CParticleEmitter()
{
	m_iszVisPoint = 0;
	m_iAttachmentPoint = 0;
	m_fBrightness = 255;
}

void CParticleEmitter::KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq( pkvd->szKeyName, "target_origin" ) )
	{
		m_iszTargetOrigin = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "target_direction" ) )
	{
		m_iszTargetDirection = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "particle_speed" ) )
	{
		m_iSpeed = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "particle_noise" ) )
	{
		m_iNoise = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "particle_count" ) )
	{
		m_iCount = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "particle_brightness" ) )
	{
		m_fBrightness = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "rnd_count" ) )
	{
		m_iCountRand = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "frequency" ) )
	{
		m_iFrequency = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}

	// The original starts a second chain here. For keys in the first
	// chain the base handler below clears fHandled after assignment.
	if ( FStrEq( pkvd->szKeyName, "particle_texture" ) )
	{
		m_iszTextureName = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "particle_gravity" ) )
	{
		m_flGravity = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "particle_type" ) )
	{
		m_eType = (particle_type)atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "particle_scale" ) )
	{
		m_iScale = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "scale_speed" ) )
	{
		m_iScaleSpeed = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "fade_speed" ) )
	{
		m_iFadeSpeed = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "particle_life" ) )
	{
		m_iLife = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "particle_avelocity" ) )
	{
		Vector tmp;
		UTIL_StringToVector( tmp, pkvd->szValue );
		if ( tmp != g_vecZero )
			pev->avelocity = tmp;
	}
	else if ( FStrEq( pkvd->szKeyName, "vis_point" ) )
	{
		m_iszVisPoint = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "attach_point" ) )
	{
		m_iAttachmentPoint = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseEntity::KeyValue( pkvd );
}

void CParticleEmitter::Spawn()
{
	Precache();
	SET_MODEL( edict(), "models/null.mdl" );
	pev->takedamage = DAMAGE_NO;
	pev->movetype = MOVETYPE_NONE;
	pev->solid = SOLID_NOT;
	UTIL_SetOrigin( pev, pev->origin );
	UTIL_SetSize( pev, Vector( 0, 0, 0 ), Vector( 0, 0, 0 ) );
	m_iOn = 0;
	SetTouch( NULL );
	SetUse( &CParticleEmitter::UseToggle );
	if ( pev->spawnflags & SF_PARTICLE_START_ON )
		m_iOn = 1;
}

void CParticleEmitter::Precache()
{
	PRECACHE_MODEL( "models/null.mdl" );
	if ( m_iszTextureName )
		m_iTexture = PRECACHE_MODEL( (char *)STRING(m_iszTextureName) );
}

bool CParticleEmitter::UpdateOnClientConnect( edict_t *pEntity )
{
	int srcIndex, dstIndex, visIndex;

	if ( !m_iszVisPoint || !strcmp( "none", STRING(m_iszVisPoint) ) || !strcmp( "", STRING(m_iszVisPoint) ) )
		visIndex = entindex();
	else if ( !strcmp( "player", STRING(m_iszVisPoint) ) )
		visIndex = 0;
	else
	{
		CBaseEntity *pTempVisPoint = UTIL_FindEntityByTargetname( NULL, STRING(m_iszVisPoint) );
		if ( pTempVisPoint )
			visIndex = pTempVisPoint->entindex();
		else
			visIndex = entindex();
	}

	if ( !strcmp( "none", STRING(m_iszTargetOrigin) ) )
		srcIndex = entindex();
	else if ( !strcmp( "player", STRING(m_iszTargetOrigin) ) )
		srcIndex = 1;
	else
	{
		CBaseEntity *pTempOrigin = UTIL_FindEntityByTargetname( NULL, STRING(m_iszTargetOrigin) );
		if ( pTempOrigin )
			srcIndex = pTempOrigin->entindex();
		else
			srcIndex = entindex();
	}

	CBaseEntity *pTemp = NULL;
	if ( !strcmp( "player", STRING(m_iszTargetDirection) ) )
		pTemp = CBaseEntity::Instance( INDEXENT( 1 ) );
	else if ( strcmp( "none", STRING(m_iszTargetDirection) ) )
		pTemp = UTIL_FindEntityByTargetname( NULL, STRING(m_iszTargetDirection) );

	if ( pTemp )
		dstIndex = pTemp->entindex();
	else
		dstIndex = 0;

	Vector color = pev->rendercolor;
	int brightness = (int)m_fBrightness;
	if ( !brightness )
		brightness = (int)pev->renderamt;

	MESSAGE_BEGIN( MSG_ONE, gmsgParticle, NULL, pEntity );
		WRITE_SHORT( m_iTexture );
		WRITE_BYTE( m_iCount );
		WRITE_SHORT( m_iSpeed );
		WRITE_BYTE( m_iNoise );
		WRITE_BYTE( pev->rendermode );
		WRITE_SHORT( m_flGravity );
		WRITE_SHORT( m_iScale );
		WRITE_BYTE( m_iScaleSpeed );
		WRITE_BYTE( brightness );
		WRITE_BYTE( m_iFadeSpeed );
		WRITE_SHORT( m_iLife );
		WRITE_BYTE( m_eType );
		WRITE_BYTE( pev->spawnflags );
		WRITE_COORD( pev->angles.x );
		WRITE_COORD( pev->angles.y );
		WRITE_COORD( pev->angles.z );
		WRITE_COORD( pev->avelocity.x );
		WRITE_COORD( pev->avelocity.y );
		WRITE_COORD( pev->avelocity.z );
		WRITE_BYTE( color.x );
		WRITE_BYTE( color.y );
		WRITE_BYTE( color.z );
		WRITE_BYTE( m_iOn );
		WRITE_SHORT( m_iFrequency );
		WRITE_BYTE( m_iCountRand );
		WRITE_SHORT( dstIndex );
		WRITE_SHORT( srcIndex );
		WRITE_SHORT( entindex() );
		WRITE_SHORT( visIndex );
		WRITE_BYTE( m_iAttachmentPoint );
	MESSAGE_END();
	return true;
}

void CParticleEmitter::UseToggle( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	m_iOn = !m_iOn;
	MESSAGE_BEGIN( MSG_ALL, gmsgPartState );
		WRITE_SHORT( entindex() );
		WRITE_BYTE( m_iOn );
	MESSAGE_END();
}

void CParticleEmitter::Restart()
{
	m_iOn = (pev->spawnflags & SF_PARTICLE_START_ON) != 0;
	MESSAGE_BEGIN( MSG_ALL, gmsgPartState );
		WRITE_SHORT( entindex() );
		WRITE_BYTE( m_iOn );
	MESSAGE_END();
}

// The binary retains this type without registering a map classname. Its older
// message stops at the visibility index and omits the attachment byte.
class CWaterDrop : public CParticleEmitter
{
public:
	virtual void Precache();
	virtual void KeyValue(KeyValueData *);
	virtual bool UpdateOnClientConnect(edict_t *);

	int m_fParticles;
};

void CWaterDrop::KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq( pkvd->szKeyName, "drop_size" ) )
	{
		m_iScale = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "splash_particles" ) )
	{
		m_fParticles = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "frequency" ) )
	{
		m_iFrequency = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CParticleEmitter::KeyValue( pkvd );
}

void CWaterDrop::Precache()
{
	PRECACHE_MODEL( "models/null.mdl" );
	PRECACHE_MODEL( "sprites/waterripple.spr" );
	m_iTexture = PRECACHE_MODEL( "sprites/snow_01.spr" );
}

bool CWaterDrop::UpdateOnClientConnect( edict_t *pEntity )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgParticle, NULL, pEntity );
		WRITE_SHORT( m_iTexture );
		WRITE_BYTE( 1 );
		WRITE_SHORT( 0 );
		WRITE_BYTE( 0 );
		WRITE_BYTE( kRenderTransAlpha );
		WRITE_SHORT( 10 );
		WRITE_SHORT( m_iScale );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 0 );
		WRITE_SHORT( 600 );
		WRITE_BYTE( PARTICLE_WATERDROP );
		WRITE_BYTE( pev->spawnflags | 1 );
		WRITE_COORD( pev->angles.x );
		WRITE_COORD( pev->angles.y );
		WRITE_COORD( pev->angles.z );
		WRITE_COORD( pev->avelocity.x );
		WRITE_COORD( pev->avelocity.y );
		WRITE_COORD( pev->avelocity.z );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( m_iOn );
		WRITE_SHORT( m_iFrequency );
		WRITE_BYTE( 0 );
		WRITE_SHORT( 0 );
		WRITE_SHORT( entindex() );
		WRITE_SHORT( entindex() );
		WRITE_SHORT( 0 );
	MESSAGE_END();
	return true;
}
