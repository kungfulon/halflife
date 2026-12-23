#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum fiveseven_e
{
	FIVESEVEN_IDLE = 0,
	FIVESEVEN_SHOOT1 = 1,
	FIVESEVEN_SHOOT2 = 2,
	FIVESEVEN_SHOOT_EMPTY = 3,
	FIVESEVEN_RELOAD = 4,
	FIVESEVEN_DRAW = 5,
};

LINK_ENTITY_TO_CLASS( weapon_fiveseven, CFiveSeven );

void CFiveSeven::Spawn( void )
{
	pev->classname = MAKE_STRING( "weapon_fiveseven" );
	Precache();
	m_iId = WEAPON_FIVESEVEN;
	SET_MODEL( ENT( pev ), "models/w_fiveseven.mdl" );
	m_iDefaultAmmo = 20;
	m_flAccuracy = 0.92;
	m_bIsAccessory = FALSE;

	FallInit();
}

void CFiveSeven::Precache( void )
{
	PRECACHE_MODEL( "models/v_fiveseven.mdl" );
	PRECACHE_MODEL( "models/w_fiveseven.mdl" );
	PRECACHE_MODEL( "models/p_fiveseven.mdl" );
	PRECACHE_SOUND( "weapons/fiveseven-1.wav" );
	PRECACHE_SOUND( "weapons/fiveseven_clipout.wav" );
	PRECACHE_SOUND( "weapons/fiveseven_clipin.wav" );
	PRECACHE_SOUND( "weapons/fiveseven_sliderelease.wav" );
	PRECACHE_SOUND( "weapons/fiveseven_slidepull.wav" );
	m_iShell = PRECACHE_MODEL( "models/pshell.mdl" );
	m_usFireFiveSeven = PRECACHE_EVENT( 1, "events/fiveseven.sc" );
}

int CFiveSeven::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "57mm";
	p->iMaxAmmo1 = 100;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 20;
	p->iSlot = 1;
	p->iPosition = 6;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_FIVESEVEN;
	p->iWeight = 5;
	p->bIsAccessory = FALSE;

	return 1;
}

BOOL CFiveSeven::Deploy( void )
{
	m_flAccuracy = 0.92;

	return DefaultDeploy( "models/v_fiveseven.mdl", NULL, FIVESEVEN_DRAW, "onehanded", UseDecrement() ? 1 : 0 );
}

void CFiveSeven::PrimaryAttack( void )
{
	if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		FiveSevenFire( 1.5 * ( 1 - m_flAccuracy ), 0.2, FALSE );
	else if ( m_pPlayer->pev->velocity.Length2D() > 0 )
		FiveSevenFire( 0.255 * ( 1 - m_flAccuracy ), 0.2, FALSE );
	else if ( m_pPlayer->pev->flags & FL_DUCKING )
		FiveSevenFire( 0.075 * ( 1 - m_flAccuracy ), 0.2, FALSE );
	else
		FiveSevenFire( 0.15 * ( 1 - m_flAccuracy ), 0.2, FALSE );
}

void CFiveSeven::FiveSevenFire( float flSpread, float flCycleTime, BOOL fUseSemi )
{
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

	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );

	m_pPlayer->m_iWeaponVolume = QUIET_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = DIM_GUN_FLASH;

	Vector vecAiming = m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecDir;
	vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 4096.0, 1, BULLET_PLAYER_57MM, 20, 0.885, m_pPlayer->pev, false, m_pPlayer->random_seed );

	int flag = 0;
	PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireFiveSeven, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		vecDir.x, vecDir.y, (int)( m_pPlayer->pev->punchangle.x * 100 ), (int)( m_pPlayer->pev->punchangle.y * 100 ), m_iClip == 0, FALSE );

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flCycleTime;

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 2.0;
	m_pPlayer->pev->punchangle.x -= 2;

}

void CFiveSeven::Reload( void )
{
	if ( m_pPlayer->ammo_57mm <= 0 )
		return;

	if ( DefaultReload( 20, FIVESEVEN_RELOAD, 2.7 ) )
	{
		m_pPlayer->SetAnimation( PLAYER_RELOAD );
		m_flAccuracy = 0.92;
	}
}

void CFiveSeven::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	if ( !m_iClip )
		return;

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 3.0625;
	SendWeaponAnim( FIVESEVEN_IDLE, UseDecrement() ? 1 : 0 );
}
