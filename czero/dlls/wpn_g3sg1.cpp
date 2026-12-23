#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum g3sg1_e
{
	G3SG1_IDLE = 0,
	G3SG1_SHOOT = 1,
	G3SG1_SHOOT2 = 2,
	G3SG1_RELOAD = 3,
	G3SG1_DRAW = 4,
};

LINK_ENTITY_TO_CLASS( weapon_g3sg1, CG3SG1 );

void CG3SG1::Spawn( void )
{
	pev->classname = MAKE_STRING( "weapon_g3sg1" );
	Precache();
	m_iId = WEAPON_G3SG1;
	SET_MODEL( ENT( pev ), "models/w_g3sg1.mdl" );
	m_iDefaultAmmo = 20;
	m_bIsAccessory = FALSE;

	FallInit();
}

void CG3SG1::Precache( void )
{
	PRECACHE_MODEL( "models/v_g3sg1.mdl" );
	PRECACHE_MODEL( "models/w_g3sg1.mdl" );
	PRECACHE_SOUND( "weapons/g3sg1-1.wav" );
	PRECACHE_SOUND( "weapons/g3sg1_slide.wav" );
	PRECACHE_SOUND( "weapons/g3sg1_clipin.wav" );
	PRECACHE_SOUND( "weapons/g3sg1_clipout.wav" );
	PRECACHE_SOUND( "weapons/zoom.wav" );
	m_iShellId = m_iShell = PRECACHE_MODEL( "models/rshell.mdl" );
	m_usFireG3SG1 = PRECACHE_EVENT( 1, "events/g3sg1.sc" );
}

int CG3SG1::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "762Nato";
	p->iMaxAmmo1 = 90;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 20;
	p->iSlot = 0;
	p->iPosition = 3;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_G3SG1;
	p->iWeight = 20;
	p->bIsAccessory = FALSE;

	return 1;
}

BOOL CG3SG1::Deploy( void )
{
	m_flAccuracy = 0.2;

	return DefaultDeploy( "models/v_g3sg1.mdl", NULL, G3SG1_DRAW, "mp5", UseDecrement() ? 1 : 0 );
}

void CG3SG1::SecondaryAttack( void )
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

void CG3SG1::PrimaryAttack( void )
{
	if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		G3SG1Fire( 0.45 * ( 1 - m_flAccuracy ), 0.25, FALSE );
	else if ( m_pPlayer->pev->velocity.Length2D() > 0 )
		G3SG1Fire( 0.15, 0.25, FALSE );
	else if ( m_pPlayer->pev->flags & FL_DUCKING )
		G3SG1Fire( 0.035 * ( 1 - m_flAccuracy ), 0.25, FALSE );
	else
		G3SG1Fire( 0.055 * ( 1 - m_flAccuracy ), 0.25, FALSE );
}

void CG3SG1::G3SG1Fire( float flSpread, float flCycleTime, BOOL fUseAutoAim )
{
	if ( m_pPlayer->m_iFOV == 90 )
		flSpread += 0.025;

	if ( !m_flLastFire )
	{
		m_flLastFire = gpGlobals->time;
	}
	else
	{
		m_flAccuracy = ( gpGlobals->time - m_flLastFire ) * 0.3 + 0.55;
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
	vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 8192.0, 3, BULLET_PLAYER_762MM, 60, 0.98, m_pPlayer->pev, true, m_pPlayer->random_seed );

	int flag = 0;
	PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireG3SG1, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		vecDir.x, vecDir.y, (int)( m_pPlayer->pev->punchangle.x * 100 ), (int)( m_pPlayer->pev->punchangle.y * 100 ), FALSE, FALSE );

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flCycleTime;

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.8;

	m_pPlayer->pev->punchangle.x -= UTIL_SharedRandomFloat( m_pPlayer->random_seed + 4, 2.75, 3.25 ) + m_pPlayer->pev->punchangle.x * 0.25f;
	m_pPlayer->pev->punchangle.y += UTIL_SharedRandomFloat( m_pPlayer->random_seed + 5, -1.25, 1.5 );
}

void CG3SG1::Reload( void )
{
	if ( m_pPlayer->ammo_762nato <= 0 )
		return;

	int iResult;

	iResult = DefaultReload( 20, G3SG1_RELOAD, 3.5 );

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

void CG3SG1::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	if ( !m_iClip )
		return;

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 60.0;
	SendWeaponAnim( G3SG1_IDLE, UseDecrement() ? 1 : 0 );
}

float CG3SG1::GetMaxSpeed( void )
{
	if ( m_pPlayer->m_iFOV == 90 )
		return 189.0;
	return 135.0;
}
