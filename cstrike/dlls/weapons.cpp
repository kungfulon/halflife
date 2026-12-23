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

===== weapons.cpp ========================================================

  functions governing the selection/use of weapons for players

*/
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "monsters.h"
#include "soundent.h"
#include "decals.h"
#include "gamerules.h"
#include "game.h"
#include "cs_bot.h"
#include "hltv.h"

extern int gmsgBombPickup;
#define DISPLAY_HISTORY_BOMB_RETRIEVED (1 << 12)
#include "cdll_dll.h"

extern int gEvilImpulse101;

#define NOT_USED 255

DLL_GLOBAL	short	g_sModelIndexLaser;// holds the index for the laser beam
DLL_GLOBAL  const char *g_pModelNameLaser = "sprites/laserbeam.spr";
DLL_GLOBAL	short	g_sModelIndexLaserDot;// holds the index for the laser beam dot
DLL_GLOBAL	short	g_sModelIndexFireball;// holds the index for the fireball
DLL_GLOBAL	short	g_sModelIndexSmoke;// holds the index for the smoke cloud
DLL_GLOBAL	short	g_sModelIndexWExplosion;// holds the index for the underwater explosion
DLL_GLOBAL	short	g_sModelIndexBubbles;// holds the index for the bubbles model
DLL_GLOBAL	short	g_sModelIndexBloodDrop;// holds the sprite index for the initial blood
DLL_GLOBAL	short	g_sModelIndexBloodSpray;// holds the sprite index for splattered blood
DLL_GLOBAL short g_sModelIndexSmokePuff;
DLL_GLOBAL short g_sModelIndexFireball2;
DLL_GLOBAL short g_sModelIndexFireball3;
DLL_GLOBAL short g_sModelIndexFireball4;
DLL_GLOBAL short g_sModelIndexRadio;
DLL_GLOBAL short g_sModelIndexCTGhost;
DLL_GLOBAL short g_sModelIndexTGhost;
DLL_GLOBAL short g_sModelIndexC4Glow;

ItemInfo CBasePlayerItem::ItemInfoArray[MAX_WEAPONS];
AmmoInfo CBasePlayerItem::AmmoInfoArray[MAX_AMMO_SLOTS];

extern int gmsgCurWeapon;

MULTIDAMAGE gMultiDamage;

//=========================================================
// MaxAmmoCarry - pass in a name and this function will tell
// you the maximum amount of that type of ammunition that a
// player can carry.
//=========================================================
int MaxAmmoCarry( int iszName )
{
	for ( int i = 0;  i < MAX_WEAPONS; i++ )
	{
		if ( CBasePlayerItem::ItemInfoArray[i].pszAmmo1 && !strcmp( STRING(iszName), CBasePlayerItem::ItemInfoArray[i].pszAmmo1 ) )
			return CBasePlayerItem::ItemInfoArray[i].iMaxAmmo1;
		if ( CBasePlayerItem::ItemInfoArray[i].pszAmmo2 && !strcmp( STRING(iszName), CBasePlayerItem::ItemInfoArray[i].pszAmmo2 ) )
			return CBasePlayerItem::ItemInfoArray[i].iMaxAmmo2;
	}

	ALERT( at_console, "MaxAmmoCarry() doesn't recognize '%s'!\n", STRING( iszName ) );
	return -1;
}

/*
==============================================================================

MULTI-DAMAGE

Collects multiple small damages into a single damage

==============================================================================
*/

//
// ClearMultiDamage - resets the global multi damage accumulator
//
void ClearMultiDamage(void)
{
	gMultiDamage.pEntity = NULL;
	gMultiDamage.amount	= 0;
	gMultiDamage.type = 0;
}

//
// ApplyMultiDamage - inflicts contents of global multi damage register on gMultiDamage.pEntity
//
// GLOBALS USED:
//		gMultiDamage

void ApplyMultiDamage(entvars_t *pevInflictor, entvars_t *pevAttacker )
{
	Vector		vecSpot1;//where blood comes from
	Vector		vecDir;//direction blood should go
	TraceResult	tr;

	if ( !gMultiDamage.pEntity )
		return;

	gMultiDamage.pEntity->TakeDamage(pevInflictor, pevAttacker, gMultiDamage.amount, gMultiDamage.type );
}

// GLOBALS USED:
//		gMultiDamage

void AddMultiDamage( entvars_t *pevInflictor, CBaseEntity *pEntity, float flDamage, int bitsDamageType)
{
	if ( !pEntity )
		return;

	gMultiDamage.type |= bitsDamageType;

	if ( pEntity != gMultiDamage.pEntity )
	{
		ApplyMultiDamage(pevInflictor,pevInflictor); // UNDONE: wrong attacker!
		gMultiDamage.pEntity	= pEntity;
		gMultiDamage.amount		= 0;
	}

	gMultiDamage.amount += flDamage;
}

/*
================
SpawnBlood
================
*/
void SpawnBlood(Vector vecSpot, int bloodColor, float flDamage)
{
	UTIL_BloodDrips( vecSpot, g_vecAttackDir, bloodColor, (int)flDamage );
}

int DamageDecal( CBaseEntity *pEntity, int bitsDamageType )
{
	if ( !pEntity )
		return RANDOM_LONG( DECAL_GUNSHOT4, DECAL_GUNSHOT5 );

	return pEntity->DamageDecal( bitsDamageType );
}

void DecalGunshot( TraceResult *pTrace, int iBulletType, bool ClientOnly, entvars_t *pShooter, bool bHitMetal )
{
}

extern int gmsgBrass;

void EjectBrass( const Vector &vecOrigin, const Vector &vecLeft, const Vector &vecVelocity,
	float rotation, int model, int soundtype, int entityIndex )
{
	CBaseEntity *ent = UTIL_PlayerByIndex( entityIndex );
	bool useNewBehavior = UTIL_IsGame( "czero" );

	MESSAGE_BEGIN( MSG_PVS, gmsgBrass, vecOrigin );
		if ( !useNewBehavior )
			WRITE_BYTE( TE_MODEL );
		WRITE_COORD( vecOrigin.x );
		WRITE_COORD( vecOrigin.y );
		WRITE_COORD( vecOrigin.z );
		if ( !useNewBehavior )
		{
			WRITE_COORD( vecLeft.x );
			WRITE_COORD( vecLeft.y );
			WRITE_COORD( vecLeft.z );
		}
		WRITE_COORD( vecVelocity.x );
		WRITE_COORD( vecVelocity.y );
		WRITE_COORD( vecVelocity.z );
		WRITE_ANGLE( rotation );
		WRITE_SHORT( model );
		WRITE_BYTE( soundtype );
		if ( !useNewBehavior )
			WRITE_BYTE( 25 );
		WRITE_BYTE( entityIndex );
	MESSAGE_END();
}

void EjectBrass2( const Vector &vecOrigin, const Vector &vecVelocity,
	float rotation, int model, int soundtype, entvars_t *pev )
{
	MESSAGE_BEGIN( MSG_ONE, SVC_TEMPENTITY, NULL, pev );
		WRITE_BYTE( TE_MODEL );
		WRITE_COORD( vecOrigin.x );
		WRITE_COORD( vecOrigin.y );
		WRITE_COORD( vecOrigin.z );
		WRITE_COORD( vecVelocity.x );
		WRITE_COORD( vecVelocity.y );
		WRITE_COORD( vecVelocity.z );
		WRITE_ANGLE( rotation );
		WRITE_SHORT( model );
		WRITE_BYTE( TE_BOUNCE_NULL );
		WRITE_BYTE( 5 );
	MESSAGE_END();
}

int giAmmoIndex = 0;

// Precaches the ammo and queues the ammo info for sending to clients
void AddAmmoNameToAmmoRegistry( const char *szAmmoname )
{
	// make sure it's not already in the registry
	for ( int i = 0; i < MAX_AMMO_SLOTS; i++ )
	{
		if ( !CBasePlayerItem::AmmoInfoArray[i].pszName)
			continue;

		if ( stricmp( CBasePlayerItem::AmmoInfoArray[i].pszName, szAmmoname ) == 0 )
			return; // ammo already in registry, just quite
	}

	giAmmoIndex++;
	ASSERT( giAmmoIndex < MAX_AMMO_SLOTS );
	if ( giAmmoIndex >= MAX_AMMO_SLOTS )
		giAmmoIndex = 0;

	CBasePlayerItem::AmmoInfoArray[giAmmoIndex].pszName = szAmmoname;
	CBasePlayerItem::AmmoInfoArray[giAmmoIndex].iId = giAmmoIndex;   // yes, this info is redundant
}

// Precaches the weapon and queues the weapon info for sending to clients
void UTIL_PrecacheOtherWeapon2( const char *szClassname )
{
	edict_t	*pent;

	pent = CREATE_NAMED_ENTITY( MAKE_STRING( szClassname ) );
	if ( FNullEnt( pent ) )
	{
		ALERT ( at_console, "NULL Ent in UTIL_PrecacheOtherWeapon\n" );
		return;
	}

	CBaseEntity *pEntity = CBaseEntity::Instance (VARS( pent ));

	if (pEntity)
	{
		ItemInfo II;
		pEntity->Precache( );
		memset( &II, 0, sizeof II );
		if ( ((CBasePlayerItem*)pEntity)->GetItemInfo( &II ) )
		{
			CBasePlayerItem::ItemInfoArray[II.iId] = II;

			if ( II.pszAmmo1 && *II.pszAmmo1 )
			{
				AddAmmoNameToAmmoRegistry( II.pszAmmo1 );
			}

			if ( II.pszAmmo2 && *II.pszAmmo2 )
			{
				AddAmmoNameToAmmoRegistry( II.pszAmmo2 );
			}

			memset( &II, 0, sizeof II );
		}
	}

	REMOVE_ENTITY(pent);
}

void UTIL_PrecacheOtherWeapon( const char *szClassname )
{
	UTIL_PrecacheOtherWeapon2( szClassname );
}

void W_Precache( void )
{
	memset( CBasePlayerItem::ItemInfoArray, 0, sizeof( CBasePlayerItem::ItemInfoArray ) );
	memset( CBasePlayerItem::AmmoInfoArray, 0, sizeof( CBasePlayerItem::AmmoInfoArray ) );
	giAmmoIndex = 0;

	UTIL_PrecacheOther( "item_suit" );
	UTIL_PrecacheOther( "item_battery" );
	UTIL_PrecacheOther( "item_antidote" );
	UTIL_PrecacheOther( "item_security" );
	UTIL_PrecacheOther( "item_longjump" );
	UTIL_PrecacheOther( "item_kevlar" );
	UTIL_PrecacheOther( "item_assaultsuit" );
	UTIL_PrecacheOther( "item_thighpack" );
	UTIL_PrecacheOtherWeapon2( "weapon_awp" );
	UTIL_PrecacheOther( "ammo_338magnum" );
	UTIL_PrecacheOtherWeapon2( "weapon_g3sg1" );
	UTIL_PrecacheOtherWeapon2( "weapon_ak47" );
	UTIL_PrecacheOtherWeapon2( "weapon_scout" );
	UTIL_PrecacheOther( "ammo_762nato" );
	UTIL_PrecacheOtherWeapon2( "weapon_m249" );
	UTIL_PrecacheOther( "ammo_556natobox" );
	UTIL_PrecacheOtherWeapon2( "weapon_m4a1" );
	UTIL_PrecacheOtherWeapon2( "weapon_sg552" );
	UTIL_PrecacheOtherWeapon2( "weapon_aug" );
	UTIL_PrecacheOtherWeapon2( "weapon_sg550" );
	UTIL_PrecacheOther( "ammo_556nato" );
	UTIL_PrecacheOtherWeapon2( "weapon_m3" );
	UTIL_PrecacheOtherWeapon2( "weapon_xm1014" );
	UTIL_PrecacheOther( "ammo_buckshot" );
	UTIL_PrecacheOtherWeapon2( "weapon_usp" );
	UTIL_PrecacheOtherWeapon2( "weapon_mac10" );
	UTIL_PrecacheOtherWeapon2( "weapon_ump45" );
	UTIL_PrecacheOther( "ammo_45acp" );
	UTIL_PrecacheOtherWeapon2( "weapon_fiveseven" );
	UTIL_PrecacheOtherWeapon2( "weapon_p90" );
	UTIL_PrecacheOther( "ammo_57mm" );
	UTIL_PrecacheOtherWeapon2( "weapon_deagle" );
	UTIL_PrecacheOther( "ammo_50ae" );
	UTIL_PrecacheOtherWeapon2( "weapon_p228" );
	UTIL_PrecacheOther( "ammo_357sig" );
	UTIL_PrecacheOtherWeapon2( "weapon_knife" );
	UTIL_PrecacheOtherWeapon2( "weapon_glock18" );
	UTIL_PrecacheOtherWeapon2( "weapon_mp5navy" );
	UTIL_PrecacheOtherWeapon2( "weapon_tmp" );
	UTIL_PrecacheOtherWeapon2( "weapon_elite" );
	UTIL_PrecacheOther( "ammo_9mm" );
	UTIL_PrecacheOtherWeapon2( "weapon_flashbang" );
	UTIL_PrecacheOtherWeapon2( "weapon_hegrenade" );
	UTIL_PrecacheOtherWeapon2( "weapon_smokegrenade" );
	UTIL_PrecacheOtherWeapon2( "weapon_c4" );
	UTIL_PrecacheOtherWeapon2( "weapon_galil" );
	UTIL_PrecacheOtherWeapon2( "weapon_famas" );

	if ( g_pGameRules->IsDeathmatch() )
		UTIL_PrecacheOther( "weaponbox" );
	g_sModelIndexFireball = PRECACHE_MODEL( "sprites/zerogxplode.spr" );
	g_sModelIndexWExplosion = PRECACHE_MODEL( "sprites/WXplo1.spr" );
	g_sModelIndexSmoke = PRECACHE_MODEL( "sprites/steam1.spr" );
	g_sModelIndexBubbles = PRECACHE_MODEL( "sprites/bubble.spr" );
	g_sModelIndexBloodSpray = PRECACHE_MODEL( "sprites/bloodspray.spr" );
	g_sModelIndexBloodDrop = PRECACHE_MODEL( "sprites/blood.spr" );
	g_sModelIndexSmokePuff = PRECACHE_MODEL( "sprites/smokepuff.spr" );
	g_sModelIndexFireball2 = PRECACHE_MODEL( "sprites/eexplo.spr" );
	g_sModelIndexFireball3 = PRECACHE_MODEL( "sprites/fexplo.spr" );
	g_sModelIndexFireball4 = PRECACHE_MODEL( "sprites/fexplo1.spr" );
	g_sModelIndexRadio = PRECACHE_MODEL( "sprites/radio.spr" );
	g_sModelIndexCTGhost = PRECACHE_MODEL( "sprites/b-tele1.spr" );
	g_sModelIndexTGhost = PRECACHE_MODEL( "sprites/c-tele1.spr" );
	g_sModelIndexC4Glow = PRECACHE_MODEL( "sprites/ledglow.spr" );
	g_sModelIndexLaser = PRECACHE_MODEL( const_cast<char *>( g_pModelNameLaser ) );
	g_sModelIndexLaserDot = PRECACHE_MODEL( "sprites/laserdot.spr" );
	PRECACHE_MODEL( "models/grenade.mdl" );
	PRECACHE_MODEL( "sprites/explode1.spr" );
	PRECACHE_SOUND( "weapons/debris1.wav" );
	PRECACHE_SOUND( "weapons/debris2.wav" );
	PRECACHE_SOUND( "weapons/debris3.wav" );
	PRECACHE_SOUND( "weapons/grenade_hit1.wav" );
	PRECACHE_SOUND( "weapons/grenade_hit2.wav" );
	PRECACHE_SOUND( "weapons/grenade_hit3.wav" );
	PRECACHE_SOUND( "weapons/bullet_hit1.wav" );
	PRECACHE_SOUND( "weapons/bullet_hit2.wav" );
	PRECACHE_SOUND( "items/weapondrop1.wav" );
	PRECACHE_SOUND( "weapons/generic_reload.wav" );
}

TYPEDESCRIPTION	CBasePlayerItem::m_SaveData[] =
{
	DEFINE_FIELD( CBasePlayerItem, m_pPlayer, FIELD_CLASSPTR ),
	DEFINE_FIELD( CBasePlayerItem, m_pNext, FIELD_CLASSPTR ),
	//DEFINE_FIELD( CBasePlayerItem, m_fKnown, FIELD_INTEGER ),Reset to zero on load
	DEFINE_FIELD( CBasePlayerItem, m_iId, FIELD_INTEGER ),
	// DEFINE_FIELD( CBasePlayerItem, m_iIdPrimary, FIELD_INTEGER ),
	// DEFINE_FIELD( CBasePlayerItem, m_iIdSecondary, FIELD_INTEGER ),
};
IMPLEMENT_SAVERESTORE( CBasePlayerItem, CBaseAnimating );

TYPEDESCRIPTION	CBasePlayerWeapon::m_SaveData[] =
{
	DEFINE_FIELD( CBasePlayerWeapon, m_flNextPrimaryAttack, FIELD_TIME ),
	DEFINE_FIELD( CBasePlayerWeapon, m_flNextSecondaryAttack, FIELD_TIME ),
	DEFINE_FIELD( CBasePlayerWeapon, m_flTimeWeaponIdle, FIELD_TIME ),
	DEFINE_FIELD( CBasePlayerWeapon, m_iPrimaryAmmoType, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayerWeapon, m_iSecondaryAmmoType, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayerWeapon, m_iClip, FIELD_INTEGER ),
	DEFINE_FIELD( CBasePlayerWeapon, m_iDefaultAmmo, FIELD_INTEGER ),
//	DEFINE_FIELD( CBasePlayerWeapon, m_iClientClip, FIELD_INTEGER )	 , reset to zero on load so hud gets updated correctly
//  DEFINE_FIELD( CBasePlayerWeapon, m_iClientWeaponState, FIELD_INTEGER ), reset to zero on load so hud gets updated correctly
};

IMPLEMENT_SAVERESTORE( CBasePlayerWeapon, CBasePlayerItem );

void CBasePlayerItem::SetObjectCollisionBox( void )
{
	pev->absmin = Vector( pev->origin ) + Vector(-24, -24, 0);
	pev->absmax = Vector( pev->origin ) + Vector(24, 24, 16);
}

//=========================================================
// Sets up movetype, size, solidtype for a new weapon.
//=========================================================
void CBasePlayerItem::FallInit( void )
{
	pev->movetype = MOVETYPE_TOSS;
	pev->solid = SOLID_BBOX;

	UTIL_SetOrigin( pev, pev->origin );
	UTIL_SetSize(pev, Vector( 0, 0, 0), Vector(0, 0, 0) );//pointsize until it lands on the ground.

	SetTouch( &CBasePlayerItem::DefaultTouch );
	SetThink( &CBasePlayerItem::FallThink );

	pev->nextthink = gpGlobals->time + 0.1;
}

//=========================================================
// FallThink - Items that have just spawned run this think
// to catch them when they hit the ground. Once we're sure
// that the object is grounded, we change its solid type
// to trigger and set it in a large box that helps the
// player get it.
//=========================================================
void CBasePlayerItem::FallThink ( void )
{
	pev->nextthink = gpGlobals->time + 0.1;

	if ( pev->flags & FL_ONGROUND )
	{
		// clatter if we have an owner (i.e., dropped by someone)
		// don't clatter if the gun is waiting to respawn (if it's waiting, it is invisible!)
		if ( !FNullEnt( pev->owner ) )
		{
			int pitch = 95 + RANDOM_LONG(0,29);
			EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "items/weapondrop1.wav", 1, ATTN_NORM, 0, pitch);
		}

		// lie flat
		pev->angles.x = 0;
		pev->angles.z = 0;

		Materialize();
	}
}

//=========================================================
// Materialize - make a CBasePlayerItem visible and tangible
//=========================================================
void CBasePlayerItem::Materialize( void )
{
	if ( pev->effects & EF_NODRAW )
	{
		// changing from invisible state to visible.
		if ( g_pGameRules->IsMultiplayer() )
			EMIT_SOUND_DYN( ENT(pev), CHAN_WEAPON, "items/suitchargeok1.wav", 1, ATTN_NORM, 0, 150 );
		pev->effects &= ~EF_NODRAW;
		pev->effects |= EF_MUZZLEFLASH;
	}

	pev->solid = SOLID_TRIGGER;

	UTIL_SetOrigin( pev, pev->origin );// link into world.
	SetTouch( &CBasePlayerItem::DefaultTouch );
	if ( g_pGameRules->IsMultiplayer() )
	{
		if ( !CanDrop() )
			SetTouch( NULL );

		SetThink( &CBasePlayerItem::SUB_Remove );
		pev->nextthink = gpGlobals->time + 1;
	}
	else
		SetThink( NULL );

}

//=========================================================
// AttemptToMaterialize - the item is trying to rematerialize,
// should it do so now or wait longer?
//=========================================================
void CBasePlayerItem::AttemptToMaterialize( void )
{
	float time = g_pGameRules->FlWeaponTryRespawn( this );

	if ( time == 0 )
	{
		Materialize();
		return;
	}

	pev->nextthink = gpGlobals->time + time;
}

//=========================================================
// CheckRespawn - a player is taking this weapon, should
// it respawn?
//=========================================================
void CBasePlayerItem::CheckRespawn ( void )
{
	g_pGameRules->WeaponShouldRespawn( this );
}

BOOL CBasePlayerItem::Deploy( void )
{
	return TRUE;
}

//=========================================================
// Respawn- this item is already in the world, but it is
// invisible and intangible. Make it visible and tangible.
//=========================================================
CBaseEntity* CBasePlayerItem::Respawn( void )
{
	// make a copy of this weapon that is invisible and inaccessible to players (no touch function). The weapon spawn/respawn code
	// will decide when to make the weapon visible and touchable.
	CBaseEntity *pNewWeapon = CBaseEntity::Create( (char *)STRING( pev->classname ), g_pGameRules->VecWeaponRespawnSpot( this ), pev->angles, pev->owner );

	if ( pNewWeapon )
	{
		pNewWeapon->pev->effects |= EF_NODRAW;// invisible for now
		pNewWeapon->SetTouch( NULL );// no touch
		pNewWeapon->SetThink( &CBasePlayerItem::AttemptToMaterialize );

		DROP_TO_FLOOR ( ENT(pev) );

		// not a typo! We want to know when the weapon the player just picked up should respawn! This new entity we created is the replacement,
		// but when it should respawn is based on conditions belonging to the weapon that was taken.
		pNewWeapon->pev->nextthink = g_pGameRules->FlWeaponRespawnTime( this );
	}
	else
	{
		ALERT ( at_console, "Respawn failed to create %s!\n", STRING( pev->classname ) );
	}

	return pNewWeapon;
}

void CBasePlayerItem::DefaultTouch( CBaseEntity *pOther )
{
	// if it's not a player, ignore
	if ( !pOther->IsPlayer() )
		return;

	CBasePlayer *pPlayer = (CBasePlayer *)pOther;

	if ( m_iId != WEAPON_P228 && m_iId != WEAPON_USP && m_iId != WEAPON_GLOCK18 &&
		m_iId != WEAPON_DEAGLE && m_iId != WEAPON_KNIFE && pPlayer->m_bIsVIP )
		return;

	// can I have this?
	if ( !g_pGameRules->CanHavePlayerItem( pPlayer, this ) )
	{
		if ( gEvilImpulse101 )
		{
			UTIL_Remove( this );
		}
		return;
	}

	if (pOther->AddPlayerItem( this ))
	{
		AttachToPlayer( pPlayer );
		SetThink( NULL );

		// The disabled zombie check is inferred from the gap before the pickup sound.
		if ( !IsZombieGame() )
		{
			EMIT_SOUND( ENT( pPlayer->pev ), CHAN_ITEM, "items/gunpickup2.wav", 1, ATTN_NORM );
		}
	}

	SUB_UseTargets( pOther, USE_TOGGLE, 0 ); // UNDONE: when should this happen?
}

void CBasePlayerWeapon::SetPlayerShieldAnim( void )
{
	if ( m_pPlayer->HasShield() )
	{
		if ( m_iWeaponState & WPNSTATE_SHIELD_DRAWN )
			strcpy( m_pPlayer->m_szAnimExtention, "shield" );
		else
			strcpy( m_pPlayer->m_szAnimExtention, "shieldgun" );
	}
}

void CBasePlayerWeapon::ResetPlayerShieldAnim( void )
{
	if ( !m_pPlayer->HasShield() )
		return;

	if ( m_iWeaponState & WPNSTATE_SHIELD_DRAWN )
		strcpy( m_pPlayer->m_szAnimExtention, "shieldgun" );
}

void CBasePlayerWeapon::EjectBrassLate( void )
{
	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );

	Vector vecShellVelocity = m_pPlayer->pev->velocity + gpGlobals->v_right * RANDOM_FLOAT( 50, 70 ) +
		gpGlobals->v_up * RANDOM_FLOAT( 100, 150 ) + gpGlobals->v_forward * 25;

	int soundType = ( m_iId == WEAPON_M3 || m_iId == WEAPON_XM1014 ) ? TE_BOUNCE_SHOTSHELL : TE_BOUNCE_SHELL;

	EjectBrass( pev->origin + m_pPlayer->pev->view_ofs + gpGlobals->v_up * -9 + gpGlobals->v_forward * 16,
		gpGlobals->v_right * -9, vecShellVelocity, pev->angles.y, m_iShellId, soundType,
		ENTINDEX( m_pPlayer->edict() ) );
}

bool CBasePlayerWeapon::ShieldSecondaryFire( int iUpAnim, int iDownAnim )
{
	if ( !m_pPlayer->HasShield() )
		return false;

	if ( !( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) )
	{
		m_iWeaponState |= WPNSTATE_SHIELD_DRAWN;
		SendWeaponAnim( iUpAnim, UseDecrement() ? 1 : 0 );
		strcpy( m_pPlayer->m_szAnimExtention, "shielded" );
		m_fMaxSpeed = 180;
		m_pPlayer->m_bShieldDrawn = true;
	}
	else
	{
		m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
		SendWeaponAnim( iDownAnim, UseDecrement() ? 1 : 0 );
		strcpy( m_pPlayer->m_szAnimExtention, "shieldgun" );
		m_fMaxSpeed = 250;
		m_pPlayer->m_bShieldDrawn = false;
	}

	m_pPlayer->UpdateShieldCrosshair( !( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) );
	m_pPlayer->ResetMaxSpeed();
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.4;
	m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.4;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.6;
	return true;
}

void CBasePlayerWeapon::KickBack( float up_base, float lateral_base, float up_modifier,
	float lateral_modifier, float up_max, float lateral_max, int direction_change )
{
	float flKickUp, flKickLateral;

	if ( m_iShotsFired == 1 )
	{
		flKickUp = up_base;
		flKickLateral = lateral_base;
	}
	else
	{
		flKickUp = up_base + m_iShotsFired * up_modifier;
		flKickLateral = lateral_base + m_iShotsFired * lateral_modifier;
	}

	m_pPlayer->pev->punchangle.x -= flKickUp;
	if ( m_pPlayer->pev->punchangle.x < -up_max )
		m_pPlayer->pev->punchangle.x = -up_max;

	if ( m_iDirection == 1 )
	{
		m_pPlayer->pev->punchangle.y += flKickLateral;
		if ( m_pPlayer->pev->punchangle.y > lateral_max )
			m_pPlayer->pev->punchangle.y = lateral_max;
	}
	else
	{
		m_pPlayer->pev->punchangle.y -= flKickLateral;
		if ( m_pPlayer->pev->punchangle.y < -lateral_max )
			m_pPlayer->pev->punchangle.y = -lateral_max;
	}

	if ( !RANDOM_LONG( 0, direction_change ) )
		m_iDirection = 1 - m_iDirection;
}

void CBasePlayerWeapon::FireRemaining( int &shotsFired, float &shootTime, BOOL bIsGlock )
{
	float nexttime = 0.1;

	m_iClip--;
	if ( m_iClip < 0 )
	{
		m_iClip = 0;
		shotsFired = 3;
		shootTime = 0;
		return;
	}

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );

	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecAiming;
	vecAiming = gpGlobals->v_forward;
	Vector vecDir;

	if ( bIsGlock )
		vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, 0.05, 8192, 1, BULLET_PLAYER_9MM, 18, 0.9, m_pPlayer->pev, true, m_pPlayer->random_seed );
	else
		vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, m_fBurstSpread, 8192, 2, BULLET_PLAYER_556MM, 30, 0.96, m_pPlayer->pev, false, m_pPlayer->random_seed );

	int flag = FEV_NOTHOST;

	if ( bIsGlock )
	{
		--m_pPlayer->ammo_9mm;
		PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireGlock18, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
			vecDir.x, vecDir.y, (int)( m_pPlayer->pev->punchangle.x * 10000 ), (int)( m_pPlayer->pev->punchangle.y * 10000 ), m_iClip == 0, FALSE );
	}
	else
	{
		--m_pPlayer->ammo_556nato;
		PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireFamas, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
			vecDir.x, vecDir.y, (int)( m_pPlayer->pev->punchangle.x * 10000000 ), (int)( m_pPlayer->pev->punchangle.y * 10000000 ), FALSE, FALSE );
	}

	m_pPlayer->pev->effects |= EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

	if ( ++shotsFired == 3 )
		shootTime = 0;
	else
		shootTime = gpGlobals->time + nexttime;
}

BOOL CanAttack( float attack_time, float curtime, BOOL isPredicted )
{
#if defined( CLIENT_WEAPONS )
	if ( !isPredicted )
#else
	if ( 1 )
#endif
	{
		return ( attack_time <= curtime ) ? TRUE : FALSE;
	}
	else
	{
		return ( attack_time <= 0.0 ) ? TRUE : FALSE;
	}
}

bool CBasePlayerWeapon::HasSecondaryAttack( void )
{
	if ( m_pPlayer->HasShield() )
		return true;

	if ( m_iId == WEAPON_P228 ||
		m_iId == WEAPON_XM1014 ||
		m_iId == WEAPON_C4 ||
		m_iId == WEAPON_MAC10 ||
		m_iId == WEAPON_ELITE ||
		m_iId == WEAPON_FIVESEVEN ||
		m_iId == WEAPON_UMP45 ||
		m_iId == WEAPON_GALIL ||
		m_iId == WEAPON_MP5N ||
		m_iId == WEAPON_M249 ||
		m_iId == WEAPON_M3 ||
		m_iId == WEAPON_TMP ||
		m_iId == WEAPON_DEAGLE ||
		m_iId == WEAPON_AK47 ||
		m_iId == WEAPON_P90 )
		return false;

	return true;
}

void CBasePlayerWeapon::HandleInfiniteAmmo( void )
{
	int nInfiniteAmmo = (int)infiniteAmmo.value;

	if ( nInfiniteAmmo == 1 )
		m_iClip = iMaxClip();
	else if ( nInfiniteAmmo == 2 )
	{
		if ( pszAmmo1() )
			m_pPlayer->m_rgAmmo[PrimaryAmmoIndex()] = iMaxAmmo1();
		if ( pszAmmo2() )
			m_pPlayer->m_rgAmmo[SecondaryAmmoIndex()] = iMaxAmmo2();
	}
}

void CBasePlayerWeapon::ItemPostFrame( void )
{
	int usableButtons = m_pPlayer->pev->button;
	if ( !HasSecondaryAttack() )
		usableButtons &= ~IN_ATTACK2;

	if ( m_flGlock18Shoot )
		FireRemaining( m_iGlock18ShotsFired, m_flGlock18Shoot, TRUE );
	else if ( gpGlobals->time > m_flFamasShoot && m_flFamasShoot )
		FireRemaining( m_iFamasShotsFired, m_flFamasShoot, FALSE );

	if ( m_flNextPrimaryAttack <= UTIL_WeaponTimeBase() && m_pPlayer->m_bResumeZoom )
	{
		m_pPlayer->m_iFOV = m_pPlayer->m_iLastZoom;
		m_pPlayer->pev->fov = m_pPlayer->m_iFOV;
		if ( m_pPlayer->m_iFOV == m_pPlayer->m_iLastZoom )
		{
			m_pPlayer->m_bResumeZoom = false;
		}
	}

	if ( m_pPlayer->m_flEjectBrass && gpGlobals->time >= m_pPlayer->m_flEjectBrass )
	{
		m_pPlayer->m_flEjectBrass = 0;
		EjectBrassLate();
	}

	if ( !( m_pPlayer->pev->button & IN_ATTACK ) )
		m_flLastFireTime = 0;

	if ( m_pPlayer->HasShield() )
	{
		if ( m_fInReload && ( m_pPlayer->pev->button & IN_ATTACK2 ) )
		{
			SecondaryAttack();
			m_pPlayer->pev->button &= ~IN_ATTACK2;
			m_fInReload = FALSE;
			m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase();
		}
	}

	if ( m_fInReload && m_pPlayer->m_flNextAttack <= UTIL_WeaponTimeBase() )
	{
		int j = min( iMaxClip() - m_iClip, m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] );
		m_iClip += j;
		m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] -= j;
		m_pPlayer->TabulateAmmo();
		m_fInReload = FALSE;
	}

	if ( ( usableButtons & IN_ATTACK2 ) && m_flNextSecondaryAttack <= UTIL_WeaponTimeBase() )
	{
		if ( pszAmmo2() && !m_pPlayer->m_rgAmmo[SecondaryAmmoIndex()] )
			m_fFireOnEmpty = TRUE;

		SecondaryAttack();
		m_pPlayer->pev->button &= ~IN_ATTACK2;
	}
	else if ( ( m_pPlayer->pev->button & IN_ATTACK ) && m_flNextPrimaryAttack <= UTIL_WeaponTimeBase() )
	{
		if ( ( m_iClip == 0 && pszAmmo1() ) || ( iMaxClip() == WEAPON_NOCLIP && !m_pPlayer->m_rgAmmo[PrimaryAmmoIndex()] ) )
			m_fFireOnEmpty = TRUE;

		m_pPlayer->TabulateAmmo();

		if ( ( m_pPlayer->m_bCanShoot && g_pGameRules->IsMultiplayer() && !g_pGameRules->IsFreezePeriod() &&
			!m_pPlayer->m_bIsDefusing ) || !g_pGameRules->IsMultiplayer() )
			PrimaryAttack();
	}
	else if ( ( m_pPlayer->pev->button & IN_RELOAD ) && iMaxClip() != WEAPON_NOCLIP && !m_fInReload &&
		m_flNextPrimaryAttack < UTIL_WeaponTimeBase() && !m_flFamasShoot && !m_flGlock18Shoot )
	{
		if ( !( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) )
			Reload();
	}
	else if ( !( usableButtons & ( IN_ATTACK | IN_ATTACK2 ) ) )
	{
		if ( m_bDelayFire )
		{
			m_bDelayFire = false;
			if ( m_iShotsFired > 15 )
				m_iShotsFired = 15;
			m_flDecreaseShotsFired = gpGlobals->time + 0.4;
		}

		m_fFireOnEmpty = FALSE;

		if ( m_iId == WEAPON_P228 || m_iId == WEAPON_ELITE || m_iId == WEAPON_FIVESEVEN ||
			 m_iId == WEAPON_USP || m_iId == WEAPON_GLOCK18 || m_iId == WEAPON_DEAGLE )
			m_iShotsFired = 0;
		else if ( m_iShotsFired > 0 && gpGlobals->time > m_flDecreaseShotsFired )
		{
			m_flDecreaseShotsFired = gpGlobals->time + 0.0225;
			m_iShotsFired--;
		}

		if ( !IsUseable() && m_flNextPrimaryAttack < UTIL_WeaponTimeBase() )
		{
			// No automatic switch on an empty weapon.
		}
		else
		{
			if ( !( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) && !m_iClip &&
				!( iFlags() & ITEM_FLAG_NOAUTORELOAD ) && m_flNextPrimaryAttack < UTIL_WeaponTimeBase() &&
				!m_flFamasShoot && !m_flGlock18Shoot )
			{
				Reload();
				return;
			}
		}

		HandleInfiniteAmmo();
		WeaponIdle();
		return;
	}

	HandleInfiniteAmmo();

	if ( ShouldWeaponIdle() )
		WeaponIdle();
}

void CBasePlayerItem::DestroyItem( void )
{
	if ( m_pPlayer )
	{
		// if attached to a player, remove.
		m_pPlayer->RemovePlayerItem( this );
	}

	Kill( );
}

int CBasePlayerItem::AddToPlayer( CBasePlayer *pPlayer )
{
	m_pPlayer = pPlayer;

	MESSAGE_BEGIN( MSG_ONE, gmsgWeapPickup, NULL, pPlayer->pev );
		WRITE_BYTE( m_iId );
	MESSAGE_END();

	return TRUE;
}

void CBasePlayerItem::Drop( void )
{
	SetTouch( NULL );
	SetThink(&CBasePlayerItem::SUB_Remove);
	pev->nextthink = gpGlobals->time + .1;
}

void CBasePlayerItem::Kill( void )
{
	SetTouch( NULL );
	SetThink(&CBasePlayerItem::SUB_Remove);
	pev->nextthink = gpGlobals->time + .1;
}

void CBasePlayerItem::Holster( int skiplocal /* = 0 */ )
{
	m_pPlayer->pev->viewmodel = 0;
	m_pPlayer->pev->weaponmodel = 0;
}

void CBasePlayerItem::AttachToPlayer ( CBasePlayer *pPlayer )
{
	pev->movetype = MOVETYPE_FOLLOW;
	pev->solid = SOLID_NOT;
	pev->aiment = pPlayer->edict();
	pev->effects = EF_NODRAW; // ??
	pev->modelindex = 0;// server won't send down to clients if modelindex == 0
	pev->model = iStringNull;
	pev->owner = pPlayer->edict();
	pev->nextthink = gpGlobals->time + .1;
	SetTouch( NULL );
}

// CALLED THROUGH the newly-touched weapon's instance. The existing player weapon is pOriginal
int CBasePlayerWeapon::AddDuplicate( CBasePlayerItem *pOriginal )
{
	if ( m_iDefaultAmmo )
	{
		return ExtractAmmo( (CBasePlayerWeapon *)pOriginal );
	}
	else
	{
		// a dead player dropped this.
		return ExtractClipAmmo( (CBasePlayerWeapon *)pOriginal );
	}
}

int CBasePlayerWeapon::AddToPlayer( CBasePlayer *pPlayer )
{
	m_pPlayer = pPlayer;

	pPlayer->pev->weapons |= (1<<m_iId);

	if ( !m_iPrimaryAmmoType )
	{
		m_iPrimaryAmmoType = pPlayer->GetAmmoIndex( pszAmmo1() );
		m_iSecondaryAmmoType = pPlayer->GetAmmoIndex( pszAmmo2() );
	}

	if ( AddWeapon() )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgWeapPickup, NULL, pPlayer->pev );
			WRITE_BYTE( m_iId );
		MESSAGE_END();
		return TRUE;
	}
	return FALSE;
}

int CBasePlayerWeapon::UpdateClientData( CBasePlayer *pPlayer )
{
	BOOL bSend = FALSE;
	int state = 0;
	if ( pPlayer->m_pActiveItem == this )
	{
		if ( pPlayer->m_fOnTarget )
			state = WEAPON_IS_ONTARGET;
		else
			state = 1;
	}

	// Forcing send of all data!
	if ( !pPlayer->m_fWeapon )
	{
		bSend = TRUE;
	}

	// This is the current or last weapon, so the state will need to be updated
	if ( this == pPlayer->m_pActiveItem ||
		 this == pPlayer->m_pClientActiveItem )
	{
		if ( pPlayer->m_pActiveItem != pPlayer->m_pClientActiveItem )
		{
			bSend = TRUE;
		}
	}

	// If the ammo, state, or fov has changed, update the weapon
	if ( m_iClip != m_iClientClip ||
		 state != m_iClientWeaponState ||
		 pPlayer->m_iFOV != pPlayer->m_iClientFOV )
	{
		bSend = TRUE;
	}

	if ( bSend )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgCurWeapon, NULL, pPlayer->pev );
			WRITE_BYTE( state );
			WRITE_BYTE( m_iId );
			WRITE_BYTE( m_iClip );
		MESSAGE_END();

		m_iClientClip = m_iClip;
		m_iClientWeaponState = state;
		pPlayer->m_fWeapon = TRUE;
	}

	if ( m_pNext )
		m_pNext->UpdateClientData( pPlayer );

	return 1;
}

void CBasePlayerWeapon::SendWeaponAnim( int iAnim, int skiplocal )
{

	m_pPlayer->pev->weaponanim = iAnim;

#if defined( CLIENT_WEAPONS )
	if ( skiplocal && ENGINE_CANSKIP( m_pPlayer->edict() ) )
		return;
#endif

	MESSAGE_BEGIN( MSG_ONE, SVC_WEAPONANIM, NULL, m_pPlayer->pev );
		WRITE_BYTE( iAnim );						// sequence number
		WRITE_BYTE( pev->body );					// weaponmodel bodygroup.
	MESSAGE_END();
}

BOOL CBasePlayerWeapon::AddPrimaryAmmo( int iCount, char *szName, int iMaxClip, int iMaxCarry )
{
	int iIdAmmo;

	if (iMaxClip < 1)
	{
		m_iClip = -1;
		iIdAmmo = m_pPlayer->GiveAmmo( iCount, szName, iMaxCarry );
	}
	else if (m_iClip == 0)
	{
		int i;
		i = min( m_iClip + iCount, iMaxClip ) - m_iClip;
		m_iClip += i;
		iIdAmmo = m_pPlayer->GiveAmmo( iCount - i, szName, iMaxCarry );
	}
	else
	{
		iIdAmmo = m_pPlayer->GiveAmmo( iCount, szName, iMaxCarry );
	}

	// m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] = iMaxCarry; // hack for testing

	if (iIdAmmo > 0)
	{
		m_iPrimaryAmmoType = iIdAmmo;
		if (m_pPlayer->HasPlayerItem( this ) )
		{
			// play the "got ammo" sound only if we gave some ammo to a player that already had this gun.
			// if the player is just getting this gun for the first time, DefaultTouch will play the "picked up gun" sound for us.
			EMIT_SOUND(ENT(pev), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM);
		}
	}

	return iIdAmmo > 0 ? TRUE : FALSE;
}

BOOL CBasePlayerWeapon::AddSecondaryAmmo( int iCount, char *szName, int iMax )
{
	int iIdAmmo;

	iIdAmmo = m_pPlayer->GiveAmmo( iCount, szName, iMax );

	//m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] = iMax; // hack for testing

	if (iIdAmmo > 0)
	{
		m_iSecondaryAmmoType = iIdAmmo;
		EMIT_SOUND(ENT(pev), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM);
	}
	return iIdAmmo > 0 ? TRUE : FALSE;
}

//=========================================================
// IsUseable - this function determines whether or not a
// weapon is useable by the player in its current state.
// (does it have ammo loaded? do I have any ammo for the
// weapon?, etc)
//=========================================================
BOOL CBasePlayerWeapon::IsUseable( void )
{
	if ( m_iClip <= 0 )
	{
		if ( m_pPlayer->m_rgAmmo[ PrimaryAmmoIndex() ] <= 0 && iMaxAmmo1() != -1 )
		{
			// clip is empty (or nonexistant) and the player has no more ammo of this type.
			return FALSE;
		}
	}

	return TRUE;
}

BOOL CBasePlayerWeapon::CanDeploy( void )
{
	return TRUE;
}

BOOL CBasePlayerWeapon::DefaultDeploy( char *szViewModel, char *szWeaponModel, int iAnim, char *szAnimExt, int skiplocal /* = 0 */ )
{
	if (!CanDeploy( ))
		return FALSE;

	m_pPlayer->TabulateAmmo();
	m_pPlayer->pev->viewmodel = MAKE_STRING(szViewModel);
	m_pPlayer->pev->weaponmodel = MAKE_STRING(szWeaponModel);
	model_name = m_pPlayer->pev->viewmodel;
	strcpy( m_pPlayer->m_szAnimExtention, szAnimExt );
	SendWeaponAnim( iAnim, skiplocal );

	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.75;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.5;
	m_flDecreaseShotsFired = gpGlobals->time;
	m_flLastFireTime = 0.0;
	m_pPlayer->m_iFOV = 90;
	m_pPlayer->pev->fov = 90;
	m_pPlayer->m_bResumeZoom = false;
	m_pPlayer->m_iLastZoom = 90;

	return TRUE;
}

extern int gmsgReloadSound;

void CBasePlayerWeapon::ReloadSound( void )
{
	Vector newVector, origin = m_pPlayer->pev->origin;
	CBaseEntity *pPlayer = UTIL_FindEntityByClassname( NULL, "player" );
	float distance;

	for ( ; pPlayer; pPlayer = UTIL_FindEntityByClassname( pPlayer, "player" ) )
	{
		if ( pPlayer->pev->flags == FL_DORMANT )
			break;
		if ( pPlayer == m_pPlayer )
			continue;

		newVector = origin - pPlayer->pev->origin;
		distance = newVector.Length();
		if ( !( distance <= 512 ) )
			continue;

		MESSAGE_BEGIN( MSG_ONE, gmsgReloadSound, NULL, pPlayer->pev );
			WRITE_BYTE( (byte)( ( 1.0 - distance / 512 ) * 255 ) );
			if ( !strcmp( STRING( pev->classname ), "weapon_m3" ) || !strcmp( STRING( pev->classname ), "weapon_xm1014" ) )
				WRITE_BYTE( 0 );
			else
				WRITE_BYTE( 1 );
		MESSAGE_END();
	}
}

BOOL CBasePlayerWeapon::DefaultReload( int iClipSize, int iAnim, float fDelay )
{
	if (m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0)
		return FALSE;

	int j = min(iClipSize - m_iClip, m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType]);

	if (j == 0)
		return FALSE;

	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + fDelay;

	ReloadSound();
	SendWeaponAnim( iAnim, UseDecrement() ? 1 : 0 );

	m_fInReload = TRUE;

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + fDelay + 0.5f;
	return TRUE;
}

BOOL CBasePlayerWeapon::PlayEmptySound( void )
{
	if ( m_iId == WEAPON_P228 || m_iId == WEAPON_ELITE || m_iId == WEAPON_FIVESEVEN ||
		 m_iId == WEAPON_USP || m_iId == WEAPON_GLOCK18 || m_iId == WEAPON_DEAGLE )
	{
		if ( m_iPlayEmptySound )
			EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/dryfire_pistol.wav", 0.8, ATTN_NORM );
	}
	else if ( m_iPlayEmptySound )
		EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/dryfire_rifle.wav", 0.8, ATTN_NORM );

	return FALSE;
}

void CBasePlayerWeapon::ResetEmptySound( void )
{
	m_iPlayEmptySound = 1;
}

//=========================================================
//=========================================================
int CBasePlayerWeapon::PrimaryAmmoIndex( void )
{
	return m_iPrimaryAmmoType;
}

//=========================================================
//=========================================================
int CBasePlayerWeapon::SecondaryAmmoIndex( void )
{
	return -1;
}

void CBasePlayerWeapon::Holster( int skiplocal /* = 0 */ )
{
	m_fInReload = FALSE; // cancel any reload in progress.
	m_pPlayer->pev->viewmodel = 0;
	m_pPlayer->pev->weaponmodel = 0;
}

void CBasePlayerAmmo::Spawn( void )
{
	pev->movetype = MOVETYPE_TOSS;
	pev->solid = SOLID_TRIGGER;
	UTIL_SetSize(pev, Vector(-16, -16, 0), Vector(16, 16, 16));
	UTIL_SetOrigin( pev, pev->origin );

	SetTouch( &CBasePlayerAmmo::DefaultTouch );
	if ( g_pGameRules->IsMultiplayer() )
	{
		SetThink( &CBasePlayerAmmo::SUB_Remove );
		pev->nextthink = gpGlobals->time + 2;
	}
}

CBaseEntity* CBasePlayerAmmo::Respawn( void )
{
	pev->effects |= EF_NODRAW;
	SetTouch( NULL );

	UTIL_SetOrigin( pev, g_pGameRules->VecAmmoRespawnSpot( this ) );// move to wherever I'm supposed to repawn.

	SetThink( &CBasePlayerAmmo::Materialize );
	pev->nextthink = g_pGameRules->FlAmmoRespawnTime( this );

	return this;
}

void CBasePlayerAmmo::Materialize( void )
{
	if ( pev->effects & EF_NODRAW )
	{
		// changing from invisible state to visible.
		if ( g_pGameRules->IsMultiplayer() )
			EMIT_SOUND_DYN( ENT(pev), CHAN_WEAPON, "items/suitchargeok1.wav", 1, ATTN_NORM, 0, 150 );
		pev->effects &= ~EF_NODRAW;
		pev->effects |= EF_MUZZLEFLASH;
	}

	SetTouch( &CBasePlayerAmmo::DefaultTouch );
}

void CBasePlayerAmmo ::DefaultTouch( CBaseEntity *pOther )
{
	if ( !pOther->IsPlayer() )
	{
		return;
	}

	if (AddAmmo( pOther ))
	{
		if ( g_pGameRules->AmmoShouldRespawn( this ) == GR_AMMO_RESPAWN_YES )
		{
			Respawn();
		}
		else
		{
			SetTouch( NULL );
			SetThink(&CBasePlayerAmmo::SUB_Remove);
			pev->nextthink = gpGlobals->time + .1;
		}
	}
	else if (gEvilImpulse101)
	{
		// evil impulse 101 hack, kill always
		SetTouch( NULL );
		SetThink(&CBasePlayerAmmo::SUB_Remove);
		pev->nextthink = gpGlobals->time + .1;
	}
}

//=========================================================
// called by the new item with the existing item as parameter
//
// if we call ExtractAmmo(), it's because the player is picking up this type of weapon for
// the first time. If it is spawned by the world, m_iDefaultAmmo will have a default ammo amount in it.
// if  this is a weapon dropped by a dying player, has 0 m_iDefaultAmmo, which means only the ammo in
// the weapon clip comes along.
//=========================================================
int CBasePlayerWeapon::ExtractAmmo( CBasePlayerWeapon *pWeapon )
{
	int			iReturn = 0;

	if ( pszAmmo1() != NULL )
	{
		// blindly call with m_iDefaultAmmo. It's either going to be a value or zero. If it is zero,
		// we only get the ammo in the weapon's clip, which is what we want.
		iReturn = pWeapon->AddPrimaryAmmo( m_iDefaultAmmo, (char *)pszAmmo1(), iMaxClip(), iMaxAmmo1() );
		m_iDefaultAmmo = 0;
	}

	if ( pszAmmo2() != NULL )
	{
		iReturn = pWeapon->AddSecondaryAmmo( 0, (char *)pszAmmo2(), iMaxAmmo2() );
	}

	return iReturn;
}

//=========================================================
// called by the new item's class with the existing item as parameter
//=========================================================
int CBasePlayerWeapon::ExtractClipAmmo( CBasePlayerWeapon *pWeapon )
{
	int			iAmmo;

	if ( m_iClip == WEAPON_NOCLIP )
	{
		iAmmo = 0;// guns with no clips always come empty if they are second-hand
	}
	else
	{
		iAmmo = m_iClip;
	}

	return pWeapon->m_pPlayer->GiveAmmo( iAmmo, (char *)pszAmmo1(), iMaxAmmo1() ); // , &m_iPrimaryAmmoType
}

//=========================================================
// RetireWeapon - no more ammo for this gun, put it away.
//=========================================================
void CBasePlayerWeapon::RetireWeapon( void )
{
	// first, no viewmodel at all.
	m_pPlayer->pev->viewmodel = iStringNull;
	m_pPlayer->pev->weaponmodel = iStringNull;
	//m_pPlayer->pev->viewmodelindex = NULL;

	g_pGameRules->GetNextBestWeapon( m_pPlayer, this );
}

//=========================================================================
// GetNextAttackDelay - An accurate way of calcualting the next attack time.
//=========================================================================
float CBasePlayerWeapon::GetNextAttackDelay( float delay )
{
	if(m_flLastFireTime == 0 || m_flNextPrimaryAttack == -1)
	{
		// At this point, we are assuming that the client has stopped firing
		// and we are going to reset our book keeping variables.
		m_flLastFireTime = gpGlobals->time;
		m_flPrevPrimaryAttack = delay;
	}
	// calculate the time between this shot and the previous
	float flTimeBetweenFires = gpGlobals->time - m_flLastFireTime;
	float flCreep = 0.0f;
	if(flTimeBetweenFires > 0)
			flCreep = flTimeBetweenFires - m_flPrevPrimaryAttack; // postive or negative

	// save the last fire time
	m_flLastFireTime = gpGlobals->time;

	float flNextAttack = UTIL_WeaponTimeBase() + delay;
	// we need to remember what the m_flNextPrimaryAttack time is set to for each shot,
	// store it as m_flPrevPrimaryAttack.
	m_flPrevPrimaryAttack = flNextAttack - UTIL_WeaponTimeBase();
// 	char szMsg[256];
// 	_snprintf( szMsg, sizeof(szMsg), "next attack time: %0.4f\n", gpGlobals->time + flNextAttack );
// 	OutputDebugString( szMsg );
	return flNextAttack;
}

LINK_ENTITY_TO_CLASS( weaponbox, CWeaponBox );

TYPEDESCRIPTION	CWeaponBox::m_SaveData[] =
{
	DEFINE_ARRAY( CWeaponBox, m_rgAmmo, FIELD_INTEGER, MAX_AMMO_SLOTS ),
	DEFINE_ARRAY( CWeaponBox, m_rgiszAmmo, FIELD_STRING, MAX_AMMO_SLOTS ),
	DEFINE_ARRAY( CWeaponBox, m_rgpPlayerItems, FIELD_CLASSPTR, MAX_ITEM_TYPES ),
	DEFINE_FIELD( CWeaponBox, m_cAmmoTypes, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CWeaponBox, CBaseEntity );

//=========================================================
//
//=========================================================
void CWeaponBox::Precache( void )
{
	PRECACHE_MODEL("models/w_weaponbox.mdl");
}

//=========================================================
//=========================================================
void CWeaponBox ::KeyValue( KeyValueData *pkvd )
{
	if ( m_cAmmoTypes < MAX_AMMO_SLOTS )
	{
		PackAmmo( ALLOC_STRING(pkvd->szKeyName), atoi(pkvd->szValue) );
		m_cAmmoTypes++;// count this new ammo type.

		pkvd->fHandled = TRUE;
	}
	else
	{
		ALERT ( at_console, "WeaponBox too full! only %d ammotypes allowed\n", MAX_AMMO_SLOTS );
	}
}

//=========================================================
// CWeaponBox - Spawn
//=========================================================
extern int gmsgBombDrop;

void CWeaponBox::BombThink( void )
{
	if ( m_bIsBomb )
	{
		CBaseEntity *pEntity = UTIL_FindEntityByClassname( NULL, "player" );

		for ( ; pEntity; pEntity = UTIL_FindEntityByClassname( pEntity, "player" ) )
		{
			if ( FNullEnt( pEntity->edict() ) )
				break;
			if ( !pEntity->IsPlayer() || pEntity->pev->flags == FL_DORMANT )
				continue;

			CBasePlayer *pTempPlayer = GetClassPtr( (CBasePlayer *)pEntity->pev );
			if ( pTempPlayer->pev->deadflag == DEAD_NO && pTempPlayer->m_iTeam == TERRORIST )
			{
				MESSAGE_BEGIN( MSG_ONE, gmsgBombDrop, NULL, pTempPlayer->pev );
					WRITE_COORD( pev->origin.x );
					WRITE_COORD( pev->origin.y );
					WRITE_COORD( pev->origin.z );
					WRITE_BYTE( 0 );
				MESSAGE_END();
			}
		}

		pev->nextthink = gpGlobals->time + 1;
	}
}

void CWeaponBox::Spawn( void )
{
	Precache( );

	pev->movetype = MOVETYPE_TOSS;
	pev->solid = SOLID_TRIGGER;
	m_bIsBomb = false;

	UTIL_SetSize( pev, g_vecZero, g_vecZero );

	SET_MODEL( ENT(pev), "models/w_weaponbox.mdl");
}

//=========================================================
// CWeaponBox - Kill - the think function that removes the
// box from the world.
//=========================================================
void CWeaponBox::Kill( void )
{
	CBasePlayerItem *pWeapon;
	int i;

	// destroy the weapons
	for ( i = 0 ; i < MAX_ITEM_TYPES ; i++ )
	{
		pWeapon = m_rgpPlayerItems[ i ];

		while ( pWeapon )
		{
			pWeapon->SetThink(&CBasePlayerItem::SUB_Remove);
			pWeapon->pev->nextthink = gpGlobals->time + 0.1;
			pWeapon = pWeapon->m_pNext;
		}
	}

	// remove the box
	UTIL_Remove( this );
}

//=========================================================
// CWeaponBox - Touch: try to add my contents to the toucher
// if the toucher is a player.
//=========================================================
void CWeaponBox::Touch( CBaseEntity *pOther )
{
	if ( !( pev->flags & FL_ONGROUND ) )
		return;

	if ( !pOther->IsPlayer() )
		return;
	if ( !pOther->IsAlive() )
		return;

	CBasePlayer *pPlayer = static_cast<CBasePlayer *>( pOther );
	if ( pPlayer->m_bIsVIP )
		return;
	if ( pPlayer->m_bShieldDrawn )
		return;

	pPlayer->OnTouchingWeapon( this );

	int i;
	bool bRemove = true;
	bool bEmitSound = false;

	for ( i = 0; i < MAX_ITEM_TYPES; ++i )
	{
		CBasePlayerItem *pItem = m_rgpPlayerItems[i];
		while ( pItem )
		{
			if ( pPlayer->HasShield() && pItem->m_iId == WEAPON_ELITE )
				return;

			if ( pPlayer->IsBot() )
			{
				CCSBotManager *ctrl = TheCSBots();
				if ( !ctrl->IsWeaponUseable( pItem ) )
					return;
			}

			if ( !strcmp( STRING( pItem->pev->classname ), "weapon_c4" ) )
			{
				if ( !pPlayer || pPlayer->m_iTeam != TERRORIST || pPlayer->pev->deadflag != DEAD_NO )
					return;

				if ( pPlayer->m_bShowHints && !( pPlayer->m_flDisplayHistory & DISPLAY_HISTORY_BOMB_RETRIEVED ) )
				{
					pPlayer->m_flDisplayHistory |= DISPLAY_HISTORY_BOMB_RETRIEVED;
					pPlayer->HintMessage( "#Hint_you_have_the_bomb", FALSE, FALSE );
				}
				else
					ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "#Got_bomb" );

				UTIL_LogPrintf( "\"%s<%i><%s><TERRORIST>\" triggered \"Got_The_Bomb\"\n",
					STRING( pPlayer->pev->netname ), GETPLAYERUSERID( pPlayer->edict() ), GETPLAYERAUTHID( pPlayer->edict() ) );

				g_pGameRules->m_bBombDropped = FALSE;

				MESSAGE_BEGIN( MSG_SPEC, SVC_DIRECTOR );
					WRITE_BYTE( 9 );
					WRITE_BYTE( DRC_CMD_EVENT );
					WRITE_SHORT( ENTINDEX( pPlayer->edict() ) );
					WRITE_SHORT( ENTINDEX( edict() ) );
					WRITE_LONG( 6 );
				MESSAGE_END();

				pPlayer->m_bHasC4 = true;
				pPlayer->SetBombIcon( FALSE );
				pPlayer->pev->body = 1;

				CBaseEntity *pEntity = UTIL_FindEntityByClassname( NULL, "player" );
				CBasePlayer *pTempPlayer;

				for ( ; pEntity; pEntity = UTIL_FindEntityByClassname( pEntity, "player" ) )
				{
					if ( FNullEnt( pEntity->edict() ) )
						break;

					if ( !pEntity->IsPlayer() || pEntity->pev->flags == FL_DORMANT )
						continue;

					pTempPlayer = GetClassPtr( (CBasePlayer *)pEntity->pev );
					if ( pTempPlayer->pev->deadflag == DEAD_NO && pTempPlayer->m_iTeam == TERRORIST )
					{
						if ( pTempPlayer != pPlayer )
							ClientPrint( pTempPlayer->pev, HUD_PRINTCENTER, "#Game_bomb_pickup", STRING( pPlayer->pev->netname ) );

						MESSAGE_BEGIN( MSG_ONE, gmsgBombPickup, NULL, pTempPlayer->pev );
						MESSAGE_END();
					}
				}

				CCSBotManager *csBots = TheCSBots();
				csBots->SetLooseBomb( NULL );
				csBots->OnEvent( EVENT_BOMB_PICKED_UP, pPlayer );
			}

			if ( i == PRIMARY_WEAPON_SLOT || i == PISTOL_SLOT )
			{
				if ( pPlayer->m_rgpPlayerItems[i] )
				{
					bRemove = false;
					pItem = m_rgpPlayerItems[i]->m_pNext;
					continue;
				}
			}
			else if ( i == GRENADE_SLOT )
			{
				CBasePlayerWeapon *pGrenade = m_rgpPlayerItems[i]->IsWeapon() ?
					static_cast<CBasePlayerWeapon *>( m_rgpPlayerItems[i] ) : NULL;
				if ( !pGrenade )
				{
					bRemove = false;
					pItem = m_rgpPlayerItems[i]->m_pNext;
					continue;
				}

				int playerGrenades = pPlayer->m_rgAmmo[pGrenade->m_iPrimaryAmmoType];
				int maxGrenades = 1;
				const char *grenadeName = NULL;

				switch ( pGrenade->m_iId )
				{
				case WEAPON_HEGRENADE:
					grenadeName = "weapon_hegrenade";
					break;
				case WEAPON_SMOKEGRENADE:
					grenadeName = "weapon_smokegrenade";
					break;
				case WEAPON_FLASHBANG:
					grenadeName = "weapon_flashbang";
					maxGrenades = 2;
					break;
				}

				if ( playerGrenades >= maxGrenades || !grenadeName )
				{
					bRemove = false;
					pItem = pItem->m_pNext;
					continue;
				}
				pPlayer->GiveNamedItem( grenadeName );
				bEmitSound = true;
				pItem = m_rgpPlayerItems[i] = m_rgpPlayerItems[i]->m_pNext;
				continue;
			}

			if ( pPlayer->HasShield() )
			{
				if ( i == PRIMARY_WEAPON_SLOT )
				{
					bRemove = false;
					pItem = m_rgpPlayerItems[i]->m_pNext;
					continue;
				}
			}

			if ( pPlayer->AddPlayerItem( pItem ) )
			{
				pItem->AttachToPlayer( pPlayer );
				bEmitSound = true;
			}

			pItem = m_rgpPlayerItems[i] = m_rgpPlayerItems[i]->m_pNext;
		}
	}

	if ( bRemove )
	{
		for ( int n = 0; n < MAX_AMMO_SLOTS; ++n )
		{
			if ( m_rgiszAmmo[n] )
			{
				pPlayer->GiveAmmo( m_rgAmmo[n], const_cast<char *>( STRING( m_rgiszAmmo[n] ) ), MaxAmmoCarry( m_rgiszAmmo[n] ) );
				m_rgiszAmmo[n] = 0;
				m_rgAmmo[n] = 0;
			}
		}
	}

	if ( bEmitSound )
		EMIT_SOUND( ENT( pPlayer->pev ), CHAN_ITEM, "items/gunpickup2.wav", 1, ATTN_NORM );

	if ( bRemove )
	{
		SetTouch( NULL );
		UTIL_Remove( this );
	}
}

//=========================================================
// CWeaponBox - PackWeapon: Add this weapon to the box
//=========================================================
BOOL CWeaponBox::PackWeapon( CBasePlayerItem *pWeapon )
{
	// is one of these weapons already packed in this box?
	if ( HasWeapon( pWeapon ) )
	{
		return FALSE;// box can only hold one of each weapon type
	}

	if ( pWeapon->m_pPlayer )
	{
		if ( pWeapon == pWeapon->m_pPlayer->m_pActiveItem )
			pWeapon->Holster();

		if ( !pWeapon->m_pPlayer->RemovePlayerItem( pWeapon ) )
		{
			// failed to unhook the weapon from the player!
			return FALSE;
		}
	}

	int iWeaponSlot = pWeapon->iItemSlot();

	if ( m_rgpPlayerItems[ iWeaponSlot ] )
	{
		// there's already one weapon in this slot, so link this into the slot's column
		pWeapon->m_pNext = m_rgpPlayerItems[ iWeaponSlot ];
		m_rgpPlayerItems[ iWeaponSlot ] = pWeapon;
	}
	else
	{
		// first weapon we have for this slot
		m_rgpPlayerItems[ iWeaponSlot ] = pWeapon;
		pWeapon->m_pNext = NULL;
	}

	pWeapon->pev->spawnflags |= SF_NORESPAWN;// never respawn
	pWeapon->pev->movetype = MOVETYPE_NONE;
	pWeapon->pev->solid = SOLID_NOT;
	pWeapon->pev->effects = EF_NODRAW;
	pWeapon->pev->modelindex = 0;
	pWeapon->pev->model = iStringNull;
	pWeapon->pev->owner = edict();
	pWeapon->SetThink( NULL );// crowbar may be trying to swing again, etc.
	pWeapon->SetTouch( NULL );
	pWeapon->m_pPlayer = NULL;

	//ALERT ( at_console, "packed %s\n", STRING(pWeapon->pev->classname) );

	return TRUE;
}

//=========================================================
// CWeaponBox - PackAmmo
//=========================================================
BOOL CWeaponBox::PackAmmo( int iszName, int iCount )
{
	int iMaxCarry;

	if ( FStringNull( iszName ) )
	{
		// error here
		ALERT ( at_console, "NULL String in PackAmmo!\n" );
		return FALSE;
	}

	iMaxCarry = MaxAmmoCarry( iszName );

	if ( iMaxCarry != -1 && iCount > 0 )
	{
		//ALERT ( at_console, "Packed %d rounds of %s\n", iCount, STRING(iszName) );
		GiveAmmo( iCount, (char *)STRING( iszName ), iMaxCarry );
		return TRUE;
	}

	return FALSE;
}

//=========================================================
// CWeaponBox - GiveAmmo
//=========================================================
int CWeaponBox::GiveAmmo( int iCount, char *szName, int iMax, int *pIndex/* = NULL*/ )
{
	int i;

	for (i = 1; i < MAX_AMMO_SLOTS && !FStringNull( m_rgiszAmmo[i] ); i++)
	{
		if (stricmp( szName, STRING( m_rgiszAmmo[i])) == 0)
		{
			if (pIndex)
				*pIndex = i;

			int iAdd = min( iCount, iMax - m_rgAmmo[i]);
			if (iCount == 0 || iAdd > 0)
			{
				m_rgAmmo[i] += iAdd;

				return i;
			}
			return -1;
		}
	}
	if (i < MAX_AMMO_SLOTS)
	{
		if (pIndex)
			*pIndex = i;

		m_rgiszAmmo[i] = MAKE_STRING( szName );
		m_rgAmmo[i] = iCount;

		return i;
	}
	ALERT( at_console, "out of named ammo slots\n");
	return i;
}

//=========================================================
// CWeaponBox::HasWeapon - is a weapon of this type already
// packed in this box?
//=========================================================
BOOL CWeaponBox::HasWeapon( CBasePlayerItem *pCheckItem )
{
	CBasePlayerItem *pItem = m_rgpPlayerItems[pCheckItem->iItemSlot()];

	while (pItem)
	{
		if (FClassnameIs( pItem->pev, STRING( pCheckItem->pev->classname) ))
		{
			return TRUE;
		}
		pItem = pItem->m_pNext;
	}

	return FALSE;
}

//=========================================================
// CWeaponBox::IsEmpty - is there anything in this box?
//=========================================================
BOOL CWeaponBox::IsEmpty( void )
{
	int i;

	for ( i = 0 ; i < MAX_ITEM_TYPES ; i++ )
	{
		if ( m_rgpPlayerItems[ i ] )
		{
			return FALSE;
		}
	}

	for ( i = 0 ; i < MAX_AMMO_SLOTS ; i++ )
	{
		if ( !FStringNull( m_rgiszAmmo[ i ] ) )
		{
			// still have a bit of this type of ammo
			return FALSE;
		}
	}

	return TRUE;
}

//=========================================================
//=========================================================
void CWeaponBox::SetObjectCollisionBox( void )
{
	pev->absmin = Vector( pev->origin ) + Vector(-16, -16, 0);
	pev->absmax = Vector( pev->origin ) + Vector(16, 16, 16);
}

enum
{
	ARMOURY_MP5,
	ARMOURY_TMP,
	ARMOURY_P90,
	ARMOURY_MAC10,
	ARMOURY_AK47,
	ARMOURY_SG552,
	ARMOURY_M4A1,
	ARMOURY_AUG,
	ARMOURY_SCOUT,
	ARMOURY_G3SG1,
	ARMOURY_AWP,
	ARMOURY_M3,
	ARMOURY_XM1014,
	ARMOURY_M249,
	ARMOURY_FLASHBANG,
	ARMOURY_HEGRENADE,
	ARMOURY_KEVLAR,
	ARMOURY_ASSAULT,
	ARMOURY_SMOKEGRENADE,
};

class CArmoury : public CBaseEntity
{
public:
	int m_iItem;
	int m_iCount;
	int m_iInitialCount;
	bool m_bAlreadyCounted;

	virtual void KeyValue(KeyValueData *);

	virtual void Spawn( void )
	{
		Precache();
		pev->movetype = MOVETYPE_TOSS;
		pev->solid = SOLID_TRIGGER;
		UTIL_SetSize( pev, Vector( -16, -16, 0 ), Vector( 16, 16, 16 ) );
		UTIL_SetOrigin( pev, pev->origin );
		SetTouch( &CArmoury::ArmouryTouch );

		switch ( m_iItem )
		{
		case ARMOURY_MP5: SET_MODEL( ENT( pev ), "models/w_mp5.mdl" ); break;
		case ARMOURY_TMP: SET_MODEL( ENT( pev ), "models/w_tmp.mdl" ); break;
		case ARMOURY_P90: SET_MODEL( ENT( pev ), "models/w_p90.mdl" ); break;
		case ARMOURY_MAC10: SET_MODEL( ENT( pev ), "models/w_mac10.mdl" ); break;
		case ARMOURY_AK47: SET_MODEL( ENT( pev ), "models/w_ak47.mdl" ); break;
		case ARMOURY_SG552: SET_MODEL( ENT( pev ), "models/w_sg552.mdl" ); break;
		case ARMOURY_M4A1: SET_MODEL( ENT( pev ), "models/w_m4a1.mdl" ); break;
		case ARMOURY_AUG: SET_MODEL( ENT( pev ), "models/w_aug.mdl" ); break;
		case ARMOURY_SCOUT: SET_MODEL( ENT( pev ), "models/w_scout.mdl" ); break;
		case ARMOURY_G3SG1: SET_MODEL( ENT( pev ), "models/w_g3sg1.mdl" ); break;
		case ARMOURY_AWP: SET_MODEL( ENT( pev ), "models/w_awp.mdl" ); break;
		case ARMOURY_M3: SET_MODEL( ENT( pev ), "models/w_m3.mdl" ); break;
		case ARMOURY_XM1014: SET_MODEL( ENT( pev ), "models/w_xm1014.mdl" ); break;
		case ARMOURY_M249: SET_MODEL( ENT( pev ), "models/w_m249.mdl" ); break;
		case ARMOURY_FLASHBANG: SET_MODEL( ENT( pev ), "models/w_flashbang.mdl" ); break;
		case ARMOURY_HEGRENADE: SET_MODEL( ENT( pev ), "models/w_hegrenade.mdl" ); break;
		case ARMOURY_KEVLAR: SET_MODEL( ENT( pev ), "models/w_kevlar.mdl" ); break;
		case ARMOURY_ASSAULT: SET_MODEL( ENT( pev ), "models/w_assault.mdl" ); break;
		case ARMOURY_SMOKEGRENADE: SET_MODEL( ENT( pev ), "models/w_smokegrenade.mdl" ); break;
		default: SET_MODEL( ENT( pev ), "models/w_kevlar.mdl" ); break;
		}

		if ( m_iCount <= 0 )
			m_iCount = 1;
		m_iInitialCount = m_iCount;
		m_bAlreadyCounted = false;
	}

	virtual void Restart( void )
	{
		CHalfLifeMultiplay *mp = static_cast<CHalfLifeMultiplay *>( g_pGameRules );

		if ( m_iItem == ARMOURY_FLASHBANG || m_iItem == ARMOURY_HEGRENADE )
		{
			if ( !m_bAlreadyCounted )
			{
				m_bAlreadyCounted = true;
				mp->m_iTotalGrenadeCount += m_iInitialCount;
				m_iCount = m_iInitialCount;
			}
			else
			{
				float flRatio = m_iInitialCount / mp->m_iTotalGrenadeCount;
				m_iCount = (int)( flRatio * mp->m_iNumTerrorist * 1.75 );
				if ( m_iCount < 1 )
					m_iCount = 1;
			}
		}
		else if ( m_iItem == ARMOURY_KEVLAR || m_iItem == ARMOURY_ASSAULT )
		{
			if ( !m_bAlreadyCounted )
			{
				m_bAlreadyCounted = true;
				mp->m_iTotalArmourCount += m_iInitialCount;
				m_iCount = m_iInitialCount;
			}
			else
			{
				float flRatio = m_iInitialCount / mp->m_iTotalArmourCount;
				m_iCount = (int)( flRatio * mp->m_iNumTerrorist );
				if ( m_iCount < 1 )
					m_iCount = 1;
			}
		}
		else
		{
			if ( !m_bAlreadyCounted )
			{
				m_bAlreadyCounted = true;
				mp->m_iTotalGunCount += m_iInitialCount;
				m_iCount = m_iInitialCount;
			}
			else
			{
				float flRatio = m_iInitialCount / mp->m_iTotalGunCount;
				m_iCount = (int)( flRatio * mp->m_iNumTerrorist * 0.85 );
				if ( m_iCount < 1 )
					m_iCount = 1;
			}
		}

		pev->effects &= ~EF_NODRAW;
	}

	virtual void Precache( void )
	{
		switch ( m_iItem )
		{
		case ARMOURY_MP5: PRECACHE_MODEL( "models/w_mp5.mdl" ); break;
		case ARMOURY_TMP: PRECACHE_MODEL( "models/w_tmp.mdl" ); break;
		case ARMOURY_P90: PRECACHE_MODEL( "models/w_p90.mdl" ); break;
		case ARMOURY_MAC10: PRECACHE_MODEL( "models/w_mac10.mdl" ); break;
		case ARMOURY_AK47: PRECACHE_MODEL( "models/w_ak47.mdl" ); break;
		case ARMOURY_SG552: PRECACHE_MODEL( "models/w_sg552.mdl" ); break;
		case ARMOURY_M4A1: PRECACHE_MODEL( "models/w_m4a1.mdl" ); break;
		case ARMOURY_AUG: PRECACHE_MODEL( "models/w_aug.mdl" ); break;
		case ARMOURY_SCOUT: PRECACHE_MODEL( "models/w_scout.mdl" ); break;
		case ARMOURY_G3SG1: PRECACHE_MODEL( "models/w_g3sg1.mdl" ); break;
		case ARMOURY_AWP: PRECACHE_MODEL( "models/w_awp.mdl" ); break;
		case ARMOURY_M3: PRECACHE_MODEL( "models/w_m3.mdl" ); break;
		case ARMOURY_XM1014: PRECACHE_MODEL( "models/w_xm1014.mdl" ); break;
		case ARMOURY_M249: PRECACHE_MODEL( "models/w_m249.mdl" ); break;
		case ARMOURY_FLASHBANG: PRECACHE_MODEL( "models/w_flashbang.mdl" ); break;
		case ARMOURY_HEGRENADE: PRECACHE_MODEL( "models/w_hegrenade.mdl" ); break;
		case ARMOURY_KEVLAR: PRECACHE_MODEL( "models/w_kevlar.mdl" ); break;
		case ARMOURY_ASSAULT: PRECACHE_MODEL( "models/w_assault.mdl" ); break;
		case ARMOURY_SMOKEGRENADE: PRECACHE_MODEL( "models/w_smokegrenade.mdl" ); break;
		default: PRECACHE_MODEL( "models/w_kevlar.mdl" ); break;
		}
	}

	void EXPORT ArmouryTouch( CBaseEntity *pOther )
	{
		if ( !pOther->IsPlayer() )
			return;

		CBasePlayer *p = static_cast<CBasePlayer *>( pOther );
		if ( p->m_bIsVIP )
			return;

		if ( m_iCount > 0 )
		{
			if ( m_iItem <= ARMOURY_M249 )
			{
				if ( !p->m_bHasPrimary )
				{
					--m_iCount;
					switch ( m_iItem )
					{
					case ARMOURY_MP5:
						p->GiveNamedItem( "weapon_mp5navy" );
						p->GiveAmmo( 60, "9mm", 120 );
						break;
					case ARMOURY_TMP:
						p->GiveNamedItem( "weapon_tmp" );
						p->GiveAmmo( 60, "9mm", 120 );
						break;
					case ARMOURY_P90:
						p->GiveNamedItem( "weapon_p90" );
						p->GiveAmmo( 50, "57mm", 100 );
						break;
					case ARMOURY_MAC10:
						p->GiveNamedItem( "weapon_mac10" );
						p->GiveAmmo( 60, "45acp", 100 );
						break;
					case ARMOURY_AK47:
						p->GiveNamedItem( "weapon_ak47" );
						p->GiveAmmo( 60, "762Nato", 90 );
						break;
					case ARMOURY_SG552:
						p->GiveNamedItem( "weapon_sg552" );
						p->GiveAmmo( 60, "556Nato", 90 );
						break;
					case ARMOURY_M4A1:
						p->GiveNamedItem( "weapon_m4a1" );
						p->GiveAmmo( 60, "556Nato", 90 );
						break;
					case ARMOURY_AUG:
						p->GiveNamedItem( "weapon_aug" );
						p->GiveAmmo( 60, "556Nato", 90 );
						break;
					case ARMOURY_SCOUT:
						p->GiveNamedItem( "weapon_scout" );
						p->GiveAmmo( 30, "762Nato", 90 );
						break;
					case ARMOURY_G3SG1:
						p->GiveNamedItem( "weapon_g3sg1" );
						p->GiveAmmo( 30, "762Nato", 90 );
						break;
					case ARMOURY_AWP:
						p->GiveNamedItem( "weapon_awp" );
						p->GiveAmmo( 20, "338Magnum", 30 );
						break;
					case ARMOURY_M3:
						p->GiveNamedItem( "weapon_m3" );
						p->GiveAmmo( 24, "buckshot", 32 );
						break;
					case ARMOURY_XM1014:
						p->GiveNamedItem( "weapon_xm1014" );
						p->GiveAmmo( 24, "buckshot", 32 );
						break;
					case ARMOURY_M249:
						p->GiveNamedItem( "weapon_m249" );
						p->GiveAmmo( 60, "556NatoBox", 200 );
						break;
					}
				}
				else
					return;
			}
			else
			{
				switch ( m_iItem )
				{
				case ARMOURY_FLASHBANG:
					if ( p->AmmoInventory( p->GetAmmoIndex( "Flashbang" ) ) < 2 )
					{
						p->GiveNamedItem( "weapon_flashbang" );
						--m_iCount;
					}
					else
						return;
					break;
				case ARMOURY_HEGRENADE:
					if ( p->AmmoInventory( p->GetAmmoIndex( "HEGrenade" ) ) < 1 )
					{
						p->GiveNamedItem( "weapon_hegrenade" );
						--m_iCount;
					}
					else
						return;
					break;
				case ARMOURY_KEVLAR:
					if ( p->m_iKevlar != 1 )
					{
						p->GiveNamedItem( "item_kevlar" );
						--m_iCount;
					}
					else
						return;
					break;
				case ARMOURY_ASSAULT:
					if ( p->m_iKevlar != 2 )
					{
						p->GiveNamedItem( "item_assaultsuit" );
						--m_iCount;
					}
					else
						return;
					break;
				case ARMOURY_SMOKEGRENADE:
					if ( p->AmmoInventory( p->GetAmmoIndex( "SmokeGrenade" ) ) < 1 )
					{
						p->GiveNamedItem( "weapon_smokegrenade" );
						--m_iCount;
					}
					else
						return;
					break;
				}
			}
		}

		if ( !m_iCount )
			pev->effects |= EF_NODRAW;
	}
};

void CArmoury::KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq( pkvd->szKeyName, "item" ) )
	{
		m_iItem = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "count" ) )
	{
		m_iCount = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseEntity::KeyValue( pkvd );
}

LINK_ENTITY_TO_CLASS( armoury_entity, CArmoury );
