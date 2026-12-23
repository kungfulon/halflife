#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum zipline_e
{
	ZIPLINE_DRAW = 0,
	ZIPLINE_USE = 1,
	ZIPLINE_HOLSTER = 2,
	ZIPLINE_DISCARD = 3,
	ZIPLINE_IDLE = 4,
};

LINK_ENTITY_TO_CLASS( weapon_zipline, CZipline );

void CZipline::Spawn( void )
{
	Precache();
	SET_MODEL( ENT( pev ), "models/w_zipline.mdl" );
	pev->frame = 0;
	pev->body = 3;
	pev->sequence = 4;
	pev->framerate = 0;

	pev->classname = MAKE_STRING( "weapon_zipline" );
	m_iId = ACCESSORY_ZIPLINE;
	m_iDefaultAmmo = -1;
	m_iClip = -1;
	m_bIsAccessory = TRUE;

	FallInit();
	pev->nextthink = UTIL_WeaponTimeBase() + 0.1;
}

void CZipline::Precache( void )
{
	PRECACHE_MODEL( "models/v_zipline.mdl" );
	PRECACHE_MODEL( "models/w_zipline.mdl" );
	m_usFireZipline = PRECACHE_EVENT( 1, "events/zipline.sc" );
}

int CZipline::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = NULL;
	p->iMaxAmmo1 = -1;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = -1;
	p->iSlot = 4;
	p->iPosition = 13;
	p->iId = m_iId = ACCESSORY_ZIPLINE;
	p->iWeight = 2;
	p->iFlags = 0;
	p->bIsAccessory = TRUE;
	m_iPlayEmptySound = 1;

	return 1;
}

BOOL CZipline::Deploy( void )
{
	return DefaultDeploy( "models/v_zipline.mdl", NULL, ZIPLINE_DRAW, "zipline", UseDecrement() ? 1 : 0 );
}

void CZipline::Holster( int skiplocal )
{
	m_pPlayer->EnableControl( TRUE );
	m_pPlayer->RemovePlayerItem( this );
}

CBaseEntity * CZipline::FindZipLineEntity( void )
{
	return NULL;
}

void CZipline::SetWeaponState( const unsigned short weaponState )
{
	float duration = 0;
	float nextAttack = 0;

	switch ( weaponState )
	{
	case ZIPLINE_DRAW:
		duration = 1.033;
		nextAttack = 1.033;
		break;
	case ZIPLINE_USE:
		duration = 2;
		nextAttack = 2;
		break;
	case ZIPLINE_HOLSTER:
		duration = 0.766;
		nextAttack = 0.766;
		break;
	case ZIPLINE_DISCARD:
		duration = 0.766;
		nextAttack = 0.766;
		break;
	case ZIPLINE_IDLE:
		duration = 0;
		nextAttack = 0;
		break;
	}

	SendWeaponAnim( weaponState, UseDecrement() ? 1 : 0 );
	m_WeaponState = weaponState;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + duration;
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + nextAttack;
}

float CZipline::GetMaxSpeed( void )
{
	float speed = 0;

	switch ( m_WeaponState )
	{
	case ZIPLINE_DRAW:
	case ZIPLINE_HOLSTER:
	case ZIPLINE_DISCARD:
	case ZIPLINE_IDLE:
		speed = 225;
		break;
	case ZIPLINE_USE:
		speed = 1;
		break;
	}

	return speed;
}

void CZipline::PrimaryAttack( void )
{
	if ( GetWeaponState() != ZIPLINE_IDLE )
		return;

	PLAYBACK_EVENT_FULL( 0, m_pPlayer->edict(), m_usFireZipline, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		0, 0, (int)m_pPlayer->GetGunPosition().x, (int)m_pPlayer->GetGunPosition().y, (int)m_pPlayer->GetGunPosition().z, FALSE );

	m_pPlayer->pev->flags |= FL_FROZEN;
	m_pPlayer->pev->flags |= FL_IMMUNE_LAVA;
	SetWeaponState( ZIPLINE_USE );
}

void CZipline::SecondaryAttack( void )
{
	if ( GetWeaponState() != ZIPLINE_USE )
		return;

	m_pPlayer->pev->flags &= ~FL_IMMUNE_LAVA;
	m_pPlayer->pev->flags &= ~FL_FROZEN;
	SetWeaponState( ZIPLINE_HOLSTER );
}

void CZipline::WeaponIdle( void )
{
	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	switch ( GetWeaponState() )
	{
	case ZIPLINE_DRAW:
		SetWeaponState( ZIPLINE_IDLE );
		break;
	case ZIPLINE_USE:
#ifndef CLIENT_DLL
		m_pPlayer->ResetMaxSpeed();
#endif
		break;
	case ZIPLINE_HOLSTER:
		RetireWeapon();
		break;
	case ZIPLINE_DISCARD:
		RetireWeapon();
		break;
	case ZIPLINE_IDLE:
		PrimaryAttack();
		break;
	}
}
