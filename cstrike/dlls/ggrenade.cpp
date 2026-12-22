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
#include "cs_bot.h"

#define DMG_GRENADE (1 << 24)
#define NORMAL_EXPLOSION_VOLUME 1024
#include "nodes.h"
#include "soundent.h"
#include "decals.h"
#include "career_tasks.h"
#include "hltv.h"
#include "cdll_dll.h"

extern int gmsgBombPickup;
extern int gmsgScenarioIcon;
void Broadcast( const char *sentence );

extern void RadiusFlash( Vector vecSrc, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int iClassIgnore, int bitsDamageType );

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
		pev->origin = pTrace->vecEndPos + (pTrace->vecPlaneNormal * (pev->dmg - 24) * 0.6);
	}

	int iContents = UTIL_PointContents( pev->origin );

	CSoundEnt::InsertSound ( bits_SOUND_COMBAT, pev->origin, NORMAL_EXPLOSION_VOLUME, 3.0 );
	entvars_t *pevOwner;
	if ( pev->owner )
		pevOwner = VARS( pev->owner );
	else
		pevOwner = NULL;

	TheBots->OnEvent( EVENT_FLASHBANG_GRENADE_EXPLODED, CBaseEntity::Instance(pev->owner), (CBaseEntity *)&pev->origin );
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
	mp->m_bTargetBombed = true;
	if ( ((CHalfLifeMultiplay *)g_pGameRules)->IsCareer() )
		TheCareerTasks->LatchRoundEndMessage();

	m_bJustBlew = true;
	mp->CheckWinConditions();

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
	RadiusDamage( pev, pevOwner, mp->m_flBombRadius, CLASS_NONE, bitsDamageType );

	if ( ((CHalfLifeMultiplay *)g_pGameRules)->IsCareer() )
		TheCareerTasks->UnlatchRoundEndMessage();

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

	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_EXPLOSION );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z + 20 );
		WRITE_SHORT( g_sModelIndexFireball3 );
		WRITE_BYTE( 25 );
		WRITE_BYTE( 30 );
		WRITE_BYTE( TE_EXPLFLAG_NONE );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_EXPLOSION );
		WRITE_COORD( pev->origin.x + RANDOM_FLOAT( -64, 64 ) );
		WRITE_COORD( pev->origin.y + RANDOM_FLOAT( -64, 64 ) );
		WRITE_COORD( pev->origin.z + RANDOM_FLOAT( 30, 35 ) );
		WRITE_SHORT( g_sModelIndexFireball2 );
		WRITE_BYTE( 30 );
		WRITE_BYTE( 30 );
		WRITE_BYTE( TE_EXPLFLAG_NONE );
	MESSAGE_END();

	CSoundEnt::InsertSound ( bits_SOUND_COMBAT, pev->origin, NORMAL_EXPLOSION_VOLUME, 3.0 );
	entvars_t *pevOwner;
	if ( pev->owner )
		pevOwner = VARS( pev->owner );
	else
		pevOwner = NULL;

	TheBots->OnEvent( EVENT_HE_GRENADE_EXPLODED, CBaseEntity::Instance(pev->owner) );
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

	{
		int sparkCount = RANDOM_LONG(0,3);
		for ( int i = 0; i < sparkCount; i++ )
			Create( "spark_shower", pev->origin, pTrace->vecPlaneNormal, NULL );
	}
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
	else
	{
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
			WRITE_BYTE( TE_SMOKE );
			WRITE_COORD( pev->origin.x );
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z - 5 );
			WRITE_SHORT( g_sModelIndexSmoke );
			WRITE_BYTE( 35 + RANDOM_FLOAT( 0, 10 ) ); // scale * 10
			WRITE_BYTE( 5 ); // framerate
		MESSAGE_END();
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

		PLAYBACK_EVENT_FULL( 0, NULL, m_usEvent, 0, pev->origin, m_vSmokeDetonate, origin.x, origin.y,
			(int)(origin.z * 100), 4, m_bLightSmoke, 6 );
	}

	int iMaxSmokePuffs = 20;
	float flSmokeInterval = 1.0;
	if ( m_SGSmoke > iMaxSmokePuffs )
	{
		pev->effects |= EF_NODRAW;
		TheBots->RemoveGrenade( this );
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
}

void CGrenade::SG_Detonate( void )
{
	TraceResult tr;
	Vector vecSpot;
	vecSpot = pev->origin + Vector(0, 0, 8);
	UTIL_TraceLine( vecSpot, vecSpot + Vector(0, 0, -40), ignore_monsters, ENT(pev), &tr );

	TheBots->OnEvent( EVENT_SMOKE_GRENADE_EXPLODED, CBaseEntity::Instance(pev->owner) );
	TheBots->AddGrenade( WEAPON_SMOKEGRENADE, this );
	EMIT_SOUND( ENT(pev), CHAN_WEAPON, "weapons/sg_explode.wav", VOL_NORM, ATTN_NORM );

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
	m_vSmokeDetonate = pev->origin;
	pev->velocity.x = RANDOM_FLOAT( -175, 175 );
	pev->velocity.y = RANDOM_FLOAT( -175, 175 );
	pev->velocity.z = RANDOM_FLOAT( 250, 350 );
	pev->nextthink = gpGlobals->time + 0.1f;
	SetThink( &CGrenade::SG_Smoke );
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

	Explode( &tr, DMG_BLAST );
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
		pev->velocity = pev->velocity * -2;
		return;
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
		if ( m_iBounceCount < 5 )
			BounceSound();

		if ( m_iBounceCount >= 10 )
		{
			pev->groundentity = ENT(0);
			pev->flags |= FL_ONGROUND;
			pev->velocity = g_vecZero;
		}
		++m_iBounceCount;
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
	m_iBounceCount = 0;
	pev->movetype = MOVETYPE_BOUNCE;
	MAKE_STRING_CLASS( "grenade", pev );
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
	pGrenade->pev->dmg = 100;
	return pGrenade;
}

CGrenade *CGrenade::ShootTimed( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time )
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
	pGrenade->pev->dmg = 35;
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
		TheBots->OnEvent( EVENT_BOMB_DEFUSING, pActivator );
		if ( ((CHalfLifeMultiplay *)g_pGameRules)->IsCareer() )
			TheCareerTasks->HandleEvent( EVENT_BOMB_DEFUSING );

		if ( player->m_bHasDefuser )
		{
			UTIL_LogPrintf( "\"%s<%i><%s><CT>\" triggered \"Begin_Bomb_Defuse_With_Kit\"\n",
				STRING(player->pev->netname), GETPLAYERUSERID(player->edict()), GETPLAYERAUTHID(player->edict()) );
			ClientPrint( player->pev, HUD_PRINTCENTER, "#Defusing_Bomb_With_Defuse_Kit" );
			EMIT_SOUND( player->edict(), CHAN_ITEM, "weapons/c4_disarm.wav", VOL_NORM, ATTN_NORM );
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
			EMIT_SOUND( player->edict(), CHAN_ITEM, "weapons/c4_disarm.wav", VOL_NORM, ATTN_NORM );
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
	MAKE_STRING_CLASS( "grenade", pGrenade->pev );
	pGrenade->pev->solid = SOLID_BBOX;

	SET_MODEL( ENT(pGrenade->pev), "models/w_c4.mdl" );
	UTIL_SetSize( pGrenade->pev, Vector(-3, -6, 0), Vector(3, 6, 8) );
	pGrenade->pev->dmg = 100;
	UTIL_SetOrigin( pGrenade->pev, vecStart );
	pGrenade->pev->velocity = g_vecZero;
	pGrenade->pev->angles = vecAngles;
	pGrenade->pev->owner = ENT(pevOwner);

	pGrenade->SetThink( &CGrenade::C4Think );
	pGrenade->SetTouch( &CGrenade::C4Touch );
	pGrenade->pev->spawnflags = SF_DETONATE;
	pGrenade->pev->nextthink = gpGlobals->time + 0.1;
	pGrenade->m_flC4Blow = gpGlobals->time + ((CHalfLifeMultiplay *)g_pGameRules)->m_iC4Timer;
	pGrenade->m_flNextFreqInterval = ((CHalfLifeMultiplay *)g_pGameRules)->m_iC4Timer / 4;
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

	CBasePlayer *owner = dynamic_cast<CBasePlayer *>( CBaseEntity::Instance( pevOwner ) );
	if ( owner && owner->IsPlayer() )
		pGrenade->m_pentCurBombTarget = owner->m_pentCurBombTarget;
	else
		pGrenade->m_pentCurBombTarget = NULL;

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

static void AnnounceFlashInterval( float interval, float offset )
{
	if ( UTIL_IsGame( "czero" ) )
	{
		MESSAGE_BEGIN( MSG_ALL, gmsgScenarioIcon );
			WRITE_BYTE( 1 );
			WRITE_STRING( "bombticking" );
			WRITE_BYTE( 255 );
			WRITE_SHORT( interval * 100 );
			WRITE_SHORT( offset * 100 );
		MESSAGE_END();
	}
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
			AnnounceFlashInterval( 1.4, 0 );
			break;
		case 1:
			m_sBeepName = "weapons/c4_beep2.wav";
			m_fAttenu = 1.0;
			AnnounceFlashInterval( 0.7, 0.1 );
			break;
		case 2:
			m_sBeepName = "weapons/c4_beep3.wav";
			m_fAttenu = 0.8;
			AnnounceFlashInterval( 0.4, 0 );
			break;
		case 3:
			m_sBeepName = "weapons/c4_beep4.wav";
			m_fAttenu = 0.5;
			AnnounceFlashInterval( 0.3, 0 );
			break;
		case 4:
			m_sBeepName = "weapons/c4_beep5.wav";
			m_fAttenu = 0.2;
			AnnounceFlashInterval( 0.2, 0 );
			break;
		}
		++m_iCurWave;
	}

	if ( gpGlobals->time >= m_flNextBeep )
	{
		m_flNextBeep = gpGlobals->time + 1.4;
		EMIT_SOUND( ENT(pev), CHAN_VOICE, m_sBeepName, VOL_NORM, m_fAttenu );
		TheBots->OnEvent( EVENT_BOMB_BEEP, this );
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
		TheBots->OnEvent( EVENT_BOMB_EXPLODED );

		MESSAGE_BEGIN( MSG_ALL, gmsgScenarioIcon );
			WRITE_BYTE( 0 );
		MESSAGE_END();

		if ( m_pentCurBombTarget )
		{
			CBaseEntity *pBombTarget = CBaseEntity::Instance( m_pentCurBombTarget );
			if ( pBombTarget )
				pBombTarget->Use( CBaseEntity::Instance( pev->owner ), this, USE_TOGGLE, 0 );
		}

		CBasePlayer *pBombOwner = dynamic_cast<CBasePlayer *>( CBaseEntity::Instance( pev->owner ) );
		if ( pBombOwner )
			pBombOwner->pev->frags += 3;

		MESSAGE_BEGIN( MSG_ALL, gmsgBombPickup );
		MESSAGE_END();
		g_pGameRules->m_bBombDropped = FALSE;

		if ( pev->waterlevel != 0 )
			UTIL_Remove( this );
		else
			SetThink( &CGrenade::Detonate2 );
	}

	if ( m_bStartDefuse )
	{
		if ( GET_PRIVATE( m_pBombDefuser.Get() ) && m_flDefuseCountDown > gpGlobals->time )
		{
			int iOnGround = m_pBombDefuser->pev->flags & FL_ONGROUND;
			if ( gpGlobals->time > m_fNextDefuse || !iOnGround )
			{
				if ( !iOnGround )
					ClientPrint( m_pBombDefuser->pev, HUD_PRINTCENTER, "#C4_Defuse_Must_Be_On_Ground" );

				((CBasePlayer *)GET_PRIVATE( m_pBombDefuser.Get() ))->ResetMaxSpeed();
				((CBasePlayer *)GET_PRIVATE( m_pBombDefuser.Get() ))->m_bIsDefusing = false;
				((CBasePlayer *)GET_PRIVATE( m_pBombDefuser.Get() ))->SetProgressBarTime( 0 );

				m_pBombDefuser = NULL;
				m_bStartDefuse = false;
				m_flDefuseCountDown = 0;
				TheBots->OnEvent( EVENT_BOMB_DEFUSE_ABORTED );
			}
		}
		else
		{
			if ( GET_PRIVATE( m_pBombDefuser.Get() ) && m_pBombDefuser->pev->deadflag == DEAD_NO )
			{
				TheBots->OnEvent( EVENT_BOMB_DEFUSED, ((CBasePlayer *)GET_PRIVATE( m_pBombDefuser.Get() )) );
				Broadcast( "BOMBDEF" );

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
				EMIT_SOUND( m_pBombDefuser->edict(), CHAN_WEAPON, "weapons/c4_disarmed.wav", VOL_NORM, ATTN_NORM );
				UTIL_Remove( this );
				m_bJustBlew = true;

				((CBasePlayer *)GET_PRIVATE( m_pBombDefuser.Get() ))->ResetMaxSpeed();
				((CBasePlayer *)GET_PRIVATE( m_pBombDefuser.Get() ))->m_bIsDefusing = false;

				MESSAGE_BEGIN( MSG_ALL, gmsgScenarioIcon );
					WRITE_BYTE( 0 );
				MESSAGE_END();

				if ( ((CHalfLifeMultiplay *)g_pGameRules)->IsCareer() )
				{
					CBasePlayer *pPlayer = ((CBasePlayer *)GET_PRIVATE( m_pBombDefuser.Get() ));
					if ( !pPlayer->IsBot() )
						TheCareerTasks->HandleEvent( EVENT_BOMB_DEFUSED, pPlayer );
				}

				((CHalfLifeMultiplay *)g_pGameRules)->m_bBombDefused = true;
				((CHalfLifeMultiplay *)g_pGameRules)->CheckWinConditions();
				((CBasePlayer *)GET_PRIVATE( m_pBombDefuser.Get() ))->pev->frags += 3;

				MESSAGE_BEGIN( MSG_ALL, gmsgBombPickup );
				MESSAGE_END();
				g_pGameRules->m_bBombDropped = FALSE;
				m_pBombDefuser = NULL;
				m_bStartDefuse = false;
			}
			else
			{
				if ( GET_PRIVATE( m_pBombDefuser.Get() ) )
				{
					((CBasePlayer *)GET_PRIVATE( m_pBombDefuser.Get() ))->ResetMaxSpeed();
					((CBasePlayer *)GET_PRIVATE( m_pBombDefuser.Get() ))->m_bIsDefusing = false;
				}

				m_bStartDefuse = false;
				m_pBombDefuser = NULL;
				TheBots->OnEvent( EVENT_BOMB_DEFUSE_ABORTED );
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
};

IMPLEMENT_SAVERESTORE( CGrenade, CBaseMonster );
