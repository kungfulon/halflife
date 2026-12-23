#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum deagle_e
{
	DEAGLE_IDLE1 = 0,
	DEAGLE_SHOOT1 = 1,
	DEAGLE_SHOOT2 = 2,
	DEAGLE_SHOOT_EMPTY = 3,
	DEAGLE_RELOAD = 4,
	DEAGLE_DRAW = 5,
};

LINK_ENTITY_TO_CLASS( weapon_deagle, CDEAGLE );

void CDEAGLE::Spawn( void )
{
	pev->classname = MAKE_STRING( "weapon_deagle" );
	Precache();
	m_iId = WEAPON_DEAGLE;
	SET_MODEL( ENT( pev ), "models/w_deagle.mdl" );
	m_iDefaultAmmo = 7;
	m_flAccuracy = 0.9;
	m_bIsAccessory = FALSE;

	FallInit();
}

void CDEAGLE::Precache( void )
{
	PRECACHE_MODEL( "models/v_deagle.mdl" );
	PRECACHE_MODEL( "models/w_deagle.mdl" );
	PRECACHE_SOUND( "weapons/deagle-1.wav" );
	PRECACHE_SOUND( "weapons/deagle-2.wav" );
	PRECACHE_SOUND( "weapons/de_clipout.wav" );
	PRECACHE_SOUND( "weapons/de_clipin.wav" );
	PRECACHE_SOUND( "weapons/de_deploy.wav" );
	m_iShell = PRECACHE_MODEL( "models/pshell.mdl" );
	m_usFireDeagle = PRECACHE_EVENT( 1, "events/deagle.sc" );
}

int CDEAGLE::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "50AE";
	p->iMaxAmmo1 = 35;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 7;
	p->iSlot = 1;
	p->iPosition = 1;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_DEAGLE;
	p->iWeight = 7;
	p->bIsAccessory = FALSE;

	return 1;
}

BOOL CDEAGLE::Deploy( void )
{
	m_flAccuracy = 0.9;

	return DefaultDeploy( "models/v_deagle.mdl", NULL, DEAGLE_DRAW, "onehanded", UseDecrement() ? 1 : 0 );
}

void CDEAGLE::PrimaryAttack( void )
{
	if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		DEAGLEFire( 1.5 * ( 1 - m_flAccuracy ), 0.3, FALSE );
	else if ( m_pPlayer->pev->velocity.Length2D() > 0 )
		DEAGLEFire( 0.25 * ( 1 - m_flAccuracy ), 0.3, FALSE );
	else if ( m_pPlayer->pev->flags & FL_DUCKING )
		DEAGLEFire( 0.115 * ( 1 - m_flAccuracy ), 0.3, FALSE );
	else
		DEAGLEFire( 0.13 * ( 1 - m_flAccuracy ), 0.3, FALSE );
}

void CDEAGLE::DEAGLEFire( float flSpread, float flCycleTime, BOOL fUseSemi )
{
	flCycleTime -= 0.075;
	if ( ++m_iShotsFired > 1 )
		return;

	if ( !m_flLastFire )
		m_flLastFire = gpGlobals->time;
	else
	{
		m_flAccuracy -= ( 0.4 - ( gpGlobals->time - m_flLastFire ) ) * 0.35;

		if ( m_flAccuracy > 0.9 )
			m_flAccuracy = 0.9;
		else if ( m_flAccuracy < 0.55 )
			m_flAccuracy = 0.55;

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
	m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;

	Vector vecAiming = m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecDir;
	vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 8192.0, 2, BULLET_PLAYER_50AE, 54, 0.81, m_pPlayer->pev, true, m_pPlayer->random_seed );

	int flag = 0;
	PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireDeagle, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		vecDir.x, vecDir.y, (int)( m_pPlayer->pev->punchangle.x * 100 ), (int)( m_pPlayer->pev->punchangle.y * 100 ), m_iClip == 0, FALSE );

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flCycleTime;

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.8;
	m_pPlayer->pev->punchangle.x -= 2;

}

void CDEAGLE::Reload( void )
{
	if ( m_pPlayer->ammo_50ae <= 0 )
		return;

	if ( DefaultReload( 7, DEAGLE_RELOAD, 2.2 ) )
	{
		m_pPlayer->SetAnimation( PLAYER_RELOAD );
		m_flAccuracy = 0.9;
	}
}

void CDEAGLE::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	if ( !m_iClip )
		return;

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 3.75;
	SendWeaponAnim( DEAGLE_IDLE1, UseDecrement() ? 1 : 0 );
}
