#include "extdll.h"
#include "../../../common/compiler.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"
#ifndef CLIENT_DLL
#include "bot.h"
#endif

enum scout_e
{
	SCOUT_IDLE = 0,
	SCOUT_SHOOT = 1,
	SCOUT_SHOOT2 = 2,
	SCOUT_RELOAD = 3,
	SCOUT_DRAW = 4,
};

LINK_ENTITY_TO_CLASS( weapon_scout, CSCOUT );

void CSCOUT::Spawn( void )
{
	Precache();
	m_iId = WEAPON_SCOUT;
	SET_MODEL( ENT( pev ), "models/w_scout.mdl" );
	m_iDefaultAmmo = 10;

	FallInit();
}

void CSCOUT::Precache( void )
{
	PRECACHE_MODEL( "models/v_scout.mdl" );
	PRECACHE_MODEL( "models/w_scout.mdl" );
	PRECACHE_SOUND( "weapons/scout_fire-1.wav" );
	PRECACHE_SOUND( "weapons/scout_bolt.wav" );
	PRECACHE_SOUND( "weapons/scout_clipin.wav" );
	PRECACHE_SOUND( "weapons/scout_clipout.wav" );
	PRECACHE_SOUND( "weapons/zoom.wav" );
	m_iShellId = m_iShell = PRECACHE_MODEL( "models/rshell_big.mdl" );
	m_usFireScout = PRECACHE_EVENT( 1, "events/scout.sc" );
}

int CSCOUT::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "762Nato";
	p->iMaxAmmo1 = 90;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 10;
	p->iSlot = 0;
	p->iPosition = 9;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_SCOUT;
	p->iWeight = 30;

	return 1;
}

BOOL CSCOUT::Deploy( void )
{
	if ( !DefaultDeploy( "models/v_scout.mdl", "models/p_scout.mdl", SCOUT_DRAW, "rifle", UseDecrement() ? 1 : 0 ) )
		return FALSE;

	m_pPlayer->m_flNextAttack = m_flNextPrimaryAttack = GetNextAttackDelay( 1.25 );
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 1.0;
	return TRUE;
}

void CSCOUT::SecondaryAttack( void )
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

#ifndef CLIENT_DLL
	if ( TheBots )
		TheBots->OnEvent( EVENT_WEAPON_ZOOMED, m_pPlayer );
#endif
	m_pPlayer->ResetMaxSpeed();
	EMIT_SOUND( m_pPlayer->edict(), CHAN_ITEM, "weapons/zoom.wav", 0.2, 2.4 );
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.3;
}

void CSCOUT::PrimaryAttack( void )
{
	if ( !( m_pPlayer->pev->flags & FL_ONGROUND ) )
		SCOUTFire( 0.2, 1.25, FALSE );
	else if ( m_pPlayer->pev->velocity.Length2D() > 170 )
		SCOUTFire( 0.075, 1.25, FALSE );
	else if ( m_pPlayer->pev->flags & FL_DUCKING )
		SCOUTFire( 0.0, 1.25, FALSE );
	else
		SCOUTFire( 0.007, 1.25, FALSE );
}

void CSCOUT::SCOUTFire( float flSpread, float flCycleTime, BOOL fUseAutoAim )
{
	if ( m_pPlayer->pev->fov != 90 )
	{
		m_pPlayer->m_bResumeZoom = true;
		m_pPlayer->m_iLastZoom = m_pPlayer->m_iFOV;
		m_pPlayer->m_iFOV = 90;
	}
	else
		flSpread += 0.025;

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

	m_iClip--;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );
	m_pPlayer->m_flEjectBrass = gpGlobals->time + 0.56;
	m_pPlayer->m_iWeaponVolume = 2048;
	m_pPlayer->m_iWeaponFlash = NORMAL_GUN_FLASH;

	Vector vecAiming = gpGlobals->v_forward;
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecDir;
	vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, flSpread, 8192.0, 3, BULLET_PLAYER_762MM, 75, 0.98, m_pPlayer->pev, true, m_pPlayer->random_seed );

	int flag = FEV_NOTHOST;
	PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireScout, 0.0, (float *)&g_vecZero, (float *)&m_pPlayer->pev->angles,
		vecDir.x * 1000, vecDir.y * 1000, (int)( m_pPlayer->pev->punchangle.x * 100 ), (int)( m_pPlayer->pev->punchangle.y * 100 ), FALSE, FALSE );

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = GetNextAttackDelay( flCycleTime );

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.8;
	m_pPlayer->pev->punchangle.x -= 2;
}

void CSCOUT::Reload( void )
{
	int iResult;

	iResult = DefaultReload( 10, SCOUT_RELOAD, 2.0 );

	if ( HLSDK_LIKELY( iResult != 0 ) )
	{
		if ( m_pPlayer->m_iFOV != 90 )
		{
			m_pPlayer->m_iFOV = 15;
			m_pPlayer->pev->fov = 15;
			SecondaryAttack();
		}
		m_pPlayer->SetAnimation( PLAYER_RELOAD );
	}
}

void CSCOUT::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	if ( !m_iClip )
		return;

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 60.0;
	SendWeaponAnim( SCOUT_IDLE, UseDecrement() ? 1 : 0 );
}

float CSCOUT::GetMaxSpeed( void )
{
	if ( m_pPlayer->m_iFOV == 90 )
		return 260.0;
	return 220.0;
}
