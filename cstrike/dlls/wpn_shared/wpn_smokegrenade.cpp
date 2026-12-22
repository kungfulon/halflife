#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum smokegrenade_e
{
	SMOKEGRENADE_IDLE = 0,
	SMOKEGRENADE_PINPULL = 1,
	SMOKEGRENADE_THROW = 2,
	SMOKEGRENADE_DRAW = 3,
};

#ifdef CLIENT_DLL
extern CBasePlayer *g_pLocalPlayer;
extern CSmokeGrenade g_SmokeGrenade;
#endif

LINK_ENTITY_TO_CLASS( weapon_smokegrenade, CSmokeGrenade );

void CSmokeGrenade::Spawn( void )
{
	Precache();
	m_iId = WEAPON_SMOKEGRENADE;
	SET_MODEL( ENT( pev ), "models/w_smokegrenade.mdl" );
	pev->dmg = 4.0;
	m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
	m_iDefaultAmmo = 1;
	m_flStartThrow = 0.0;
	m_flReleaseThrow = -1.0;

	FallInit();
}

void CSmokeGrenade::Precache( void )
{
	PRECACHE_MODEL( "models/v_smokegrenade.mdl" );
	PRECACHE_MODEL( "models/shield/v_shield_smokegrenade.mdl" );
	PRECACHE_SOUND( "weapons/pinpull.wav" );
	PRECACHE_SOUND( "weapons/sg_explode.wav" );
	m_usCreateSmoke = PRECACHE_EVENT( 1, "events/createsmoke.sc" );
}

int CSmokeGrenade::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "SmokeGrenade";
	p->iMaxAmmo1 = 1;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = WEAPON_NOCLIP;
	p->iSlot = 3;
	p->iPosition = 3;
	p->iId = m_iId = WEAPON_SMOKEGRENADE;
	p->iWeight = 1;
	p->iFlags = ITEM_FLAG_LIMITINWORLD | ITEM_FLAG_EXHAUSTIBLE;

	return 1;
}

BOOL CSmokeGrenade::Deploy( void )
{
	m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
	m_flReleaseThrow = -1.0;
	m_fMaxSpeed = 250.0;
	m_pPlayer->m_bShieldDrawn = false;

	if ( m_pPlayer->HasShield() )
		return DefaultDeploy( "models/shield/v_shield_smokegrenade.mdl", "models/shield/p_shield_smokegrenade.mdl", SMOKEGRENADE_DRAW, "shieldgren", UseDecrement() ? 1 : 0 );
	return DefaultDeploy( "models/v_smokegrenade.mdl", "models/p_smokegrenade.mdl", SMOKEGRENADE_DRAW, "grenade", UseDecrement() ? 1 : 0 );
}

void CSmokeGrenade::Holster( int skiplocal )
{
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;
	if ( !m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
	{
		m_pPlayer->pev->weapons &= ~( 1 << WEAPON_SMOKEGRENADE );
		DestroyItem();
	}

	m_flStartThrow = 0;
	m_flReleaseThrow = -1.0;
}

void CSmokeGrenade::PrimaryAttack( void )
{
	if ( m_iWeaponState & WPNSTATE_SHIELD_DRAWN )
		return;

	if ( !m_flStartThrow && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] > 0 )
	{
		m_flStartThrow = gpGlobals->time;
		m_flReleaseThrow = 0;
		SendWeaponAnim( SMOKEGRENADE_PINPULL, UseDecrement() ? 1 : 0 );
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.5;
	}
}

bool CSmokeGrenade::ShieldSecondaryFire( int iUpAnim, int iDownAnim )
{
	if ( !m_pPlayer->HasShield() )
		return false;

	if ( m_flStartThrow > 0 )
		return false;

	if ( !( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) )
	{
		m_iWeaponState |= WPNSTATE_SHIELD_DRAWN;
		SendWeaponAnim( iUpAnim, UseDecrement() ? 1 : 0 );
		strcpy( m_pPlayer->m_szAnimExtention, "shielded" );
		m_fMaxSpeed = 180;
		m_pPlayer->m_bShieldDrawn = true;
	}
	else
	{
		m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
		SendWeaponAnim( iDownAnim, UseDecrement() ? 1 : 0 );
		strcpy( m_pPlayer->m_szAnimExtention, "shieldgren" );
		m_fMaxSpeed = 250;
		m_pPlayer->m_bShieldDrawn = false;
	}

	m_pPlayer->UpdateShieldCrosshair( !( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) );
	m_pPlayer->ResetMaxSpeed();
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.4;
	m_flNextPrimaryAttack = GetNextAttackDelay( 0.4 );
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.6;
	return true;
}

void CSmokeGrenade::SecondaryAttack( void )
{
	ShieldSecondaryFire( GRENADE_SHIELD_UP, GRENADE_SHIELD_DOWN );
}

void CSmokeGrenade::SetPlayerShieldAnim( void )
{
	if ( m_pPlayer->HasShield() )
	{
		if ( m_iWeaponState & WPNSTATE_SHIELD_DRAWN )
			strcpy( m_pPlayer->m_szAnimExtention, "shield" );
		else
			strcpy( m_pPlayer->m_szAnimExtention, "shieldgren" );
	}
}

void CSmokeGrenade::ResetPlayerShieldAnim( void )
{
	if ( !m_pPlayer->HasShield() )
		return;

	if ( m_iWeaponState & WPNSTATE_SHIELD_DRAWN )
		strcpy( m_pPlayer->m_szAnimExtention, "shieldgren" );
}

void CSmokeGrenade::WeaponIdle( void )
{
	if ( !m_flReleaseThrow )
		m_flReleaseThrow = gpGlobals->time;

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	if ( m_flStartThrow )
	{
		m_pPlayer->Radio( "%!MRAD_FIREINHOLE", "#Fire_in_the_hole", 100, true );

		Vector angThrow = m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle;

		if ( angThrow.x < 0 )
			angThrow.x = -10 + angThrow.x * ( ( 90.0 - 10.0 ) / 90.0 );
		else
			angThrow.x = -10 + angThrow.x * ( ( 90.0 + 10.0 ) / 90.0 );

		float flVel = ( 90 - angThrow.x ) * 6;
		if ( flVel > 750 )
			flVel = 750;

		UTIL_MakeVectors( angThrow );

		Vector vecSrc = m_pPlayer->pev->origin + m_pPlayer->pev->view_ofs + gpGlobals->v_forward * 16;
		Vector vecThrow = gpGlobals->v_forward * flVel + m_pPlayer->pev->velocity;

		CGrenade::ShootSmokeGrenade( m_pPlayer->pev, vecSrc, vecThrow, 1.5, m_usCreateSmoke );
		SendWeaponAnim( SMOKEGRENADE_THROW, UseDecrement() ? 1 : 0 );

		SetPlayerShieldAnim();
		m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

		m_flStartThrow = 0;
		m_flNextPrimaryAttack = GetNextAttackDelay( 0.5 );
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.75;

		m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType]--;
		if ( !m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
			m_flTimeWeaponIdle = m_flNextSecondaryAttack = m_flNextPrimaryAttack = GetNextAttackDelay( 0.5 );

		ResetPlayerShieldAnim();
		return;
	}
	else if ( m_flReleaseThrow > 0 )
	{
		m_flStartThrow = 0;
		if ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
		{
			SendWeaponAnim( SMOKEGRENADE_DRAW, UseDecrement() ? 1 : 0 );
			m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + RANDOM_FLOAT( 10, 15 );
			m_flReleaseThrow = -1;
		}
		else
			RetireWeapon();
	}
	else if ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
	{
		int iAnim;
		float flRand = RANDOM_FLOAT( 0, 1 );

		if ( m_pPlayer->HasShield() )
		{
			m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 20;
			if ( m_iWeaponState & WPNSTATE_SHIELD_DRAWN )
				SendWeaponAnim( GRENADE_SHIELD_IDLE, UseDecrement() ? 1 : 0 );
			return;
		}

		if ( flRand <= 0.75 )
		{
			iAnim = SMOKEGRENADE_IDLE;
			m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + RANDOM_FLOAT( 10, 15 );
		}
		else
		{
			iAnim = SMOKEGRENADE_IDLE;
			m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 2.5;
		}
		SendWeaponAnim( iAnim, UseDecrement() ? 1 : 0 );
	}
}

BOOL CSmokeGrenade::CanDeploy( void )
{
#ifdef CLIENT_DLL
	return g_pLocalPlayer->m_rgAmmo[g_SmokeGrenade.m_iPrimaryAmmoType] != 0;
#else
	return m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] != 0;
#endif
}
