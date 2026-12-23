#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum medkit_e
{
	MEDKIT_IDLE = 0,
	MEDKIT_PINPULL = 1,
	MEDKIT_THROW = 2,
	MEDKIT_DRAW = 3,
};

#ifdef CLIENT_DLL
extern CBasePlayer *g_pLocalPlayer;
extern CMedkit g_Medkit;
#endif

LINK_ENTITY_TO_CLASS( weapon_medkit, CMedkit );

void CMedkit::Spawn( void )
{
	Precache();
	m_iId = ACCESSORY_MEDKIT;
	SET_MODEL( ENT( pev ), "models/w_medkit.mdl" );
	pev->dmg = 80;
	m_iDefaultAmmo = 1;
	m_flStartThrow = 0;
	m_flReleaseThrow = -1;
	m_bIsAccessory = TRUE;

	FallInit();
}

void CMedkit::Precache( void )
{
	PRECACHE_MODEL( "models/v_medkit.mdl" );
	PRECACHE_MODEL( "models/w_medkit.mdl" );
	PRECACHE_SOUND( "weapons/medkit-1.wav" );
	m_usFireMedkit = PRECACHE_EVENT( 1, "events/medkit.sc" );
}

int CMedkit::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "Medkit";
	p->iMaxAmmo1 = 1;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = -1;
	p->iSlot = 4;
	p->iPosition = 9;
	p->iId = m_iId = ACCESSORY_MEDKIT;
	p->iWeight = 2;
	p->iFlags = 24;
	p->bIsAccessory = TRUE;

	return 1;
}

BOOL CMedkit::Deploy( void )
{
	m_flReleaseThrow = -1;
	return DefaultDeploy( "models/v_medkit.mdl", NULL, MEDKIT_DRAW, "grenade", UseDecrement() ? 1 : 0 );
}

BOOL CMedkit::CanHolster( void )
{
	return !m_flStartThrow;
}

void CMedkit::Holster( int skiplocal )
{
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;
	if ( !m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
	{
		m_pPlayer->m_iAccessoryBits &= ~( 1 << ACCESSORY_MEDKIT );
		DestroyItem();
	}
}

void CMedkit::PrimaryAttack( void )
{
	if ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] > 0 )
	{
		m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType]--;
		m_pPlayer->TakeHealth( pev->dmg, DMG_GENERIC );
		SendWeaponAnim( MEDKIT_PINPULL, UseDecrement() ? 1 : 0 );
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.5;
	}
}

void CMedkit::WeaponIdle( void )
{
	if ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
	{
		SendWeaponAnim( MEDKIT_IDLE, UseDecrement() ? 1 : 0 );
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + RANDOM_FLOAT( 10, 15 );
	}
}

BOOL CMedkit::CanDeploy( void )
{
#ifdef CLIENT_DLL
	return g_pLocalPlayer->m_rgAmmo[g_Medkit.m_iPrimaryAmmoType] != 0;
#else
	return m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] != 0;
#endif
}
