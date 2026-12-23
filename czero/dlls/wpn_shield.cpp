#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum shieldgun_e
{
	SHIELDGUN_IDLE = 0,
	SHIELDGUN_SHOOT1 = 1,
	SHIELDGUN_SHOOT2 = 2,
	SHIELDGUN_SHOOT_EMPTY = 3,
	SHIELDGUN_RELOAD = 4,
	SHIELDGUN_DRAW = 5,
	SHIELDGUN_DRAWN_IDLE = 6,
	SHIELDGUN_UP = 7,
	SHIELDGUN_DOWN = 8,
};

LINK_ENTITY_TO_CLASS( weapon_shieldgun, CShieldGun );

#ifndef CLIENT_DLL
TYPEDESCRIPTION CShieldGun::m_SaveData[] =
{
	DEFINE_FIELD( CShieldGun, m_bShieldDrawn, FIELD_BOOLEAN ),
	DEFINE_FIELD( CShieldGun, m_fMaxSpeed, FIELD_FLOAT ),
};

IMPLEMENT_SAVERESTORE( CShieldGun, CBasePlayerWeapon )
#endif

void CShieldGun::Spawn( void )
{
	pev->classname = MAKE_STRING( "weapon_shieldgun" );
	Precache();
	m_iId = WEAPON_SHIELDGUN;
	SET_MODEL( ENT( pev ), "models/w_shield.mdl" );
	m_iDefaultAmmo = 20;
	m_bShieldDrawn = FALSE;
	m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
	m_fMaxSpeed = 180;
	m_bIsAccessory = FALSE;

	FallInit();
}

void CShieldGun::Precache( void )
{
	PRECACHE_MODEL( "models/v_shield_r.mdl" );
	PRECACHE_MODEL( "models/w_shield.mdl" );
	PRECACHE_SOUND( "weapons/fiveseven-1.wav" );
	PRECACHE_SOUND( "weapons/fiveseven_clipout.wav" );
	PRECACHE_SOUND( "weapons/fiveseven_clipin.wav" );
	PRECACHE_SOUND( "weapons/fiveseven_sliderelease.wav" );
	PRECACHE_SOUND( "weapons/fiveseven_slidepull.wav" );
	m_iShell = PRECACHE_MODEL( "models/pshell.mdl" );
	m_usFireShieldGun = PRECACHE_EVENT( 1, "events/shieldgun.sc" );
}

int CShieldGun::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "57mm";
	p->iMaxAmmo1 = 100;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 20;
	p->iSlot = 0;
	p->iPosition = 20;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_SHIELDGUN;
	p->iWeight = 50;
	p->bIsAccessory = FALSE;

	return 1;
}

BOOL CShieldGun::Deploy( void )
{
	m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
	m_bShieldDrawn = FALSE;
	m_flAccuracy = 0.92;

	return DefaultDeploy( "models/v_shield_r.mdl", NULL, SHIELDGUN_DRAW, "shieldgun", UseDecrement() ? 1 : 0 );
}

void CShieldGun::Holster( int skiplocal )
{
	m_pPlayer->UpdateShieldCrosshair( true );
	m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
}

void CShieldGun::PrimaryAttack( void )
{
	if ( m_pPlayer->pev->waterlevel == 3 )
	{
		PlayEmptySound();
		m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.15;
		return;
	}

	if ( m_pPlayer->pev->velocity.Length2D() > 0 )
		ShieldGunFire( 0.255 * ( 1 - m_flAccuracy ), 0.2, FALSE );
	else if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		ShieldGunFire( 0.35 * ( 1 - m_flAccuracy ), 0.2, FALSE );
	else if ( m_pPlayer->pev->flags & FL_DUCKING )
		ShieldGunFire( 0.075 * ( 1 - m_flAccuracy ), 0.2, FALSE );
	else
		ShieldGunFire( 0.15 * ( 1 - m_flAccuracy ), 0.2, FALSE );
}

void CShieldGun::SecondaryAttack( void )
{
	if ( !( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) && !m_bShieldDrawn )
	{
		m_iWeaponState |= WPNSTATE_SHIELD_DRAWN;
		SendWeaponAnim( SHIELDGUN_UP, UseDecrement() ? 1 : 0 );
		strcpy( m_pPlayer->m_szAnimExtention, "shield" );
		m_bShieldDrawn = TRUE;
		m_fMaxSpeed = 150;
		m_pPlayer->m_bShieldDrawn = TRUE;
	}
	else if ( ( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) && m_bShieldDrawn )
	{
		m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
		SendWeaponAnim( SHIELDGUN_DOWN, UseDecrement() ? 1 : 0 );
		strcpy( m_pPlayer->m_szAnimExtention, "shieldgun" );
		m_bShieldDrawn = FALSE;
		m_fMaxSpeed = 180;
		m_pPlayer->m_bShieldDrawn = FALSE;
	}
	else
		return;

	m_pPlayer->UpdateShieldCrosshair( !m_bShieldDrawn );
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.4;
	m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.4;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.6;
}

void CShieldGun::ShieldGunFire( float flSpread, float flCycleTime, BOOL fUseSemi )
{
	if ( ( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) && m_bShieldDrawn )
		return;

	flCycleTime -= 0.05;
	if ( ++m_iShotsFired > 1 )
		return;

	if ( !m_flLastFire )
		m_flLastFire = gpGlobals->time;
	else
	{
		m_flAccuracy -= ( 0.275 - ( gpGlobals->time - m_flLastFire ) ) * 0.25;

		if ( m_flAccuracy > 0.92 )
			m_flAccuracy = 0.92;
		else if ( m_flAccuracy < 0.725 )
			m_flAccuracy = 0.725;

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

	if ( ( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) && m_bShieldDrawn )
		strcpy( m_pPlayer->m_szAnimExtention, "shield" );
	else
		strcpy( m_pPlayer->m_szAnimExtention, "shieldgun" );

	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );

	m_pPlayer->m_iWeaponVolume = QUIET_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = DIM_GUN_FLASH;

	Vector vecAiming = m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecDir;
	vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 4096.0, 1, BULLET_PLAYER_57MM, 25, 0.885, m_pPlayer->pev, false, m_pPlayer->random_seed );

	int flag = 0;
	PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireShieldGun, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		vecDir.x, vecDir.y, (int)( m_pPlayer->pev->punchangle.x * 10000000 ), (int)( m_pPlayer->pev->punchangle.y * 10000000 ), m_iClip == 0, FALSE );

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flCycleTime;

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 2.0;
	m_pPlayer->pev->punchangle.x -= 2;

	if ( ( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) && m_bShieldDrawn )
		strcpy( m_pPlayer->m_szAnimExtention, "shieldgun" );
}

void CShieldGun::Reload( void )
{
	if ( ( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) && m_bShieldDrawn )
		return;

	if ( m_pPlayer->ammo_57mm <= 0 )
		return;

	if ( DefaultReload( 20, SHIELDGUN_RELOAD, 2.7 ) )
	{
		m_pPlayer->SetAnimation( PLAYER_RELOAD );
		m_flAccuracy = 0.92;
	}
}

void CShieldGun::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 20;
	if ( m_iWeaponState & WPNSTATE_SHIELD_DRAWN )
		SendWeaponAnim( SHIELDGUN_DRAWN_IDLE, UseDecrement() ? 1 : 0 );
}
