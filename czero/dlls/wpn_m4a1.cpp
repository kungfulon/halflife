#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum m4a1_e
{
	M4A1_IDLE = 0,
	M4A1_SHOOT1 = 1,
	M4A1_SHOOT2 = 2,
	M4A1_SHOOT3 = 3,
	M4A1_RELOAD = 4,
	M4A1_DRAW = 5,
	M4A1_ATTACH_SILENCER = 6,
	M4A1_UNSIL_IDLE = 7,
	M4A1_UNSIL_SHOOT1 = 8,
	M4A1_UNSIL_SHOOT2 = 9,
	M4A1_UNSIL_SHOOT3 = 10,
	M4A1_UNSIL_RELOAD = 11,
	M4A1_UNSIL_DRAW = 12,
	M4A1_DETACH_SILENCER = 13,
};

LINK_ENTITY_TO_CLASS( weapon_m4a1, CM4A1 );

#ifndef CLIENT_DLL
TYPEDESCRIPTION CM4A1::m_SaveData[] =
{
	DEFINE_FIELD( CM4A1, iShellOn, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CM4A1, CBasePlayerWeapon )
#endif

void CM4A1::Spawn( void )
{
	pev->classname = MAKE_STRING( "weapon_m4a1" );
	Precache();
	m_iId = WEAPON_M4A1;
	SET_MODEL( ENT( pev ), "models/w_m4a1.mdl" );
	m_iDefaultAmmo = 30;
	m_flAccuracy = 0.2;
	m_iShotsFired = 0;
	m_bDelayFire = TRUE;
	m_bIsAccessory = FALSE;

	FallInit();
}

void CM4A1::Precache( void )
{
	PRECACHE_MODEL( "models/v_m4a1.mdl" );
	PRECACHE_MODEL( "models/w_m4a1.mdl" );
	PRECACHE_SOUND( "weapons/m4a1-1.wav" );
	PRECACHE_SOUND( "weapons/m4a1_unsil-1.wav" );
	PRECACHE_SOUND( "weapons/m4a1_unsil-2.wav" );
	PRECACHE_SOUND( "weapons/m4a1_clipin.wav" );
	PRECACHE_SOUND( "weapons/m4a1_clipout.wav" );
	PRECACHE_SOUND( "weapons/m4a1_boltpull.wav" );
	PRECACHE_SOUND( "weapons/m4a1_deploy.wav" );
	PRECACHE_SOUND( "weapons/m4a1_silencer_on.wav" );
	PRECACHE_SOUND( "weapons/m4a1_silencer_off.wav" );
	m_iShell = PRECACHE_MODEL( "models/rshell.mdl" );
	m_usFireM4A1 = PRECACHE_EVENT( 1, "events/m4a1.sc" );
}

int CM4A1::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "556Nato";
	p->iMaxAmmo1 = 90;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 30;
	p->iSlot = 0;
	p->iPosition = 6;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_M4A1;
	p->iWeight = 25;
	p->bIsAccessory = FALSE;

	return 1;
}

BOOL CM4A1::Deploy( void )
{
	m_iShotsFired = 0;
	m_flAccuracy = 0.2;
	m_bDelayFire = true;
	iShellOn = 1;

	if ( m_iWeaponState & WPNSTATE_M4A1_SILENCED )
		return DefaultDeploy( "models/v_m4a1.mdl", NULL, M4A1_DRAW, "rifle", UseDecrement() ? 1 : 0 );
	return DefaultDeploy( "models/v_m4a1.mdl", NULL, M4A1_UNSIL_DRAW, "rifle", UseDecrement() ? 1 : 0 );
}

void CM4A1::SecondaryAttack( void )
{
	if ( !( m_iWeaponState & WPNSTATE_M4A1_SILENCED ) )
	{
		m_iWeaponState |= WPNSTATE_M4A1_SILENCED;
		SendWeaponAnim( M4A1_ATTACH_SILENCER, UseDecrement() ? 1 : 0 );
		strcpy( m_pPlayer->m_szAnimExtention, "rifle" );
	}
	else
	{
		m_iWeaponState &= ~WPNSTATE_M4A1_SILENCED;
		SendWeaponAnim( M4A1_DETACH_SILENCER, UseDecrement() ? 1 : 0 );
		strcpy( m_pPlayer->m_szAnimExtention, "rifle" );
	}

	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 2.0;
	m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 2.0;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 2.0;
}

void CM4A1::PrimaryAttack( void )
{
	if ( !( m_iWeaponState & WPNSTATE_M4A1_SILENCED ) )
	{
		if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
			M4A1Fire( 0.035 + 0.4 * m_flAccuracy, 0.0875, FALSE );
		else if ( m_pPlayer->pev->velocity.Length2D() > 140 )
			M4A1Fire( 0.035 + 0.07 * m_flAccuracy, 0.0875, FALSE );
		else
			M4A1Fire( 0.02 * m_flAccuracy, 0.0875, FALSE );
	}
	else
	{
		if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
			M4A1Fire( 0.035 + 0.4 * m_flAccuracy, 0.0875, FALSE );
		else if ( m_pPlayer->pev->velocity.Length2D() > 140 )
			M4A1Fire( 0.035 + 0.07 * m_flAccuracy, 0.0875, FALSE );
		else
			M4A1Fire( 0.025 * m_flAccuracy, 0.0875, FALSE );
	}
}

void CM4A1::M4A1Fire( float flSpread, float flCycleTime, BOOL fUseAutoAim )
{
	m_bDelayFire = true;
	m_iShotsFired++;
	m_flAccuracy = ( m_iShotsFired * m_iShotsFired * m_iShotsFired / 220 ) + 0.3;
	if ( m_flAccuracy > 1 )
		m_flAccuracy = 1;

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
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );

	if ( m_iWeaponState & WPNSTATE_M4A1_SILENCED )
	{
		m_pPlayer->m_iWeaponVolume = NORMAL_GUN_VOLUME;
		m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;
	}
	else
	{
		m_pPlayer->m_iWeaponVolume = 800;
		m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;
	}

	Vector vecAiming = m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecDir;

	if ( !( m_iWeaponState & WPNSTATE_M4A1_SILENCED ) )
	{
		vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 8192.0, 2, BULLET_PLAYER_556MM, 32, 0.97, m_pPlayer->pev, false, m_pPlayer->random_seed );
		m_pPlayer->pev->effects |= EF_MUZZLEFLASH;
	}
	else
		vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 8192.0, 2, BULLET_PLAYER_556MM, 30, 0.95, m_pPlayer->pev, false, m_pPlayer->random_seed );

	m_pPlayer->ammo_556nato--;

	int flag = 0;
	PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireM4A1, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		vecDir.x, vecDir.y, (int)( m_pPlayer->pev->punchangle.x * 100 ), (int)( m_pPlayer->pev->punchangle.y * 100 ), ( m_iWeaponState & WPNSTATE_M4A1_SILENCED ) != 0, FALSE );

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flCycleTime;

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.5;

	if ( m_pPlayer->pev->velocity.Length2D() > 0 )
		KickBack( 1.0, 0.45, 0.28, 0.045, 3.75, 3.0, 7 );
	else if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		KickBack( 1.2, 0.5, 0.23, 0.15, 5.5, 3.5, 6 );
	else if ( m_pPlayer->pev->flags & FL_DUCKING )
		KickBack( 0.6, 0.3, 0.2, 0.0125, 3.25, 2.0, 7 );
	else
		KickBack( 0.65, 0.35, 0.25, 0.015, 3.5, 2.25, 7 );
}

void CM4A1::Reload( void )
{
	if ( m_pPlayer->ammo_556nato <= 0 )
		return;

	int iResult;
	if ( !( m_iWeaponState & WPNSTATE_M4A1_SILENCED ) )
		iResult = DefaultReload( 30, M4A1_UNSIL_RELOAD, 3.05 );
	else
		iResult = DefaultReload( 30, M4A1_RELOAD, 3.05 );

	if ( iResult )
	{
		m_pPlayer->SetAnimation( PLAYER_RELOAD );
		m_flAccuracy = 0.2;
		m_iShotsFired = 0;
		m_bDelayFire = false;
	}
}

void CM4A1::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 20.0;
	if ( !( m_iWeaponState & WPNSTATE_M4A1_SILENCED ) )
		SendWeaponAnim( M4A1_UNSIL_IDLE, UseDecrement() ? 1 : 0 );
	else
		SendWeaponAnim( M4A1_IDLE, UseDecrement() ? 1 : 0 );
}

float CM4A1::GetMaxSpeed( void )
{
	return 207;
}
