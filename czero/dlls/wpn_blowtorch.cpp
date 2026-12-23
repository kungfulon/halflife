#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"
#include "entity_state.h"
#include "triggers.h"

enum blowtorch_e
{
	BLOWTORCH_IDLE = 0,
	BLOWTORCH_USE = 1,
	BLOWTORCH_DRAW = 2,
	BLOWTORCH_RELOAD = 3,
	BLOWTORCH_HOLSTER = 4,
};

LINK_ENTITY_TO_CLASS( weapon_blowtorch, CBlowtorch );

void CBlowtorch::Spawn( void )
{
	pev->classname = MAKE_STRING( "weapon_blowtorch" );
	Precache();
	m_iId = ACCESSORY_BLOWTORCH;
	SET_MODEL( ENT( pev ), "models/w_btorch.mdl" );
	m_iDefaultAmmo = -1;
	m_iClip = -1;
	m_bIsAccessory = TRUE;
	m_playFireSound = TRUE;

	FallInit();
}

void CBlowtorch::Restart()
{
	m_playFireSound = TRUE;
}

void CBlowtorch::Precache( void )
{
	PRECACHE_MODEL( "models/v_btorch.mdl" );
	PRECACHE_MODEL( "models/w_btorch.mdl" );
	PRECACHE_MODEL( "sprites/fire.spr" );
	PRECACHE_MODEL( "sprites/lgtning.spr" );
	PRECACHE_SOUND( "weapons/blowtorch-1.wav" );
	m_usFireBlowtorch = PRECACHE_EVENT( 1, "events/blowtorch.sc" );
	m_usIdleBlowtorch = PRECACHE_EVENT( 1, "events/blowtorchidle.sc" );
	m_usHolsterBlowtorch = PRECACHE_EVENT( 1, "events/blowtorchholster.sc" );
}

int CBlowtorch::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = NULL;
	p->iMaxAmmo1 = -1;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = -1;
	p->iSlot = 4;
	p->iPosition = 5;
	p->iFlags = 0;
	p->iId = m_iId = ACCESSORY_BLOWTORCH;
	p->iWeight = 5;
	p->bIsAccessory = TRUE;
	m_iPlayEmptySound = 1;

	return 1;
}

BOOL CBlowtorch::Deploy( void )
{
	return DefaultDeploy( "models/v_btorch.mdl", NULL, BLOWTORCH_DRAW, "onehanded", UseDecrement() ? 1 : 0 );
}

Vector CBlowtorch::Use( void )
{
	m_bDelayFire = true;
	m_iShotsFired++;
	m_flLastFire = gpGlobals->time;

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );
	Vector vecAiming;
	vecAiming = gpGlobals->v_forward;
	Vector vecSrc = m_pPlayer->GetGunPosition();

	m_bDelayFire = false;
	if ( m_playFireSound )
	{
		EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "weapons/blowtorch-1.wav", 1, ATTN_NORM );
		m_playFireSound = FALSE;
	}

	return m_pPlayer->FireBullets3( vecSrc, vecAiming, 0, 64, 2, BULLET_PLAYER_BLOWTORCH, 2, 0.98,
		m_pPlayer->pev, false, m_pPlayer->random_seed );
}

void CBlowtorch::SetWeaponState( const unsigned short weaponState )
{
	float duration = 0;
	float nextAttack = 0;
	Vector direction;

	switch ( weaponState )
	{
	case BLOWTORCH_IDLE:
		m_playFireSound = TRUE;
		STOP_SOUND( ENT( pev ), CHAN_WEAPON, "weapons/blowtorch-1.wav" );
		duration = 20;
		nextAttack = 0;
		break;
	case BLOWTORCH_USE:
		m_pPlayer->m_iWeaponFlash = DIM_GUN_FLASH;
		direction = Use();
		PLAYBACK_EVENT_FULL( 0, m_pPlayer->edict(), m_usFireBlowtorch, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
			direction.x, direction.y, (int)( m_pPlayer->pev->punchangle.x * 100 ), (int)( m_pPlayer->pev->punchangle.y * 100 ), FALSE, FALSE );
		g_engfuncs.pfnSetClientMaxspeed( m_pPlayer->edict(), 1 );
		duration = 0.466;
		nextAttack = 0.066;
		break;
	case BLOWTORCH_RELOAD:
		duration = 4.7;
		nextAttack = 4.7;
		break;
	case BLOWTORCH_DRAW:
		duration = 1;
		nextAttack = 1;
		break;
	case BLOWTORCH_HOLSTER:
		duration = 1.066;
		nextAttack = 1.066;
		break;
	}

	SendWeaponAnim( weaponState, UseDecrement() ? 1 : 0 );
	m_WeaponState = weaponState;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + duration;
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + nextAttack;
}

float CBlowtorch::GetMaxSpeed( void )
{
	float speed = 0;

	switch ( m_WeaponState )
	{
	case BLOWTORCH_IDLE:
	case BLOWTORCH_DRAW:
	case BLOWTORCH_RELOAD:
	case BLOWTORCH_HOLSTER:
		speed = 225;
		break;
	case BLOWTORCH_USE:
		speed = 1;
		break;
	}

	return speed;
}

void CBlowtorch::PrimaryAttack( void )
{
	if ( GetWeaponState() == BLOWTORCH_IDLE || GetWeaponState() == BLOWTORCH_USE )
	{
		if ( m_pPlayer->m_toolTrigger && m_pPlayer->m_toolTrigger->IsPlayerInPositionUsingProperTool() )
			SetWeaponState( BLOWTORCH_USE );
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
			
			UTIL_HudMessageAll( hudTextParms, "#BLOWTORCH_MESSAGE" );
		}
	}
}

void CBlowtorch::SecondaryAttack( void )
{

}

void CBlowtorch::Reload( void )
{

}

void CBlowtorch::Holster( int skiplocal )
{
	PLAYBACK_EVENT_FULL( 0, m_pPlayer->edict(), m_usHolsterBlowtorch, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		0, 0, (int)( m_pPlayer->pev->punchangle.x * 100 ), (int)( m_pPlayer->pev->punchangle.y * 100 ), FALSE, FALSE );
}

void CBlowtorch::WeaponIdle( void )
{
	PLAYBACK_EVENT_FULL( 0, m_pPlayer->edict(), m_usIdleBlowtorch, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		0, 0, (int)( m_pPlayer->pev->punchangle.x * 100 ), (int)( m_pPlayer->pev->punchangle.y * 100 ), FALSE, FALSE );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	switch ( GetWeaponState() )
	{
	case BLOWTORCH_IDLE:
		SetWeaponState( BLOWTORCH_IDLE );
		break;
	case BLOWTORCH_USE:
		SetWeaponState( BLOWTORCH_IDLE );
#ifndef CLIENT_DLL
		m_pPlayer->ResetMaxSpeed();
#endif
		break;
	case BLOWTORCH_DRAW:
		SetWeaponState( BLOWTORCH_IDLE );
		break;
	case BLOWTORCH_RELOAD:
		SetWeaponState( BLOWTORCH_IDLE );
		break;
	case BLOWTORCH_HOLSTER:
		RetireWeapon();
		break;
	}
}
