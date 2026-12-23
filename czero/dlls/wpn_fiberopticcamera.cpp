#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"
#include "triggers.h"

enum fiberopticcamera_e
{
	FIBER_OPTIC_CAMERA_IDLE = 0,
	FIBER_OPTIC_CAMERA_DRAW = 1,
	FIBER_OPTIC_CAMERA_USE = 2,
	FIBER_OPTIC_CAMERA_IN_USE = 3,
};

LINK_ENTITY_TO_CLASS( weapon_fiberopticcamera, CFiberOpticCamera );

#ifndef CLIENT_DLL
TYPEDESCRIPTION CFiberOpticCamera::m_SaveData[] =
{
	DEFINE_FIELD( CFiberOpticCamera, m_bIsZoomed, FIELD_BOOLEAN ),
};

IMPLEMENT_SAVERESTORE( CFiberOpticCamera, CBasePlayerWeapon )
#endif

void CFiberOpticCamera::Spawn( void )
{
	SET_MODEL( ENT( pev ), "models/w_focamera.mdl" );
	pev->frame = 0;
	pev->body = 3;
	pev->sequence = 0;
	pev->framerate = 0;

	pev->classname = MAKE_STRING( "weapon_fiberopticcamera" );
	Precache();
	m_iId = ACCESSORY_FIBEROPTICCAMERA;
	m_iDefaultAmmo = -1;
	m_iClip = -1;
	m_bIsAccessory = TRUE;

	FallInit();
}

void CFiberOpticCamera::Precache( void )
{
	PRECACHE_MODEL( "models/p_focamera.mdl" );
	PRECACHE_MODEL( "models/v_focamera.mdl" );
	PRECACHE_MODEL( "models/v_nothing.mdl" );
	PRECACHE_MODEL( "models/w_focamera.mdl" );
	PRECACHE_SOUND( "weapons/camera-1.wav" );
	PRECACHE_SOUND( "weapons/camera_clipout.wav" );
	PRECACHE_SOUND( "weapons/camera_clipin.wav" );
	PRECACHE_SOUND( "weapons/camera_sliderelease.wav" );
	PRECACHE_SOUND( "weapons/camera_slidepull.wav" );
	m_usFireFiberOpticCamera = PRECACHE_EVENT( 1, "events/fiberopticcamera.sc" );
}

int CFiberOpticCamera::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = NULL;
	p->iMaxAmmo1 = -1;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = -1;
	p->iSlot = 4;
	p->iPosition = 12;
	p->iId = m_iId = ACCESSORY_FIBEROPTICCAMERA;
	p->iWeight = 5;
	p->iFlags = 0;
	p->bIsAccessory = TRUE;
	m_iPlayEmptySound = 1;

	return 1;
}

BOOL CFiberOpticCamera::Deploy( void )
{
	return DefaultDeploy( "models/v_focamera.mdl", "models/p_focamera.mdl", FIBER_OPTIC_CAMERA_DRAW, "onehanded", UseDecrement() ? 1 : 0 );
}

void CFiberOpticCamera::Holster( int skiplocal )
{
	m_pPlayer->m_iFOV = 90;
	if ( GetWeaponState() == FIBER_OPTIC_CAMERA_IN_USE && m_pPlayer->m_toolTrigger )
		m_pPlayer->m_toolTrigger->FireUseTarget( m_pPlayer, NULL, USE_SET, 0 );
	m_pPlayer->pev->iuser3 = 0;
	SetWeaponState( FIBER_OPTIC_CAMERA_DRAW );
}

void CFiberOpticCamera::SetWeaponState( const unsigned short weaponState )
{
	float duration = 0;
	float nextAttack = 0;

	switch ( weaponState )
	{
	case FIBER_OPTIC_CAMERA_IDLE:
		m_pPlayer->m_iFOV = 90;
		m_pPlayer->ResetMaxSpeed();
		m_pPlayer->pev->iuser3 = 0;
		DefaultDeploy( "models/v_focamera.mdl", "models/p_focamera.mdl", FIBER_OPTIC_CAMERA_DRAW, "onehanded", UseDecrement() ? 1 : 0 );
		duration = 20;
		nextAttack = 0;
		break;
	case FIBER_OPTIC_CAMERA_USE:
		m_pPlayer->SetMaxSpeed( 1 );
		duration = 1.166;
		nextAttack = 1.166;
		break;
	case FIBER_OPTIC_CAMERA_IN_USE:
		m_bIsZoomed = FALSE;
		if ( m_pPlayer->m_toolTrigger )
		{
			DefaultDeploy( "models/v_nothing.mdl", "models/v_nothing.mdl", 0, "onehanded", UseDecrement() ? 1 : 0 );
			m_pPlayer->m_toolTrigger->FireUseTarget( m_pPlayer, NULL, USE_SET, 0 );
		}
		m_pPlayer->m_iFOV = 120;
		duration = 20;
		nextAttack = 0.1;
		break;
	case FIBER_OPTIC_CAMERA_DRAW:
		duration = 1;
		nextAttack = 1;
		break;
	}

	SendWeaponAnim( weaponState, UseDecrement() ? 1 : 0 );
	m_WeaponState = weaponState;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + duration;
	m_pPlayer->m_flNextAttack = nextAttack;
}

float CFiberOpticCamera::GetMaxSpeed( void )
{
	float speed = 0;

	switch ( m_WeaponState )
	{
	case FIBER_OPTIC_CAMERA_IDLE:
	case FIBER_OPTIC_CAMERA_DRAW:
		speed = 225;
		break;
	case FIBER_OPTIC_CAMERA_USE:
	case FIBER_OPTIC_CAMERA_IN_USE:
		speed = 1;
		break;
	}

	return speed;
}

void CFiberOpticCamera::PrimaryAttack( void )
{
	switch ( GetWeaponState() )
	{
	case FIBER_OPTIC_CAMERA_IDLE:
		if ( m_pPlayer->m_toolTrigger && m_pPlayer->m_toolTrigger->IsPlayerInPositionUsingProperTool() )
		{
			SetWeaponState( FIBER_OPTIC_CAMERA_USE );
			m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.2;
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
			
			UTIL_HudMessageAll( hudTextParms, "#FIBERCAMERA_MESSAGE" );
		}
		break;
	case FIBER_OPTIC_CAMERA_IN_USE:
		if ( m_pPlayer->m_toolTrigger )
			m_pPlayer->m_toolTrigger->FireUseTarget( m_pPlayer, NULL, USE_SET, 0 );
		SetWeaponState( FIBER_OPTIC_CAMERA_IDLE );
		m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.2;
		break;
	}
}

void CFiberOpticCamera::SecondaryAttack( void )
{
	if ( GetWeaponState() != FIBER_OPTIC_CAMERA_IN_USE )
		return;

	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.2;
	if ( m_bIsZoomed )
	{
		m_bIsZoomed = FALSE;
		m_pPlayer->m_iFOV = 120;
	}
	else
	{
		m_bIsZoomed = TRUE;
		m_pPlayer->m_iFOV = 60;
	}
}

void CFiberOpticCamera::Reload( void )
{

}

void CFiberOpticCamera::WeaponIdle( void )
{
	switch ( GetWeaponState() )
	{
	case FIBER_OPTIC_CAMERA_USE:
		if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
			return;
		m_pPlayer->pev->iuser3 = 1;
		m_pPlayer->pev->flags |= FL_DUCKING;
		SetWeaponState( FIBER_OPTIC_CAMERA_IN_USE );
		break;
	case FIBER_OPTIC_CAMERA_IDLE:
		if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
			return;
		SetWeaponState( FIBER_OPTIC_CAMERA_IDLE );
		break;
	case FIBER_OPTIC_CAMERA_DRAW:
		if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
			return;
		SetWeaponState( FIBER_OPTIC_CAMERA_IDLE );
		break;
	}
}
