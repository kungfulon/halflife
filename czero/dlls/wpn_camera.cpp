#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"
#include "triggers.h"

enum camera_e
{
	CAMERA_IDLE = 0,
	CAMERA_USE = 1,
	CAMERA_DRAW = 2,
	CAMERA_HOLSTER = 3,
};

LINK_ENTITY_TO_CLASS( weapon_camera, CCamera );

void CCamera::Spawn( void )
{
	SET_MODEL( ENT( pev ), "models/w_camera.mdl" );
	pev->frame = 0;
	pev->body = 3;
	pev->sequence = 0;
	pev->framerate = 0;

	pev->classname = MAKE_STRING( "weapon_camera" );
	Precache();
	m_iId = ACCESSORY_CAMERA;
	m_iDefaultAmmo = -1;
	m_iClip = -1;
	m_bIsAccessory = TRUE;

	FallInit();
	pev->nextthink = UTIL_WeaponTimeBase() + 0.1;
}

void CCamera::Precache( void )
{
	PRECACHE_MODEL( "models/v_camera.mdl" );
	PRECACHE_MODEL( "models/w_camera.mdl" );
	PRECACHE_SOUND( "weapons/camera-1.wav" );
	PRECACHE_SOUND( "weapons/camera_clipout.wav" );
	PRECACHE_SOUND( "weapons/camera_clipin.wav" );
	PRECACHE_SOUND( "weapons/camera_sliderelease.wav" );
	PRECACHE_SOUND( "weapons/camera_slidepull.wav" );
	m_usFireCamera = PRECACHE_EVENT( 1, "events/camera.sc" );
}

int CCamera::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = NULL;
	p->iMaxAmmo1 = -1;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 20;
	p->iSlot = 4;
	p->iPosition = 4;
	p->iFlags = 0;
	p->iId = m_iId = ACCESSORY_CAMERA;
	p->iWeight = 5;
	p->bIsAccessory = TRUE;
	m_iPlayEmptySound = 1;

	return 1;
}

BOOL CCamera::Deploy( void )
{
	return DefaultDeploy( "models/v_camera.mdl", NULL, CAMERA_DRAW, "onehanded", UseDecrement() ? 1 : 0 );
}

void CCamera::Holster( int skiplocal )
{
	SetWeaponState( CAMERA_DRAW );
}

void CCamera::SetWeaponState( const unsigned short weaponState )
{
	float duration = 0;
	float nextAttack = 0;

	switch ( weaponState )
	{
	case CAMERA_IDLE:
		duration = 20;
		nextAttack = 0;
		break;
	case CAMERA_USE:
		g_engfuncs.pfnSetClientMaxspeed( m_pPlayer->edict(), 1 );
		duration = 1.794;
		nextAttack = 1.794;
		break;
	case CAMERA_DRAW:
		duration = 1;
		nextAttack = 1;
		break;
	case CAMERA_HOLSTER:
		duration = 0.7;
		nextAttack = 0.7;
		break;
	}

	SendWeaponAnim( weaponState, UseDecrement() ? 1 : 0 );
	m_WeaponState = weaponState;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + duration;
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + nextAttack;
}

float CCamera::GetMaxSpeed( void )
{
	float speed = 0;

	switch ( m_WeaponState )
	{
	case CAMERA_IDLE:
	case CAMERA_DRAW:
	case CAMERA_HOLSTER:
		speed = 225;
		break;
	case CAMERA_USE:
		speed = 1;
		break;
	}

	return speed;
}

void CCamera::PrimaryAttack( void )
{
	if ( GetWeaponState() == CAMERA_IDLE )
	{
		if ( m_pPlayer->m_toolTrigger && m_pPlayer->m_toolTrigger->IsPlayerInPositionUsingProperTool() )
			SetWeaponState( CAMERA_USE );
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
			
			UTIL_HudMessageAll( hudTextParms, "#CAMERA_MESSAGE" );
		}
	}
}

void CCamera::SecondaryAttack( void )
{

}

void CCamera::Reload( void )
{

}

void CCamera::WeaponIdle( void )
{
	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	switch ( GetWeaponState() )
	{
	case CAMERA_IDLE:
		SetWeaponState( CAMERA_IDLE );
		break;
	case CAMERA_USE:
		if ( m_pPlayer->m_toolTrigger )
			m_pPlayer->m_toolTrigger->FireUseTarget( m_pPlayer, NULL, USE_SET, 0 );
		SetWeaponState( CAMERA_IDLE );
#ifndef CLIENT_DLL
		m_pPlayer->ResetMaxSpeed();
#endif
		break;
	case CAMERA_DRAW:
		SetWeaponState( CAMERA_IDLE );
		break;
	case CAMERA_HOLSTER:
		RetireWeapon();
		break;
	}
}
