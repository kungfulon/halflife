#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum sg552_e
{
	SG552_IDLE1 = 0,
	SG552_RELOAD = 1,
	SG552_DRAW = 2,
	SG552_SHOOT1 = 3,
	SG552_SHOOT2 = 4,
	SG552_SHOOT3 = 5,
};

LINK_ENTITY_TO_CLASS( weapon_sg552, CSG552 );

#ifndef CLIENT_DLL
TYPEDESCRIPTION CSG552::m_SaveData[] =
{
	DEFINE_FIELD( CSG552, iShellOn, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CSG552, CBasePlayerWeapon )
#endif

void CSG552::Spawn( void )
{
	pev->classname = MAKE_STRING( "weapon_sg552" );
	Precache();
	m_iId = WEAPON_SG552;
	SET_MODEL( ENT( pev ), "models/w_sg552.mdl" );
	m_iDefaultAmmo = 30;
	m_iShotsFired = 0;
	m_flAccuracy = 0.2;
	m_bIsAccessory = FALSE;

	FallInit();
}

void CSG552::Precache( void )
{
	PRECACHE_MODEL( "models/v_sg552.mdl" );
	PRECACHE_MODEL( "models/w_sg552.mdl" );
	PRECACHE_SOUND( "weapons/sg552-1.wav" );
	PRECACHE_SOUND( "weapons/sg552-2.wav" );
	PRECACHE_SOUND( "weapons/sg552_clipout.wav" );
	PRECACHE_SOUND( "weapons/sg552_clipin.wav" );
	PRECACHE_SOUND( "weapons/sg552_boltpull.wav" );
	m_iShell = PRECACHE_MODEL( "models/rshell.mdl" );
	m_usFireSG552 = PRECACHE_EVENT( 1, "events/sg552.sc" );
}

int CSG552::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "556Nato";
	p->iMaxAmmo1 = 90;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 30;
	p->iSlot = 0;
	p->iPosition = 10;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_SG552;
	p->iWeight = 25;
	p->bIsAccessory = FALSE;

	return 1;
}

BOOL CSG552::Deploy( void )
{
	m_iShotsFired = 0;
	iShellOn = 1;
	m_flAccuracy = 0.2;

	return DefaultDeploy( "models/v_sg552.mdl", NULL, SG552_DRAW, "mp5", UseDecrement() ? 1 : 0 );
}

void CSG552::SecondaryAttack( void )
{
	if ( m_pPlayer->m_iFOV == 90 )
	{
		m_pPlayer->m_iFOV = 55;
		m_pPlayer->pev->fov = 55;
	}
	else if ( m_pPlayer->m_iFOV == 55 )
	{
		m_pPlayer->m_iFOV = 90;
		m_pPlayer->pev->fov = 90;
	}
	else
	{
		m_pPlayer->m_iFOV = 90;
		m_pPlayer->pev->fov = 90;
	}
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.3;
}

void CSG552::PrimaryAttack( void )
{
	if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		SG552Fire( 0.035 + 0.45 * m_flAccuracy, 0.0825, FALSE );
	else if ( m_pPlayer->pev->velocity.Length2D() > 140 )
		SG552Fire( 0.035 + 0.075 * m_flAccuracy, 0.0825, FALSE );
	else if ( m_pPlayer->m_iFOV == 90 )
		SG552Fire( 0.02 * m_flAccuracy, 0.0825, FALSE );
	else
		SG552Fire( 0.02 * m_flAccuracy, 0.135, FALSE );
}

void CSG552::SG552Fire( float flSpread, float flCycleTime, BOOL fUseAutoAim )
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
	m_pPlayer->pev->effects |= EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

	m_pPlayer->m_iWeaponVolume = NORMAL_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;

	int flag = 0;

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );
	Vector vecAiming = m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecDir;

	vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 8192.0, 2, BULLET_PLAYER_556MM, 33, 0.955, m_pPlayer->pev, false, m_pPlayer->random_seed );
	PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireSG552, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		vecDir.x, vecDir.y, (int)( m_pPlayer->pev->punchangle.x * 100 ), (int)( m_pPlayer->pev->punchangle.y * 100 ), 5, FALSE );

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flCycleTime;

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 2.0;

	if ( m_pPlayer->pev->velocity.Length2D() > 0 )
		KickBack( 1.0, 0.45, 0.28, 0.04, 4.25, 2.5, 7 );
	else if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		KickBack( 1.25, 0.45, 0.22, 0.18, 6.0, 4.0, 5 );
	else if ( m_pPlayer->pev->flags & FL_DUCKING )
		KickBack( 0.6, 0.35, 0.2, 0.0125, 3.7, 2.0, 10 );
	else
		KickBack( 0.625, 0.375, 0.25, 0.0125, 4.0, 2.25, 9 );
}

void CSG552::Reload( void )
{
	if ( m_pPlayer->ammo_556nato <= 0 )
		return;

	int iResult;

	iResult = DefaultReload( 30, SG552_RELOAD, 3.0 );

	if ( iResult )
	{
		if ( m_pPlayer->m_iFOV != 90 )
			SecondaryAttack();
		m_pPlayer->SetAnimation( PLAYER_RELOAD );
		m_flAccuracy = 0.2;
		m_iShotsFired = 0;
		m_bDelayFire = false;
	}
}

void CSG552::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 20.0;
	SendWeaponAnim( SG552_IDLE1, UseDecrement() ? 1 : 0 );
}

float CSG552::GetMaxSpeed( void )
{
	if ( m_pPlayer->m_iFOV == 90 )
		return 212.0;
	return 180.0;
}
