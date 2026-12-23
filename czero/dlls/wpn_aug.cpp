#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum aug_e
{
	AUG_IDLE1 = 0,
	AUG_RELOAD = 1,
	AUG_DRAW = 2,
	AUG_SHOOT1 = 3,
	AUG_SHOOT2 = 4,
	AUG_SHOOT3 = 5,
};

LINK_ENTITY_TO_CLASS( weapon_aug, CAUG );

#ifndef CLIENT_DLL
TYPEDESCRIPTION CAUG::m_SaveData[] =
{
	DEFINE_FIELD( CAUG, iShellOn, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CAUG, CBasePlayerWeapon )
#endif

void CAUG::Spawn( void )
{
	pev->classname = MAKE_STRING( "weapon_aug" );
	Precache();
	m_iId = WEAPON_AUG;
	SET_MODEL( ENT( pev ), "models/w_aug.mdl" );
	m_iDefaultAmmo = 30;
	m_iShotsFired = 0;
	m_flAccuracy = 0.2;
	m_bIsAccessory = FALSE;

	FallInit();
}

void CAUG::Precache( void )
{
	PRECACHE_MODEL( "models/v_aug.mdl" );
	PRECACHE_MODEL( "models/w_aug.mdl" );
	PRECACHE_SOUND( "weapons/aug-1.wav" );
	PRECACHE_SOUND( "weapons/aug_clipout.wav" );
	PRECACHE_SOUND( "weapons/aug_clipin.wav" );
	PRECACHE_SOUND( "weapons/aug_boltpull.wav" );
	PRECACHE_SOUND( "weapons/aug_boltslap.wav" );
	PRECACHE_SOUND( "weapons/aug_forearm.wav" );
	m_iShell = PRECACHE_MODEL( "models/rshell.mdl" );
	m_usFireAug = PRECACHE_EVENT( 1, "events/aug.sc" );
}

int CAUG::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "556Nato";
	p->iMaxAmmo1 = 90;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 30;
	p->iSlot = 0;
	p->iPosition = 14;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_AUG;
	p->iWeight = 25;
	p->bIsAccessory = FALSE;

	return 1;
}

BOOL CAUG::Deploy( void )
{
	m_iShotsFired = 0;
	iShellOn = 1;
	m_flAccuracy = 0.2;

	return DefaultDeploy( "models/v_aug.mdl", NULL, AUG_DRAW, "carbine", UseDecrement() ? 1 : 0 );
}

void CAUG::SecondaryAttack( void )
{
	if ( m_pPlayer->m_iFOV == 90 )
	{
		m_pPlayer->m_iFOV = 55;
		m_pPlayer->pev->fov = 55;
	}
	// Both remaining paths reset the view. Scout also inlines this code in Reload.
	else if ( m_pPlayer->m_iFOV != 55 )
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

void CAUG::PrimaryAttack( void )
{
	if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		AUGFire( 0.035 + 0.4 * m_flAccuracy, 0.0825, FALSE );
	else if ( m_pPlayer->pev->velocity.Length2D() > 140 )
		AUGFire( 0.035 + 0.07 * m_flAccuracy, 0.0825, FALSE );
	else if ( m_pPlayer->m_iFOV == 90 )
		AUGFire( 0.02 * m_flAccuracy, 0.0825, FALSE );
	else
		AUGFire( 0.02 * m_flAccuracy, 0.135, FALSE );
}

void CAUG::AUGFire( float flSpread, float flCycleTime, BOOL fUseAutoAim )
{
	m_bDelayFire = true;
	m_iShotsFired++;
	m_flAccuracy = ( m_iShotsFired * m_iShotsFired * m_iShotsFired / 215 ) + 0.3;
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

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );
	Vector vecAiming = m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecDir;

	vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 8192.0, 2, BULLET_PLAYER_556MM, 32, 0.96, m_pPlayer->pev, false, m_pPlayer->random_seed );

	int flag = 0;
	PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireAug, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		vecDir.x, vecDir.y, (int)( m_pPlayer->pev->punchangle.x * 100 ), (int)( m_pPlayer->pev->punchangle.y * 100 ), FALSE, FALSE );

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flCycleTime;

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.9;

	if ( m_pPlayer->pev->velocity.Length2D() > 0 )
		KickBack( 1.0, 0.45, 0.275, 0.05, 4.0, 2.5, 7 );
	else if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		KickBack( 1.25, 0.45, 0.22, 0.18, 5.5, 4.0, 5 );
	else if ( m_pPlayer->pev->flags & FL_DUCKING )
		KickBack( 0.575, 0.325, 0.2, 0.011, 3.25, 2.0, 8 );
	else
		KickBack( 0.625, 0.375, 0.25, 0.0125, 3.5, 2.25, 8 );
}

void CAUG::Reload( void )
{
	if ( m_pPlayer->ammo_556nato <= 0 )
		return;

	int iResult;

	iResult = DefaultReload( 30, AUG_RELOAD, 3.3 );

	if ( iResult )
	{
		m_pPlayer->SetAnimation( PLAYER_RELOAD );
		if ( m_pPlayer->m_iFOV != 90 )
			SecondaryAttack();
		m_flAccuracy = 0.0;
		m_iShotsFired = 0;
		m_bDelayFire = false;
	}
}

void CAUG::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 20.0;
	SendWeaponAnim( AUG_IDLE1, UseDecrement() ? 1 : 0 );
}
