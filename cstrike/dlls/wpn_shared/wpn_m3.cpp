#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"
#ifndef CLIENT_DLL
#include "bot.h"
#endif

enum m3_e
{
	M3_IDLE = 0,
	M3_FIRE1 = 1,
	M3_FIRE2 = 2,
	M3_RELOAD = 3,
	M3_PUMP = 4,
	M3_START_RELOAD = 5,
	M3_DRAW = 6,
	M3_HOLSTER = 7,
};

LINK_ENTITY_TO_CLASS( weapon_m3, CM3 );

void CM3::Spawn( void )
{
	Precache();
	m_iId = WEAPON_M3;
	SET_MODEL( ENT( pev ), "models/w_m3.mdl" );
	m_iDefaultAmmo = 8;

	FallInit();
}

void CM3::Precache( void )
{
	PRECACHE_MODEL( "models/v_m3.mdl" );
	PRECACHE_MODEL( "models/w_m3.mdl" );
	m_iShellId = m_iShell = PRECACHE_MODEL( "models/shotgunshell.mdl" );
	PRECACHE_SOUND( "weapons/m3-1.wav" );
	PRECACHE_SOUND( "weapons/m3_insertshell.wav" );
	PRECACHE_SOUND( "weapons/m3_pump.wav" );
	PRECACHE_SOUND( "weapons/reload1.wav" );
	PRECACHE_SOUND( "weapons/reload3.wav" );
	m_usFireM3 = PRECACHE_EVENT( 1, "events/m3.sc" );
}

int CM3::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "buckshot";
	p->iMaxAmmo1 = 32;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 8;
	p->iSlot = 0;
	p->iPosition = 5;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_M3;
	p->iWeight = 20;

	return 1;
}

BOOL CM3::Deploy( void )
{
	return DefaultDeploy( "models/v_m3.mdl", "models/p_m3.mdl", M3_DRAW, "shotgun", UseDecrement() ? 1 : 0 );
}

void CM3::PrimaryAttack( void )
{
	if ( m_pPlayer->pev->waterlevel == 3 )
	{
		PlayEmptySound();
		m_flNextPrimaryAttack = GetNextAttackDelay( 0.15 );
		return;
	}

	if ( m_iClip <= 0 )
	{
		if ( !m_fInSpecialReload )
		{
			PlayEmptySound();
#ifndef CLIENT_DLL
			if ( TheBots )
				TheBots->OnEvent( EVENT_WEAPON_FIRED_ON_EMPTY, m_pPlayer );
#endif
		}
		Reload();
		return;
	}

	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;

	m_iClip--;
	m_pPlayer->pev->effects |= EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );

	Vector vecAiming = gpGlobals->v_forward;
	Vector vecSrc = m_pPlayer->GetGunPosition();
	m_pPlayer->FireBullets( 9, vecSrc, vecAiming, Vector( 0.0675, 0.0675, 0 ), 3000, BULLET_PLAYER_BUCKSHOT, 0, 0, NULL );

	int flag = FEV_NOTHOST;
	PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireM3, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		0.0, 0.0, 0, 0, FALSE, FALSE );

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	if ( m_iClip )
		m_flPumpTime = UTIL_WeaponTimeBase() + 0.5;

	m_flNextPrimaryAttack = GetNextAttackDelay( 0.875 );
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.875;

	if ( m_iClip )
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 2.5;
	else
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.875;

	m_fInSpecialReload = 0;

	m_pPlayer->pev->punchangle.x -= !( m_pPlayer->pev->flags & FL_ONGROUND ) ?
		UTIL_SharedRandomLong( m_pPlayer->random_seed + 1, 8, 11 ) :
		UTIL_SharedRandomLong( m_pPlayer->random_seed + 1, 4, 6 );
	m_pPlayer->m_flEjectBrass = gpGlobals->time + 0.45;
}

void CM3::Reload( void )
{
	if ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 || m_iClip == 8 )
		return;

	if ( m_flNextPrimaryAttack > UTIL_WeaponTimeBase() )
		return;

	ResetEmptySound();

	if ( m_fInSpecialReload == 0 )
	{
		m_pPlayer->SetAnimation( PLAYER_RELOAD );
		m_fInSpecialReload = 1;
		SendWeaponAnim( M3_START_RELOAD, UseDecrement() ? 1 : 0 );
		m_flNextPrimaryAttack = GetNextAttackDelay( 0.55 );
		m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.55;
		m_flNextReload = UTIL_WeaponTimeBase() + 0.55;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.55;
		return;
	}
	else if ( m_fInSpecialReload == 1 )
	{
		if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
			return;

		m_fInSpecialReload = 2;

		SendWeaponAnim( M3_RELOAD, UseDecrement() ? 1 : 0 );
		m_flNextReload = UTIL_WeaponTimeBase() + 0.45;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.45;
	}
	else
	{
		if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
			return;

		m_fInSpecialReload = 1;
		m_iClip++;
		m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType]--;
		m_pPlayer->ammo_buckshot--;
	}
}

void CM3::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_5DEGREES );

	if ( m_flPumpTime )
	{
		if ( m_flPumpTime < UTIL_WeaponTimeBase() )
			m_flPumpTime = 0;
	}

	if ( m_flTimeWeaponIdle < UTIL_WeaponTimeBase() )
	{
		if ( m_iClip == 0 && m_fInSpecialReload == 0 && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
			Reload();
		else if ( m_fInSpecialReload != 0 )
		{
			if ( m_iClip != 8 && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
				Reload();
			else
			{
				SendWeaponAnim( M3_PUMP, UseDecrement() ? 1 : 0 );
				m_fInSpecialReload = 0;
				m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.5;
			}
		}
		else
		{
			SendWeaponAnim( M3_IDLE, UseDecrement() ? 1 : 0 );
			m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 20;
		}
	}
}

BOOL CM3::PlayEmptySound( void )
{
	BOOL result = CBasePlayerWeapon::PlayEmptySound();
	m_iPlayEmptySound = 0;
	return result;
}
