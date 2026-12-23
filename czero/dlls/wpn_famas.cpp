#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum famas_e
{
	FAMAS_IDLE1 = 0,
	FAMAS_RELOAD = 1,
	FAMAS_DRAW = 2,
	FAMAS_SHOOT1 = 3,
	FAMAS_SHOOT2 = 4,
	FAMAS_SHOOT3 = 5,
};

LINK_ENTITY_TO_CLASS( weapon_famas, CFamas );

#ifndef CLIENT_DLL
TYPEDESCRIPTION CFamas::m_SaveData[] =
{
	DEFINE_FIELD( CFamas, iShellOn, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CFamas, CBasePlayerWeapon )
#endif

void CFamas::Spawn( void )
{
	pev->classname = MAKE_STRING( "weapon_famas" );
	Precache();
	m_iId = WEAPON_FAMAS;
	SET_MODEL( ENT( pev ), "models/w_famas.mdl" );
	m_iDefaultAmmo = 25;
	m_bIsAccessory = FALSE;

	FallInit();
}

void CFamas::Precache( void )
{
	PRECACHE_MODEL( "models/v_famas_r.mdl" );
	PRECACHE_MODEL( "models/w_famas.mdl" );
	PRECACHE_SOUND( "weapons/famas-1.wav" );
	PRECACHE_SOUND( "weapons/famas-2.wav" );
	PRECACHE_SOUND( "weapons/famas_clipout.wav" );
	PRECACHE_SOUND( "weapons/famas_clipin.wav" );
	PRECACHE_SOUND( "weapons/famas_boltpull.wav" );
	PRECACHE_SOUND( "weapons/famas_boltslap.wav" );
	PRECACHE_SOUND( "weapons/famas_forearm.wav" );
	PRECACHE_SOUND( "weapons/famas-burst.wav" );
	m_iShell = PRECACHE_MODEL( "models/rshell.mdl" );
	m_usFireFamas = PRECACHE_EVENT( 1, "events/famas.sc" );
}

int CFamas::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "556Nato";
	p->iMaxAmmo1 = 75;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 25;
	p->iSlot = 0;
	p->iPosition = 18;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_FAMAS;
	p->iWeight = 75;
	p->bIsAccessory = FALSE;

	return 1;
}

BOOL CFamas::Deploy( void )
{
	m_iShotsFired = 0;
	iShellOn = 1;
	m_flAccuracy = 0.2;

	return DefaultDeploy( "models/v_famas_r.mdl", NULL, FAMAS_DRAW, "carbine", UseDecrement() ? 1 : 0 );
}

void CFamas::SecondaryAttack( void )
{
	if ( !( m_iWeaponState & WPNSTATE_FAMAS_BURST_MODE ) )
	{
		ClientPrint( m_pPlayer->pev, HUD_PRINTCENTER, "#Switch_To_BurstFire" );
		m_iWeaponState |= WPNSTATE_FAMAS_BURST_MODE;
	}
	else
	{
		ClientPrint( m_pPlayer->pev, HUD_PRINTCENTER, "#Switch_To_FullAuto" );
		m_iWeaponState &= ~WPNSTATE_FAMAS_BURST_MODE;
	}

	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.3;
}

void CFamas::PrimaryAttack( void )
{
	if ( m_pPlayer->pev->waterlevel == 3 )
	{
		PlayEmptySound();
		m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.15;
		return;
	}

	bool bFireBurst = ( m_iWeaponState & WPNSTATE_FAMAS_BURST_MODE ) != 0;

	if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		FamasFire( 0.035 + 0.3 * m_flAccuracy, 0.0825, FALSE, bFireBurst );
	else if ( m_pPlayer->pev->velocity.Length2D() > 140 )
		FamasFire( 0.035 + 0.07 * m_flAccuracy, 0.0825, FALSE, bFireBurst );
	else
		FamasFire( 0.025 * m_flAccuracy, 0.0825, FALSE, bFireBurst );
}

void CFamas::FamasFire( float flSpread, float flCycleTime, BOOL fUseAutoAim, BOOL bFireBurst )
{
	if ( bFireBurst )
	{
		m_iFamasShotsFired = 0;
		flCycleTime = 0.55;
	}
	else
		flSpread += 0.01;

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

	if ( !bFireBurst )
		vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 8192.0, 2, BULLET_PLAYER_556MM, 30, 0.96, m_pPlayer->pev, false, m_pPlayer->random_seed );
	else
		vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 8192.0, 2, BULLET_PLAYER_556MM, 34, 0.96, m_pPlayer->pev, false, m_pPlayer->random_seed );

	int flag = 0;
	PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireFamas, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		vecDir.x, vecDir.y, (int)( m_pPlayer->pev->punchangle.x * 10000000 ), (int)( m_pPlayer->pev->punchangle.y * 10000000 ), FALSE, FALSE );

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flCycleTime;

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.1;

	if ( m_pPlayer->pev->velocity.Length2D() > 0 )
		KickBack( 1.0, 0.45, 0.275, 0.05, 4.0, 2.5, 7 );
	else if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		KickBack( 1.25, 0.45, 0.22, 0.18, 5.5, 4.0, 5 );
	else if ( m_pPlayer->pev->flags & FL_DUCKING )
		KickBack( 0.575, 0.325, 0.2, 0.011, 3.25, 2.0, 8 );
	else
		KickBack( 0.625, 0.375, 0.25, 0.0125, 3.5, 2.25, 8 );

	if ( bFireBurst == TRUE )
	{
		m_flFamasShoot = gpGlobals->time + 0.05;
		m_iFamasShotsFired++;
		m_fBurstSpread = flSpread;
	}
}

void CFamas::Reload( void )
{
	if ( m_pPlayer->ammo_556nato <= 0 )
		return;

	int iResult;

	iResult = DefaultReload( 25, FAMAS_RELOAD, 3.3 );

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

void CFamas::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 20.0;
	SendWeaponAnim( FAMAS_IDLE1, UseDecrement() ? 1 : 0 );
}
