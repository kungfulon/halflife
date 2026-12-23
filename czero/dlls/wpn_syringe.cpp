#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum syringe_e
{
	SYRINGE_IDLE = 0,
	SYRINGE_USE = 1,
	SYRINGE_DRAW = 2,
	SYRINGE_DISCARD = 3,
	SYRINGE_HOLSTER = 4,
};

void CSyringe::Spawn( void )
{
	SET_MODEL( ENT( pev ), "models/w_syringegun.mdl" );
	pev->frame = 0;
	pev->body = 3;
	pev->sequence = 0;
	pev->framerate = 0;

	pev->classname = MAKE_STRING( "weapon_syringe" );
	Precache();
	m_iId = ACCESSORY_SYRINGE;
	m_iDefaultAmmo = 3;
	m_iClip = -1;
	m_bIsAccessory = TRUE;

	FallInit();
	pev->nextthink = UTIL_WeaponTimeBase() + 0.1;
}

void CSyringe::Precache( void )
{
	PRECACHE_MODEL( "models/v_syringegun.mdl" );
	PRECACHE_MODEL( "models/w_syringegun.mdl" );
	m_usFireSyringe = PRECACHE_EVENT( 1, "events/syringe.sc" );
}

int CSyringe::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "syringe";
	p->iMaxAmmo1 = 3;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 3;
	p->iSlot = 4;
	p->iPosition = 10;
	p->iId = m_iId = ACCESSORY_SYRINGE;
	p->iWeight = 2;
	p->iFlags = 0;
	p->bIsAccessory = TRUE;
	m_iPlayEmptySound = 1;

	return 1;
}

BOOL CSyringe::Deploy( void )
{
	return DefaultDeploy( "models/v_syringegun.mdl", NULL, SYRINGE_DRAW, "syringe", UseDecrement() ? 1 : 0 );
}

void CSyringe::Holster( int skiplocal )
{
	SetWeaponState( SYRINGE_DRAW );
}

CBaseEntity * CSyringe::FindInjectionTarget( void )
{
	Vector traceStartPoint = m_pPlayer->GetGunPosition() + gpGlobals->v_forward * 12;
	Vector traceEndPoint = traceStartPoint + gpGlobals->v_forward * 36;

	TraceResult traceResult;
	traceResult.pHit = NULL;
	UTIL_TraceLine( traceStartPoint, traceEndPoint, dont_ignore_monsters, m_pPlayer->edict(), &traceResult );
	CBaseMonster *monster = GetMonsterPointer( traceResult.pHit );
	if ( monster && monster->HasHealthModifier() )
		return monster;

	return NULL;
}

void CSyringe::Inject( CBaseEntity *entity )
{
	PLAYBACK_EVENT_FULL( 0, m_pPlayer->edict(), m_usFireSyringe, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		0, 0, (int)m_pPlayer->GetGunPosition().x, (int)m_pPlayer->GetGunPosition().y, (int)m_pPlayer->GetGunPosition().z, FALSE );
#ifndef CLIENT_DLL
	entity->Use( m_pPlayer, m_pPlayer, USE_SET, 1 );
	m_pPlayer->m_rgAmmo[m_pPlayer->GetAmmoIndex( "syringe" )]--;
#endif
}

void CSyringe::SetWeaponState( const unsigned short weaponState )
{
	float duration = 0;
	float nextAttack = 0;

	switch ( weaponState )
	{
	case SYRINGE_IDLE:
		duration = 20;
		nextAttack = 0;
		break;
	case SYRINGE_USE:
		g_engfuncs.pfnSetClientMaxspeed( m_pPlayer->edict(), 1 );
		duration = 2.9;
		nextAttack = 2.9;
		break;
	case SYRINGE_DRAW:
		duration = 1.033;
		nextAttack = 1.033;
		break;
	case SYRINGE_DISCARD:
		duration = 0.766;
		nextAttack = 0.766;
		break;
	case SYRINGE_HOLSTER:
		duration = 0.766;
		nextAttack = 0.766;
		break;
	}

	SendWeaponAnim( weaponState, UseDecrement() ? 1 : 0 );
	m_WeaponState = weaponState;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + duration;
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + nextAttack;
}

float CSyringe::GetMaxSpeed( void )
{
	float speed = 0;

	switch ( m_WeaponState )
	{
	case SYRINGE_IDLE:
	case SYRINGE_DRAW:
	case SYRINGE_DISCARD:
	case SYRINGE_HOLSTER:
		speed = 225;
		break;
	case SYRINGE_USE:
		speed = 1;
		break;
	}

	return speed;
}

void CSyringe::PrimaryAttack( void )
{
	if ( GetWeaponState() == SYRINGE_IDLE )
	{
		CBaseEntity *entity = FindInjectionTarget();
		if ( entity )
		{
			Inject( entity );
			SetWeaponState( SYRINGE_USE );
		}
	}
}

void CSyringe::WeaponIdle( void )
{
	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	switch ( GetWeaponState() )
	{
	case SYRINGE_IDLE:
		SetWeaponState( SYRINGE_IDLE );
		break;
	case SYRINGE_USE:
		if ( m_pPlayer->m_rgAmmo[m_pPlayer->GetAmmoIndex( "syringe" )] <= 0 )
			RetireWeapon();
		else
			SetWeaponState( SYRINGE_IDLE );
#ifndef CLIENT_DLL
		m_pPlayer->ResetMaxSpeed();
#endif
		break;
	case SYRINGE_DRAW:
		SetWeaponState( SYRINGE_IDLE );
		break;
	case SYRINGE_DISCARD:
		RetireWeapon();
		break;
	case SYRINGE_HOLSTER:
		RetireWeapon();
		break;
	}
}
