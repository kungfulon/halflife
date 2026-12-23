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

===== generic grenade.cpp ========================================================

*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "weapons.h"
#include "player.h"
#include "gamerules.h"

#define DMG_GRENADE (1 << 24)
#define NORMAL_EXPLOSION_VOLUME 1024
#include "nodes.h"
#include "soundent.h"
#include "decals.h"
#include "func_break.h"

#include "hltv.h"
#include "event_flags.h"
extern short g_sModelIndexC4Glow;
extern short g_sModelIndexFireball2;
extern short g_sModelIndexFireball3;
unsigned short g_usExplosion;

extern void RadiusFlash( Vector vecSrc, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int iClassIgnore, int bitsDamageType );

class CWeaponEffects : public CPointEntity
{
public:
	void Spawn();
	void EXPORT SmokeEffectThink();
	void EXPORT FlashEffectThink();

	float m_flNextSwitchTime;
	float m_flDieTime;
	float m_flRadius;
	int m_iEffectType;
	int m_throwerClasstype;

	void SetEffectType( int type ) { m_iEffectType = type; }
};

LINK_ENTITY_TO_CLASS( weapon_effectspoint, CWeaponEffects );

void CWeaponEffects::Spawn()
{
	pev->movetype = MOVETYPE_NONE;
	pev->solid = SOLID_NOT;
	pev->effects |= EF_NODRAW;

	if ( m_iEffectType == ACCESSORY_SMOKEGRENADE )
	{
		m_flRadius = 128;
		m_flDieTime = gpGlobals->time + 25;
		m_flNextSwitchTime = gpGlobals->time + 0.25;
		SetThink( &CWeaponEffects::SmokeEffectThink );
		pev->nextthink = m_flNextSwitchTime;
	}
	else if ( m_iEffectType == ACCESSORY_FLASHBANG )
	{
		m_flRadius = 256;
		m_flNextSwitchTime = gpGlobals->time + 0.25;
		SetThink( &CWeaponEffects::FlashEffectThink );
		pev->nextthink = m_flNextSwitchTime;
	}
}

void CWeaponEffects::SmokeEffectThink()
{
	CBaseEntity *pEntity = NULL;
	BOOL active = TRUE;

	m_flRadius += 3;

	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( INDEXENT( 1 ) );
	pPlayer->SetWeaponEffect( 0, FALSE );

	if ( gpGlobals->time > m_flDieTime )
	{
		active = FALSE;
		UTIL_Remove( this );
	}

	while ( (pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, m_flRadius )) != NULL )
	{
		if ( (pEntity->pev->flags & FL_MONSTER) || pEntity->IsPlayer() )
		{
			CBaseMonster *pMonster = pEntity->MyMonsterPointer();
			if ( pMonster )
				pMonster->SetWeaponEffect( m_iEffectType, active );
		}
	}

	if ( gpGlobals->time > m_flDieTime )
		return;

	m_flNextSwitchTime = gpGlobals->time + 0.25;
	SetThink( &CWeaponEffects::SmokeEffectThink );
	pev->nextthink = m_flNextSwitchTime;
}

void CWeaponEffects::FlashEffectThink()
{
	CBaseEntity *pEntity = NULL;
	while ( (pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, m_flRadius )) != NULL )
	{
		if ( pEntity->pev->flags & FL_MONSTER )
		{
			CBaseMonster *pMonster = pEntity->MyMonsterPointer();
			if ( pMonster && pMonster->m_classtype != m_throwerClasstype )
				pMonster->SetWeaponEffect( m_iEffectType, TRUE );
		}
	}

	UTIL_Remove( this );
}

//===================grenade

LINK_ENTITY_TO_CLASS( grenade, CGrenade );

// Grenades flagged with this will be triggered when the owner calls detonateSatchelCharges
#define SF_DETONATE		0x0001

//
// Grenade Explode
//
void CGrenade::Explode( Vector vecSrc, Vector vecAim )
{
	TraceResult tr;
	UTIL_TraceLine ( pev->origin, pev->origin + Vector ( 0, 0, -32 ),  ignore_monsters, ENT(pev), & tr);

	Explode( &tr, DMG_BLAST );
}

// UNDONE: temporary scorching for PreAlpha - find a less sleazy permenant solution.
void CGrenade::Explode( TraceResult *pTrace, int bitsDamageType )
{
	float		flRndSound;// sound randomizer

	pev->model = iStringNull;//invisible
	pev->solid = SOLID_NOT;// intangible

	pev->takedamage = DAMAGE_NO;

	// Pull out of the wall a bit
	if ( pTrace->flFraction != 1.0 )
	{
		float displacementDistance = pev->dmg - 24;
		if ( displacementDistance < 4 )
			displacementDistance = 4;
		pev->origin = pTrace->vecEndPos + (pTrace->vecPlaneNormal * displacementDistance * 0.6);
	}

	int iContents = UTIL_PointContents( pev->origin );

	CSoundEnt::InsertSound ( bits_SOUND_COMBAT, pev->origin, NORMAL_EXPLOSION_VOLUME, 3.0 );
	entvars_t *pevOwner;
	if ( pev->owner )
		pevOwner = VARS( pev->owner );
	else
		pevOwner = NULL;

	pev->owner = NULL;
	RadiusFlash( pev->origin, pev, pevOwner, 4, CLASS_NONE, bitsDamageType );

	if ( RANDOM_FLOAT( 0 , 1 ) < 0.5 )
	{
		UTIL_DecalTrace( pTrace, DECAL_SCORCH1 );
	}
	else
	{
		UTIL_DecalTrace( pTrace, DECAL_SCORCH2 );
	}

	flRndSound = RANDOM_FLOAT( 0 , 1 );

	if ( RANDOM_LONG( 0, 1 ) )
		EMIT_SOUND( ENT(pev), CHAN_VOICE, "weapons/flashbang-1.wav", 0.55, ATTN_NORM );
	else
		EMIT_SOUND( ENT(pev), CHAN_VOICE, "weapons/flashbang-2.wav", 0.55, ATTN_NORM );

	pev->effects |= EF_NODRAW;
	SetThink( &CGrenade::Smoke );
	pev->velocity = g_vecZero;
	pev->nextthink = gpGlobals->time + 0.3;

	if (iContents != CONTENTS_WATER)
	{
		int sparkCount = RANDOM_LONG(0,3);
		for ( int i = 0; i < sparkCount; i++ )
			Create( "spark_shower", pev->origin, pTrace->vecPlaneNormal, NULL );
	}
}

void CGrenade::Explode2( TraceResult *pTrace, int bitsDamageType )
{
	float		flRndSound;// sound randomizer

	CHalfLifeMultiplay *mp = (CHalfLifeMultiplay *)g_pGameRules;

	pev->model = iStringNull;//invisible
	pev->solid = SOLID_NOT;// intangible

	pev->takedamage = DAMAGE_NO;

	UTIL_ScreenShake( pTrace->vecEndPos, 25, 150, 1, 3000 );

	m_bJustBlew = true;

	// Pull out of the wall a bit
	if ( pTrace->flFraction != 1.0 )
	{
		pev->origin = pTrace->vecEndPos + (pTrace->vecPlaneNormal * (pev->dmg - 24) * 0.6);
	}

	int iContents = UTIL_PointContents( pev->origin );

	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_SPRITE );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z - 10 );
		WRITE_SHORT( g_sModelIndexFireball3 );
		WRITE_BYTE( (pev->dmg - 275) * 0.6 );
		WRITE_BYTE( 150 );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_SPRITE );
		WRITE_COORD( pev->origin.x + RANDOM_FLOAT( -512, 512 ) );
		WRITE_COORD( pev->origin.y + RANDOM_FLOAT( -512, 512 ) );
		WRITE_COORD( pev->origin.z + RANDOM_FLOAT( -10, 10 ) );
		WRITE_SHORT( g_sModelIndexFireball2 );
		WRITE_BYTE( (pev->dmg - 275) * 0.6 );
		WRITE_BYTE( 150 );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_SPRITE );
		WRITE_COORD( pev->origin.x + RANDOM_FLOAT( -512, 512 ) );
		WRITE_COORD( pev->origin.y + RANDOM_FLOAT( -512, 512 ) );
		WRITE_COORD( pev->origin.z + RANDOM_FLOAT( -10, 10 ) );
		WRITE_SHORT( g_sModelIndexFireball3 );
		WRITE_BYTE( (pev->dmg - 275) * 0.6 );
		WRITE_BYTE( 150 );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_SPRITE );
		WRITE_COORD( pev->origin.x + RANDOM_FLOAT( -512, 512 ) );
		WRITE_COORD( pev->origin.y + RANDOM_FLOAT( -512, 512 ) );
		WRITE_COORD( pev->origin.z + RANDOM_FLOAT( -10, 10 ) );
		WRITE_SHORT( g_sModelIndexFireball );
		WRITE_BYTE( (pev->dmg - 275) * 0.6 );
		WRITE_BYTE( 17 );
	MESSAGE_END();

	EMIT_SOUND( ENT(pev), CHAN_WEAPON, "weapons/c4_explode1.wav", 1.0, 0.25 );
	CSoundEnt::InsertSound ( bits_SOUND_COMBAT, pev->origin, NORMAL_EXPLOSION_VOLUME, 3.0 );
	entvars_t *pevOwner;
	if ( pev->owner )
		pevOwner = VARS( pev->owner );
	else
		pevOwner = NULL;

	pev->owner = NULL;

	MESSAGE_BEGIN( MSG_SPEC, SVC_DIRECTOR );
		WRITE_BYTE( 9 );
		WRITE_BYTE( DRC_CMD_EVENT );
		WRITE_SHORT( ENTINDEX( edict() ) );
		WRITE_SHORT( 0 );
		WRITE_LONG( 15 | DRC_FLAG_FINAL );
	MESSAGE_END();

	if ( RANDOM_FLOAT( 0 , 1 ) < 0.5 )
	{
		UTIL_DecalTrace( pTrace, DECAL_SCORCH1 );
	}
	else
	{
		UTIL_DecalTrace( pTrace, DECAL_SCORCH2 );
	}

	flRndSound = RANDOM_FLOAT( 0 , 1 );

	switch ( RANDOM_LONG( 0, 2 ) )
	{
		case 0:	EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/debris1.wav", 0.55, ATTN_NORM);	break;
		case 1:	EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/debris2.wav", 0.55, ATTN_NORM);	break;
		case 2:	EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/debris3.wav", 0.55, ATTN_NORM);	break;
	}

	pev->effects |= EF_NODRAW;
	SetThink( &CGrenade::Smoke2 );
	pev->velocity = g_vecZero;
	pev->nextthink = gpGlobals->time + 0.85;

	if (iContents != CONTENTS_WATER)
	{
		int sparkCount = RANDOM_LONG(0,3);
		for ( int i = 0; i < sparkCount; i++ )
			Create( "spark_shower", pev->origin, pTrace->vecPlaneNormal, NULL );
	}
}

void CGrenade::Explode3( TraceResult *pTrace, int bitsDamageType )
{
	float		flRndSound;// sound randomizer

	pev->model = iStringNull;//invisible
	pev->solid = SOLID_NOT;// intangible

	pev->takedamage = DAMAGE_NO;

	// Pull out of the wall a bit
	if ( pTrace->flFraction != 1.0 )
	{
		pev->origin = pTrace->vecEndPos + (pTrace->vecPlaneNormal * (pev->dmg - 24) * 0.6);
	}

	if ( UTIL_PointContents( pev->origin ) != CONTENTS_WATER )
	{
		PLAYBACK_EVENT_FULL( FEV_GLOBAL, NULL, g_usExplosion, 0.0, pev->origin, (float *)&g_vecZero,
			0.0, 0.0, 0, 0, 0, 0 );
	}

	CSoundEnt::InsertSound ( bits_SOUND_COMBAT, pev->origin, NORMAL_EXPLOSION_VOLUME, 3.0 );
	entvars_t *pevOwner;
	if ( pev->owner )
		pevOwner = VARS( pev->owner );
	else
		pevOwner = NULL;

	pev->owner = NULL;
	float damage = pev->dmg;
	RadiusDamage( pev, pevOwner, damage, CLASS_NONE, bitsDamageType );

	if ( RANDOM_FLOAT( 0 , 1 ) < 0.5 )
	{
		UTIL_DecalTrace( pTrace, DECAL_SCORCH1 );
	}
	else
	{
		UTIL_DecalTrace( pTrace, DECAL_SCORCH2 );
	}

	flRndSound = RANDOM_FLOAT( 0 , 1 );

	switch ( RANDOM_LONG( 0, 2 ) )
	{
		case 0:	EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/debris1.wav", 0.55, ATTN_NORM);	break;
		case 1:	EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/debris2.wav", 0.55, ATTN_NORM);	break;
		case 2:	EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/debris3.wav", 0.55, ATTN_NORM);	break;
	}

	pev->effects |= EF_NODRAW;
	SetThink( &CGrenade::Smoke3_C );
	pev->velocity = g_vecZero;
	pev->nextthink = gpGlobals->time + 0.55;

}

void CGrenade::SG_Explode( TraceResult *pTrace, int bitsDamageType )
{
	float		flRndSound;// sound randomizer

	pev->model = iStringNull;//invisible
	pev->solid = SOLID_NOT;// intangible

	pev->takedamage = DAMAGE_NO;

	// Pull out of the wall a bit
	if ( pTrace->flFraction != 1.0 )
	{
		pev->origin = pTrace->vecEndPos + (pTrace->vecPlaneNormal * (pev->dmg - 24) * 0.6);
	}

	int iContents = UTIL_PointContents( pev->origin );

	CSoundEnt::InsertSound ( bits_SOUND_COMBAT, pev->origin, NORMAL_EXPLOSION_VOLUME, 3.0 );
	entvars_t *pevOwner;
	if ( pev->owner )
		pevOwner = VARS( pev->owner );
	else
		pevOwner = NULL;

	pev->owner = NULL;

	if ( RANDOM_FLOAT( 0 , 1 ) < 0.5 )
	{
		UTIL_DecalTrace( pTrace, DECAL_SCORCH1 );
	}
	else
	{
		UTIL_DecalTrace( pTrace, DECAL_SCORCH2 );
	}

	flRndSound = RANDOM_FLOAT( 0 , 1 );

	if ( RANDOM_LONG( 0, 1 ) )
		EMIT_SOUND( ENT(pev), CHAN_VOICE, "weapons/flashbang-1.wav", 0.55, ATTN_NORM );
	else
		EMIT_SOUND( ENT(pev), CHAN_VOICE, "weapons/flashbang-2.wav", 0.55, ATTN_NORM );

	SetThink( &CGrenade::SG_Smoke );
	pev->nextthink = gpGlobals->time + 0.1;

	if (iContents != CONTENTS_WATER)
	{
		int sparkCount = RANDOM_LONG(0,3);
		for ( int i = 0; i < sparkCount; i++ )
			Create( "spark_shower", pev->origin, pTrace->vecPlaneNormal, NULL );
	}
}

void CGrenade::Smoke3_C( void )
{
	if (UTIL_PointContents ( pev->origin ) == CONTENTS_WATER)
	{
		UTIL_Bubbles( pev->origin - Vector( 64, 64, 64 ), pev->origin + Vector( 64, 64, 64 ), 100 );
	}
	UTIL_Remove( this );
}

void CGrenade::Smoke3_B( void )
{
	if (UTIL_PointContents ( pev->origin ) == CONTENTS_WATER)
	{
		UTIL_Bubbles( pev->origin - Vector( 64, 64, 64 ), pev->origin + Vector( 64, 64, 64 ), 100 );
	}
	else
	{
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
			WRITE_BYTE( TE_SMOKE );
			WRITE_COORD( pev->origin.x + RANDOM_FLOAT( -128, 128 ) );
			WRITE_COORD( pev->origin.y + RANDOM_FLOAT( -128, 128 ) );
			WRITE_COORD( pev->origin.z + RANDOM_FLOAT( -10, 10 ) );
			WRITE_SHORT( g_sModelIndexSmoke );
			WRITE_BYTE( 15 + RANDOM_FLOAT( 0, 10 ) ); // scale * 10
			WRITE_BYTE( 10 ); // framerate
		MESSAGE_END();
	}
	pev->nextthink = gpGlobals->time + 0.15;
	SetThink( &CGrenade::Smoke3_A );
}

void CGrenade::Smoke3_A( void )
{
	if (UTIL_PointContents ( pev->origin ) == CONTENTS_WATER)
	{
		UTIL_Bubbles( pev->origin - Vector( 64, 64, 64 ), pev->origin + Vector( 64, 64, 64 ), 100 );
	}
	else
	{
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
			WRITE_BYTE( TE_SMOKE );
			WRITE_COORD( pev->origin.x + RANDOM_FLOAT( -128, 128 ) );
			WRITE_COORD( pev->origin.y + RANDOM_FLOAT( -128, 128 ) );
			WRITE_COORD( pev->origin.z + RANDOM_FLOAT( -10, 10 ) );
			WRITE_SHORT( g_sModelIndexSmoke );
			WRITE_BYTE( 15 + RANDOM_FLOAT( 0, 10 ) ); // scale * 10
			WRITE_BYTE( 12 ); // framerate
		MESSAGE_END();
	}
	UTIL_Remove( this );
}

void CGrenade::Smoke2( void )
{
	if (UTIL_PointContents ( pev->origin ) == CONTENTS_WATER)
	{
		UTIL_Bubbles( pev->origin - Vector( 64, 64, 64 ), pev->origin + Vector( 64, 64, 64 ), 100 );
	}
	else
	{
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
			WRITE_BYTE( TE_SMOKE );
			WRITE_COORD( pev->origin.x );
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z );
			WRITE_SHORT( g_sModelIndexSmoke );
			WRITE_BYTE( 150 ); // scale * 10
			WRITE_BYTE( 8 ); // framerate
		MESSAGE_END();
	}
	UTIL_Remove( this );
}

void CGrenade::Smoke( void )
{
	if (UTIL_PointContents ( pev->origin ) == CONTENTS_WATER)
	{
		UTIL_Bubbles( pev->origin - Vector( 64, 64, 64 ), pev->origin + Vector( 64, 64, 64 ), 100 );
	}
	else
	{
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
			WRITE_BYTE( TE_SMOKE );
			WRITE_COORD( pev->origin.x );
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z );
			WRITE_SHORT( g_sModelIndexSmoke );
			WRITE_BYTE( 25 ); // scale * 10
			WRITE_BYTE( 6 ); // framerate
		MESSAGE_END();
	}
	UTIL_Remove( this );
}

void CGrenade::SG_Smoke( void )
{
	if ( UTIL_PointContents( pev->origin ) == CONTENTS_WATER )
	{
		UTIL_Bubbles( pev->origin - Vector(64, 64, 64), pev->origin + Vector(64, 64, 64), 100 );
	}
	else
	{
		Vector origin, angle;
		UTIL_MakeVectors( pev->angles );
		origin = gpGlobals->v_forward * RANDOM_FLOAT( 3, 8 );

		float x_old, y_old, R_angle;
		x_old = origin.x;
		y_old = origin.y;
		R_angle = m_angle * (3.141517 / 180);
		m_angle = (m_angle + 30) % 360;
		origin.x = x_old * cos( R_angle ) - y_old * sin( R_angle );
		origin.y = y_old * cos( R_angle ) + x_old * sin( R_angle );
		origin.z = RANDOM_FLOAT( 1.5, 3.5 );

		PLAYBACK_EVENT_FULL( 0, NULL, m_usEvent, 0, pev->origin, (float *)&g_vecZero, origin.x, origin.y,
			(int)(origin.z * 100), 0, m_bLightSmoke, 6 );
	}

	int iMaxSmokePuffs = 20;
	float flSmokeInterval = 1.0;
	if ( m_SGSmoke > iMaxSmokePuffs )
	{
		pev->effects |= EF_NODRAW;
		UTIL_Remove( this );
	}
	else
	{
		pev->nextthink = gpGlobals->time + flSmokeInterval;
		SetThink( &CGrenade::SG_Smoke );
		++m_SGSmoke;
	}
}

void CGrenade::Killed( entvars_t *pevAttacker, int iGib )
{
	Detonate( );
}

// Timed grenade, this think is called when time runs out.
void CGrenade::DetonateUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	SetThink( &CGrenade::Detonate );
	pev->nextthink = gpGlobals->time;
}

void CGrenade::PreDetonate( void )
{
	CSoundEnt::InsertSound ( bits_SOUND_DANGER, pev->origin, 400, 0.3 );

	SetThink( &CGrenade::Detonate );
	pev->nextthink = gpGlobals->time + 1;
}

void CGrenade::Detonate( void )
{
	TraceResult tr;
	Vector		vecSpot;// trace starts here!

	vecSpot = pev->origin + Vector ( 0 , 0 , 8 );
	UTIL_TraceLine ( vecSpot, vecSpot + Vector ( 0, 0, -40 ),  ignore_monsters, ENT(pev), & tr);

	Explode( &tr, DMG_BLAST );

	edict_t *pent;
	entvars_t *pevCreate;
	string_t entname = ALLOC_STRING( "weapon_effectspoint" );

	pent = CREATE_NAMED_ENTITY( entname );
	if ( FNullEnt( pent ) )
	{
		ALERT( at_console, "NULL Ent in Smoke Grenade!\n" );
		return;
	}

	pevCreate = VARS( pent );
	pevCreate->origin = pev->origin;
	pevCreate->angles = pev->angles;

	CWeaponEffects *effectPoint = (CWeaponEffects *)CBaseEntity::Instance( pevCreate );
	effectPoint->SetEffectType( ACCESSORY_FLASHBANG );
	effectPoint->m_throwerClasstype = m_throwerClasstype;
	DispatchSpawn( ENT( pevCreate ) );
	pevCreate->owner = ENT(pev);
}

void CGrenade::SG_Detonate( void )
{
	TraceResult tr;
	Vector vecSpot;
	vecSpot = pev->origin + Vector(0, 0, 8);
	UTIL_TraceLine( vecSpot, vecSpot + Vector(0, 0, -40), ignore_monsters, ENT(pev), &tr );

	EMIT_SOUND( ENT(pev), CHAN_WEAPON, "weapons/sg_explode.wav", 1.0, ATTN_NORM );

	edict_t *pentFind = FIND_ENTITY_BY_CLASSNAME( NULL, "grenade" );
	while ( !FNullEnt(pentFind) )
	{
		CBaseEntity *pEnt = CBaseEntity::Instance( pentFind );
		if ( pEnt )
		{
			float fDistance = (pEnt->pev->origin - pev->origin).Length();
			if ( fDistance != 0 && fDistance <= 250 && gpGlobals->time > pEnt->pev->dmgtime )
				m_bLightSmoke = true;
		}
		pentFind = FIND_ENTITY_BY_CLASSNAME( pentFind, "grenade" );
	}

	m_bDetonated = true;
	PLAYBACK_EVENT_FULL( 0, NULL, m_usEvent, 0, pev->origin, (float *)&g_vecZero, 0, 0, 0, 1, m_bLightSmoke, 0 );
	pev->velocity.x = RANDOM_FLOAT( -175, 175 );
	pev->velocity.y = RANDOM_FLOAT( -175, 175 );
	pev->velocity.z = RANDOM_FLOAT( 250, 350 );
	pev->avelocity = Vector( RANDOM_FLOAT(150,450), RANDOM_FLOAT(150,450), RANDOM_FLOAT(150,450) );
	pev->nextthink = gpGlobals->time + 0.1f;
	SetThink( &CGrenade::SG_Smoke );

	edict_t *pent;
	entvars_t *pevCreate;
	string_t entname = ALLOC_STRING( "weapon_effectspoint" );

	pent = CREATE_NAMED_ENTITY( entname );
	if ( FNullEnt( pent ) )
	{
		ALERT( at_console, "NULL Ent in Smoke Grenade!\n" );
		return;
	}

	pevCreate = VARS( pent );
	pevCreate->origin = pev->origin;
	pevCreate->angles = pev->angles;

	CWeaponEffects *effectPoint = (CWeaponEffects *)CBaseEntity::Instance( pevCreate );
	effectPoint->SetEffectType( ACCESSORY_SMOKEGRENADE );
	effectPoint->m_throwerClasstype = m_throwerClasstype;
	DispatchSpawn( ENT( pevCreate ) );
	pevCreate->owner = ENT(pev);
}

void CGrenade::Detonate2( void )
{
	TraceResult tr;
	Vector		vecSpot;// trace starts here!

	vecSpot = pev->origin + Vector ( 0 , 0 , 8 );
	UTIL_TraceLine ( vecSpot, vecSpot + Vector ( 0, 0, -40 ),  ignore_monsters, ENT(pev), & tr);

	Explode2( &tr, DMG_BLAST );
}

void CGrenade::Detonate3( void )
{
	TraceResult tr;
	Vector		vecSpot;// trace starts here!

	vecSpot = pev->origin + Vector ( 0 , 0 , 8 );
	UTIL_TraceLine ( vecSpot, vecSpot + Vector ( 0, 0, -40 ),  ignore_monsters, ENT(pev), & tr);

	Explode3( &tr, DMG_GRENADE );
}

//
// Contact grenade, explode when it touches something
//
void CGrenade::ExplodeTouch( CBaseEntity *pOther )
{
	TraceResult tr;
	Vector		vecSpot;// trace starts here!

	pev->enemy = pOther->edict();

	vecSpot = pev->origin - pev->velocity.Normalize() * 32;
	UTIL_TraceLine( vecSpot, vecSpot + pev->velocity.Normalize() * 64, ignore_monsters, ENT(pev), &tr );

	Explode3( &tr, DMG_BLAST );
}

void CGrenade::DangerSoundThink( void )
{
	if (!IsInWorld())
	{
		UTIL_Remove( this );
		return;
	}

	CSoundEnt::InsertSound ( bits_SOUND_DANGER, pev->origin + pev->velocity * 0.5, pev->velocity.Length( ), 0.2 );
	pev->nextthink = gpGlobals->time + 0.2;

	if (pev->waterlevel != 0)
	{
		pev->velocity = pev->velocity * 0.5;
	}
}

void CGrenade::BounceTouch( CBaseEntity *pOther )
{
	// don't hit the guy that launched this grenade
	if ( pOther->edict() == pev->owner )
		return;

	if ( !strcmp( STRING(pOther->pev->classname), "func_breakable" ) && pOther->pev->rendermode != kRenderNormal )
	{
		CBreakable *breakable = (CBreakable *)pOther;
		if ( breakable->m_grenadeTouch )
		{
			pev->velocity = pev->velocity * -1.5;
			return;
		}
	}

	Vector vecTestVelocity;
	// this is my heuristic for modulating the grenade velocity because grenades dropped purely vertical
	// or thrown very far tend to slow down too quickly for me to always catch just by testing velocity.
	// trimming the Z velocity a bit seems to help quite a bit.
	vecTestVelocity = pev->velocity;
	vecTestVelocity.z *= 0.7;

	if ( !m_fRegisteredSound && vecTestVelocity.Length() <= 60 )
	{
		//ALERT( at_console, "Grenade Registered!: %f\n", vecTestVelocity.Length() );

		// grenade is moving really slow. It's probably very close to where it will ultimately stop moving.
		// go ahead and emit the danger sound.

		// register a radius louder than the explosion, so we make sure everyone gets out of the way
		CSoundEnt::InsertSound ( bits_SOUND_DANGER, pev->origin, pev->dmg / 0.4, 0.3 );
		m_fRegisteredSound = TRUE;
	}

	if (pev->flags & FL_ONGROUND)
	{
		// add a bit of static friction
		pev->velocity = pev->velocity * 0.8;

		pev->sequence = RANDOM_LONG( 1, 1 );
	}
	else
	{
		BounceSound();
	}
	pev->framerate = pev->velocity.Length() / 200.0;
	if (pev->framerate > 1.0)
		pev->framerate = 1;
	else if (pev->framerate < 0.5)
		pev->framerate = 0;

}

void CGrenade::SlideTouch( CBaseEntity *pOther )
{
	// don't hit the guy that launched this grenade
	if ( pOther->edict() == pev->owner )
		return;

	// pev->avelocity = Vector (300, 300, 300);

	if (pev->flags & FL_ONGROUND)
	{
		// add a bit of static friction
		pev->velocity = pev->velocity * 0.95;

		if (pev->velocity.x != 0 || pev->velocity.y != 0)
		{
			// maintain sliding sound
		}
	}
	else
	{
		BounceSound();
	}
}

void CGrenade :: BounceSound( void )
{
	if ( pev->dmg > 50 )
	{
		EMIT_SOUND( ENT(pev), CHAN_VOICE, "weapons/he_bounce-1.wav", 0.25, ATTN_NORM );
		return;
	}
	switch ( RANDOM_LONG( 0, 2 ) )
	{
	case 0:	EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/grenade_hit1.wav", 0.25, ATTN_NORM);	break;
	case 1:	EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/grenade_hit2.wav", 0.25, ATTN_NORM);	break;
	case 2:	EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/grenade_hit3.wav", 0.25, ATTN_NORM);	break;
	}
}

void CGrenade :: TumbleThink( void )
{
	if (!IsInWorld())
	{
		UTIL_Remove( this );
		return;
	}

	StudioFrameAdvance( );
	pev->nextthink = gpGlobals->time + 0.1;

	if (pev->dmgtime - 1 < gpGlobals->time)
	{
		CSoundEnt::InsertSound ( bits_SOUND_DANGER, pev->origin + pev->velocity * (pev->dmgtime - gpGlobals->time), 400, 0.1 );
	}

	if (pev->dmgtime <= gpGlobals->time)
	{
		if ( pev->dmg > 40 )
			SetThink( &CGrenade::Detonate3 );
		else
			SetThink( &CGrenade::Detonate );
	}
	if (pev->waterlevel != 0)
	{
		pev->velocity = pev->velocity * 0.5;
		pev->framerate = 0.2;
	}
}

void CGrenade ::SG_TumbleThink( void )
{
	if (!IsInWorld())
	{
		UTIL_Remove( this );
		return;
	}

	if ( pev->flags & FL_ONGROUND )
		pev->velocity = pev->velocity * 0.95;

	StudioFrameAdvance( );
	pev->nextthink = gpGlobals->time + 0.1;

	if (pev->dmgtime - 1 < gpGlobals->time)
	{
		CSoundEnt::InsertSound ( bits_SOUND_DANGER, pev->origin + pev->velocity * (pev->dmgtime - gpGlobals->time), 400, 0.1 );
	}

	if (pev->dmgtime <= gpGlobals->time && (pev->flags & FL_ONGROUND))
	{
		SetThink( &CGrenade::SG_Detonate );
	}
	if (pev->waterlevel != 0)
	{
		pev->velocity = pev->velocity * 0.5;
		pev->framerate = 0.2;
	}
}

void CGrenade::Spawn( void )
{
	pev->movetype = MOVETYPE_BOUNCE;
	pev->classname = MAKE_STRING( "grenade" );
	m_bIsC4 = false;
	pev->solid = SOLID_BBOX;

	SET_MODEL( ENT(pev), "models/grenade.mdl" );
	UTIL_SetSize( pev, Vector(0, 0, 0), Vector(0, 0, 0) );
	pev->dmg = 30;
	m_fRegisteredSound = FALSE;
}

CGrenade *CGrenade::ShootContact( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity )
{
	CGrenade *pGrenade = GetClassPtr( (CGrenade *)NULL );
	pGrenade->Spawn();
	// contact grenades arc lower
	pGrenade->pev->gravity = 0.5;// lower gravity since grenade is aerodynamic and engine doesn't know it.
	UTIL_SetOrigin( pGrenade->pev, vecStart );
	pGrenade->pev->velocity = vecVelocity;
	pGrenade->pev->angles = UTIL_VecToAngles (pGrenade->pev->velocity);
	pGrenade->pev->owner = ENT(pevOwner);

	// make monsters afaid of it while in the air
	pGrenade->SetThink( &CGrenade::DangerSoundThink );
	pGrenade->pev->nextthink = gpGlobals->time;

	// Tumble in air
	pGrenade->pev->avelocity.x = RANDOM_FLOAT ( -100, -500 );

	// Explode on contact
	pGrenade->SetTouch( &CGrenade::ExplodeTouch );

	pGrenade->pev->dmg = gSkillData.plrDmgM203Grenade;
	pGrenade->m_bJustBlew = true;

	return pGrenade;
}

CGrenade *CGrenade::ShootTimed2( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time, int iTeam, unsigned short usEvent )
{
	CGrenade *pGrenade = GetClassPtr( (CGrenade *)NULL );
	pGrenade->Spawn();

	UTIL_SetOrigin( pGrenade->pev, vecStart );
	pGrenade->pev->velocity = vecVelocity * 1.0;
	pGrenade->pev->angles = pevOwner->angles;
	pGrenade->pev->owner = ENT(pevOwner);

	pGrenade->m_usEvent = usEvent;
	pGrenade->SetTouch( &CGrenade::BounceTouch );
	pGrenade->pev->dmgtime = gpGlobals->time + time;
	pGrenade->SetThink( &CGrenade::TumbleThink );
	pGrenade->pev->nextthink = gpGlobals->time + 0.1;

	pGrenade->pev->sequence = RANDOM_LONG( 3, 6 );
	pGrenade->pev->framerate = 1.0;
	pGrenade->m_bJustBlew = true;
	pGrenade->pev->gravity = 0.55;
	pGrenade->pev->friction = 0.7;
	pGrenade->m_iTeam = iTeam;

	SET_MODEL( ENT(pGrenade->pev), "models/w_hegrenade.mdl" );
	pGrenade->pev->dmg = 175;
	return pGrenade;
}

CGrenade *CGrenade::ShootTimed( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time, float damage, int throwerClasstype )
{
	CGrenade *pGrenade = GetClassPtr( (CGrenade *)NULL );
	pGrenade->Spawn();

	UTIL_SetOrigin( pGrenade->pev, vecStart );
	pGrenade->pev->velocity = vecVelocity;
	pGrenade->pev->angles = pevOwner->angles;
	pGrenade->pev->owner = ENT(pevOwner);

	pGrenade->SetTouch( &CGrenade::BounceTouch );
	pGrenade->pev->dmgtime = gpGlobals->time + time;
	pGrenade->SetThink( &CGrenade::TumbleThink );
	pGrenade->pev->nextthink = gpGlobals->time + 0.1;

	if ( time < 0.1 )
	{
		pGrenade->pev->nextthink = gpGlobals->time;
		pGrenade->pev->velocity = Vector(0, 0, 0);
	}

	pGrenade->pev->sequence = RANDOM_LONG( 3, 6 );
	pGrenade->pev->framerate = 1.0;
	pGrenade->m_bJustBlew = true;
	pGrenade->pev->gravity = 0.5;
	pGrenade->pev->friction = 0.8;

	SET_MODEL( ENT(pGrenade->pev), "models/w_flashbang.mdl" );
	// This build takes throwerClasstype but never copies it to the grenade.
	pGrenade->pev->dmg = damage;
	return pGrenade;
}

void CGrenade::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( !m_bIsC4 )
		return;

	CBasePlayer *player = GetClassPtr( (CBasePlayer *)pActivator->pev );
	if ( player->m_iTeam != CT )
		return;

	if ( !m_bStartDefuse )
	{
		g_engfuncs.pfnSetClientMaxspeed( player->edict(), 1 );

		if ( player->m_bHasDefuser == TRUE )
		{
			UTIL_LogPrintf( "\"%s<%i><%s><CT>\" triggered \"Begin_Bomb_Defuse_With_Kit\"\n",
				STRING(player->pev->netname), GETPLAYERUSERID(player->edict()), GETPLAYERAUTHID(player->edict()) );
			ClientPrint( player->pev, HUD_PRINTCENTER, "#Defusing_Bomb_With_Defuse_Kit" );
			EMIT_SOUND( player->edict(), CHAN_ITEM, "weapons/c4_disarm.wav", 1.0, ATTN_NORM );
			player->m_bIsDefusing = true;
			m_pBombDefuser = pActivator;
			m_bStartDefuse = true;
			m_flDefuseCountDown = gpGlobals->time + 5;
			m_fNextDefuse = gpGlobals->time + 0.5;
			player->SetProgressBarTime( 5 );
		}
		else
		{
			UTIL_LogPrintf( "\"%s<%i><%s><CT>\" triggered \"Begin_Bomb_Defuse_Without_Kit\"\n",
				STRING(player->pev->netname), GETPLAYERUSERID(player->edict()), GETPLAYERAUTHID(player->edict()) );
			ClientPrint( player->pev, HUD_PRINTCENTER, "#Defusing_Bomb_Without_Defuse_Kit" );
			EMIT_SOUND( player->edict(), CHAN_ITEM, "weapons/c4_disarm.wav", 1.0, ATTN_NORM );
			player->m_bIsDefusing = true;
			m_pBombDefuser = pActivator;
			m_bStartDefuse = true;
			m_flDefuseCountDown = gpGlobals->time + 10;
			m_fNextDefuse = gpGlobals->time + 0.5;
			player->SetProgressBarTime( 10 );
		}
	}
	else
		m_fNextDefuse = gpGlobals->time + 0.5;
}

CGrenade *CGrenade::ShootSatchelCharge( entvars_t *pevOwner, Vector vecStart, Vector vecAngles )
{
	CGrenade *pGrenade = GetClassPtr( (CGrenade *)NULL );
	pGrenade->pev->movetype = MOVETYPE_TOSS;
	pGrenade->pev->classname = MAKE_STRING( "grenade" );
	pGrenade->pev->solid = SOLID_BBOX;

	SET_MODEL( ENT(pGrenade->pev), "models/w_c4.mdl" );
	UTIL_SetSize( pGrenade->pev, Vector(0, 0, 0), Vector(8, 8, 8) );
	pGrenade->pev->dmg = 100;
	UTIL_SetOrigin( pGrenade->pev, vecStart );
	pGrenade->pev->velocity = g_vecZero;
	pGrenade->pev->angles = vecAngles;
	pGrenade->pev->owner = ENT(pevOwner);

	pGrenade->SetThink( &CGrenade::C4Think );
	pGrenade->SetTouch( &CGrenade::C4Touch );
	pGrenade->pev->spawnflags = SF_DETONATE;
	pGrenade->pev->nextthink = gpGlobals->time + 0.1;

	pGrenade->m_flNextFreq = gpGlobals->time;
	pGrenade->m_flNextBeep = gpGlobals->time + 0.5;
	pGrenade->m_iCurWave = 0;
	pGrenade->m_fAttenu = 0;
	pGrenade->m_sBeepName = NULL;
	pGrenade->m_flNextBlink = gpGlobals->time + 2.0;
	pGrenade->m_bIsC4 = true;
	pGrenade->m_fNextDefuse = 0;
	pGrenade->m_bStartDefuse = false;
	pGrenade->pev->friction = 0.9;
	pGrenade->m_bJustBlew = false;

	CBasePlayer *owner = (CBasePlayer *)CBaseEntity::Instance( pevOwner );

	return pGrenade;
}

CGrenade *CGrenade::ShootSmokeGrenade( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time, unsigned short usEvent )
{
	CGrenade *pGrenade = GetClassPtr( (CGrenade *)NULL );
	pGrenade->Spawn();

	UTIL_SetOrigin( pGrenade->pev, vecStart );
	pGrenade->pev->velocity = vecVelocity;
	pGrenade->pev->angles = pevOwner->angles;
	pGrenade->pev->owner = ENT(pevOwner);

	pGrenade->m_bLightSmoke = false;
	pGrenade->m_bDetonated = false;
	pGrenade->m_usEvent = usEvent;
	pGrenade->SetTouch( &CGrenade::BounceTouch );
	pGrenade->pev->dmgtime = gpGlobals->time + time;
	pGrenade->SetThink( &CGrenade::SG_TumbleThink );
	pGrenade->pev->nextthink = gpGlobals->time + 0.1;

	if ( time < 0.1 )
	{
		pGrenade->pev->nextthink = gpGlobals->time;
		pGrenade->pev->velocity = Vector(0, 0, 0);
	}

	pGrenade->pev->sequence = RANDOM_LONG( 3, 6 );
	pGrenade->pev->framerate = 1.0;
	pGrenade->m_bJustBlew = true;
	pGrenade->pev->gravity = 0.5;
	pGrenade->pev->friction = 0.8;
	pGrenade->m_SGSmoke = 0;

	SET_MODEL( ENT(pGrenade->pev), "models/w_smokegrenade.mdl" );
	pGrenade->pev->dmg = 35;
	return pGrenade;
}

void CGrenade::C4Think( void )
{
	if ( !IsInWorld() )
	{
		UTIL_Remove( this );
		return;
	}

	pev->nextthink = gpGlobals->time + 0.12;

	if ( gpGlobals->time >= m_flNextFreq )
	{
		m_flNextFreq = gpGlobals->time + m_flNextFreqInterval;
		m_flNextFreqInterval *= 0.9;
		switch ( m_iCurWave )
		{
		case 0:
			m_sBeepName = "weapons/c4_beep1.wav";
			m_fAttenu = 1.5;
			break;
		case 1:
			m_sBeepName = "weapons/c4_beep2.wav";
			m_fAttenu = 1.0;
			break;
		case 2:
			m_sBeepName = "weapons/c4_beep3.wav";
			m_fAttenu = 0.8;
			break;
		case 3:
			m_sBeepName = "weapons/c4_beep4.wav";
			m_fAttenu = 0.5;
			break;
		case 4:
			m_sBeepName = "weapons/c4_beep5.wav";
			m_fAttenu = 0.2;
			break;
		}
		++m_iCurWave;
	}

	if ( gpGlobals->time >= m_flNextBeep )
	{
		m_flNextBeep = gpGlobals->time + 1.4;
		EMIT_SOUND( ENT(pev), CHAN_VOICE, m_sBeepName, 1.0, m_fAttenu );
	}

	if ( gpGlobals->time >= m_flNextBlink )
	{
		m_flNextBlink = gpGlobals->time + 2;
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
			WRITE_BYTE( TE_GLOWSPRITE );
			WRITE_COORD( pev->origin.x );
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z + 5 );
			WRITE_SHORT( g_sModelIndexC4Glow );
			WRITE_BYTE( 1 );
			WRITE_BYTE( 3 );
			WRITE_BYTE( 255 );
		MESSAGE_END();
	}

	if ( gpGlobals->time >= m_flC4Blow )
	{
		if ( m_pentCurBombTarget )
		{
			CBaseEntity *pBombTarget = CBaseEntity::Instance( m_pentCurBombTarget );
			if ( pBombTarget )
				pBombTarget->Use( CBaseEntity::Instance( pev->owner ), this, USE_TOGGLE, 0 );
		}

		if ( pev->waterlevel != 0 )
			UTIL_Remove( this );
		else
			SetThink( &CGrenade::Detonate2 );
	}

	if ( m_bStartDefuse && m_pBombDefuser )
	{
		if ( m_flDefuseCountDown > gpGlobals->time )
		{
			int iOnGround = m_pBombDefuser->pev->flags & FL_ONGROUND;
			if ( gpGlobals->time > m_fNextDefuse || !iOnGround )
			{
				if ( !iOnGround )
					ClientPrint( m_pBombDefuser->pev, HUD_PRINTCENTER, "#C4_Defuse_Must_Be_On_Ground" );

				((CBasePlayer *)m_pBombDefuser)->ResetMaxSpeed();
				((CBasePlayer *)m_pBombDefuser)->m_bIsDefusing = false;
				((CBasePlayer *)m_pBombDefuser)->SetProgressBarTime( 0 );

				m_pBombDefuser = NULL;
				m_bStartDefuse = false;
				m_flDefuseCountDown = 0;
			}
		}
		else
		{
			if ( m_pBombDefuser->pev->deadflag == DEAD_NO )
			{
				MESSAGE_BEGIN( MSG_SPEC, SVC_DIRECTOR );
					WRITE_BYTE( 9 );
					WRITE_BYTE( DRC_CMD_EVENT );
					WRITE_SHORT( ENTINDEX( m_pBombDefuser->edict() ) );
					WRITE_SHORT( 0 );
					WRITE_LONG( 15 | DRC_FLAG_DRAMATIC | DRC_FLAG_FACEPLAYER | DRC_FLAG_FINAL );
				MESSAGE_END();

				UTIL_LogPrintf( "\"%s<%i><%s><CT>\" triggered \"Defused_The_Bomb\"\n",
					STRING(m_pBombDefuser->pev->netname), GETPLAYERUSERID(m_pBombDefuser->edict()),
					GETPLAYERAUTHID(m_pBombDefuser->edict()) );

				UTIL_EmitAmbientSound( edict(), pev->origin, "weapons/c4_beep5.wav", 0, 0, SND_STOP, 0 );
				EMIT_SOUND( m_pBombDefuser->edict(), CHAN_WEAPON, "weapons/c4_disarmed.wav", 1.0, ATTN_NORM );
				UTIL_Remove( this );
				m_bJustBlew = true;

				((CBasePlayer *)m_pBombDefuser)->ResetMaxSpeed();
				((CBasePlayer *)m_pBombDefuser)->m_bIsDefusing = false;

				m_pBombDefuser = NULL;
				m_bStartDefuse = false;
			}
			else
			{
				((CBasePlayer *)m_pBombDefuser)->ResetMaxSpeed();
				((CBasePlayer *)m_pBombDefuser)->m_bIsDefusing = false;

				m_bStartDefuse = false;
				m_pBombDefuser = NULL;
			}
		}
	}
}

void CGrenade::C4Touch( CBaseEntity *pOther )
{
}

void CGrenade :: UseSatchelCharges( entvars_t *pevOwner, SATCHELCODE code )
{
	edict_t *pentFind;
	edict_t *pentOwner;

	if ( !pevOwner )
		return;

	CBaseEntity	*pOwner = CBaseEntity::Instance( pevOwner );

	pentOwner = pOwner->edict();

	pentFind = FIND_ENTITY_BY_CLASSNAME( NULL, "grenade" );
	while ( !FNullEnt( pentFind ) )
	{
		CBaseEntity *pEnt = Instance( pentFind );
		if ( pEnt )
		{
			if ( FBitSet( pEnt->pev->spawnflags, SF_DETONATE ) && pEnt->pev->owner == pentOwner )
			{
				if ( code == SATCHEL_DETONATE )
					pEnt->Use( pOwner, pOwner, USE_ON, 0 );
				else	// SATCHEL_RELEASE
					pEnt->pev->owner = NULL;
			}
		}
		pentFind = FIND_ENTITY_BY_CLASSNAME( pentFind, "grenade" );
	}
}

TYPEDESCRIPTION CGrenade::m_SaveData[] =
{
	DEFINE_FIELD( CGrenade, m_fAttenu, FIELD_FLOAT ),
	DEFINE_FIELD( CGrenade, m_flNextFreq, FIELD_TIME ),
	DEFINE_FIELD( CGrenade, m_flC4Blow, FIELD_TIME ),
	DEFINE_FIELD( CGrenade, m_flNextFreqInterval, FIELD_TIME ),
	DEFINE_FIELD( CGrenade, m_flNextBeep, FIELD_TIME ),
	DEFINE_FIELD( CGrenade, m_flDefuseCountDown, FIELD_TIME ),
	DEFINE_FIELD( CGrenade, m_flNextBlink, FIELD_TIME ),
	DEFINE_FIELD( CGrenade, m_pentCurBombTarget, FIELD_EDICT ),
	DEFINE_FIELD( CGrenade, m_sBeepName, FIELD_POINTER ),
	DEFINE_FIELD( CGrenade, m_bIsC4, FIELD_BOOLEAN ),
	DEFINE_FIELD( CGrenade, m_bStartDefuse, FIELD_BOOLEAN ),
	DEFINE_FIELD( CGrenade, m_SGSmoke, FIELD_INTEGER ),
	DEFINE_FIELD( CGrenade, m_bJustBlew, FIELD_BOOLEAN ),
	DEFINE_FIELD( CGrenade, m_bLightSmoke, FIELD_BOOLEAN ),
	DEFINE_FIELD( CGrenade, m_usEvent, FIELD_INTEGER ),
	DEFINE_FIELD( CGrenade, m_throwerClasstype, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CGrenade, CBaseMonster )
