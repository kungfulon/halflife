#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum p228_e
{
	P228_IDLE = 0,
	P228_SHOOT1 = 1,
	P228_SHOOT2 = 2,
	P228_SHOOT3 = 3,
	P228_SHOOT_EMPTY = 4,
	P228_RELOAD = 5,
	P228_DRAW = 6,
};

LINK_ENTITY_TO_CLASS( weapon_p228, CP228 );

void CP228::Spawn( void )
{
	pev->classname = MAKE_STRING( "weapon_p228" );
	Precache();
	m_iId = WEAPON_P228;
	SET_MODEL( ENT( pev ), "models/w_p228.mdl" );
	m_iDefaultAmmo = 13;
	m_flAccuracy = 0.9;
	m_bIsAccessory = FALSE;

	FallInit();
}

void CP228::Precache( void )
{
	PRECACHE_MODEL( "models/v_p228.mdl" );
	PRECACHE_MODEL( "models/w_p228.mdl" );
	PRECACHE_SOUND( "weapons/p228-1.wav" );
	PRECACHE_SOUND( "weapons/p228_clipout.wav" );
	PRECACHE_SOUND( "weapons/p228_clipin.wav" );
	PRECACHE_SOUND( "weapons/p228_sliderelease.wav" );
	PRECACHE_SOUND( "weapons/p228_slidepull.wav" );
	m_iShell = PRECACHE_MODEL( "models/pshell.mdl" );
	m_usFireP228 = PRECACHE_EVENT( 1, "events/p228.sc" );
}

int CP228::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "357SIG";
	p->iMaxAmmo1 = 52;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 13;
	p->iSlot = 1;
	p->iPosition = 3;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_P228;
	p->iWeight = 5;
	p->bIsAccessory = FALSE;

	return 1;
}

BOOL CP228::Deploy( void )
{
	m_flAccuracy = 0.9;

	return DefaultDeploy( "models/v_p228.mdl", NULL, P228_DRAW, "onehanded", UseDecrement() ? 1 : 0 );
}

void CP228::PrimaryAttack( void )
{
	if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		P228Fire( 1.5 * ( 1 - m_flAccuracy ), 0.2, FALSE );
	else if ( m_pPlayer->pev->velocity.Length2D() > 0 )
		P228Fire( 0.255 * ( 1 - m_flAccuracy ), 0.2, FALSE );
	else if ( m_pPlayer->pev->flags & FL_DUCKING )
		P228Fire( 0.075 * ( 1 - m_flAccuracy ), 0.2, FALSE );
	else
		P228Fire( 0.15 * ( 1 - m_flAccuracy ), 0.2, FALSE );
}

void CP228::P228Fire( float flSpread, float flCycleTime, BOOL fUseSemi )
{
	flCycleTime -= 0.05;
	if ( ++m_iShotsFired > 1 )
		return;

	if ( !m_flLastFire )
		m_flLastFire = gpGlobals->time;
	else
	{
		m_flAccuracy -= ( 0.325 - ( gpGlobals->time - m_flLastFire ) ) * 0.3;

		if ( m_flAccuracy > 0.9 )
			m_flAccuracy = 0.9;
		else if ( m_flAccuracy < 0.6 )
			m_flAccuracy = 0.6;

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

	m_pPlayer->m_iWeaponVolume = QUIET_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = DIM_GUN_FLASH;

	Vector vecAiming = m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecDir;
	vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 4096.0, 1, BULLET_PLAYER_357SIG, 32, 0.8, m_pPlayer->pev, true, m_pPlayer->random_seed );

	int flag = 0;
	PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireP228, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		vecDir.x, vecDir.y, (int)( m_pPlayer->pev->punchangle.x * 100 ), (int)( m_pPlayer->pev->punchangle.y * 100 ), m_iClip == 0, FALSE );

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flCycleTime;

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 2.0;

#ifndef CLIENT_DLL
	m_pPlayer->pev->punchangle.x -= 2;
#endif
}

void CP228::Reload( void )
{
	if ( m_pPlayer->ammo_357sig <= 0 )
		return;

	int iResult;
	iResult = DefaultReload( 13, P228_RELOAD, 2.7 );

	if ( iResult )
	{
		m_pPlayer->SetAnimation( PLAYER_RELOAD );
		m_flAccuracy = 0.9;
	}
}

void CP228::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	if ( !m_iClip )
		return;

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 3.0625;
	SendWeaponAnim( P228_IDLE, UseDecrement() ? 1 : 0 );
}
