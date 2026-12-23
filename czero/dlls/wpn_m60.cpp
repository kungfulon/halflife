#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum m60_e
{
	M60_IDLE1 = 0,
	M60_SHOOT1 = 1,
	M60_SHOOT2 = 2,
	M60_RELOAD = 3,
	M60_DRAW = 4,
};

LINK_ENTITY_TO_CLASS( weapon_m60, CM60 );

#ifndef CLIENT_DLL
TYPEDESCRIPTION CM60::m_SaveData[] =
{
	DEFINE_FIELD( CM60, iShellOn, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CM60, CBasePlayerWeapon )
#endif

void CM60::Spawn( void )
{
	pev->classname = MAKE_STRING( "weapon_m60" );
	Precache();
	m_iId = WEAPON_M60;
	SET_MODEL( ENT( pev ), "models/w_m60.mdl" );
	m_iDefaultAmmo = 100;
	m_iShotsFired = 0;
	m_flAccuracy = 0.2;
	m_bIsAccessory = FALSE;

	FallInit();
}

void CM60::Precache( void )
{
	PRECACHE_MODEL( "models/v_m60.mdl" );
	PRECACHE_MODEL( "models/w_m60.mdl" );
	PRECACHE_SOUND( "weapons/m60-1.wav" );
	PRECACHE_SOUND( "weapons/m60-2.wav" );
	PRECACHE_SOUND( "weapons/m60_boxout.wav" );
	PRECACHE_SOUND( "weapons/m60_boxin.wav" );
	PRECACHE_SOUND( "weapons/m60_chain.wav" );
	PRECACHE_SOUND( "weapons/m60_coverup.wav" );
	PRECACHE_SOUND( "weapons/m60_coverdown.wav" );
	m_iShell = PRECACHE_MODEL( "models/rshell.mdl" );
	m_usFireM60 = PRECACHE_EVENT( 1, "events/m60.sc" );
}

int CM60::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "762NatoBox";
	p->iMaxAmmo1 = 200;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 100;
	p->iSlot = 0;
	p->iPosition = 21;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_M60;
	p->iWeight = 25;
	p->bIsAccessory = FALSE;

	return 1;
}

BOOL CM60::Deploy( void )
{
	m_iShotsFired = 0;
	iShellOn = 1;
	m_flAccuracy = 0.2;

	return DefaultDeploy( "models/v_m60.mdl", NULL, M60_DRAW, "m60", UseDecrement() ? 1 : 0 );
}

void CM60::PrimaryAttack( void )
{
	if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		M60Fire( 0.045 + 0.5 * m_flAccuracy, 0.1, FALSE );
	else if ( m_pPlayer->pev->velocity.Length2D() > 140 )
		M60Fire( 0.045 + 0.095 * m_flAccuracy, 0.1, FALSE );
	else
		M60Fire( 0.03 * m_flAccuracy, 0.1, FALSE );
}

void CM60::M60Fire( float flSpread, float flCycleTime, BOOL fUseAutoAim )
{
	m_bDelayFire = true;
	m_iShotsFired++;
	m_flAccuracy = ( m_iShotsFired * m_iShotsFired * m_iShotsFired / 175 ) + 0.4;
	if ( m_flAccuracy > 0.9 )
		m_flAccuracy = 0.9;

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

	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;

	Vector vecAiming = m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecDir;

	vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 8192.0, 2, BULLET_PLAYER_762MM, 50, 0.97, m_pPlayer->pev, false, m_pPlayer->random_seed );

	int flag = 0;
	PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireM60, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		vecDir.x, vecDir.y, (int)( m_pPlayer->pev->punchangle.x * 100 ), (int)( m_pPlayer->pev->punchangle.y * 100 ), FALSE, FALSE );

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flCycleTime;

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.6;

	if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		KickBack( 1.8, 0.65, 0.45, 0.125, 5.0, 3.5, 8 );
	else if ( m_pPlayer->pev->velocity.Length2D() > 0 )
		KickBack( 1.1, 0.5, 0.3, 0.06, 4.0, 3.0, 8 );
	else if ( m_pPlayer->pev->flags & FL_DUCKING )
		KickBack( 0.75, 0.325, 0.25, 0.025, 3.5, 2.5, 9 );
	else
		KickBack( 0.8, 0.35, 0.3, 0.03, 3.75, 3.0, 9 );
}

void CM60::Reload( void )
{
	if ( m_pPlayer->ammo_762natobox <= 0 )
		return;

	int iResult;

	iResult = DefaultReload( 100, M60_RELOAD, 5.766 );

	if ( iResult )
	{
		m_pPlayer->SetAnimation( PLAYER_RELOAD );
		m_flAccuracy = 0.2;
		m_bDelayFire = false;
		m_iShotsFired = 0;
	}
}

void CM60::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 20.0;
	SendWeaponAnim( M60_IDLE1, UseDecrement() ? 1 : 0 );
}
