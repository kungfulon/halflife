#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum sg550_e
{
	SG550_IDLE = 0,
	SG550_SHOOT = 1,
	SG550_SHOOT2 = 2,
	SG550_RELOAD = 3,
	SG550_DRAW = 4,
};

LINK_ENTITY_TO_CLASS( weapon_sg550, CSG550 );

void CSG550::Spawn( void )
{
	pev->classname = MAKE_STRING( "weapon_sg550" );
	Precache();
	m_iId = WEAPON_SG550;
	SET_MODEL( ENT( pev ), "models/w_sg550.mdl" );
	m_iDefaultAmmo = 30;
	m_bIsAccessory = FALSE;

	FallInit();
}

void CSG550::Precache( void )
{
	PRECACHE_MODEL( "models/v_sg550.mdl" );
	PRECACHE_MODEL( "models/w_sg550.mdl" );
	PRECACHE_SOUND( "weapons/sg550-1.wav" );
	PRECACHE_SOUND( "weapons/sg550_boltpull.wav" );
	PRECACHE_SOUND( "weapons/sg550_clipin.wav" );
	PRECACHE_SOUND( "weapons/sg550_clipout.wav" );
	PRECACHE_SOUND( "weapons/zoom.wav" );
	m_iShellId = m_iShell = PRECACHE_MODEL( "models/rshell.mdl" );
	m_usFireSG550 = PRECACHE_EVENT( 1, "events/sg550.sc" );
}

int CSG550::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "556Nato";
	p->iMaxAmmo1 = 90;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 30;
	p->iSlot = 0;
	p->iPosition = 16;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_SG550;
	p->iWeight = 20;
	p->bIsAccessory = FALSE;

	return 1;
}

BOOL CSG550::Deploy( void )
{
	m_flAccuracy = 0.2;
	return DefaultDeploy( "models/v_sg550.mdl", NULL, SG550_DRAW, "rifle", UseDecrement() ? 1 : 0 );
}

void CSG550::SecondaryAttack( void )
{
	if ( m_pPlayer->m_iFOV == 90 )
	{
		m_pPlayer->m_iFOV = 40;
		m_pPlayer->pev->fov = 40;
	}
	else if ( m_pPlayer->m_iFOV == 40 )
	{
		m_pPlayer->m_iFOV = 15;
		m_pPlayer->pev->fov = 15;
	}
	else if ( m_pPlayer->m_iFOV == 15 )
	{
		m_pPlayer->m_iFOV = 90;
		m_pPlayer->pev->fov = 90;
	}

	EMIT_SOUND( m_pPlayer->edict(), CHAN_ITEM, "weapons/zoom.wav", 0.2, 2.4 );
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.3;
}

void CSG550::PrimaryAttack( void )
{
	if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		SG550Fire( 0.45 * ( 1 - m_flAccuracy ), 0.25, FALSE );
	else if ( m_pPlayer->pev->velocity.Length2D() > 0 )
		SG550Fire( 0.15, 0.25, FALSE );
	else if ( m_pPlayer->pev->flags & FL_DUCKING )
		SG550Fire( 0.04 * ( 1 - m_flAccuracy ), 0.25, FALSE );
	else
		SG550Fire( 0.05 * ( 1 - m_flAccuracy ), 0.25, FALSE );
}

void CSG550::SG550Fire( float flSpread, float flCycleTime, BOOL fUseAutoAim )
{
	if ( m_pPlayer->m_iFOV == 90 )
		flSpread += 0.025;

	if ( !m_flLastFire )
	{
		m_flLastFire = gpGlobals->time;
	}
	else
	{
		m_flAccuracy = ( gpGlobals->time - m_flLastFire ) * 0.35 + 0.65;
		if ( m_flAccuracy > 0.98 )
			m_flAccuracy = 0.98;

		m_flLastFire = gpGlobals->time;
	}

	if ( m_iClip <= 0 )
	{
		if ( m_fFireOnEmpty )
		{
			PlayEmptySound();
			m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.2;
		}
		return;
	}

	m_iClip--;
	m_pPlayer->pev->effects |= EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );
	m_pPlayer->m_iWeaponVolume = NORMAL_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = NORMAL_GUN_FLASH;

	Vector vecAiming;
	vecAiming = gpGlobals->v_forward;
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecDir;
	vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 8192.0, 2, BULLET_PLAYER_556MM, 40, 0.98, m_pPlayer->pev, true, m_pPlayer->random_seed );

	int flag = 0;
	PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireSG550, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		vecDir.x, vecDir.y, (int)( m_pPlayer->pev->punchangle.x * 100 ), (int)( m_pPlayer->pev->punchangle.y * 100 ), 5, FALSE );

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flCycleTime;

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.8;

	m_pPlayer->pev->punchangle.x -= UTIL_SharedRandomFloat( m_pPlayer->random_seed + 4, 1.5, 1.75 ) + m_pPlayer->pev->punchangle.x * 0.25f;
	m_pPlayer->pev->punchangle.y += UTIL_SharedRandomFloat( m_pPlayer->random_seed + 5, -1.0, 1.0 );
}

void CSG550::Reload( void )
{
	if ( m_pPlayer->ammo_556nato <= 0 )
		return;

	int iResult;

	iResult = DefaultReload( 30, SG550_RELOAD, 3.35 );

	if ( iResult )
	{
		m_flAccuracy = 0.2;
		m_pPlayer->SetAnimation( PLAYER_RELOAD );
		if ( iResult && m_pPlayer->m_iFOV != 90 )
		{
			m_pPlayer->pev->fov = 15;
			m_pPlayer->m_iFOV = 15;
			SecondaryAttack();
		}
	}
}

void CSG550::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	if ( !m_iClip )
		return;

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 60.0;
	SendWeaponAnim( SG550_IDLE, UseDecrement() ? 1 : 0 );
}

float CSG550::GetMaxSpeed( void )
{
	if ( m_pPlayer->m_iFOV == 90 )
		return 189.0;
	return 135.0;
}
