#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"
#include "triggers.h"

enum briefcase_e
{
	BRIEFCASE_IDLE = 0,
	BRIEFCASE_DRAW = 1,
	BRIEFCASE_HOLSTER = 2,
	BRIEFCASE_USE = 3,
};

LINK_ENTITY_TO_CLASS( weapon_briefcase, CBriefcase );

void CBriefcase::Spawn( void )
{
	SET_MODEL( ENT( pev ), "models/w_briefcase.mdl" );
	pev->frame = 0;
	pev->body = 3;
	pev->sequence = 0;
	pev->framerate = 0;

	pev->classname = MAKE_STRING( "weapon_briefcase" );
	Precache();
	m_iId = ACCESSORY_BRIEFCASE;
	m_iDefaultAmmo = -1;
	m_iClip = -1;
	m_bIsAccessory = TRUE;

	FallInit();
	pev->nextthink = UTIL_WeaponTimeBase() + 0.1;
}

void CBriefcase::Precache( void )
{
	PRECACHE_MODEL( "models/v_briefcase.mdl" );
	PRECACHE_MODEL( "models/w_briefcase.mdl" );
	PRECACHE_SOUND( "weapons/briefcase_use.wav" );
	PRECACHE_SOUND( "weapons/briefcase_deploy.wav" );
	m_usFireBriefcase = PRECACHE_EVENT( 1, "events/briefcase.sc" );
}

int CBriefcase::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = NULL;
	p->iMaxAmmo1 = -1;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = -1;
	p->iSlot = 4;
	p->iPosition = 8;
	p->iId = m_iId = ACCESSORY_BRIEFCASE;
	p->iWeight = 5;
	p->iFlags = 0;
	p->bIsAccessory = TRUE;
	m_iPlayEmptySound = 1;

	return 1;
}

BOOL CBriefcase::Deploy( void )
{
	int originalIncog = m_pPlayer->m_iIncognito;
	BOOL returnVal = DefaultDeploy( "models/v_briefcase.mdl", NULL, BRIEFCASE_DRAW, "onehanded", UseDecrement() ? 1 : 0 );
	m_pPlayer->m_iIncognito = originalIncog;
	return returnVal;
}

void CBriefcase::Holster( int skiplocal )
{
	SetWeaponState( BRIEFCASE_DRAW );
}

void CBriefcase::SetWeaponState( const unsigned short weaponState )
{
	float duration = 0;
	float nextAttack = 0;

	switch ( weaponState )
	{
	case BRIEFCASE_IDLE:
		duration = 20;
		nextAttack = 0;
		break;
	case BRIEFCASE_DRAW:
		duration = 0.833;
		nextAttack = 0.833;
		break;
	case BRIEFCASE_HOLSTER:
		duration = 0.533;
		nextAttack = 0.533;
		break;
	case BRIEFCASE_USE:
		PLAYBACK_EVENT_FULL( 0, m_pPlayer->edict(), m_usFireBriefcase, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
			0, 0, (int)m_pPlayer->GetGunPosition().x, (int)m_pPlayer->GetGunPosition().y, (int)m_pPlayer->GetGunPosition().z, FALSE );
		g_engfuncs.pfnSetClientMaxspeed( m_pPlayer->edict(), 1 );
		duration = 5.733;
		nextAttack = 5.733;
		break;
	}

	SendWeaponAnim( weaponState, UseDecrement() ? 1 : 0 );
	m_WeaponState = weaponState;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + duration;
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + nextAttack;
}

float CBriefcase::GetMaxSpeed( void )
{
	float speed = 0;

	switch ( m_WeaponState )
	{
	case BRIEFCASE_IDLE:
	case BRIEFCASE_DRAW:
	case BRIEFCASE_HOLSTER:
		speed = 225;
		break;
	case BRIEFCASE_USE:
		speed = 1;
		break;
	}

	return speed;
}

void CBriefcase::PrimaryAttack( void )
{
	if ( GetWeaponState() == BRIEFCASE_IDLE )
	{
		if ( m_pPlayer->m_toolTrigger && m_pPlayer->m_toolTrigger->IsPlayerInPositionUsingProperTool() )
		{
			SetWeaponState( BRIEFCASE_USE );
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
			
			UTIL_HudMessageAll( hudTextParms, "#BRIEFCASE_MESSAGE" );
		}
	}
}

void CBriefcase::SecondaryAttack( void )
{

}

void CBriefcase::Reload( void )
{

}

void CBriefcase::WeaponIdle( void )
{
	switch ( GetWeaponState() )
	{
	case BRIEFCASE_IDLE:
		if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
			return;
		SetWeaponState( BRIEFCASE_IDLE );
		break;
	case BRIEFCASE_DRAW:
		if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
			return;
		SetWeaponState( BRIEFCASE_IDLE );
		break;
	case BRIEFCASE_HOLSTER:
		if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
			return;
		RetireWeapon();
		break;
	case BRIEFCASE_USE:
		if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
			return;
		if ( m_pPlayer->m_toolTrigger )
			m_pPlayer->m_toolTrigger->FireUseTarget( m_pPlayer, NULL, USE_SET, 0 );
		RetireWeapon();
		m_pPlayer->m_iAccessoryBits &= ~( 1 << ACCESSORY_BRIEFCASE );
		DestroyItem();
#ifndef CLIENT_DLL
		m_pPlayer->ResetMaxSpeed();
#endif
		break;
	}
}
