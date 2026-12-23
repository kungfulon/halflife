#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum tmp_e
{
	TMP_IDLE1 = 0,
	TMP_RELOAD = 1,
	TMP_DRAW = 2,
	TMP_SHOOT1 = 3,
	TMP_SHOOT2 = 4,
	TMP_SHOOT3 = 5,
};

LINK_ENTITY_TO_CLASS( weapon_tmp, CTMP );

#ifndef CLIENT_DLL
TYPEDESCRIPTION CTMP::m_SaveData[] =
{
	DEFINE_FIELD( CTMP, iShellOn, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CTMP, CBasePlayerWeapon )
#endif

void CTMP::Spawn( void )
{
	pev->classname = MAKE_STRING( "weapon_tmp" );
	Precache();
	m_iId = WEAPON_TMP;
	SET_MODEL( ENT( pev ), "models/w_tmp.mdl" );
	m_iDefaultAmmo = 30;
	m_flAccuracy = 0.2;
	m_iShotsFired = 0;
	m_bDelayFire = FALSE;
	m_bIsAccessory = FALSE;

	FallInit();
}

void CTMP::Precache( void )
{
	PRECACHE_MODEL( "models/v_tmp.mdl" );
	PRECACHE_MODEL( "models/w_tmp.mdl" );
	PRECACHE_SOUND( "weapons/tmp-1.wav" );
	PRECACHE_SOUND( "weapons/tmp-2.wav" );
	m_iShell = PRECACHE_MODEL( "models/pshell.mdl" );
	m_usFireTMP = PRECACHE_EVENT( 1, "events/tmp.sc" );
}

int CTMP::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "9mm";
	p->iMaxAmmo1 = 120;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 30;
	p->iSlot = 0;
	p->iPosition = 11;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_TMP;
	p->iWeight = 25;
	p->bIsAccessory = FALSE;

	return 1;
}

BOOL CTMP::Deploy( void )
{
	m_iShotsFired = 0;
	iShellOn = 1;
	m_flAccuracy = 0.2;
	m_bDelayFire = false;

	return DefaultDeploy( "models/v_tmp.mdl", NULL, TMP_DRAW, "onehanded", UseDecrement() ? 1 : 0 );
}

void CTMP::PrimaryAttack( void )
{
	if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		TMPFire( 0.25 * m_flAccuracy, 0.07, FALSE );
	else
		TMPFire( 0.03 * m_flAccuracy, 0.07, FALSE );
}

void CTMP::TMPFire( float flSpread, float flCycleTime, BOOL fUseAutoAim )
{
	m_bDelayFire = true;
	m_iShotsFired++;
	m_flAccuracy = ( m_iShotsFired * m_iShotsFired * m_iShotsFired / 200 ) + 0.55;
	if ( m_flAccuracy > 1.4 )
		m_flAccuracy = 1.4;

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
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );

	m_pPlayer->m_iWeaponVolume = QUIET_GUN_VOLUME;

	Vector vecAiming = m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecDir;

	vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 8192.0, 1, BULLET_PLAYER_9MM, 20, 0.85, m_pPlayer->pev, false, m_pPlayer->random_seed );

	int flag = 0;
	PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireTMP, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		vecDir.x, vecDir.y, (int)( m_pPlayer->pev->punchangle.x * 100 ), (int)( m_pPlayer->pev->punchangle.y * 100 ), 5, FALSE );

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flCycleTime;

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 2.0;

	if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		KickBack( 1.1, 0.5, 0.35, 0.045, 4.5, 3.5, 6 );
	else if ( m_pPlayer->pev->velocity.Length2D() > 0 )
		KickBack( 0.8, 0.4, 0.2, 0.03, 3.0, 2.5, 7 );
	else if ( m_pPlayer->pev->flags & FL_DUCKING )
		KickBack( 0.7, 0.35, 0.125, 0.025, 2.5, 2.0, 10 );
	else
		KickBack( 0.725, 0.375, 0.15, 0.025, 2.75, 2.25, 9 );
}

void CTMP::Reload( void )
{
	if ( m_pPlayer->ammo_9mm <= 0 )
		return;

	if ( DefaultReload( 30, TMP_RELOAD, 2.12 ) )
	{
		m_pPlayer->SetAnimation( PLAYER_RELOAD );
		m_flAccuracy = 0.2;
		m_iShotsFired = 0;
	}
}

void CTMP::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 20.0;
	SendWeaponAnim( TMP_IDLE1, UseDecrement() ? 1 : 0 );
}
