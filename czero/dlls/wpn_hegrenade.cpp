#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum hegrenade_e
{
	HEGRENADE_IDLE = 0,
	HEGRENADE_PINPULL = 1,
	HEGRENADE_THROW = 2,
	HEGRENADE_DRAW = 3,
};

#ifdef CLIENT_DLL
extern CBasePlayer *g_pLocalPlayer;
extern CHEGrenade g_HEGrenade;
#endif

LINK_ENTITY_TO_CLASS( weapon_hegrenade, CHEGrenade );

void CHEGrenade::Spawn( void )
{
	Precache();
	m_iId = ACCESSORY_HEGRENADE;
	SET_MODEL( ENT( pev ), "models/w_hegrenade.mdl" );
	pev->dmg = 4.0;
	m_iDefaultAmmo = 1;
	m_flStartThrow = 0;
	m_flReleaseThrow = -1;
	m_bIsAccessory = TRUE;

	FallInit();
}

void CHEGrenade::Precache( void )
{
	PRECACHE_MODEL( "models/v_hegrenade.mdl" );
	PRECACHE_MODEL( "models/w_hegrenade.mdl" );
	PRECACHE_SOUND( "weapons/hegrenade-1.wav" );
	PRECACHE_SOUND( "weapons/hegrenade-2.wav" );
	PRECACHE_SOUND( "weapons/he_bounce-1.wav" );
	PRECACHE_SOUND( "weapons/pinpull.wav" );
	m_usCreateExplosion = PRECACHE_EVENT( 1, "events/createexplo.sc" );
}

int CHEGrenade::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "HEGrenade";
	p->iMaxAmmo1 = 3;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = -1;
	p->iSlot = 3;
	p->iPosition = 1;
	p->iId = m_iId = ACCESSORY_HEGRENADE;
	p->iWeight = 2;
	p->iFlags = 24;
	p->bIsAccessory = TRUE;

	return 1;
}

BOOL CHEGrenade::Deploy( void )
{
	m_flStartThrow = 0;
	m_flReleaseThrow = -1;
	return DefaultDeploy( "models/v_hegrenade.mdl", NULL, HEGRENADE_DRAW, "grenade", UseDecrement() ? 1 : 0 );
}

BOOL CHEGrenade::CanHolster( void )
{
	return !m_flStartThrow;
}

void CHEGrenade::Holster( int skiplocal )
{
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;
	if ( !m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
	{
		m_pPlayer->m_iAccessoryBits &= ~( 1 << ACCESSORY_HEGRENADE );
		DestroyItem();
	}

	m_flReleaseThrow = 0;
	m_flStartThrow = 0;
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "common/null.wav", 1, ATTN_NORM );
}

void CHEGrenade::PrimaryAttack( void )
{
	if ( !m_flStartThrow && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] > 0 )
	{
		m_flStartThrow = gpGlobals->time;
		m_flReleaseThrow = 0;
		SendWeaponAnim( HEGRENADE_PINPULL, UseDecrement() ? 1 : 0 );
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.5;
	}
}

void CHEGrenade::WeaponIdle( void )
{
	if ( !m_flReleaseThrow && m_flStartThrow )
		m_flReleaseThrow = gpGlobals->time;

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	if ( m_flStartThrow )
	{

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

		CGrenade::ShootTimed2( m_pPlayer->pev, vecSrc, vecThrow, 1.5, m_pPlayer->m_iTeam, m_usCreateExplosion );
		SendWeaponAnim( HEGRENADE_THROW, UseDecrement() ? 1 : 0 );

		m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

		m_flStartThrow = 0;
		m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.5;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.75;

		m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType]--;
		if ( !m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
			m_flTimeWeaponIdle = m_flNextSecondaryAttack = m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.5;

		return;
	}
	else if ( m_flReleaseThrow > 0 )
	{
		m_flStartThrow = 0;
		if ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
		{
			SendWeaponAnim( HEGRENADE_DRAW, UseDecrement() ? 1 : 0 );
			m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + RANDOM_FLOAT( 10, 15 );
			m_flReleaseThrow = -1;
		}
		else
			RetireWeapon();
	}
	else if ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
	{

		SendWeaponAnim( HEGRENADE_IDLE, UseDecrement() ? 1 : 0 );
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + RANDOM_FLOAT( 10, 15 );
	}
}

BOOL CHEGrenade::CanDeploy( void )
{
#ifdef CLIENT_DLL
	return g_pLocalPlayer->m_rgAmmo[g_HEGrenade.m_iPrimaryAmmoType] != 0;
#else
	return m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] != 0;
#endif
}
