#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"
#ifndef CLIENT_DLL
#include "bot.h"
#endif

enum elite_e
{
	ELITE_IDLE = 0,
	ELITE_IDLE_LEFTEMPTY = 1,
	ELITE_SHOOTLEFT1 = 2,
	ELITE_SHOOTLEFT2 = 3,
	ELITE_SHOOTLEFT3 = 4,
	ELITE_SHOOTLEFT4 = 5,
	ELITE_SHOOTLEFT5 = 6,
	ELITE_SHOOTLEFTLAST = 7,
	ELITE_SHOOTRIGHT1 = 8,
	ELITE_SHOOTRIGHT2 = 9,
	ELITE_SHOOTRIGHT3 = 10,
	ELITE_SHOOTRIGHT4 = 11,
	ELITE_SHOOTRIGHT5 = 12,
	ELITE_SHOOTRIGHTLAST = 13,
	ELITE_RELOAD = 14,
	ELITE_DRAW = 15,
};

LINK_ENTITY_TO_CLASS( weapon_elite, CELITE );

void CELITE::Spawn( void )
{
	Precache();
	m_iId = WEAPON_ELITE;
	SET_MODEL( ENT( pev ), "models/w_elite.mdl" );
	m_iDefaultAmmo = 30;
	m_flAccuracy = 0.88;

	FallInit();
}

void CELITE::Precache( void )
{
	PRECACHE_MODEL( "models/v_elite.mdl" );
	PRECACHE_MODEL( "models/w_elite.mdl" );
	PRECACHE_SOUND( "weapons/elite_fire.wav" );
	PRECACHE_SOUND( "weapons/elite_reloadstart.wav" );
	PRECACHE_SOUND( "weapons/elite_leftclipin.wav" );
	PRECACHE_SOUND( "weapons/elite_clipout.wav" );
	PRECACHE_SOUND( "weapons/elite_sliderelease.wav" );
	PRECACHE_SOUND( "weapons/elite_rightclipin.wav" );
	PRECACHE_SOUND( "weapons/elite_deploy.wav" );
	m_iShell = PRECACHE_MODEL( "models/pshell.mdl" );
	m_usFireELITE_LEFT = PRECACHE_EVENT( 1, "events/elite_left.sc" );
	m_usFireELITE_RIGHT = PRECACHE_EVENT( 1, "events/elite_right.sc" );
}

int CELITE::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "9mm";
	p->iMaxAmmo1 = 120;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 30;
	p->iSlot = 1;
	p->iPosition = 5;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_ELITE;
	p->iWeight = 5;

	return 1;
}

BOOL CELITE::Deploy( void )
{
	m_flAccuracy = 0.88;
	if ( !( m_iClip & 1 ) )
		m_iWeaponState |= WPNSTATE_ELITE_LEFT;

	return DefaultDeploy( "models/v_elite.mdl", "models/p_elite.mdl", ELITE_DRAW, "dualpistols", UseDecrement() ? 1 : 0 );
}

void CELITE::PrimaryAttack( void )
{
	if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		ELITEFire( 1.3 * ( 1 - m_flAccuracy ), 0.2, FALSE );
	else if ( m_pPlayer->pev->velocity.Length2D() > 0 )
		ELITEFire( 0.175 * ( 1 - m_flAccuracy ), 0.2, FALSE );
	else if ( m_pPlayer->pev->flags & FL_DUCKING )
		ELITEFire( 0.08 * ( 1 - m_flAccuracy ), 0.2, FALSE );
	else
		ELITEFire( 0.1 * ( 1 - m_flAccuracy ), 0.2, FALSE );
}

void CELITE::ELITEFire( float flSpread, float flCycleTime, BOOL fUseSemi )
{
	flCycleTime -= 0.125;
	if ( ++m_iShotsFired > 1 )
		return;

	float flTimeDiff = gpGlobals->time - m_flLastFire;

	if ( !m_flLastFire )
		m_flLastFire = gpGlobals->time;
	else
	{
		m_flAccuracy -= ( 0.325 - flTimeDiff ) * 0.275;

		if ( m_flAccuracy > 0.88 )
			m_flAccuracy = 0.88;
		else if ( m_flAccuracy < 0.55 )
			m_flAccuracy = 0.55;

		m_flLastFire = gpGlobals->time;
	}

	if ( m_iClip <= 0 )
	{
		if ( m_fFireOnEmpty )
		{
			PlayEmptySound();
			m_flNextPrimaryAttack = GetNextAttackDelay( 0.2 );
		}
#ifndef CLIENT_DLL
		if ( TheBots )
			TheBots->OnEvent( EVENT_WEAPON_FIRED_ON_EMPTY, m_pPlayer );
#endif
		return;
	}

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = GetNextAttackDelay( flCycleTime );

	m_iClip--;
	m_pPlayer->m_iWeaponVolume = 2048;
	m_pPlayer->m_iWeaponFlash = DIM_GUN_FLASH;

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );

	m_pPlayer->pev->effects |= EF_MUZZLEFLASH;

	int flag = FEV_NOTHOST;

	Vector vecAiming;
	vecAiming = gpGlobals->v_forward;
	Vector vecSrc = m_pPlayer->GetGunPosition();

	if ( m_iWeaponState & WPNSTATE_ELITE_LEFT )
	{
		m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
		m_iWeaponState &= ~WPNSTATE_ELITE_LEFT;
		vecSrc = vecSrc - gpGlobals->v_right * 5;

		Vector vecDir;
		vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 8192.0, 1, BULLET_PLAYER_9MM, 36, 0.75, m_pPlayer->pev, true, m_pPlayer->random_seed );

		PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireELITE_LEFT, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
			flTimeDiff, vecDir.x, (int)( vecDir.y * 100 ), m_iClip, FALSE, FALSE );
	}
	else
	{
		m_pPlayer->SetAnimation( PLAYER_ATTACK2 );
		m_iWeaponState |= WPNSTATE_ELITE_LEFT;
		vecSrc = vecSrc + gpGlobals->v_right * 5;

		Vector vecDir;
		vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 8192.0, 1, BULLET_PLAYER_9MM, 36, 0.75, m_pPlayer->pev, true, m_pPlayer->random_seed );

		PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireELITE_RIGHT, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
			flTimeDiff, vecDir.x, (int)( vecDir.y * 100 ), m_iClip, FALSE, FALSE );
	}

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 2.0;
	m_pPlayer->pev->punchangle.x -= 2;
}

void CELITE::Reload( void )
{
	if ( m_pPlayer->ammo_9mm <= 0 )
		return;

	if ( DefaultReload( 30, ELITE_RELOAD, 4.5 ) )
	{
		m_pPlayer->SetAnimation( PLAYER_RELOAD );
		m_flAccuracy = 0.88;
	}
}

void CELITE::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	if ( !m_iClip )
		return;

	int iAnim;
	if ( m_iClip == 1 )
		iAnim = ELITE_IDLE_LEFTEMPTY;
	else
		iAnim = ELITE_IDLE;

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 60.0;
	SendWeaponAnim( iAnim, UseDecrement() ? 1 : 0 );
}
