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

===== triggers.cpp ========================================================

  spawn and use functions for editor-placed triggers

*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "saverestore.h"
#include "trains.h"			// trigger_camera has train functionality
#include "gamerules.h"

#include "triggers.h"
#include "soundent.h"
#include "cdll_dll.h"
#include "skill.h"
#include "shake.h"

extern DLL_GLOBAL BOOL		g_fGameOver;

extern void SetMovedir(entvars_t* pev);
extern Vector VecBModelOrigin( entvars_t* pevBModel );

LINK_ENTITY_TO_CLASS( func_friction, CFrictionModifier );

TYPEDESCRIPTION CFrictionModifier::m_SaveData[] =
{
	DEFINE_FIELD( CFrictionModifier, m_frictionFraction, FIELD_FLOAT ),
};

IMPLEMENT_SAVERESTORE( CFrictionModifier, CBaseEntity )

void CFrictionModifier :: Spawn( void )
{
	pev->solid = SOLID_TRIGGER;
	SET_MODEL(ENT(pev), STRING(pev->model));    // set size and link into world
	pev->movetype = MOVETYPE_NONE;
	SetTouch( &CFrictionModifier::ChangeFriction );
}

void CFrictionModifier :: ChangeFriction( CBaseEntity *pOther )
{
	if ( pOther->pev->movetype != MOVETYPE_BOUNCEMISSILE && pOther->pev->movetype != MOVETYPE_BOUNCE )
		pOther->pev->friction = m_frictionFraction;
}

void CFrictionModifier :: KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "modifier"))
	{
		m_frictionFraction = atof(pkvd->szValue) / 100.0;
		pkvd->fHandled = TRUE;
	}
	else
		CBaseEntity::KeyValue( pkvd );
}

LINK_ENTITY_TO_CLASS( trigger_auto, CAutoTrigger );

TYPEDESCRIPTION CAutoTrigger::m_SaveData[] =
{
	DEFINE_FIELD( CAutoTrigger, m_globalstate, FIELD_STRING ),
	DEFINE_FIELD( CAutoTrigger, triggerType, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CAutoTrigger, CBaseDelay )

void CAutoTrigger::KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "globalstate"))
	{
		m_globalstate = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "triggerstate"))
	{
		int type = atoi( pkvd->szValue );
		switch( type )
		{
		case 0:
			triggerType = USE_OFF;
			break;
		case 2:
			triggerType = USE_TOGGLE;
			break;
		default:
			triggerType = USE_ON;
			break;
		}
		pkvd->fHandled = TRUE;
	}
	else
		CBaseDelay::KeyValue( pkvd );
}

void CAutoTrigger::Spawn( void )
{
	Precache();
}

void CAutoTrigger::Precache( void )
{
	pev->nextthink = gpGlobals->time + 0.1;
}

void CAutoTrigger::Think( void )
{
	if ( !m_globalstate || gGlobalState.EntityGetState( m_globalstate ) == GLOBAL_ON )
	{
		SUB_UseTargets( this, triggerType, 0 );
		if ( pev->spawnflags & SF_AUTO_FIREONCE )
			UTIL_Remove( this );
	}
}

LINK_ENTITY_TO_CLASS( trigger_relay, CTriggerRelay );

TYPEDESCRIPTION CTriggerRelay::m_SaveData[] =
{
	DEFINE_FIELD( CTriggerRelay, triggerType, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CTriggerRelay, CBaseDelay )

void CTriggerRelay::KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "triggerstate"))
	{
		int type = atoi( pkvd->szValue );
		switch( type )
		{
		case 0:
			triggerType = USE_OFF;
			break;
		case 2:
			triggerType = USE_TOGGLE;
			break;
		default:
			triggerType = USE_ON;
			break;
		}
		pkvd->fHandled = TRUE;
	}
	else
		CBaseDelay::KeyValue( pkvd );
}

void CTriggerRelay::Spawn( void )
{
}

void CTriggerRelay::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	SUB_UseTargets( this, triggerType, 0 );
	if ( pev->spawnflags & SF_RELAY_FIREONCE )
		UTIL_Remove( this );
}

LINK_ENTITY_TO_CLASS( multi_manager, CMultiManager );

TYPEDESCRIPTION CMultiManager::m_SaveData[] =
{
	DEFINE_FIELD( CMultiManager, m_cTargets, FIELD_INTEGER ),
	DEFINE_FIELD( CMultiManager, m_index, FIELD_INTEGER ),
	DEFINE_FIELD( CMultiManager, m_startTime, FIELD_TIME ),
	DEFINE_ARRAY( CMultiManager, m_iTargetName, FIELD_STRING, 16 ),
	DEFINE_ARRAY( CMultiManager, m_flTargetDelay, FIELD_FLOAT, 16 ),
};

IMPLEMENT_SAVERESTORE( CMultiManager, CBaseToggle )

void CMultiManager :: KeyValue( KeyValueData *pkvd )
{
	// UNDONE: Maybe this should do something like this:
	//CBaseToggle::KeyValue( pkvd );
	// if ( !pkvd->fHandled )
	// ... etc.

	if (FStrEq(pkvd->szKeyName, "wait"))
	{
		m_flWait = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else // add this field to the target list
	{
		// this assumes that additional fields are targetnames and their values are delay values.
		if ( m_cTargets < MAX_MULTI_TARGETS )
		{
			char tmp[128];

			UTIL_StripToken( pkvd->szKeyName, tmp, sizeof( tmp ) );
			m_iTargetName [ m_cTargets ] = ALLOC_STRING( tmp );
			m_flTargetDelay [ m_cTargets ] = atof (pkvd->szValue);
			m_cTargets++;
			pkvd->fHandled = TRUE;
		}
	}
}

void CMultiManager :: Spawn( void )
{
	pev->solid = SOLID_NOT;
	SetUse ( &CMultiManager::ManagerUse );
	SetThink ( &CMultiManager::ManagerThink);

	// Sort targets
	// Quick and dirty bubble sort
	int swapped = 1;

	while ( swapped )
	{
		swapped = 0;
		for ( int i = 1; i < m_cTargets; i++ )
		{
			if ( m_flTargetDelay[i] < m_flTargetDelay[i-1] )
			{
				// Swap out of order elements
				int name = m_iTargetName[i];
				float delay = m_flTargetDelay[i];
				m_iTargetName[i] = m_iTargetName[i-1];
				m_flTargetDelay[i] = m_flTargetDelay[i-1];
				m_iTargetName[i-1] = name;
				m_flTargetDelay[i-1] = delay;
				swapped = 1;
			}
		}
	}
}

BOOL CMultiManager::HasTarget( string_t targetname )
{
	for ( int i = 0; i < m_cTargets; i++ )
		if ( FStrEq(STRING(targetname), STRING(m_iTargetName[i])) )
			return TRUE;

	return FALSE;
}

void CMultiManager :: ManagerThink ( void )
{
	float	time;

	time = gpGlobals->time - m_startTime;
	while ( m_index < m_cTargets && m_flTargetDelay[ m_index ] <= time )
	{
		FireTargets( STRING( m_iTargetName[ m_index ] ), m_hActivator, this, USE_TOGGLE, 0 );
		m_index++;
	}

	if ( m_index >= m_cTargets )// have we fired all targets?
	{
		SetThink( NULL );
		if ( IsClone() )
		{
			UTIL_Remove( this );
			return;
		}
		SetUse ( &CMultiManager::ManagerUse );// allow manager re-use
	}
	else
		pev->nextthink = m_startTime + m_flTargetDelay[ m_index ];
}

CMultiManager *CMultiManager::Clone( void )
{
	CMultiManager *pMulti = GetClassPtr( (CMultiManager *)NULL );

	edict_t *pEdict = pMulti->pev->pContainingEntity;
	memcpy( pMulti->pev, pev, sizeof(*pev) );
	pMulti->pev->pContainingEntity = pEdict;

	pMulti->pev->spawnflags |= SF_MULTIMAN_CLONE;
	pMulti->m_cTargets = m_cTargets;
	memcpy( pMulti->m_iTargetName, m_iTargetName, sizeof( m_iTargetName ) );
	memcpy( pMulti->m_flTargetDelay, m_flTargetDelay, sizeof( m_flTargetDelay ) );

	return pMulti;
}

void CMultiManager :: ManagerUse ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	// In multiplayer games, clone the MM and execute in the clone (like a thread)
	// to allow multiple players to trigger the same multimanager
	if ( ShouldClone() )
	{
		CMultiManager *pClone = Clone();
		pClone->ManagerUse( pActivator, pCaller, useType, value );
		return;
	}

	m_hActivator = pActivator;
	m_index = 0;
	m_startTime = gpGlobals->time;

	SetUse( NULL );// disable use until all targets have fired

	SetThink ( &CMultiManager::ManagerThink );
	pev->nextthink = gpGlobals->time;
}

LINK_ENTITY_TO_CLASS( env_render, CRenderFxManager );

void CRenderFxManager :: Spawn ( void )
{
	pev->solid = SOLID_NOT;
}

void CRenderFxManager :: Use ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if (!FStringNull(pev->target))
	{
		edict_t* pentTarget	= NULL;
		while ( 1 )
		{
			pentTarget = FIND_ENTITY_BY_TARGETNAME(pentTarget, STRING(pev->target));
			if (FNullEnt(pentTarget))
				break;

			entvars_t *pevTarget = VARS( pentTarget );
			if ( !FBitSet( pev->spawnflags, SF_RENDER_MASKFX ) )
				pevTarget->renderfx = pev->renderfx;
			if ( !FBitSet( pev->spawnflags, SF_RENDER_MASKAMT ) )
				pevTarget->renderamt = pev->renderamt;
			if ( !FBitSet( pev->spawnflags, SF_RENDER_MASKMODE ) )
				pevTarget->rendermode = pev->rendermode;
			if ( !FBitSet( pev->spawnflags, SF_RENDER_MASKCOLOR ) )
				pevTarget->rendercolor = pev->rendercolor;
		}
	}
}

LINK_ENTITY_TO_CLASS( trigger_monsterjump, CTriggerMonsterJump );

void CTriggerMonsterJump :: Spawn ( void )
{
	SetMovedir ( pev );

	InitTrigger ();

	pev->nextthink = 0;
	pev->speed = 200;
	m_flHeight = 150;

	if ( !FStringNull ( pev->targetname ) )
	{// if targetted, spawn turned off
		pev->solid = SOLID_NOT;
		UTIL_SetOrigin( pev, pev->origin ); // Unlink from trigger list
		SetUse( &CTriggerMonsterJump::ToggleUse );
	}
}

void CTriggerMonsterJump :: Think( void )
{
	pev->solid = SOLID_NOT;// kill the trigger for now !!!UNDONE
	UTIL_SetOrigin( pev, pev->origin ); // Unlink from trigger list
	SetThink( NULL );
}

void CTriggerMonsterJump :: Touch( CBaseEntity *pOther )
{
	entvars_t *pevOther = pOther->pev;

	if ( !FBitSet ( pevOther->flags , FL_MONSTER ) )
	{// touched by a non-monster.
		return;
	}

	pevOther->origin.z += 1;

	if ( FBitSet ( pevOther->flags, FL_ONGROUND ) )
	{// clear the onground so physics don't bitch
		pevOther->flags &= ~FL_ONGROUND;
	}

	// toss the monster!
	pevOther->velocity = pev->movedir * pev->speed;
	pevOther->velocity.z += m_flHeight;
	pev->nextthink = gpGlobals->time;
}

void PlayCDTrack( int iTrack )
{
	edict_t *pClient;

	// manually find the single player.
	pClient = g_engfuncs.pfnPEntityOfEntIndex( 1 );

	// Can't play if the client is not connected!
	if ( !pClient )
		return;

	if ( iTrack < -1 || iTrack > 30 )
	{
		ALERT ( at_console, "TriggerCDAudio - Track %d out of range\n" );
		return;
	}

	if ( iTrack == -1 )
	{
		CLIENT_COMMAND ( pClient, "cd stop\n");
	}
	else
	{
		char string [ 64 ];

		sprintf( string, "cd play %3d\n", iTrack );
		CLIENT_COMMAND ( pClient, string);
	}
}

void PlayMP3Track( string_t trackName, int action )
{
	char command[256];
	edict_t *pClient = g_engfuncs.pfnPEntityOfEntIndex(1);
	if ( !pClient )
		return;

	switch ( action )
	{
	default:
		sprintf( command, "mp3 stop\n", STRING(trackName) );
		break;
	case 1:
		sprintf( command, "mp3 play %s\n", STRING(trackName) );
		break;
	case 2:
		sprintf( command, "mp3 loop %s\n", STRING(trackName) );
		break;
	}
	CLIENT_COMMAND( pClient, command );
}

LINK_ENTITY_TO_CLASS( trigger_cdaudio, CTriggerCDAudio );

TYPEDESCRIPTION CTriggerCDAudio::m_SaveData[] =
{
	DEFINE_FIELD( CTriggerCDAudio, m_trackname, FIELD_STRING ),
	DEFINE_FIELD( CTriggerCDAudio, m_loop, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTriggerCDAudio, m_action, FIELD_INTEGER ),
	DEFINE_FIELD( CTriggerCDAudio, m_isMP3, FIELD_BOOLEAN ),
};

CTriggerCDAudio::CTriggerCDAudio()
{
	m_isMP3 = FALSE;
	m_loop = FALSE;
	m_action = 0;
}

void CTriggerCDAudio::KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq( pkvd->szKeyName, "trackname" ) )
	{
		m_trackname = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
		m_isMP3 = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "loop" ) )
	{
		m_loop = atoi( pkvd->szValue ) != 0;
		pkvd->fHandled = TRUE;
	}
}

void CTriggerCDAudio::Restart()
{
}

void CTriggerCDAudio::PlayThink()
{
	if ( m_restarting )
	{
		PlayMP3Track( m_trackname, m_action );
		m_restarting = FALSE;
	}
	pev->nextthink = gpGlobals->time + 2;
}

void CTriggerCDAudio::Spawn()
{
	InitTrigger();
	SetThink( &CTriggerCDAudio::PlayThink );
	pev->nextthink = gpGlobals->time + 1;
}

void CTriggerCDAudio::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( !m_restarting )
		PlayTrack();
}

void CTriggerCDAudio::PlayTrack()
{
	if ( !m_isMP3 )
	{
		PlayCDTrack( (int)pev->health );
	}
	else
	{
		if ( !m_action )
		{
			m_action = m_loop ? 2 : 1;
		}
		else
		{
			m_action = 0;
		}

		PlayMP3Track( m_trackname, m_action );
	}
}

LINK_ENTITY_TO_CLASS( target_cdaudio, CTargetCDAudio );

void CTargetCDAudio :: KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "radius"))
	{
		pev->scale = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else
		CPointEntity::KeyValue( pkvd );
}

void CTargetCDAudio :: Spawn( void )
{
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;

	if ( pev->scale > 0 )
		pev->nextthink = gpGlobals->time + 1.0;
}

void CTargetCDAudio::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	Play();
}

void CTargetCDAudio::Think( void )
{
	edict_t *pClient;

	// manually find the single player.
	pClient = g_engfuncs.pfnPEntityOfEntIndex( 1 );

	// Can't play if the client is not connected!
	if ( !pClient )
		return;

	pev->nextthink = gpGlobals->time + 0.5;

	if ( (pClient->v.origin - pev->origin).Length() <= pev->scale )
		Play();

}

// The placement of the freeze, stealth and gravity spawn methods is
// inferred from Scout's order of the inlined trigger initializers.
void CTriggerFreezePlayer::Spawn()
{
	InitTrigger();
	SetUse( &CTriggerFreezePlayer::FreezeUse );
}

void CTargetCDAudio::Play( void )
{
	PlayCDTrack( (int)pev->health );
	UTIL_Remove(this);
}

LINK_ENTITY_TO_CLASS( trigger_freezeplayer, CTriggerFreezePlayer );

void CTriggerFreezePlayer::FreezeUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	BOOL fireTarget = CheckConditions( pActivator );
	if ( !fireTarget )
		return;

	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
	if ( pev->solid == SOLID_NOT )
	{
		pev->solid = SOLID_TRIGGER;
		pPlayer->EnableControl( TRUE );
		gpGlobals->force_retouch++;
	}
	else
	{
		pev->solid = SOLID_NOT;
		pPlayer->EnableControl( FALSE );
	}
	UTIL_SetOrigin( pev, pev->origin );
}

LINK_ENTITY_TO_CLASS( trigger_zipline, CTriggerZipline );

TYPEDESCRIPTION CTriggerZipline::m_SaveData[] =
{
	DEFINE_FIELD( CTriggerZipline, m_location, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTriggerZipline, m_ziplinetarget, FIELD_STRING ),
};

void CTriggerZipline::KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq( pkvd->szKeyName, "end" ) )
	{
		m_location = atoi( pkvd->szValue ) == 1;
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "start" ) )
	{
		m_location = atoi( pkvd->szValue ) != 1;
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "ziplinetarget" ) )
	{
		m_ziplinetarget = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseTrigger::KeyValue( pkvd );
}

CBaseEntity *CTriggerZipline::FindZiplineTarget()
{
	if ( !m_ziplinetarget )
		return NULL;

	CBaseEntity *target = UTIL_FindEntityByTargetname( NULL, STRING(m_ziplinetarget) );
	return target;
}

void CTriggerZipline::TeleportPlayer( CBaseEntity *teleportee, CBaseEntity *target )
{
	edict_t *pentTarget = NULL;
	entvars_t *pevToucher = teleportee->pev;

	// The original repeats the lookup here, even when supplied with the target.
	pentTarget = FIND_ENTITY_BY_TARGETNAME( pentTarget, STRING(m_ziplinetarget) );
	if (FNullEnt(pentTarget))
	   return;

	Vector tmp = VARS( pentTarget )->origin;

	if ( teleportee->IsPlayer() )
	{
		tmp.z -= pevToucher->mins.z;// make origin adjustments in case the teleportee is a player. (origin in center, not at feet)
	}

	tmp.z++;

	pevToucher->flags &= ~FL_ONGROUND;

	UTIL_SetOrigin( pevToucher, tmp );

	pevToucher->angles = pentTarget->v.angles;

	if ( teleportee->IsPlayer() )
	{
		pevToucher->v_angle = pentTarget->v.angles;
	}

	pevToucher->fixangle = TRUE;
	pevToucher->velocity = pevToucher->basevelocity = g_vecZero;
}

void CTriggerZipline::DoZipline( CBaseEntity *pActivator, CBasePlayer *pPlayer )
{
	if ( !m_location )
	{
		pPlayer->savedHudBits = pPlayer->m_iHideHUD;
		pPlayer->savedIconBits = pPlayer->m_iHudIcons;
		pPlayer->m_iHideHUD |= 0xDB;
		pPlayer->m_iHudIcons = 0;
		pPlayer->GiveNamedItem( "weapon_zipline" );

		CBaseEntity *ziplineTarget = FindZiplineTarget();
		if ( ziplineTarget )
			TeleportPlayer( pPlayer, ziplineTarget );
	}
	else
	{
		pPlayer->m_iHideHUD = pPlayer->savedHudBits;
		pPlayer->m_iHudIcons = pPlayer->savedIconBits;
		pPlayer->AltFireWeapon();
	}

	SUB_UseTargets( this, USE_TOGGLE, 0 );
	if ( pev->spawnflags & 1 )
		UTIL_Remove( this );
}

void CTriggerZipline::ZiplineTouch( CBaseEntity *pActivator )
{
	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
	if ( !pPlayer )
		return;
	if ( !UTIL_IsMasterTriggered( m_sMaster, pActivator ) )
		return;
	SetTouch( NULL );
	DoZipline( pActivator, pPlayer );
}

void CTriggerZipline::ZiplineUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
	if ( !pPlayer )
		return;
	if ( !UTIL_IsMasterTriggered( m_sMaster, pActivator ) )
		return;
	SetUse( NULL );
	DoZipline( pActivator, pPlayer );
}

LINK_ENTITY_TO_CLASS( trigger_incognito, CTriggerIncognito );

// The grouping of the two use handlers, the two teleports and the
// zone initializers is inferred from Scout's function and vtable order.
void CTriggerHud::Spawn()
{
	InitTrigger();
	SetUse( &CTriggerHud::TriggerHudUse );
}

void CTriggerIncognito::Spawn()
{
	InitTrigger();
	SetUse( &CTriggerIncognito::IncognitoUse );
}

void CTriggerIncognito::IncognitoUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	BOOL fireTarget = CheckConditions( pActivator );
	if ( !fireTarget )
		return;

	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
	pPlayer->m_iIncognito = !pPlayer->m_iIncognito;
}

LINK_ENTITY_TO_CLASS( trigger_killtarget, CTriggerKillTarget );

void CTriggerKillTarget::Spawn()
{
	InitTrigger();
	SetTouch( &CTriggerKillTarget::HurtTouch );
	if ( pev->targetname )
		SetUse( &CTriggerKillTarget::KillEmAll );
}

void CTriggerKillTarget::KillEmAll( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	BOOL fireTarget = CheckConditions( pActivator );
	if ( !fireTarget )
		return;

	CBaseEntity *pNewEntity = NULL;
	float dmg = 10;
	if ( pev->spawnflags & 1 )
		dmg = 50;

	if ( FStrEq( STRING(pev->target), "player" ) )
	{
		CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
		if ( pPlayer )
			pPlayer->TakeDamage( pev, pev, pPlayer->pev->health + 10, DMG_FALL );
		return;
	}
	else
	{
		while ( (pNewEntity = UTIL_FindEntityByTargetname( pNewEntity, STRING(pev->target) )) != NULL )
		{
			int olddamage = pNewEntity->pev->takedamage;
			pNewEntity->pev->takedamage = DAMAGE_YES;
			CBaseMonster *monster = pNewEntity->MyMonsterPointer();
			if ( monster )
				monster->m_unkillable = FALSE;
			pNewEntity->TakeDamage( pev, pev, pNewEntity->pev->health + dmg, DMG_GENERIC );
			pNewEntity->pev->takedamage = olddamage;
		}
	}
	if ( pev->spawnflags & 2 )
		UTIL_Remove( this );
}

LINK_ENTITY_TO_CLASS( trigger_hurt, CTriggerHurt );

void CTriggerHurt :: Spawn( void )
{
	InitTrigger();
	SetTouch ( &CTriggerHurt::HurtTouch );

	if ( !FStringNull ( pev->targetname ) )
	{
		SetUse ( &CTriggerHurt::ToggleUse );
	}
	else
	{
		SetUse ( NULL );
	}

	if (m_bitsDamageInflict & DMG_RADIATION)
	{
		SetThink ( &CTriggerHurt::RadiationThink );
		pev->nextthink = gpGlobals->time + RANDOM_FLOAT(0.0, 0.5);
	}

	if ( FBitSet (pev->spawnflags, SF_TRIGGER_HURT_START_OFF) )// if flagged to Start Turned Off, make trigger nonsolid.
		pev->solid = SOLID_NOT;

	UTIL_SetOrigin( pev, pev->origin );		// Link into the list
}

void CTriggerHurt :: RadiationThink( void )
{

	edict_t *pentPlayer;
	CBasePlayer *pPlayer = NULL;
	float flRange;
	entvars_t *pevTarget;
	Vector vecSpot1;
	Vector vecSpot2;
	Vector vecRange;
	Vector origin;
	Vector view_ofs;

	// check to see if a player is in pvs
	// if not, continue

	// set origin to center of trigger so that this check works
	origin = pev->origin;
	view_ofs = pev->view_ofs;

	pev->origin = (pev->absmin + pev->absmax) * 0.5;
	pev->view_ofs = pev->view_ofs * 0.0;

	pentPlayer = FIND_CLIENT_IN_PVS(edict());

	pev->origin = origin;
	pev->view_ofs = view_ofs;

	// reset origin

	if (!FNullEnt(pentPlayer))
	{

		pPlayer = GetClassPtr( (CBasePlayer *)VARS(pentPlayer));

		pevTarget = VARS(pentPlayer);

		// get range to player;

		vecSpot1 = (pev->absmin + pev->absmax) * 0.5;
		vecSpot2 = (pevTarget->absmin + pevTarget->absmax) * 0.5;

		vecRange = vecSpot1 - vecSpot2;
		flRange = vecRange.Length();

		// if player's current geiger counter range is larger
		// than range to this trigger hurt, reset player's
		// geiger counter range

		if (pPlayer->m_flgeigerRange >= flRange)
			pPlayer->m_flgeigerRange = flRange;
	}

	pev->nextthink = gpGlobals->time + 0.25;
}

LINK_ENTITY_TO_CLASS( trigger, CBaseTrigger );

TYPEDESCRIPTION CBaseTrigger::m_SaveData[] =
{
	DEFINE_FIELD( CBaseTrigger, m_cTargets, FIELD_INTEGER ),
	DEFINE_ARRAY( CBaseTrigger, m_iKey, FIELD_STRING, 16 ),
	DEFINE_ARRAY( CBaseTrigger, m_iValue, FIELD_STRING, 16 ),
	DEFINE_FIELD( CBaseTrigger, m_iQueryTarget, FIELD_STRING ),
	DEFINE_FIELD( CBaseTrigger, m_iViewTargetName, FIELD_STRING ),
	DEFINE_FIELD( CBaseTrigger, m_fViewConeDegrees, FIELD_FLOAT ),
};

IMPLEMENT_SAVERESTORE( CBaseTrigger, CBaseToggle )

CBaseTrigger::CBaseTrigger()
{
	m_iQueryTarget = 0;
	m_iViewTargetName = 0;
	m_fViewConeDegrees = 30;
}

void CBaseTrigger::InitTrigger( )
{
	// trigger angles are used for one-way touches.  An angle of 0 is assumed
	// to mean no restrictions, so use a yaw of 360 instead.
	if (pev->angles != g_vecZero)
		SetMovedir(pev);
	pev->solid = SOLID_TRIGGER;
	pev->movetype = MOVETYPE_NONE;
	SET_MODEL(ENT(pev), STRING(pev->model));    // set size and link into world
	if ( CVAR_GET_FLOAT("showtriggers") == 0 )
		SetBits( pev->effects, EF_NODRAW );
}

void CBaseTrigger :: KeyValue( KeyValueData *pkvd )
{
	// There are 32 query slots. The original save table retains only the first 16.
	if ( m_cTargets < 32 )
	{
		char tmp[128];
		UTIL_StripToken( pkvd->szKeyName, tmp, sizeof(tmp) );
		m_iKey[m_cTargets] = ALLOC_STRING( tmp );
		UTIL_StripToken( pkvd->szValue, tmp, sizeof(tmp) );
		m_iValue[m_cTargets] = ALLOC_STRING( tmp );
		m_cTargets++;
	}

	if ( FStrEq( pkvd->szKeyName, "querytarget" ) )
		m_iQueryTarget = ALLOC_STRING( pkvd->szValue );

	if ( FStrEq( pkvd->szKeyName, "viewtarget" ) )
	{
		m_iViewTargetName = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "viewconedegrees" ) )
	{
		m_fViewConeDegrees = atof( pkvd->szValue );
		if ( m_fViewConeDegrees < 1 )
			m_fViewConeDegrees = 1;
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "damage"))
	{
		pev->dmg = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "count"))
	{
		m_cTriggersLeft = (int) atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "damagetype"))
	{
		m_bitsDamageInflict = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else
		CBaseToggle::KeyValue( pkvd );
}

BOOL CBaseTrigger::IsViewObjectVisible( CBaseEntity *pActivator )
{
	if ( !m_iViewTargetName )
		return TRUE;

	if ( !pActivator->IsPlayer() )
		return FALSE;

	CBasePlayer *pPlayer = (CBasePlayer *)pActivator;
	CBaseEntity *target = UTIL_FindEntityByTargetname( NULL, STRING(m_iViewTargetName) );
	return pPlayer->FInViewCone( target, m_fViewConeDegrees ) ? TRUE : FALSE;
}

void CBaseTrigger :: ToggleUse ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	BOOL fireTarget = CheckConditions( pActivator );
	if ( !fireTarget )
		return;

	if ( !IsViewObjectVisible( pActivator ) )
		return;

	if (pev->solid == SOLID_NOT)
	{// if the trigger is off, turn it on
		pev->solid = SOLID_TRIGGER;

		// Force retouch
		gpGlobals->force_retouch++;
	}
	else
	{// turn the trigger off
		pev->solid = SOLID_NOT;
	}
	UTIL_SetOrigin( pev, pev->origin );
}

void CBaseTrigger :: HurtTouch ( CBaseEntity *pOther )
{
	float fldmg;

	BOOL fireTarget = CheckConditions( pOther );
	if ( !fireTarget )
		return;

	if ( !IsViewObjectVisible( pOther ) )
		return;

	if ( !pOther->pev->takedamage )
		return;

	if ( (pev->spawnflags & SF_TRIGGER_HURT_CLIENTONLYTOUCH) && !pOther->IsPlayer() )
	{
		// this trigger is only allowed to touch clients, and this ain't a client.
		return;
	}

	if ( (pev->spawnflags & SF_TRIGGER_HURT_NO_CLIENTS) && pOther->IsPlayer() )
		return;

	// HACKHACK -- In multiplayer, players touch this based on packet receipt.
	// So the players who send packets later aren't always hurt.  Keep track of
	// how much time has passed and whether or not you've touched that player
	if ( g_pGameRules->IsMultiplayer() )
	{
		if ( pev->dmgtime > gpGlobals->time )
		{
			if ( gpGlobals->time != pev->pain_finished )
			{// too early to hurt again, and not same frame with a different entity
				if ( pOther->IsPlayer() )
				{
					int playerMask = 1 << (pOther->entindex() - 1);

					// If I've already touched this player (this time), then bail out
					if ( pev->impulse & playerMask )
						return;

					// Mark this player as touched
					// BUGBUG - There can be only 32 players!
					pev->impulse |= playerMask;
				}
				else
				{
					return;
				}
			}
		}
		else
		{
			// New clock, "un-touch" all players
			pev->impulse = 0;
			if ( pOther->IsPlayer() )
			{
				int playerMask = 1 << (pOther->entindex() - 1);

				// Mark this player as touched
				// BUGBUG - There can be only 32 players!
				pev->impulse |= playerMask;
			}
		}
	}
	else	// Original code -- single player
	{
		if ( pev->dmgtime > gpGlobals->time && gpGlobals->time != pev->pain_finished )
		{// too early to hurt again, and not same frame with a different entity
			return;
		}
	}

	// If this is time_based damage (poison, radiation), override the pev->dmg with a
	// default for the given damage type.  Monsters only take time-based damage
	// while touching the trigger.  Player continues taking damage for a while after
	// leaving the trigger

	fldmg = pev->dmg * 0.5;	// 0.5 seconds worth of damage, pev->dmg is damage/second

	// JAY: Cut this because it wasn't fully realized.  Damage is simpler now.
#if 0
	switch (m_bitsDamageInflict)
	{
	default: break;
	case DMG_POISON:		fldmg = POISON_DAMAGE/4; break;
	case DMG_NERVEGAS:		fldmg = NERVEGAS_DAMAGE/4; break;
	case DMG_RADIATION:		fldmg = RADIATION_DAMAGE/4; break;
	case DMG_PARALYZE:		fldmg = PARALYZE_DAMAGE/4; break; // UNDONE: cut this? should slow movement to 50%
	case DMG_ACID:			fldmg = ACID_DAMAGE/4; break;
	case DMG_SLOWBURN:		fldmg = SLOWBURN_DAMAGE/4; break;
	case DMG_SLOWFREEZE:	fldmg = SLOWFREEZE_DAMAGE/4; break;
	}
#endif

	if ( fldmg < 0 )
	{
		pOther->TakeHealth( -fldmg, m_bitsDamageInflict );
	}
	else
		pOther->TakeDamage( pev, pev, fldmg, m_bitsDamageInflict );

	// Store pain time so we can get all of the other entities on this frame
	pev->pain_finished = gpGlobals->time;

	// Apply damage every half second
	pev->dmgtime = gpGlobals->time + 0.5;// half second delay until this trigger can hurt toucher again

	if ( pev->target )
	{
		// trigger has a target it wants to fire.
		if ( pev->spawnflags & SF_TRIGGER_HURT_CLIENTONLYFIRE )
		{
			// if the toucher isn't a client, don't fire the target!
			if ( !pOther->IsPlayer() )
			{
				return;
			}
		}

		SUB_UseTargets( pOther, USE_TOGGLE, 0 );
		if ( pev->spawnflags & SF_TRIGGER_HURT_TARGETONCE )
			pev->target = 0;
	}
}

void CBaseTrigger :: MultiTouch( CBaseEntity *pOther )
{
	entvars_t	*pevToucher;

	pevToucher = pOther->pev;

	// Only touch clients, monsters, or pushables (depending on flags)
	if ( ((pevToucher->flags & FL_CLIENT) && !(pev->spawnflags & SF_TRIGGER_NOCLIENTS)) ||
		 ((pevToucher->flags & FL_MONSTER) && (pev->spawnflags & SF_TRIGGER_ALLOWMONSTERS)) ||
		 (pev->spawnflags & SF_TRIGGER_PUSHABLES) && FClassnameIs(pevToucher,"func_pushable") )
	{

#if 0
		// if the trigger has an angles field, check player's facing direction
		if (pev->movedir != g_vecZero)
		{
			UTIL_MakeVectors( pevToucher->angles );
			if ( DotProduct( gpGlobals->v_forward, pev->movedir ) < 0 )
				return;         // not facing the right way
		}
#endif

		ActivateMultiTrigger( pOther );
	}
}

void CBaseTrigger :: ActivateMultiTrigger( CBaseEntity *pActivator )
{
	if (pev->nextthink > gpGlobals->time)
		return;         // still waiting for reset time

	if ( HasGlobalState() )
	{
		if ( !IsGlobalStateTriggered() )
			return;
	}
	else if ( !UTIL_IsMasterTriggered( m_sMaster, pActivator ) )
		return;

	BOOL fireTarget = CheckConditions( pActivator );
	if ( !fireTarget )
		return;

	if ( !IsViewObjectVisible( pActivator ) )
		return;

	if (FClassnameIs(pev, "trigger_secret"))
	{
		if ( pev->enemy == NULL || !FClassnameIs(pev->enemy, "player"))
			return;
		gpGlobals->found_secrets++;
	}

	if (!FStringNull(pev->noise))
		EMIT_SOUND(ENT(pev), CHAN_VOICE, (char*)STRING(pev->noise), 1, ATTN_NORM);

// don't trigger again until reset
// pev->takedamage = DAMAGE_NO;

	m_hActivator = pActivator;
	SUB_UseTargets( m_hActivator, USE_TOGGLE, 0 );

	if ( pev->message && pActivator && pActivator->IsPlayer() )
	{
		UTIL_ShowMessage( STRING(pev->message), pActivator );
//		CLIENT_PRINTF( ENT( pActivator->pev ), print_center, STRING(pev->message) );
	}

	if (m_flWait > 0)
	{
		SetThink( &CBaseTrigger::MultiWaitOver );
		pev->nextthink = gpGlobals->time + m_flWait;
	}
	else
	{
		// we can't just remove (self) here, because this is a touch function
		// called while C code is looping through area links...
		SetTouch( NULL );
		pev->nextthink = gpGlobals->time + 0.1;
		SetThink(  &CBaseTrigger::SUB_Remove );
	}
}

void CBaseTrigger :: MultiWaitOver( void )
{
//	if (pev->max_health)
//		{
//		pev->health		= pev->max_health;
//		pev->takedamage	= DAMAGE_YES;
//		pev->solid		= SOLID_BBOX;
//		}
	SetThink( NULL );
}

void CBaseTrigger::CounterUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	BOOL fireTarget = CheckConditions( pActivator );
	if ( !fireTarget )
		return;
	if ( !IsViewObjectVisible( pActivator ) )
		return;

	m_cTriggersLeft--;
	m_hActivator = pActivator;

	if (m_cTriggersLeft < 0)
		return;

	BOOL fTellActivator =
		(m_hActivator != 0) &&
		FClassnameIs(m_hActivator->pev, "player") &&
		!FBitSet(pev->spawnflags, SPAWNFLAG_NOMESSAGE);
	// This build retains the activator lookup but omits the countdown messages.
	if ( m_cTriggersLeft != 0 )
		return;

	ActivateMultiTrigger( m_hActivator );
}

void CBaseTrigger :: TeleportTouch( CBaseEntity *pOther )
{
	entvars_t* pevToucher = pOther->pev;
	edict_t	*pentTarget = NULL;

	BOOL fireTarget = CheckConditions( pOther );
	if ( !fireTarget )
		return;

	if ( !IsViewObjectVisible( pOther ) )
		return;

	// Only teleport monsters or clients
	if ( !FBitSet( pevToucher->flags, FL_CLIENT|FL_MONSTER ) )
		return;

	if (!UTIL_IsMasterTriggered(m_sMaster, pOther))
		return;

	if ( !( pev->spawnflags & SF_TRIGGER_ALLOWMONSTERS ) )
	{// no monsters allowed!
		if ( FBitSet( pevToucher->flags, FL_MONSTER ) )
		{
			return;
		}
	}

	if ( ( pev->spawnflags & SF_TRIGGER_NOCLIENTS ) )
	{// no clients allowed
		if ( pOther->IsPlayer() )
		{
			return;
		}
	}

	pentTarget = FIND_ENTITY_BY_TARGETNAME( pentTarget, STRING(pev->target) );
	if (FNullEnt(pentTarget))
	   return;

	Vector tmp = VARS( pentTarget )->origin;

	if ( pOther->IsPlayer() )
	{
		tmp.z -= pOther->pev->mins.z;// make origin adjustments in case the teleportee is a player. (origin in center, not at feet)
	}

	tmp.z++;

	pevToucher->flags &= ~FL_ONGROUND;

	UTIL_SetOrigin( pevToucher, tmp );

	pevToucher->angles = pentTarget->v.angles;

	if ( pOther->IsPlayer() )
	{
		pevToucher->v_angle = pentTarget->v.angles;
	}

	pevToucher->fixangle = TRUE;
	pevToucher->velocity = pevToucher->basevelocity = g_vecZero;
}

// Inferred single-player helper. With the SDK conversions and the
// expanded atoi below, Scout gives CheckConditions its original clone name.
inline edict_t *GetPlayerTarget()
{
	return INDEXENT( 1 );
}

CBaseEntity *CBaseTrigger::GetQueryTarget( CBaseEntity *pOther )
{
	if ( FStrEq( STRING(m_iQueryTarget), "activator" ) )
		return pOther;
	if ( FStrEq( STRING(m_iQueryTarget), "player" ) )
		return CBaseEntity::Instance( ENT( GetPlayerTarget() ) );

	return UTIL_FindEntityByTargetname( NULL, STRING(m_iQueryTarget) );
}

BOOL CBaseTrigger::CheckConditions( CBaseEntity *pOther )
{
	if ( !m_iQueryTarget )
		return TRUE;

	CBaseEntity *queryent = GetQueryTarget( pOther );
	if ( !queryent )
	{
		ALERT( at_console, "Could not check conditions for triggering %s because the entity is not found", STRING(pOther->pev->targetname) );
		return FALSE;
	}

	CBaseMonster *pMonster = queryent->MyMonsterPointer();
	int i;
	char key[128], value[128];
	entvars_t *p = queryent->pev;
	for ( i = 0; i < m_cTargets; i++ )
	{
		strcpy( key, STRING(m_iKey[i]) );
		strcpy( value, STRING(m_iValue[i]) );
		int valueInt = (int)strtol( value, NULL, 10 );

		if ( FStrEq( key, "healthover" ) )
		{
			if ( p->health < valueInt )
				return FALSE;
		}
		if ( FStrEq( key, "healthunder" ) )
		{
			if ( p->health > valueInt )
				return FALSE;
		}
		if ( FStrEq( key, "healthequal" ) )
		{
			if ( p->health != valueInt )
				return FALSE;
		}
		if ( FStrEq( key, "isdead" ) )
		{
			if ( p->deadflag == DEAD_NO )
				return FALSE;
		}
		if ( FStrEq( key, "hasclassname" ) )
		{
			if ( !FStrEq( STRING(p->classname), value ) )
				return FALSE;
		}
		if ( FStrEq( key, "usingweapon" ) )
		{
			if ( queryent->IsPlayer() )
			{
				if ( p->weaponmodel != valueInt )
					return FALSE;
			}
			else if ( p->weapons != valueInt )
				return FALSE;
		}
		if ( pMonster )
		{
			if ( FStrEq( key, "takingdamage" ) && !pMonster->HasConditions( bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE ) )
				return FALSE;
			// The sound flags are tested against monster conditions in this DLL.
			if ( FStrEq( key, "hearworld" ) )
			{
				if ( !pMonster->HasConditions( bits_COND_HEAR_SOUND ) )
					return FALSE;
				if ( !pMonster->HasConditions( bits_SOUND_WORLD ) )
					return FALSE;
			}
			if ( FStrEq( key, "hearcombat" ) )
			{
				if ( !pMonster->HasConditions( bits_COND_HEAR_SOUND ) )
					return FALSE;
				if ( !pMonster->HasConditions( bits_SOUND_COMBAT ) )
					return FALSE;
			}

			if ( !queryent->IsPlayer() )
			{
				if ( FStrEq( key, "enemyisplayer" ) )
				{
					if ( !pMonster->m_hEnemy || !pMonster->m_hEnemy->IsPlayer() )
						return FALSE;
				}
				if ( FStrEq( key, "seeplayer" ) )
				{
					if ( !pMonster->HasConditions( bits_COND_SEE_CLIENT ) )
						return FALSE;
				}
				if ( FStrEq( key, "hearplayer" ) )
				{
					if ( !pMonster->HasConditions( bits_COND_HEAR_SOUND ) )
						return FALSE;
					if ( !pMonster->HasConditions( bits_SOUND_PLAYER ) )
						return FALSE;
				}
			}
		}
	}
	return TRUE;
}

LINK_ENTITY_TO_CLASS( trigger_multiple, CTriggerMultiple );

void CTriggerMultiple :: Spawn( void )
{
	if (m_flWait == 0)
		m_flWait = 0.2;

	InitTrigger();

	ASSERTSZ(pev->health == 0, "trigger_multiple with health");
//	UTIL_SetOrigin(pev, pev->origin);
//	SET_MODEL( ENT(pev), STRING(pev->model) );
//	if (pev->health > 0)
//		{
//		if (FBitSet(pev->spawnflags, SPAWNFLAG_NOTOUCH))
//			ALERT(at_error, "trigger_multiple spawn: health and notouch don't make sense");
//		pev->max_health = pev->health;
//UNDONE: where to get pfnDie from?
//		pev->pfnDie = multi_killed;
//		pev->takedamage = DAMAGE_YES;
//		pev->solid = SOLID_BBOX;
//		UTIL_SetOrigin(pev, pev->origin);  // make sure it links into the world
//		}
//	else
		{
			SetTouch( &CTriggerMultiple::MultiTouch );
		}
	}

LINK_ENTITY_TO_CLASS( trigger_once, CTriggerOnce );

void CTriggerOnce::Spawn( void )
{
	m_flWait = -1;

	CTriggerMultiple :: Spawn();
}

LINK_ENTITY_TO_CLASS( trigger_counter, CTriggerCounter );

void CTriggerCounter :: Spawn( void )
{
	// By making the flWait be -1, this counter-trigger will disappear after it's activated
	// (but of course it needs cTriggersLeft "uses" before that happens).
	m_flWait = -1;

	if (m_cTriggersLeft == 0)
		m_cTriggersLeft = 2;
	SetUse( &CTriggerCounter::CounterUse );
}

LINK_ENTITY_TO_CLASS( trigger_transition, CTriggerVolume );

void CTriggerVolume :: Spawn( void )
{
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	SET_MODEL(ENT(pev), STRING(pev->model));    // set size and link into world
	pev->model = NULL;
	pev->modelindex = 0;
}

LINK_ENTITY_TO_CLASS( fireanddie, CFireAndDie );

void CFireAndDie::Spawn( void )
{
	pev->classname = MAKE_STRING("fireanddie");
	// Don't call Precache() - it should be called on restore
}

void CFireAndDie::Precache( void )
{
	// This gets called on restore
	pev->nextthink = gpGlobals->time + m_flDelay;
}

void CFireAndDie::Think( void )
{
	SUB_UseTargets( this, USE_TOGGLE, 0 );
	UTIL_Remove( this );
}

LINK_ENTITY_TO_CLASS( trigger_changelevel, CChangeLevel );

TYPEDESCRIPTION CChangeLevel::m_SaveData[] =
{
	DEFINE_ARRAY( CChangeLevel, m_szMapName, FIELD_CHARACTER, 32 ),
	DEFINE_ARRAY( CChangeLevel, m_szLandmarkName, FIELD_CHARACTER, 32 ),
	DEFINE_FIELD( CChangeLevel, m_changeTarget, FIELD_STRING ),
	DEFINE_FIELD( CChangeLevel, m_changeTargetDelay, FIELD_FLOAT ),
};

void CChangeLevel :: KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "map"))
	{
		if (strlen(pkvd->szValue) >= cchMapNameMost)
			ALERT( at_error, "Map name '%s' too long (32 chars)\n", pkvd->szValue );
		strcpy(m_szMapName, pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "landmark"))
	{
		if (strlen(pkvd->szValue) >= cchMapNameMost)
			ALERT( at_error, "Landmark name '%s' too long (32 chars)\n", pkvd->szValue );
		strcpy(m_szLandmarkName, pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "changetarget"))
	{
		m_changeTarget = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "changedelay"))
	{
		m_changeTargetDelay = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseTrigger::KeyValue( pkvd );
}

void CChangeLevel :: Spawn( void )
{
	if ( FStrEq( m_szMapName, "" ) )
		ALERT( at_console, "a trigger_changelevel doesn't have a map" );

	if ( FStrEq( m_szLandmarkName, "" ) )
		ALERT( at_console, "trigger_changelevel to %s doesn't have a landmark", m_szMapName );

	if (!FStringNull ( pev->targetname ) )
	{
		SetUse ( &CChangeLevel::UseChangeLevel );
	}
	InitTrigger();
	if ( !(pev->spawnflags & SF_CHANGELEVEL_USEONLY) )
		SetTouch( &CChangeLevel::TouchChangeLevel );
//	ALERT( at_console, "TRANSITION: %s (%s)\n", m_szMapName, m_szLandmarkName );
}

void CChangeLevel :: ExecuteChangeLevel( void )
{
	MESSAGE_BEGIN( MSG_ALL, SVC_CDTRACK );
		WRITE_BYTE( 3 );
		WRITE_BYTE( 3 );
	MESSAGE_END();

	MESSAGE_BEGIN(MSG_ALL, SVC_INTERMISSION);
	MESSAGE_END();
}

FILE_GLOBAL char st_szNextMap[cchMapNameMost];
FILE_GLOBAL char st_szNextSpot[cchMapNameMost];

edict_t *CChangeLevel :: FindLandmark( const char *pLandmarkName )
{
	edict_t	*pentLandmark;

	pentLandmark = FIND_ENTITY_BY_STRING( NULL, "targetname", pLandmarkName );
	while ( !FNullEnt( pentLandmark ) )
	{
		// Found the landmark
		if ( FClassnameIs( pentLandmark, "info_landmark" ) )
			return pentLandmark;
		else
			pentLandmark = FIND_ENTITY_BY_STRING( pentLandmark, "targetname", pLandmarkName );
	}
	ALERT( at_error, "Can't find landmark %s\n", pLandmarkName );
	return NULL;
}

void CChangeLevel :: UseChangeLevel ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	ChangeLevelNow( pActivator );
}

void CChangeLevel :: ChangeLevelNow( CBaseEntity *pActivator )
{
	edict_t	*pentLandmark;
	LEVELLIST	levels[16];

	ASSERT(!FStrEq(m_szMapName, ""));

	// Don't work in deathmatch
	if ( g_pGameRules->IsDeathmatch() )
		return;

	// Some people are firing these multiple times in a frame, disable
	if ( gpGlobals->time == pev->dmgtime )
		return;

	pev->dmgtime = gpGlobals->time;

	CBaseEntity *pPlayer = CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex( 1 ) );
	if ( !InTransitionVolume( pPlayer, m_szLandmarkName ) )
	{
		ALERT( at_aiconsole, "Player isn't in the transition volume %s, aborting\n", m_szLandmarkName );
		return;
	}

	// Create an entity to fire the changetarget
	if ( m_changeTarget )
	{
		CFireAndDie *pFireAndDie = GetClassPtr( (CFireAndDie *)NULL );
		if ( pFireAndDie )
		{
			// Set target and delay
			pFireAndDie->pev->target = m_changeTarget;
			pFireAndDie->m_flDelay = m_changeTargetDelay;
			pFireAndDie->pev->origin = pPlayer->pev->origin;
			// Call spawn
			DispatchSpawn( pFireAndDie->edict() );
		}
	}
	// This object will get removed in the call to CHANGE_LEVEL, copy the params into "safe" memory
	strcpy(st_szNextMap, m_szMapName);

	m_hActivator = pActivator;
	SUB_UseTargets( pActivator, USE_TOGGLE, 0 );
	st_szNextSpot[0] = 0;	// Init landmark to NULL

	// look for a landmark entity
	pentLandmark = FindLandmark( m_szLandmarkName );
	if ( !FNullEnt( pentLandmark ) )
	{
		strcpy(st_szNextSpot, m_szLandmarkName);
		gpGlobals->vecLandmarkOffset = VARS(pentLandmark)->origin;
	}
//	ALERT( at_console, "Level touches %d levels\n", ChangeList( levels, 16 ) );
	ALERT( at_console, "CHANGE LEVEL: %s %s\n", st_szNextMap, st_szNextSpot );
	CHANGE_LEVEL( st_szNextMap, st_szNextSpot );
}

void CChangeLevel :: TouchChangeLevel( CBaseEntity *pOther )
{
	if (!FClassnameIs(pOther->pev, "player"))
		return;

	ChangeLevelNow( pOther );
}

int CChangeLevel::AddTransitionToList( LEVELLIST *pLevelList, int listCount, const char *pMapName, const char *pLandmarkName, edict_t *pentLandmark )
{
	int i;

	if ( !pLevelList || !pMapName || !pLandmarkName || !pentLandmark )
		return 0;

	for ( i = 0; i < listCount; i++ )
	{
		if ( pLevelList[i].pentLandmark == pentLandmark && strcmp( pLevelList[i].mapName, pMapName ) == 0 )
			return 0;
	}
	strcpy( pLevelList[listCount].mapName, pMapName );
	strcpy( pLevelList[listCount].landmarkName, pLandmarkName );
	pLevelList[listCount].pentLandmark = pentLandmark;
	pLevelList[listCount].vecLandmarkOrigin = VARS(pentLandmark)->origin;

	return 1;
}

int BuildChangeList( LEVELLIST *pLevelList, int maxList )
{
	return CChangeLevel::ChangeList( pLevelList, maxList );
}

int CChangeLevel::InTransitionVolume( CBaseEntity *pEntity, char *pVolumeName )
{
	edict_t	*pentVolume;

	if ( pEntity->ObjectCaps() & FCAP_FORCE_TRANSITION )
		return 1;

	// If you're following another entity, follow it through the transition (weapons follow the player)
	if ( pEntity->pev->movetype == MOVETYPE_FOLLOW )
	{
		if ( pEntity->pev->aiment != NULL )
			pEntity = CBaseEntity::Instance( pEntity->pev->aiment );
	}

	int inVolume = 1;	// Unless we find a trigger_transition, everything is in the volume

	pentVolume = FIND_ENTITY_BY_TARGETNAME( NULL, pVolumeName );
	while ( !FNullEnt( pentVolume ) )
	{
		CBaseEntity *pVolume = CBaseEntity::Instance( pentVolume );

		if ( pVolume && FClassnameIs( pVolume->pev, "trigger_transition" ) )
		{
			if ( pVolume->Intersects( pEntity ) )	// It touches one, it's in the volume
				return 1;
			else
				inVolume = 0;	// Found a trigger_transition, but I don't intersect it -- if I don't find another, don't go!
		}
		pentVolume = FIND_ENTITY_BY_TARGETNAME( pentVolume, pVolumeName );
	}

	return inVolume;
}

#define MAX_ENTITY 512

int CChangeLevel::ChangeList( LEVELLIST *pLevelList, int maxList )
{
	edict_t	*pentChangelevel, *pentLandmark;
	int			i, count;

	count = 0;

	// Find all of the possible level changes on this BSP
	pentChangelevel = FIND_ENTITY_BY_STRING( NULL, "classname", "trigger_changelevel" );
	if ( FNullEnt( pentChangelevel ) )
		return 0;
	while ( !FNullEnt( pentChangelevel ) )
	{
		CChangeLevel *pTrigger;

		pTrigger = GetClassPtr((CChangeLevel *)VARS(pentChangelevel));
		if ( pTrigger )
		{
			// Find the corresponding landmark
			pentLandmark = FindLandmark( pTrigger->m_szLandmarkName );
			if ( pentLandmark )
			{
				// Build a list of unique transitions
				if ( AddTransitionToList( pLevelList, count, pTrigger->m_szMapName, pTrigger->m_szLandmarkName, pentLandmark ) )
				{
					count++;
					if ( count >= maxList )		// FULL!!
						break;
				}
			}
		}
		pentChangelevel = FIND_ENTITY_BY_STRING( pentChangelevel, "classname", "trigger_changelevel" );
	}

	if ( gpGlobals->pSaveData && ((SAVERESTOREDATA *)gpGlobals->pSaveData)->pTable )
	{
		CSave saveHelper( (SAVERESTOREDATA *)gpGlobals->pSaveData );

		for ( i = 0; i < count; i++ )
		{
			int j, entityCount = 0;
			CBaseEntity *pEntList[ MAX_ENTITY ];
			int			 entityFlags[ MAX_ENTITY ];

			// Follow the linked list of entities in the PVS of the transition landmark
			edict_t *pent = UTIL_EntitiesInPVS( pLevelList[i].pentLandmark );

			// Build a list of valid entities in this linked list (we're going to use pent->v.chain again)
			while ( !FNullEnt( pent ) )
			{
				CBaseEntity *pEntity = CBaseEntity::Instance(pent);
				if ( pEntity )
				{
//					ALERT( at_console, "Trying %s\n", STRING(pEntity->pev->classname) );
					int caps = pEntity->ObjectCaps();
					if ( !(caps & FCAP_DONT_SAVE) )
					{
						int flags = 0;

						// If this entity can be moved or is global, mark it
						if ( caps & FCAP_ACROSS_TRANSITION )
							flags |= FENTTABLE_MOVEABLE;
						if ( pEntity->pev->globalname && !pEntity->IsDormant() )
							flags |= FENTTABLE_GLOBAL;
						if ( flags )
						{
							pEntList[ entityCount ] = pEntity;
							entityFlags[ entityCount ] = flags;
							entityCount++;
							if ( entityCount > MAX_ENTITY )
								ALERT( at_error, "Too many entities across a transition!" );
						}
//						else
//							ALERT( at_console, "Failed %s\n", STRING(pEntity->pev->classname) );
					}
//					else
//						ALERT( at_console, "DON'T SAVE %s\n", STRING(pEntity->pev->classname) );
				}
				pent = pent->v.chain;
			}

			for ( j = 0; j < entityCount; j++ )
			{
				// Check to make sure the entity isn't screened out by a trigger_transition
				if ( entityFlags[j] && InTransitionVolume( pEntList[j], pLevelList[i].landmarkName ) )
				{
					// Mark entity table with 1<<i
					int index = saveHelper.EntityIndex( pEntList[j] );
					// Flag it with the level number
					saveHelper.EntityFlagsSet( index, entityFlags[j] | (1<<i) );
				}
//				else
//					ALERT( at_console, "Screened out %s\n", STRING(pEntList[j]->pev->classname) );

			}
		}
	}

	return count;
}

void NextLevel( void )
{
	edict_t* pent;
	CChangeLevel *pChange;

	// find a trigger_changelevel
	pent = FIND_ENTITY_BY_CLASSNAME(NULL, "trigger_changelevel");

	// go back to start if no trigger_changelevel
	if (FNullEnt(pent))
	{
		gpGlobals->mapname = ALLOC_STRING("start");
		pChange = GetClassPtr( (CChangeLevel *)NULL );
		strcpy(pChange->m_szMapName, "start");
	}
	else
		pChange = GetClassPtr( (CChangeLevel *)VARS(pent));

	strcpy(st_szNextMap, pChange->m_szMapName);
	g_fGameOver = TRUE;

	if (pChange->pev->nextthink < gpGlobals->time)
	{
		pChange->SetThink( &CChangeLevel::ExecuteChangeLevel );
		pChange->pev->nextthink = gpGlobals->time + 0.1;
	}
}

LINK_ENTITY_TO_CLASS( func_ladder, CLadder );

void CLadder :: KeyValue( KeyValueData *pkvd )
{
	CBaseTrigger::KeyValue( pkvd );
}

void CLadder :: Precache( void )
{
	// Do all of this in here because we need to 'convert' old saved games
	pev->solid = SOLID_NOT;
	pev->skin = CONTENTS_LADDER;
	if ( CVAR_GET_FLOAT("showtriggers") == 0 )
	{
		pev->rendermode = kRenderTransTexture;
		pev->renderamt = 0;
	}
	pev->effects &= ~EF_NODRAW;
}

void CLadder :: Spawn( void )
{
	Precache();

	SET_MODEL(ENT(pev), STRING(pev->model));    // set size and link into world
	pev->movetype = MOVETYPE_PUSH;
}

LINK_ENTITY_TO_CLASS( trigger_push, CTriggerPush );

void CTriggerPush :: KeyValue( KeyValueData *pkvd )
{
	CBaseTrigger::KeyValue( pkvd );
}

void CTriggerPush :: Spawn( )
{
	if ( pev->angles == g_vecZero )
		pev->angles.y = 360;
	InitTrigger();

	if (pev->speed == 0)
		pev->speed = 100;

	if ( FBitSet (pev->spawnflags, SF_TRIGGER_PUSH_START_OFF) )// if flagged to Start Turned Off, make trigger nonsolid.
		pev->solid = SOLID_NOT;

	SetUse( &CTriggerPush::ToggleUse );

	UTIL_SetOrigin( pev, pev->origin );		// Link into the list
}

void CTriggerPush :: Touch( CBaseEntity *pOther )
{
	entvars_t* pevToucher = pOther->pev;

	// UNDONE: Is there a better way than health to detect things that have physics? (clients/monsters)
	switch( pevToucher->movetype )
	{
	case MOVETYPE_NONE:
	case MOVETYPE_PUSH:
	case MOVETYPE_NOCLIP:
	case MOVETYPE_FOLLOW:
		return;
	}

	if ( !IsViewObjectVisible( pOther ) )
		return;

	if ( pevToucher->solid != SOLID_NOT )
	{
		if ( pevToucher->solid == SOLID_BSP &&
			( !FClassnameIs( pevToucher, "func_pushable" ) || !(pev->spawnflags & SF_TRIGGER_PUSHABLES) ) )
			return;

		// Instant trigger, just transfer velocity and remove
		if (FBitSet(pev->spawnflags, SF_TRIG_PUSH_ONCE))
		{
			pevToucher->velocity = pevToucher->velocity + (pev->speed * pev->movedir);
			if ( pevToucher->velocity.z > 0 )
				pevToucher->flags &= ~FL_ONGROUND;
			UTIL_Remove( this );
		}
		else
		{	// Push field, transfer to base velocity
			Vector vecPush = (pev->speed * pev->movedir);
			if ( pevToucher->flags & FL_BASEVELOCITY )
				vecPush = vecPush +  pevToucher->basevelocity;

			pevToucher->basevelocity = vecPush;

			pevToucher->flags |= FL_BASEVELOCITY;
//			ALERT( at_console, "Vel %f, base %f\n", pevToucher->velocity.z, pevToucher->basevelocity.z );
		}
	}
}

LINK_ENTITY_TO_CLASS( trigger_teleport, CTriggerTeleport );

void CTriggerTeleport::TeleportUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBaseEntity *pPlayer = CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
	if ( pPlayer )
		TeleportTouch( pPlayer );
}

LINK_ENTITY_TO_CLASS( info_teleport_destination, CPointEntity );

void CTriggerZipline::Spawn()
{
	InitTrigger();
	SetUse( &CTriggerZipline::ZiplineUse );
	SetTouch( &CTriggerZipline::ZiplineTouch );
}

void CTriggerTeleport :: Spawn( void )
{
	InitTrigger();

	SetTouch( &CTriggerTeleport::TeleportTouch );
	SetUse( &CTriggerTeleport::TeleportUse );
}

LINK_ENTITY_TO_CLASS( trigger_autosave, CTriggerSave );

void CTriggerSave::Spawn( void )
{
	if ( g_pGameRules->IsDeathmatch() )
	{
		REMOVE_ENTITY( ENT(pev) );
		return;
	}

	InitTrigger();
	SetTouch( (pev->spawnflags & 1) ? NULL : &CTriggerSave::SaveTouch );
	SetUse( &CTriggerSave::SaveUse );
}

void CTriggerSave::SaveTouch( CBaseEntity *pOther )
{
	if ( !UTIL_IsMasterTriggered( m_sMaster, pOther ) )
		return;

	// Only save on clients
	if ( !pOther->IsPlayer() || ((CBasePlayer *)pOther)->m_endingMission )
		return;

	SetTouch( NULL );
	UTIL_Remove( this );
	SERVER_COMMAND( "autosave\n" );
}

void CTriggerSave::SaveUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
	if ( pPlayer && !pPlayer->m_endingMission )
		SERVER_COMMAND( "autosave\n" );
}

LINK_ENTITY_TO_CLASS( trigger_endsection, CTriggerEndSection );

void CTriggerEndSection::EndSectionUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	// Only save on clients
	if ( pActivator && !pActivator->IsNetClient() )
		return;

	SetUse( NULL );

	if ( pev->message )
	{
		g_engfuncs.pfnEndSection(STRING(pev->message));
	}
	UTIL_Remove( this );
}

void CTriggerEndSection::Spawn( void )
{
	if ( g_pGameRules->IsDeathmatch() )
	{
		REMOVE_ENTITY( ENT(pev) );
		return;
	}

	InitTrigger();

	SetUse ( &CTriggerEndSection::EndSectionUse );
	// If it is a "use only" trigger, then don't set the touch function.
	if ( ! (pev->spawnflags & SF_ENDSECTION_USEONLY) )
		SetTouch( &CTriggerEndSection::EndSectionTouch );
}

void CTriggerEndSection::EndSectionTouch( CBaseEntity *pOther )
{
	// Only save on clients
	if ( !pOther->IsNetClient() )
		return;

	SetTouch( NULL );

	if (pev->message)
	{
		g_engfuncs.pfnEndSection(STRING(pev->message));
	}
	UTIL_Remove( this );
}

void CTriggerEndSection :: KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "section"))
	{
//		m_iszSectionName = ALLOC_STRING( pkvd->szValue );
		// Store this in message so we don't have to write save/restore for this ent
		pev->message = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseTrigger::KeyValue( pkvd );
}

LINK_ENTITY_TO_CLASS( trigger_endmission, CTriggerEndMission );

TYPEDESCRIPTION CTriggerEndMission::m_SaveData[] =
{
	DEFINE_FIELD( CTriggerEndMission, duration, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerEndMission, holdtime, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerEndMission, alphaamt, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerEndMission, r, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerEndMission, g, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerEndMission, b, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerEndMission, mp3Name, FIELD_STRING ),
};

void CTriggerEndMission::KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq( pkvd->szKeyName, "nextmap" ) )
	{
		pev->message = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "music" ) )
	{
		mp3Name = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "duration" ) )
	{
		duration = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "holdtime" ) )
	{
		holdtime = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "fade_red" ) )
	{
		r = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "fade_green" ) )
	{
		g = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "fade_blue" ) )
	{
		b = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "fade_alpha" ) )
	{
		alphaamt = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseTrigger::KeyValue( pkvd );
}

void CTriggerEndMission::Spawn()
{
	if ( g_pGameRules->IsDeathmatch() )
	{
		REMOVE_ENTITY( ENT(pev) );
		return;
	}

	InitTrigger();
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	pev->effects = 0;
	pev->frame = 0;
	SetDuration( duration );
	SetHoldTime( holdtime );
	pev->renderamt = alphaamt;
	pev->rendercolor.x = r;
	pev->rendercolor.y = g;
	pev->rendercolor.z = b;
	SetUse( &CTriggerEndMission::EndMissionUse );
	if ( !(pev->spawnflags & SF_ENDSECTION_USEONLY) )
		SetTouch( &CTriggerEndMission::EndMissionTouch );
}

void CTriggerStealth::Spawn()
{
	InitTrigger();
	SetTouch( &CTriggerStealth::TouchTriggerStealth );
}

void CTriggerEndMission::EndMissionTouch( CBaseEntity *pOther )
{
	int fadeFlags = 0;
	if ( !pOther->IsNetClient() )
		return;

	SetTouch( NULL );

	if ( mp3Name )
		PlayMP3Track( mp3Name, 1 );

	fadeFlags |= FFADE_OUT;
	UTIL_ScreenFadeAll( pev->rendercolor, Duration(), HoldTime(), pev->renderamt, fadeFlags );

	if ( pOther && !pOther->IsNetClient() )
		return;

	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
	if ( pPlayer )
	{
		pPlayer->m_endingMission = TRUE;

		unsigned int m_usHolsterBlowtorch = PRECACHE_EVENT( 1, "events/blowtorchholster.sc" );
		PLAYBACK_EVENT_FULL( 0, pPlayer->edict(), m_usHolsterBlowtorch, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
			0, 0, (int)( pPlayer->pev->punchangle.x * 100 ), (int)( pPlayer->pev->punchangle.y * 100 ), FALSE, FALSE );
	}

	SetThink( &CTriggerEndMission::ChangeLevelThink );
	pev->nextthink = gpGlobals->time + HoldTime() + Duration() - 0.1f;
}

void CTriggerGravity::Spawn( void )
{
	InitTrigger();
	SetTouch( &CTriggerGravity::GravityTouch );
}

void CTriggerEndMission::EndMissionUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	SetUse( NULL );
	int fadeFlags = 0;

	if ( mp3Name )
		PlayMP3Track( mp3Name, 1 );

	fadeFlags |= FFADE_OUT;
	UTIL_ScreenFadeAll( pev->rendercolor, Duration(), HoldTime(), pev->renderamt, fadeFlags );

	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
	if ( pPlayer )
	{
		pPlayer->m_endingMission = TRUE;

		unsigned int m_usHolsterBlowtorch = PRECACHE_EVENT( 1, "events/blowtorchholster.sc" );
		PLAYBACK_EVENT_FULL( 0, pPlayer->edict(), m_usHolsterBlowtorch, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
			0, 0, (int)( pPlayer->pev->punchangle.x * 100 ), (int)( pPlayer->pev->punchangle.y * 100 ), FALSE, FALSE );
	}

	SetThink( &CTriggerEndMission::ChangeLevelThink );
	pev->nextthink = gpGlobals->time + HoldTime() + Duration() - 0.1f;
}

void CTriggerEndMission::ChangeLevelThink()
{
	if ( pev->message )
	{
		UpdateLevelLocks( STRING(pev->message) );
		CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
		if ( pPlayer )
		{
			pPlayer->m_bHasNightVision = FALSE;
			pPlayer->m_endingMission = FALSE;
		}
		CHANGE_LEVEL( (char *)STRING(pev->message), NULL );
	}
	UTIL_Remove( this );
}

void CTriggerEndMission::UpdateLevelLocks( const char *levelName )
{
	if ( strstr( levelName, "cz_train" ) )
		CBasePlayer::gLevelLocks |= 1 << 1;
	else if ( strstr( levelName, "cz_recoil" ) )
		CBasePlayer::gLevelLocks |= 1 << 2;
	else if ( strstr( levelName, "cz_lostcause" ) )
		CBasePlayer::gLevelLocks |= 1 << 3;
	else if ( strstr( levelName, "cz_silo" ) )
		CBasePlayer::gLevelLocks |= 1 << 4;
	else if ( strstr( levelName, "cz_brecon" ) )
		CBasePlayer::gLevelLocks |= 1 << 5;
	else if ( strstr( levelName, "cz_druglab" ) )
		CBasePlayer::gLevelLocks |= 1 << 6;
	else if ( strstr( levelName, "cz_motor" ) )
		CBasePlayer::gLevelLocks |= 1 << 7;
	else if ( strstr( levelName, "cz_thinice" ) )
		CBasePlayer::gLevelLocks |= 1 << 8;
	else if ( strstr( levelName, "cz_downed" ) )
		CBasePlayer::gLevelLocks |= 1 << 9;
	else if ( strstr( levelName, "cz_hankagai" ) )
		CBasePlayer::gLevelLocks |= 1 << 10;
	else if ( strstr( levelName, "cz_turncrank" ) )
		CBasePlayer::gLevelLocks |= 1 << 11;
	else if ( strstr( levelName, "alamo" ) )
		CBasePlayer::gLevelLocks |= 1 << 12;
	else if ( strstr( levelName, "cz_hr" ) )
		CBasePlayer::gLevelLocks |= 1 << 13;

	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
	if ( pPlayer )
		pPlayer->m_LevelLocks = CBasePlayer::gLevelLocks;
}

LINK_ENTITY_TO_CLASS( trigger_gravity, CTriggerGravity );

void CTriggerGravity::GravityTouch( CBaseEntity *pOther )
{
	// Only save on clients
	if ( !pOther->IsPlayer() )
		return;

	pOther->pev->gravity = pev->gravity;
}

LINK_ENTITY_TO_CLASS( trigger_changetarget, CTriggerChangeTarget );

TYPEDESCRIPTION CTriggerChangeTarget::m_SaveData[] =
{
	DEFINE_FIELD( CTriggerChangeTarget, m_iszNewTarget, FIELD_STRING ),
};

IMPLEMENT_SAVERESTORE( CTriggerChangeTarget, CBaseDelay )

void CTriggerChangeTarget::KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "m_iszNewTarget"))
	{
		m_iszNewTarget = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseDelay::KeyValue( pkvd );
}

void CTriggerChangeTarget::Spawn( void )
{
}

void CTriggerChangeTarget::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBaseEntity *pTarget = UTIL_FindEntityByString( NULL, "targetname", STRING( pev->target ) );

	if (pTarget)
	{
		pTarget->pev->target = m_iszNewTarget;
		CBaseMonster *pMonster = pTarget->MyMonsterPointer( );
		if (pMonster)
		{
			pMonster->m_pGoalEnt = NULL;
		}
	}
}

LINK_ENTITY_TO_CLASS( trigger_changekeyvalue, CTriggerChangeKeyValue );

TYPEDESCRIPTION CTriggerChangeKeyValue::m_SaveData[] =
{
	DEFINE_FIELD( CTriggerChangeKeyValue, m_cTargets, FIELD_INTEGER ),
	DEFINE_ARRAY( CTriggerChangeKeyValue, m_iKey, FIELD_STRING, 16 ),
	DEFINE_ARRAY( CTriggerChangeKeyValue, m_iValue, FIELD_STRING, 16 ),
	DEFINE_FIELD( CTriggerChangeKeyValue, m_changeTargetName, FIELD_STRING ),
};

IMPLEMENT_SAVERESTORE( CTriggerChangeKeyValue, CBaseDelay )

void CTriggerChangeKeyValue::KeyValue( KeyValueData *pkvd )
{
	if ( !strcmp( pkvd->szKeyName, "origin" ) || !strcmp( pkvd->szKeyName, "target" ) ||
		 !strcmp( pkvd->szKeyName, "targetname" ) || !strcmp( pkvd->szKeyName, "classname" ) )
	{
		CBaseDelay::KeyValue( pkvd );
		return;
	}

	if ( FStrEq( pkvd->szKeyName, "changetarget" ) )
	{
		m_changeTargetName = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}

	if ( m_cTargets < MAX_MULTI_TARGETS )
	{
		char tmp[128];
		UTIL_StripToken( pkvd->szKeyName, tmp, sizeof(tmp) );
		m_iKey[m_cTargets] = ALLOC_STRING( tmp );
		UTIL_StripToken( pkvd->szValue, tmp, sizeof(tmp) );
		m_iValue[m_cTargets] = ALLOC_STRING( tmp );
		m_cTargets++;
		pkvd->fHandled = TRUE;
	}
}

void CTriggerChangeKeyValue::Spawn()
{
}

void CTriggerChangeKeyValue::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	int i;
	CBaseEntity *pTarget = UTIL_FindEntityByString( NULL, "targetname", STRING(pev->target) );
	while ( pTarget )
	{
		for ( i = 0; i < m_cTargets; i++ )
		{
			KeyValueData *kvd = new KeyValueData;
			char tmpkey[128], tmpvalue[128];
			strcpy( tmpkey, STRING(m_iKey[i]) );
			strcpy( tmpvalue, STRING(m_iValue[i]) );
			kvd->szKeyName = tmpkey;
			kvd->szValue = tmpvalue;
			kvd->fHandled = FALSE;
			kvd->szClassName = (char *)STRING(pTarget->pev->classname);
			DispatchKeyValue( pTarget->edict(), kvd );
			delete kvd;
		}

		if ( m_changeTargetName )
			pTarget->pev->target = m_changeTargetName;

		pTarget = UTIL_FindEntityByString( pTarget, "targetname", STRING(pev->target) );
	}
}

LINK_ENTITY_TO_CLASS( trigger_hud, CTriggerHud );

TYPEDESCRIPTION CTriggerHud::m_SaveData[] =
{
	DEFINE_FIELD( CTriggerHud, m_display, FIELD_BOOLEAN ),
};

void CTriggerHud::KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq( pkvd->szKeyName, "display" ) )
	{
		m_display = atoi( pkvd->szValue ) != 0 ? TRUE : FALSE;
		pkvd->fHandled = TRUE;
	}
	else
		CBaseTrigger::KeyValue( pkvd );
}

void CTriggerHud::TriggerHudUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	BOOL fireTarget = CheckConditions( pActivator );
	if ( !fireTarget )
		return;

	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
	if ( m_display )
	{
		pPlayer->m_iHideHUD = pPlayer->savedHudBits;
		pPlayer->m_iHudIcons = pPlayer->savedIconBits;
		gpGlobals->force_retouch++;
	}
	else
	{
		pPlayer->savedHudBits = pPlayer->m_iHideHUD;
		pPlayer->savedIconBits = pPlayer->m_iHudIcons;
		pPlayer->m_iHideHUD |= 0xDB;
		pPlayer->m_iHudIcons = 0;
	}
	UTIL_SetOrigin( pev, pev->origin );
}

LINK_ENTITY_TO_CLASS( trigger_stealth, CTriggerStealth );

TYPEDESCRIPTION CTriggerStealth::m_SaveData[] =
{
	DEFINE_FIELD( CTriggerStealth, m_flCover, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerStealth, m_flCoverTime, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerStealth, m_bPlayerHidden, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTriggerStealth, m_showIcon, FIELD_BOOLEAN ),
};

CTriggerStealth::~CTriggerStealth()
{
	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
	if ( pPlayer && pPlayer->m_stealthTrigger == this )
		pPlayer->m_stealthTrigger = NULL;
}

void CTriggerStealth::KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq( pkvd->szKeyName, "cover" ) )
	{
		m_flCover = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "showicon" ) )
	{
		m_showIcon = atoi( pkvd->szValue ) != 0 ? TRUE : FALSE;
		pkvd->fHandled = TRUE;
	}
	else
		CBaseTrigger::KeyValue( pkvd );
}

void CTriggerStealth::TouchTriggerStealth( CBaseEntity *pOther )
{
	if ( !pOther->IsPlayer() )
		return;

	CBasePlayer *pPlayer = (CBasePlayer *)pOther;
	if ( HasGlobalState() )
	{
		if ( !IsGlobalStateTriggered() )
		{
			pPlayer->m_stealthTrigger = NULL;
			return;
		}
	}
	else if ( !UTIL_IsMasterTriggered( m_sMaster, pOther ) )
	{
		pPlayer->m_stealthTrigger = NULL;
		return;
	}

	pPlayer->m_stealthTrigger = this;
	if ( !(pPlayer->m_iHideHUD & HIDEHUD_WEAPONS) && m_showIcon )
		pPlayer->m_iHudIcons |= HUDICON_STEALTH;
}

BOOL CTriggerStealth::IsPlayerHidden()
{
	edict_t *pPlayer = g_engfuncs.pfnPEntityOfEntIndex(1);
	if ( !pPlayer )
		return FALSE;

	if ( pPlayer->v.absmin[0] > edict()->v.absmax[0] ||
		 pPlayer->v.absmin[1] > edict()->v.absmax[1] ||
		 pPlayer->v.absmin[2] > edict()->v.absmax[2] ||
		 edict()->v.absmin[0] > pPlayer->v.absmax[0] ||
		 edict()->v.absmin[1] > pPlayer->v.absmax[1] ||
		 edict()->v.absmin[2] > pPlayer->v.absmax[2] )
		return FALSE;

	if ( gpGlobals->time > m_flCoverTime )
	{
		m_flCoverTime = gpGlobals->time + RANDOM_FLOAT( 1, 2.5 );
		if ( RANDOM_FLOAT( 0, 100 ) <= m_flCover )
			m_bPlayerHidden = TRUE;
		else
			m_bPlayerHidden = FALSE;
	}
	return m_bPlayerHidden;
}

LINK_ENTITY_TO_CLASS( trigger_camera, CTriggerCamera );

TYPEDESCRIPTION CTriggerCamera::m_SaveData[] =
{
	DEFINE_FIELD( CTriggerCamera, m_hPlayer, FIELD_EHANDLE ),
	DEFINE_FIELD( CTriggerCamera, m_hTarget, FIELD_EHANDLE ),
	DEFINE_FIELD( CTriggerCamera, m_pentPath, FIELD_CLASSPTR ),
	DEFINE_FIELD( CTriggerCamera, m_sPath, FIELD_STRING ),
	DEFINE_FIELD( CTriggerCamera, m_flWait, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerCamera, m_flReturnTime, FIELD_TIME ),
	DEFINE_FIELD( CTriggerCamera, m_flStopTime, FIELD_TIME ),
	DEFINE_FIELD( CTriggerCamera, m_moveDistance, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerCamera, m_targetSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerCamera, m_initialSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerCamera, m_acceleration, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerCamera, m_deceleration, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerCamera, m_state, FIELD_INTEGER ),
	DEFINE_FIELD( CTriggerCamera, m_useOverlay, FIELD_INTEGER ),
	DEFINE_FIELD( CTriggerCamera, m_immediate, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTriggerCamera, m_flMinimumTime, FIELD_TIME ),
};

IMPLEMENT_SAVERESTORE( CTriggerCamera, CBaseDelay )

void CTriggerCamera::Spawn( void )
{
	pev->movetype = MOVETYPE_NOCLIP;
	pev->solid = SOLID_NOT;							// Remove model & collisions
	pev->renderamt = 0;								// The engine won't draw this model if this is set to 0 and blending is on
	pev->rendermode = kRenderTransTexture;

	m_initialSpeed = pev->speed;
	if ( m_acceleration == 0 )
		m_acceleration = 500;
	if ( m_deceleration == 0 )
		m_deceleration = 500;
}

void CTriggerCamera::KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq( pkvd->szKeyName, "wait" ) )
	{
		m_flWait = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	if ( FStrEq( pkvd->szKeyName, "useoverlay" ) )
	{
		m_useOverlay = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "moveto" ) )
	{
		m_sPath = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "acceleration" ) )
	{
		m_acceleration = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "deceleration" ) )
	{
		m_deceleration = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "immediate" ) )
	{
		m_immediate = atoi( pkvd->szValue ) != 0 ? TRUE : FALSE;
		pkvd->fHandled = TRUE;
	}
	else
		CBaseDelay::KeyValue( pkvd );
}

void CTriggerCamera::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( !ShouldToggle( useType, m_state ) )
		return;

	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );

	// Toggle state
	m_state = !m_state;
	if (m_state == 0)
	{
		m_flReturnTime = gpGlobals->time;
		return;
	}
	if ( !pActivator || !pActivator->IsPlayer() )
	{
		pActivator = CBaseEntity::Instance(g_engfuncs.pfnPEntityOfEntIndex( 1 ));
	}

	m_hPlayer = pActivator;

	m_flReturnTime = gpGlobals->time + m_flWait;
	m_flMinimumTime = gpGlobals->time + 0.3;
	pev->speed = m_initialSpeed;
	m_targetSpeed = m_initialSpeed;

	if (FBitSet (pev->spawnflags, SF_CAMERA_PLAYER_TARGET ) )
	{
		m_hTarget = m_hPlayer;
	}
	else
	{
		m_hTarget = GetNextTarget();
	}

	// Nothing to look at!
	if ( m_hTarget == NULL )
	{
		return;
	}

	if (FBitSet (pev->spawnflags, SF_CAMERA_PLAYER_TAKECONTROL ) )
	{
		((CBasePlayer *)pActivator)->EnableControl(FALSE);
	}

	if ( m_sPath )
	{
		m_pentPath = Instance( FIND_ENTITY_BY_TARGETNAME ( NULL, STRING(m_sPath)) );
	}
	else
	{
		m_pentPath = NULL;
	}

	m_flStopTime = gpGlobals->time;
	if ( m_pentPath )
	{
		if ( m_pentPath->pev->speed != 0 )
			m_targetSpeed = m_pentPath->pev->speed;

		m_flStopTime += m_pentPath->GetDelay();
	}

	// copy over player information
	if (FBitSet (pev->spawnflags, SF_CAMERA_PLAYER_POSITION ) )
	{
		UTIL_SetOrigin( pev, pActivator->pev->origin + pActivator->pev->view_ofs );
		pev->angles.x = -pActivator->pev->angles.x;
		pev->angles.y = pActivator->pev->angles.y;
		pev->angles.z = 0;
		pev->velocity = pActivator->pev->velocity;
	}
	else
	{
		pev->velocity = Vector( 0, 0, 0 );
	}

	bool interruptable = false;
	if ( pev->spawnflags & 8 )
		interruptable = true;

	if ( m_useOverlay )
		pPlayer->SetSecurityCamera( true, interruptable ? this : NULL );

	SET_VIEW( pActivator->edict(), edict() );

	SET_MODEL(ENT(pev), STRING(pActivator->pev->model) );

	// follow the player down
	SetThink( &CTriggerCamera::FollowTarget );
	pev->nextthink = gpGlobals->time;

	m_moveDistance = 0;
	Move();
}

BOOL CTriggerCamera::MinimumTimeMet()
{
	return m_flMinimumTime > gpGlobals->time ? FALSE : TRUE;
}

void CTriggerCamera::FollowTarget( )
{
	if (m_hPlayer == NULL)
		return;

	if (m_hTarget == NULL || m_flReturnTime < gpGlobals->time)
	{
		if (m_hPlayer->IsAlive( ))
		{
			SET_VIEW( m_hPlayer->edict(), m_hPlayer->edict() );
			((CBasePlayer *)((CBaseEntity *)m_hPlayer))->EnableControl(TRUE);
		}
		SUB_UseTargets( this, USE_TOGGLE, 0 );
		pev->avelocity = Vector( 0, 0, 0 );
		CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
		if ( m_useOverlay )
			pPlayer->SetSecurityCamera( false, NULL );
		m_state = 0;
		return;
	}

	Vector vecGoal = UTIL_VecToAngles( m_hTarget->pev->origin - pev->origin );
	vecGoal.x = -vecGoal.x;

	if ( !(pev->spawnflags & 16) )
	{
		if (pev->angles.y > 360)
			pev->angles.y -= 360;

		if (pev->angles.y < 0)
			pev->angles.y += 360;

		float dx = vecGoal.x - pev->angles.x;
		float dy = vecGoal.y - pev->angles.y;

		if (dx < -180)
			dx += 360;
		if (dx > 180)
			dx = dx - 360;

		if (dy < -180)
			dy += 360;
		if (dy > 180)
			dy = dy - 360;

		pev->avelocity.x = dx * 40 * gpGlobals->frametime;
		pev->avelocity.y = dy * 40 * gpGlobals->frametime;
	}
	else
	{
		pev->angles.x = vecGoal.x;
		pev->angles.y = vecGoal.y;
		pev->angles.z = vecGoal.z;
		pev->avelocity.x = 0;
		pev->avelocity.y = 0;
		pev->avelocity.z = 0;
		pev->velocity.x = 0;
		pev->velocity.y = 0;
		pev->velocity.z = 0;
	}

	if (!(FBitSet (pev->spawnflags, SF_CAMERA_PLAYER_TAKECONTROL)))
	{
		pev->velocity = pev->velocity * 0.8;
		if (pev->velocity.Length( ) < 10.0)
			pev->velocity = g_vecZero;
	}

	pev->nextthink = gpGlobals->time;

	Move();
}

void CTriggerCamera::Move()
{
	// Not moving on a path, return
	if (!m_pentPath)
		return;

	// Subtract movement from the previous frame
	m_moveDistance -= pev->speed * gpGlobals->frametime;

	// Have we moved enough to reach the target?
	if ( m_moveDistance <= 0 )
	{
		// Fire the passtarget if there is one
		if ( m_pentPath->pev->message )
		{
			FireTargets( STRING(m_pentPath->pev->message), this, this, USE_TOGGLE, 0 );
			if ( FBitSet( m_pentPath->pev->spawnflags, SF_CORNER_FIREONCE ) )
				m_pentPath->pev->message = 0;
		}
		// Time to go to the next target
		m_pentPath = m_pentPath->GetNextTarget();

		// Set up next corner
		if ( !m_pentPath )
		{
			pev->velocity = g_vecZero;
		}
		else
		{
			if ( m_pentPath->pev->speed != 0 )
				m_targetSpeed = m_pentPath->pev->speed;

			Vector delta = m_pentPath->pev->origin - pev->origin;
			m_moveDistance = delta.Length();
			pev->movedir = delta.Normalize();
			m_flStopTime = gpGlobals->time + m_pentPath->GetDelay();
		}
	}

	if ( m_flStopTime > gpGlobals->time )
		pev->speed = UTIL_Approach( 0, pev->speed, m_deceleration * gpGlobals->frametime );
	else
		pev->speed = UTIL_Approach( m_targetSpeed, pev->speed, m_acceleration * gpGlobals->frametime );

	float fraction = 2 * gpGlobals->frametime;
	pev->velocity = ((pev->movedir * pev->speed) * fraction) + (pev->velocity * (1-fraction));
}

LINK_ENTITY_TO_CLASS( trigger_usetool, CTriggerUseTool );

TYPEDESCRIPTION CTriggerUseTool::m_SaveData[] =
{
	DEFINE_FIELD( CTriggerUseTool, m_iToolName, FIELD_STRING ),
	DEFINE_FIELD( CTriggerUseTool, m_iToolTarget, FIELD_STRING ),
	DEFINE_FIELD( CTriggerUseTool, m_iToolSet, FIELD_INTEGER ),
	DEFINE_FIELD( CTriggerUseTool, m_iDefuseTime, FIELD_INTEGER ),
	DEFINE_FIELD( CTriggerUseTool, m_iRCBombTarget, FIELD_STRING ),
	DEFINE_FIELD( CTriggerUseTool, m_bombPlanted, FIELD_BOOLEAN ),
};

void CTriggerUseTool::Spawn()
{
	InitTrigger();
	SetTouch( &CTriggerUseTool::TouchTriggerUseTool );
	SetUse( &CTriggerUseTool::FireUseTarget );
}

void CTriggerUseTool::PreKillTarget()
{
	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
	if ( pPlayer->m_toolTrigger == this )
		pPlayer->m_toolTrigger = NULL;
}

void CTriggerUseTool::FireUseTarget( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( !UTIL_IsMasterTriggered( m_sMaster, pActivator ) )
		return;

	if ( pev->target )
		SUB_UseTargets( pActivator, useType, value );

	if ( pev->spawnflags & 1 )
	{
		CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
		pPlayer->m_toolTrigger = NULL;
		SUB_Remove();
	}
}

void CTriggerUseTool::KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq( pkvd->szKeyName, "toolname" ) )
	{
		m_iToolName = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "tooltarget" ) )
	{
		m_iToolTarget = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "rcbombtarget" ) )
	{
		m_iRCBombTarget = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "toolset" ) )
	{
		m_iToolSet = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "bombdefusetime" ) )
	{
		m_iDefuseTime = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseTrigger::KeyValue( pkvd );
}

void CTriggerUseTool::DisplayToolMessage()
{
	if ( g_iSkillLevel != SKILL_EASY )
		return;

	hudtextparms_t hudTextParms;
	hudTextParms.x = -1;
	hudTextParms.y = 0.01;
	hudTextParms.effect = 0;
	hudTextParms.r1 = 0;
	hudTextParms.g1 = 0;
	hudTextParms.b1 = 255;
	hudTextParms.a1 = 255;
	hudTextParms.r2 = 255;
	hudTextParms.g2 = 255;
	hudTextParms.b2 = 255;
	hudTextParms.a2 = 255;
	hudTextParms.fadeinTime = 0.05;
	hudTextParms.fadeoutTime = 0.05;
	hudTextParms.holdTime = 1;
	hudTextParms.fxTime = 0;
	hudTextParms.channel = 0;

	char tmpstr[255];
	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
	strcpy( tmpstr, STRING(pPlayer->GetActiveWeaponClassname()) );

	if ( FStrEq( STRING(m_iToolName), "weapon_blowtorch" ) || (m_iToolSet & 1) )
		UTIL_HudMessageAll( hudTextParms, "#BLOWTORCH_ZONE" );
	if ( FStrEq( STRING(m_iToolName), "bomb_defuse" ) || (m_iToolSet & 128) )
		UTIL_HudMessageAll( hudTextParms, "#BOMBDEFUSE_ZONE" );
	if ( FStrEq( STRING(m_iToolName), "weapon_briefcase" ) || (m_iToolSet & 2) )
		UTIL_HudMessageAll( hudTextParms, "#BRIEFCASE_ZONE" );
	if ( FStrEq( STRING(m_iToolName), "weapon_camera" ) || (m_iToolSet & 4) )
		UTIL_HudMessageAll( hudTextParms, "#CAMERA_ZONE" );
	if ( FStrEq( STRING(m_iToolName), "weapon_fiberopticcamera" ) || (m_iToolSet & 8) )
		UTIL_HudMessageAll( hudTextParms, "#FIBERCAMERA_ZONE" );
	if ( FStrEq( STRING(m_iToolName), "weapon_radio" ) || (m_iToolSet & 16) )
		UTIL_HudMessageAll( hudTextParms, "#RADIO_ZONE" );
	if ( FStrEq( STRING(m_iToolName), "weapon_radiocontrolledbomb" ) || (m_iToolSet & 32) )
		UTIL_HudMessageAll( hudTextParms, "#RCBOMB_ZONE" );
}

void CTriggerUseTool::TouchTriggerUseTool( CBaseEntity *pOther )
{
	if ( !pOther->IsPlayer() )
		return;
	if ( !UTIL_IsMasterTriggered( m_sMaster, pOther ) )
		return;

	CBasePlayer *pPlayer = (CBasePlayer *)pOther;
	if ( pPlayer->m_toolTrigger != this )
		DisplayToolMessage();

	pPlayer->m_toolTrigger = this;
	char tmpstr[255];
	BOOL pflag = IsPlayerInPosition();
	int wflag = IsPlayerUsingProperTool();

	if ( pPlayer->m_iHideHUD & HIDEHUD_WEAPONS )
		return;

	strcpy( tmpstr, STRING(pPlayer->GetActiveWeaponClassname()) );
	if ( FStrEq( STRING(m_iToolName), "weapon_blowtorch" ) || (m_iToolSet & 1) )
	{
		pPlayer->m_iHudIcons |= HUDICON_BLOWTORCH;
		if ( pflag )
			pPlayer->m_iHudIconsInPosition |= HUDICON_BLOWTORCH;
		pPlayer->m_iHudIconsCorrectWeapon |= wflag;
	}
	if ( FStrEq( STRING(m_iToolName), "bomb_defuse" ) || (m_iToolSet & 128) )
	{
		pPlayer->m_iHudIcons |= HUDICON_BOMBDEFUSE;
		if ( pflag )
			pPlayer->m_iHudIconsInPosition |= HUDICON_BOMBDEFUSE;
		// Defusal sets its HUD bit even when no tool is equipped.
		pPlayer->m_iHudIconsCorrectWeapon |= HUDICON_BOMBDEFUSE;
	}
	if ( FStrEq( STRING(m_iToolName), "weapon_briefcase" ) || (m_iToolSet & 2) )
	{
		pPlayer->m_iHudIcons |= HUDICON_BRIEFCASE;
		if ( pflag )
			pPlayer->m_iHudIconsInPosition |= HUDICON_BRIEFCASE;
		pPlayer->m_iHudIconsCorrectWeapon |= wflag;
	}
	if ( FStrEq( STRING(m_iToolName), "weapon_camera" ) || (m_iToolSet & 4) )
	{
		pPlayer->m_iHudIcons |= HUDICON_CAMERA;
		if ( pflag )
			pPlayer->m_iHudIconsInPosition |= HUDICON_CAMERA;
		pPlayer->m_iHudIconsCorrectWeapon |= wflag;
	}
	if ( FStrEq( STRING(m_iToolName), "weapon_fiberopticcamera" ) || (m_iToolSet & 8) )
	{
		pPlayer->m_iHudIcons |= HUDICON_FIBERCAMERA;
		if ( pflag )
			pPlayer->m_iHudIconsInPosition |= HUDICON_FIBERCAMERA;
		pPlayer->m_iHudIconsCorrectWeapon |= wflag;
	}
	if ( FStrEq( STRING(m_iToolName), "weapon_radio" ) || (m_iToolSet & 16) )
	{
		pPlayer->m_iHudIcons |= HUDICON_RADIO;
		if ( pflag )
			pPlayer->m_iHudIconsInPosition |= HUDICON_RADIO;
		pPlayer->m_iHudIconsCorrectWeapon |= wflag;
	}
	if ( FStrEq( STRING(m_iToolName), "weapon_radiocontrolledbomb" ) || (m_iToolSet & 32) )
	{
		pPlayer->m_iHudIcons |= HUDICON_RADIOBOMB;
		if ( pflag )
			pPlayer->m_iHudIconsInPosition |= HUDICON_RADIOBOMB;
		pPlayer->m_iHudIconsCorrectWeapon |= wflag;
	}
	if ( FStrEq( STRING(m_iToolName), "weapon_syringe" ) || (m_iToolSet & 64) )
	{
		pPlayer->m_iHudIcons |= HUDICON_SYRINGE;
		if ( pflag )
			pPlayer->m_iHudIconsInPosition |= HUDICON_SYRINGE;
		pPlayer->m_iHudIconsCorrectWeapon |= wflag;
	}
}

int CTriggerUseTool::IsPlayerUsingProperTool()
{
	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
	if ( !pPlayer )
		return 0;

	char tmpstr[255];
	strcpy( tmpstr, STRING(pPlayer->GetActiveWeaponClassname()) );

	if ( FStrEq( tmpstr, "bomb_defuse" ) )
	{
		if ( (m_iToolSet & 128) || FStrEq( STRING(m_iToolName), tmpstr ) )
			return 128;
	}
	else if ( FStrEq( tmpstr, "weapon_blowtorch" ) )
	{
		if ( (m_iToolSet & 1) || FStrEq( STRING(m_iToolName), tmpstr ) )
			return 1;
	}
	else if ( FStrEq( tmpstr, "weapon_briefcase" ) )
	{
		if ( (m_iToolSet & 2) || FStrEq( STRING(m_iToolName), tmpstr ) )
			return 2;
	}
	else if ( FStrEq( tmpstr, "weapon_camera" ) )
	{
		if ( (m_iToolSet & 4) || FStrEq( STRING(m_iToolName), tmpstr ) )
			return 4;
	}
	else if ( FStrEq( tmpstr, "weapon_fiberopticcamera" ) )
	{
		if ( (m_iToolSet & 8) || FStrEq( STRING(m_iToolName), tmpstr ) )
			return 8;
	}
	else if ( FStrEq( tmpstr, "weapon_radio" ) )
	{
		if ( (m_iToolSet & 16) || FStrEq( STRING(m_iToolName), tmpstr ) )
			return 16;
	}
	else if ( FStrEq( tmpstr, "weapon_radiocontrolledbomb" ) )
	{
		if ( (m_iToolSet & 32) || FStrEq( STRING(m_iToolName), tmpstr ) )
			return 32;
	}
	// In the original the final name test belongs to the syringe branch.
	else if ( FStrEq( tmpstr, "weapon_syringe" ) || FStrEq( STRING(m_iToolName), tmpstr ) )
	{
		if ( m_iToolSet & 64 )
			return 64;
	}

	return 0;
}

BOOL CTriggerUseTool::IsPlayerInTrigger()
{
	edict_t *pPlayer = g_engfuncs.pfnPEntityOfEntIndex(1);
	if ( !pPlayer )
		return FALSE;

	if ( pPlayer->v.absmin.x > edict()->v.absmax.x )
		return FALSE;
	if ( pPlayer->v.absmin.y > edict()->v.absmax.y )
		return FALSE;
	if ( pPlayer->v.absmin.z > edict()->v.absmax.z )
		return FALSE;
	if ( edict()->v.absmin.x > pPlayer->v.absmax.x )
		return FALSE;
	if ( edict()->v.absmin.y > pPlayer->v.absmax.y )
		return FALSE;
	if ( edict()->v.absmin.z > pPlayer->v.absmax.z )
		return FALSE;
	return TRUE;
}

CBaseEntity *CTriggerUseTool::GetRCBombTarget()
{
	if ( !m_iRCBombTarget )
		return NULL;

	CBaseEntity *target = UTIL_FindEntityByTargetname( NULL, STRING(m_iRCBombTarget) );
	m_bombPlanted = TRUE;
	return target;
}

BOOL CTriggerUseTool::IsBombDefuseTrigger()
{
	return FStrEq( STRING(m_iToolName), "bomb_defuse" );
}

BOOL CTriggerUseTool::IsPlayerInPositionUsingProperTool()
{
	if ( !IsPlayerUsingProperTool() )
		return FALSE;
	if ( !IsPlayerInPosition() )
		return FALSE;
	return TRUE;
}

BOOL CTriggerUseTool::IsPlayerInPosition()
{
	if ( !IsPlayerInTrigger() )
		return FALSE;

	CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex(1) );
	if ( !pPlayer )
		return FALSE;

	if ( !m_iToolTarget )
		return TRUE;

	CBaseEntity *target = UTIL_FindEntityByTargetname( NULL, STRING(m_iToolTarget) );
	if ( target && pPlayer->FInViewCone( target, 30 ) )
		return TRUE;

	return FALSE;
}

LINK_ENTITY_TO_CLASS( trigger_objective, CTriggerObjective );

TYPEDESCRIPTION CTriggerObjective::m_SaveData[] =
{
	DEFINE_FIELD( CTriggerObjective, objectiveState, FIELD_INTEGER ),
	DEFINE_FIELD( CTriggerObjective, objectiveText, FIELD_STRING ),
	DEFINE_FIELD( CTriggerObjective, transition, FIELD_BOOLEAN ),
};

void CTriggerObjective::Spawn()
{
	SetUse( &CTriggerObjective::ObjectiveUse );
}

int CTriggerObjective::ObjectCaps()
{
	if ( transition )
		return CBaseTrigger::ObjectCaps() | FCAP_ACROSS_TRANSITION;
	return CBaseTrigger::ObjectCaps();
}

void CTriggerObjective::KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq( pkvd->szKeyName, "objective" ) )
	{
		objectiveText = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	if ( FStrEq( pkvd->szKeyName, "state" ) )
	{
		objectiveState = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	if ( FStrEq( pkvd->szKeyName, "notransition" ) )
	{
		transition = atoi( pkvd->szValue ) == 0 ? TRUE : FALSE;
		pkvd->fHandled = TRUE;
	}
	else
		CBaseTrigger::KeyValue( pkvd );
}

void CTriggerObjective::ObjectiveUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( !UTIL_IsMasterTriggered( m_sMaster, pActivator ) )
		return;

	if ( pev->target )
		SUB_UseTargets( pActivator, useType, value );

	if ( objectiveState == 0 )
		objectiveState = 1;
	else
		objectiveState = 2;
}

BOOL CTriggerObjective::DisplayObjective( int lineCount )
{
	if ( !objectiveState )
		return FALSE;

	hudtextparms_t hudTextParms;
	hudTextParms.x = 0.1;
	hudTextParms.y = 0.25f + lineCount * 0.04f;
	hudTextParms.effect = 0;
	hudTextParms.r1 = 255;
	hudTextParms.g1 = 255;
	hudTextParms.b1 = 255;
	hudTextParms.a1 = 255;
	hudTextParms.r2 = 255;
	hudTextParms.g2 = 255;
	hudTextParms.b2 = 255;
	hudTextParms.a2 = 255;
	hudTextParms.fadeinTime = 0.5;
	hudTextParms.fadeoutTime = 0.5;
	hudTextParms.holdTime = 5;
	hudTextParms.fxTime = 0;
	hudTextParms.channel = lineCount;

	char tmpstr[255];
	if ( objectiveState == 2 )
	{
		sprintf( tmpstr, "%s_COMPLETE", STRING(objectiveText) );
		hudTextParms.r1 = 0;
		hudTextParms.g1 = 255;
		hudTextParms.b1 = 0;
	}
	else
		strcpy( tmpstr, STRING(objectiveText) );

	UTIL_HudMessageAll( hudTextParms, tmpstr );
	return TRUE;
}

CClientFog::CClientFog()
{
	m_flDensity = 0;
	m_fStartDistance = 1500;
	m_fStopDistance = 2000;
}

void CClientFog::KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq( pkvd->szKeyName, "density" ) )
	{
		m_flDensity = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "fogStartDistance" ) )
	{
		m_fStartDistance = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "fogStopDistance" ) )
	{
		m_fStopDistance = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseEntity::KeyValue( pkvd );
}

void CClientFog::Spawn()
{
	pev->movetype = MOVETYPE_NOCLIP;
	pev->solid = SOLID_NOT;
	pev->renderamt = 0;
	pev->rendermode = kRenderTransTexture;
}

LINK_ENTITY_TO_CLASS( env_fog, CClientFog );

TYPEDESCRIPTION CClientFog::m_SaveData[] =
{
	DEFINE_FIELD( CClientFog, m_flDensity, FIELD_FLOAT ),
	DEFINE_FIELD( CClientFog, m_fStartDistance, FIELD_FLOAT ),
	DEFINE_FIELD( CClientFog, m_fStopDistance, FIELD_FLOAT ),
};

IMPLEMENT_SAVERESTORE( CClientFog, CBaseEntity )

LINK_ENTITY_TO_CLASS( func_rain, CRainZone );
LINK_ENTITY_TO_CLASS( env_rain, CRainZone );

LINK_ENTITY_TO_CLASS( func_snow, CSnowZone );
LINK_ENTITY_TO_CLASS( env_snow, CSnowZone );

void CRainZone::Spawn()
{
	InitTrigger();
}

void CSnowZone::Spawn()
{
	InitTrigger();
}

LINK_ENTITY_TO_CLASS( env_randomweather, CRandomWeather );

void CRandomWeather::Spawn()
{
	pev->movetype = MOVETYPE_NONE;
	pev->solid = SOLID_NOT;
	pev->effects |= EF_NODRAW;
	m_flNextSwitchTime = gpGlobals->time + RANDOM_FLOAT( 20, 25 );
	SetThink( &CRandomWeather::WeatherToggle );
	pev->nextthink = m_flNextSwitchTime;
}

void CRandomWeather::WeatherToggle()
{
	CBaseEntity *pPoint = UTIL_FindEntityByClassname( NULL, "env_snow" );
	while ( pPoint )
	{
		pPoint->pev->iuser2 = !pPoint->pev->iuser2;
		pPoint = UTIL_FindEntityByClassname( pPoint, "env_snow" );
	}

	pPoint = UTIL_FindEntityByClassname( NULL, "env_rain" );
	while ( pPoint )
	{
		pPoint->pev->iuser2 = !pPoint->pev->iuser2;
		pPoint = UTIL_FindEntityByClassname( pPoint, "env_rain" );
	}

	m_flNextSwitchTime = gpGlobals->time + RANDOM_FLOAT( 20, 25 );
	SetThink( &CRandomWeather::WeatherToggle );
	pev->nextthink = m_flNextSwitchTime;
}

LINK_ENTITY_TO_CLASS( trigger_sequence, CTriggerSequence );

TYPEDESCRIPTION CTriggerSequence::m_SaveData[] =
{
	DEFINE_ARRAY( CTriggerSequence, m_sequenceEntryName, FIELD_CHARACTER, 256 ),
	DEFINE_FIELD( CTriggerSequence, m_sequenceStartTime, FIELD_TIME ),
	DEFINE_FIELD( CTriggerSequence, m_activator, FIELD_CLASSPTR ),
	DEFINE_FIELD( CTriggerSequence, m_useType, FIELD_INTEGER ),
	DEFINE_FIELD( CTriggerSequence, m_value, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerSequence, m_isBusy, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTriggerSequence, m_isDisabled, FIELD_BOOLEAN ),
};

IMPLEMENT_SAVERESTORE( CTriggerSequence, CBaseDelay )

CTriggerSequence::CTriggerSequence()
{
	strcpy( m_sequenceEntryName, "" );
	m_sequenceStartTime = 0;
	m_sequenceEntry = NULL;
	m_nextCommand = NULL;
	m_activator = NULL;
	m_caller = NULL;
	m_useType = USE_OFF;
	m_value = 0;
	m_isBusy = FALSE;
	m_isDisabled = FALSE;
	m_fastForward = FALSE;

	StopSequence();
}

void CTriggerSequence::KeyValue( KeyValueData *pkvd )
{
	if ( !stricmp( pkvd->szKeyName, "sequence_id" ) )
	{
		unsigned int maxLen = sizeof( m_sequenceEntryName ) - 1;
		if ( strlen( pkvd->szValue ) > maxLen )
			ALERT( at_error, "Sequence entry label '%s' too long (was %d chars, max is %d)\n",
				pkvd->szValue, strlen(pkvd->szValue), maxLen );

		// As in the original, map labels must fit even after a length diagnostic.
		strcpy( m_sequenceEntryName, pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseDelay::KeyValue( pkvd );
}

void CTriggerSequence::Spawn()
{
	m_sequenceEntry = g_engfuncs.pfnSequenceGet( NULL, m_sequenceEntryName );
}

void CTriggerSequence::Precache()
{
}

void CTriggerSequence::ExecuteFireTargets( char *fireTargetNames )
{
	if ( fireTargetNames )
		FireTargets( fireTargetNames, m_activator, this, m_useType, m_value );
}

void CTriggerSequence::ExecuteKillTargets( char *killTargetNames )
{
	if ( !killTargetNames )
		return;

	edict_t *killTargetEnt = FIND_ENTITY_BY_TARGETNAME( NULL, killTargetNames );
	while ( !FNullEnt( killTargetEnt ) )
	{
		CBaseEntity *killEnt = CBaseEntity::Instance( killTargetEnt );
		killEnt->PreKillTarget();
		// PreKillTarget can change the private entity. The original looks it up again.
		UTIL_Remove( (CBaseEntity *)GET_PRIVATE( killTargetEnt ) );
		killTargetEnt = FIND_ENTITY_BY_TARGETNAME( killTargetEnt, killTargetNames );
	}
}

void CTriggerSequence::ExecuteTextMessage( client_textmessage_t *message, int textChannel )
{
	if ( !message || !message->pMessage )
		return;

	hudtextparms_t hudTextParms;
	hudTextParms.x = message->x;
	hudTextParms.y = message->y;
	hudTextParms.effect = message->effect;
	hudTextParms.r1 = message->r1;
	hudTextParms.g1 = message->g1;
	hudTextParms.b1 = message->b1;
	hudTextParms.a1 = message->a1;
	hudTextParms.r2 = message->r2;
	hudTextParms.g2 = message->g2;
	hudTextParms.b2 = message->b2;
	hudTextParms.a2 = message->a2;
	hudTextParms.fadeinTime = message->fadein;
	hudTextParms.fadeoutTime = message->fadeout;
	hudTextParms.holdTime = message->holdtime;
	hudTextParms.fxTime = message->fxtime;
	hudTextParms.channel = textChannel;

	if ( hudTextParms.holdTime == -1 )
		hudTextParms.holdTime = 1.0f + strlen( message->pMessage ) * 0.05f;

	UTIL_HudMessageAll( hudTextParms, message->pMessage );
}

void CTriggerSequence::ExecuteSound( char *soundName )
{
	if ( soundName )
		SENTENCEG_PlayRndSz( edict(), soundName, 1, ATTN_NONE, 0, PITCH_NORM );
}

void CTriggerSequence::ExecuteSpeech( char *soundName, char *speakerName, char *listenerName, float duration )
{
	if ( !soundName || !speakerName )
		return;

	CBaseEntity *ent = UTIL_FindEntityByTargetname( NULL, speakerName );
	if ( !ent )
		return;

	CBaseMonster *monster = ent->MyMonsterPointer();
	if ( !monster || !pev )
		return;

	CBaseEntity *pListener = UTIL_FindEntityGeneric( listenerName, pev->origin, 4096 );
	monster->PlayScriptedSentence( soundName, duration, 1, ATTN_NORM, TRUE, pListener );
}

void CTriggerSequence::ExecuteSoundOrSpeech( char *soundName, char *speakerName, char *listenerName, float duration )
{
	if ( !soundName )
		return;

	if ( speakerName && !FStrEq( speakerName, "none" ) )
		ExecuteSpeech( soundName, speakerName, listenerName, duration );
	else
		ExecuteSound( soundName );
}

void CTriggerSequence::AdvanceAndCheckForRepeat( int repeatCount )
{
	if ( repeatCount == 0 )
		m_nextCommand = m_nextCommand->nextCommandLine;
	else
		GoToFirstCommand();
}

void CTriggerSequence::GoToFirstCommand()
{
	m_sequenceStartTime = gpGlobals->time;
	m_nextCommand = m_sequenceEntry->firstCommand;
}

void CTriggerSequence::ExecuteSequenceCommand( sequenceCommandLine_s *command )
{
	if ( !command )
		return;

	ExecuteFireTargets( command->fireTargetNames );
	ExecuteKillTargets( command->killTargetNames );
	ExecuteTextMessage( &command->clientMessage, command->textChannel );
	ExecuteSoundOrSpeech( command->soundFileName, command->speakerName, command->listenerName, command->delay );
	AdvanceAndCheckForRepeat( command->repeatCount );
}

void CTriggerSequence::FastForward()
{
	float timeNow = gpGlobals->time;
	float timeNext = m_sequenceStartTime;

	m_nextCommand = m_sequenceEntry->firstCommand;
	while ( timeNext + 0.0001f < timeNow && m_nextCommand )
	{
		timeNext += m_nextCommand->delay;
		m_nextCommand = m_nextCommand->nextCommandLine;
	}
}

void CTriggerSequence::Think()
{
	float timeNow = gpGlobals->time;
	float timeNext = timeNow;

	if ( m_fastForward )
	{
		FastForward();
		m_fastForward = FALSE;
	}

	while ( timeNext <= timeNow && m_nextCommand )
	{
		timeNext += m_nextCommand->delay;
		ExecuteSequenceCommand( m_nextCommand );
	}

	if ( !m_nextCommand )
	{
		StopSequence();
		return;
	}

	if ( !pev )
	{
		StopSequence();
		return;
	}
	pev->nextthink = timeNext;
}

void CTriggerSequence::StopSequence()
{
	m_sequenceStartTime = 0;
	m_nextCommand = NULL;
	m_activator = NULL;
	m_caller = NULL;
	m_useType = USE_OFF;
	m_value = 0;
	m_isBusy = FALSE;
	if ( pev )
		pev->nextthink = 0;
}

void CTriggerSequence::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( !m_sequenceEntry )
	{
		StopSequence();
		UTIL_LogPrintf( "CTriggerSequence: unknown sequence \"%s\"; must be specified \n", m_sequenceEntryName );
		return;
	}

	if ( m_isDisabled )
	{
		UTIL_LogPrintf( "CTriggerSequence: sequence \"%s\" is disabled, not firing.\n", m_sequenceEntryName );
		return;
	}

	if ( pev->spawnflags & 1 )
		m_isDisabled = TRUE;

	StopSequence();
	if ( !m_sequenceEntry->firstCommand )
	{
		UTIL_LogPrintf( "CTriggerSequence: sequence \"%s\" (in file \"%s\") was empty!\n",
			m_sequenceEntryName, m_sequenceEntry->fileName );
		return;
	}

	m_activator = pActivator;
	m_caller = pCaller;
	m_useType = useType;
	m_value = value;
	GoToFirstCommand();
	m_isBusy = TRUE;
	Think();
}

void CTriggerSequence::Restart()
{
	m_nextCommand = NULL;
	m_sequenceEntry = g_engfuncs.pfnSequenceGet( NULL, m_sequenceEntryName );
	m_fastForward = m_isBusy;
}

// These trigger classes all delegate to CBaseTrigger. Split the SDK's
// save/restore macro so each set can follow the original i386 emission order.
#define IMPLEMENT_TRIGGER_SAVE(entityClass) \
int entityClass::Save( CSave &save ) \
{ \
	if ( !CBaseTrigger::Save( save ) ) \
		return 0; \
	return save.WriteFields( #entityClass, this, m_SaveData, ARRAYSIZE(m_SaveData) ); \
}

#define IMPLEMENT_TRIGGER_RESTORE(entityClass) \
int entityClass::Restore( CRestore &restore ) \
{ \
	if ( !CBaseTrigger::Restore( restore ) ) \
		return 0; \
	return restore.ReadFields( #entityClass, this, m_SaveData, ARRAYSIZE(m_SaveData) ); \
}

IMPLEMENT_TRIGGER_SAVE( CTriggerHud )
IMPLEMENT_TRIGGER_SAVE( CTriggerZipline )
IMPLEMENT_TRIGGER_SAVE( CTriggerObjective )
IMPLEMENT_TRIGGER_SAVE( CTriggerStealth )
IMPLEMENT_TRIGGER_SAVE( CTriggerEndMission )
IMPLEMENT_TRIGGER_SAVE( CChangeLevel )
IMPLEMENT_TRIGGER_SAVE( CTriggerCDAudio )
IMPLEMENT_TRIGGER_SAVE( CTriggerUseTool )

IMPLEMENT_TRIGGER_RESTORE( CTriggerHud )
IMPLEMENT_TRIGGER_RESTORE( CTriggerCDAudio )
IMPLEMENT_TRIGGER_RESTORE( CTriggerObjective )
IMPLEMENT_TRIGGER_RESTORE( CTriggerUseTool )
IMPLEMENT_TRIGGER_RESTORE( CTriggerZipline )
IMPLEMENT_TRIGGER_RESTORE( CChangeLevel )
IMPLEMENT_TRIGGER_RESTORE( CTriggerStealth )
IMPLEMENT_TRIGGER_RESTORE( CTriggerEndMission )

#undef IMPLEMENT_TRIGGER_SAVE
#undef IMPLEMENT_TRIGGER_RESTORE
