#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum holster_e
{
	HOLSTER_IDLE1 = 0,
	HOLSTER_IDLE2 = 1,
	HOLSTER_IDLE3 = 2,
	HOLSTER_SHOOT = 3,
	HOLSTER_SHOOT2 = 4,
	HOLSTER_SHOOT3 = 5,
	HOLSTER_SHOOT_EMPTY = 6,
	HOLSTER_RELOAD = 7,
	HOLSTER_DRAW = 8,
	HOLSTER_HOLSTER = 9,
	HOLSTER_ADD_SILENCER = 10,
	HOLSTER_DRAW2 = 11,
	HOLSTER_RELOAD2 = 12,
};

void CHolster::Spawn( void )
{
	pev->classname = MAKE_STRING( "weapon_holster" );
	Precache();
	m_iId = ACCESSORY_HOLSTER;
	SET_MODEL( ENT( pev ), "models/w_holster.mdl" );
	m_iDefaultAmmo = -1;
	m_iGlock18ShotsFired = 0;
	m_flGlock18Shoot = 0;
	m_flAccuracy = 0.9;
	m_bIsAccessory = TRUE;

	FallInit();
}

void CHolster::Precache( void )
{
	PRECACHE_MODEL( "models/v_holster.mdl" );
	PRECACHE_MODEL( "models/w_holster.mdl" );
}

int CHolster::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = NULL;
	p->iMaxAmmo1 = -1;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 20;
	p->iSlot = 5;
	p->iPosition = 1;
	p->iFlags = 0;
	p->iId = m_iId = ACCESSORY_HOLSTER;
	p->iWeight = 5;
	p->bIsAccessory = TRUE;

	return 1;
}

BOOL CHolster::Deploy( void )
{
	m_iGlock18ShotsFired = 0;
	m_flGlock18Shoot = 0;
	m_flAccuracy = 0.9;

	int originalIncog = m_pPlayer->m_iIncognito;
	BOOL returnVal = DefaultDeploy( "models/v_holster.mdl", NULL, HOLSTER_DRAW, "onehanded", UseDecrement() ? 1 : 0 );
	m_pPlayer->m_iIncognito = originalIncog;
	return returnVal;
}

void CHolster::Holster( int skiplocal )
{
	SetWeaponState( HOLSTER_DRAW );
}

void CHolster::SecondaryAttack( void )
{

}

void CHolster::PrimaryAttack( void )
{

}

void CHolster::Reload( void )
{

}

void CHolster::WeaponIdle( void )
{
	ResetEmptySound();
	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;
	if ( !m_iClip )
		return;

	int iAnim;
	float flRand = RANDOM_FLOAT( 0, 1 );
	if ( flRand <= 0.3 )
	{
		iAnim = HOLSTER_IDLE3;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 3.0625;
	}
	else if ( flRand <= 0.6 )
	{
		iAnim = HOLSTER_IDLE1;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 3.75;
	}
	else
	{
		iAnim = HOLSTER_IDLE2;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 2.5;
	}
	SendWeaponAnim( iAnim, UseDecrement() ? 1 : 0 );
}
