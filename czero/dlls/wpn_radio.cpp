#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"
#include "triggers.h"

enum radio_e
{
	RADIO_IDLE = 0,
	RADIO_DRAW = 1,
	RADIO_HOLSTER = 2,
	RADIO_USE = 3,
	RADIO_USE_START = 4,
	RADIO_USE_LOOP = 5,
	RADIO_USE_END = 6,
};

LINK_ENTITY_TO_CLASS( weapon_radio, CRadio );

void CRadio::Spawn( void )
{
	SET_MODEL( ENT( pev ), "models/w_radio.mdl" );
	pev->frame = 0;
	pev->body = 3;
	pev->sequence = 0;
	pev->framerate = 0;

	pev->classname = MAKE_STRING( "weapon_radio" );
	Precache();
	m_iId = ACCESSORY_RADIO;
	m_iDefaultAmmo = -1;
	m_iClip = -1;
	m_bIsAccessory = TRUE;

	FallInit();
	pev->nextthink = UTIL_WeaponTimeBase() + 0.1;
}

void CRadio::Precache( void )
{
	PRECACHE_MODEL( "models/v_radio.mdl" );
	PRECACHE_MODEL( "models/w_radio.mdl" );
	PRECACHE_SOUND( "weapons/radio_activate.wav" );
	PRECACHE_SOUND( "weapons/radio_deploy.wav" );
	m_usFireRadio = PRECACHE_EVENT( 1, "events/radio.sc" );
}

int CRadio::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = NULL;
	p->iMaxAmmo1 = -1;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = -1;
	p->iSlot = 4;
	p->iPosition = 11;
	p->iId = m_iId = ACCESSORY_RADIO;
	p->iWeight = 5;
	p->iFlags = 0;
	p->bIsAccessory = TRUE;
	m_iPlayEmptySound = 1;

	return 1;
}

BOOL CRadio::Deploy( void )
{
	return DefaultDeploy( "models/v_radio.mdl", NULL, RADIO_DRAW, "onehanded", UseDecrement() ? 1 : 0 );
}

void CRadio::Holster( int skiplocal )
{
	SetWeaponState( RADIO_DRAW );
}

void CRadio::SetWeaponState( const unsigned short weaponState )
{
	float duration = 0;
	float nextAttack = 0;

	switch ( weaponState )
	{
	case RADIO_IDLE:
		duration = 20;
		nextAttack = 0;
		break;
	case RADIO_DRAW:
		duration = 1;
		nextAttack = 1;
		break;
	case RADIO_HOLSTER:
		duration = 1.266;
		nextAttack = 1.266;
		break;
	case RADIO_USE:
		duration = 2.733;
		nextAttack = 2.733;
		break;
	case RADIO_USE_START:
		duration = 1.166;
		nextAttack = 1.166;
		break;
	case RADIO_USE_LOOP:
		duration = 1.933;
		nextAttack = 1.933;
		break;
	case RADIO_USE_END:
		duration = 1;
		nextAttack = 1;
		break;
	}

	SendWeaponAnim( weaponState, UseDecrement() ? 1 : 0 );
	m_WeaponState = weaponState;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + duration;
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + nextAttack;
}

float CRadio::GetMaxSpeed( void )
{
	float speed = 0;

	switch ( m_WeaponState )
	{
	case RADIO_IDLE:
	case RADIO_DRAW:
	case RADIO_HOLSTER:
		speed = 225;
		break;
	case RADIO_USE:
	case RADIO_USE_START:
	case RADIO_USE_LOOP:
	case RADIO_USE_END:
		speed = 1;
		break;
	}

	return speed;
}

void CRadio::PrimaryAttack( void )
{
	if ( GetWeaponState() == RADIO_IDLE )
	{
		if ( m_pPlayer->m_toolTrigger && m_pPlayer->m_toolTrigger->IsPlayerInPositionUsingProperTool() )
		{
			SetWeaponState( RADIO_USE );

			if ( m_pPlayer && m_pPlayer->m_toolTrigger )
				m_pPlayer->m_toolTrigger->FireUseTarget( m_pPlayer, NULL, USE_SET, 0 );
		}
		else
		{
			hudtextparms_t hudTextParms;
			
			hudTextParms.x = -1;
			hudTextParms.y = 0.01;
			hudTextParms.effect = 0;
			hudTextParms.r1 = 0;
			hudTextParms.g1 = 0;
			hudTextParms.b1 = 255;
			hudTextParms.a1 = 255;
			hudTextParms.r2 = 255;
			hudTextParms.g2 = 255;
			hudTextParms.b2 = 255;
			hudTextParms.a2 = 255;
			hudTextParms.fadeinTime = 0.25;
			hudTextParms.fadeoutTime = 0.25;
			hudTextParms.holdTime = 2;
			hudTextParms.fxTime = 0;
			hudTextParms.channel = 0;
			
			UTIL_HudMessageAll( hudTextParms, "#RADIO_MESSAGE" );
		}
	}
}

void CRadio::SecondaryAttack( void )
{

}

void CRadio::Reload( void )
{

}

void CRadio::WeaponIdle( void )
{
	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	switch ( GetWeaponState() )
	{
	case RADIO_IDLE:
		SetWeaponState( RADIO_IDLE );
		break;
	case RADIO_DRAW:
		SetWeaponState( RADIO_IDLE );
		break;
	case RADIO_USE:
		SetWeaponState( RADIO_IDLE );
		break;
	case RADIO_HOLSTER:
		RetireWeapon();
		break;
	}
}
