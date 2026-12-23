#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum mac10_e
{
	MAC10_IDLE1 = 0,
	MAC10_RELOAD = 1,
	MAC10_DRAW = 2,
	MAC10_SHOOT1 = 3,
	MAC10_SHOOT2 = 4,
	MAC10_SHOOT3 = 5,
};

LINK_ENTITY_TO_CLASS( weapon_mac10, CMAC10 );

#ifndef CLIENT_DLL
TYPEDESCRIPTION CMAC10::m_SaveData[] =
{
	DEFINE_FIELD( CMAC10, iShellOn, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CMAC10, CBasePlayerWeapon )
#endif

void CMAC10::Spawn( void )
{
	pev->classname = MAKE_STRING( "weapon_mac10" );
	Precache();
	m_iId = WEAPON_MAC10;
	SET_MODEL( ENT( pev ), "models/w_mac10.mdl" );
	m_iDefaultAmmo = 30;
	m_flAccuracy = 0.15;
	m_bDelayFire = FALSE;
	m_bIsAccessory = FALSE;

	FallInit();
}

void CMAC10::Precache( void )
{
	PRECACHE_MODEL( "models/v_mac10.mdl" );
	PRECACHE_MODEL( "models/w_mac10.mdl" );
	PRECACHE_SOUND( "weapons/mac10-1.wav" );
	PRECACHE_SOUND( "weapons/mac10_clipout.wav" );
	PRECACHE_SOUND( "weapons/mac10_clipin.wav" );
	PRECACHE_SOUND( "weapons/mac10_boltpull.wav" );
	m_iShell = PRECACHE_MODEL( "models/pshell.mdl" );
	m_usFireMAC10 = PRECACHE_EVENT( 1, "events/mac10.sc" );
}

int CMAC10::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "45acp";
	p->iMaxAmmo1 = 100;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 30;
	p->iSlot = 0;
	p->iPosition = 13;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_MAC10;
	p->iWeight = 25;
	p->bIsAccessory = FALSE;

	return 1;
}

BOOL CMAC10::Deploy( void )
{
	iShellOn = 1;
	m_flAccuracy = 0.15;
	m_bDelayFire = false;

	return DefaultDeploy( "models/v_mac10.mdl", NULL, MAC10_DRAW, "onehanded", UseDecrement() ? 1 : 0 );
}

void CMAC10::PrimaryAttack( void )
{
	if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		MAC10Fire( 0.375 * m_flAccuracy, 0.07, FALSE );
	else
		MAC10Fire( 0.03 * m_flAccuracy, 0.07, FALSE );
}

void CMAC10::MAC10Fire( float flSpread, float flCycleTime, BOOL fUseAutoAim )
{
	m_bDelayFire = true;
	m_iShotsFired++;
	m_flAccuracy = ( m_iShotsFired * m_iShotsFired * m_iShotsFired / 200 ) + 0.6;
	if ( m_flAccuracy > 1.65 )
		m_flAccuracy = 1.65;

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

	m_pPlayer->m_iWeaponVolume = 800;
	m_pPlayer->m_iWeaponFlash = DIM_GUN_FLASH;

	Vector vecAiming = m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecDir;

	vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 8192.0, 1, BULLET_PLAYER_45ACP, 29, 0.82, m_pPlayer->pev, false, m_pPlayer->random_seed );

	int flag = 0;
	PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireMAC10, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		vecDir.x, vecDir.y, (int)( m_pPlayer->pev->punchangle.x * 100 ), (int)( m_pPlayer->pev->punchangle.y * 100 ), FALSE, FALSE );

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flCycleTime;

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 2.0;

	if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		KickBack( 1.3, 0.55, 0.4, 0.05, 4.75, 3.75, 5 );
	else if ( m_pPlayer->pev->velocity.Length2D() > 0 )
		KickBack( 0.9, 0.45, 0.25, 0.035, 3.5, 2.75, 7 );
	else if ( m_pPlayer->pev->flags & FL_DUCKING )
		KickBack( 0.75, 0.4, 0.175, 0.03, 2.75, 2.5, 10 );
	else
		KickBack( 0.775, 0.425, 0.2, 0.03, 3.0, 2.75, 9 );
}

void CMAC10::Reload( void )
{
	if ( m_pPlayer->ammo_45acp <= 0 )
		return;

	if ( DefaultReload( 30, MAC10_RELOAD, 3.15 ) )
	{
		m_pPlayer->SetAnimation( PLAYER_RELOAD );
		m_flAccuracy = 0.0;
		m_iShotsFired = 0;
	}
}

void CMAC10::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 20.0;
	SendWeaponAnim( MAC10_IDLE1, UseDecrement() ? 1 : 0 );
}
