#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum laws_e
{
	LAWS_IDLE = 0,
	LAWS_DRAW = 1,
	LAWS_SHOOT = 2,
	LAWS_HOLSTER = 3,
};

LINK_ENTITY_TO_CLASS( weapon_laws, CLaws );

#ifndef CLIENT_DLL
LINK_ENTITY_TO_CLASS( laws_rocket, CLawsRocket );

CLawsRocket *CLawsRocket::CreateLawsRocket( Vector vecOrigin, Vector vecAngles, CBaseEntity *pOwner, CLaws *pLauncher )
{
	CLawsRocket *pRocket = GetClassPtr( (CLawsRocket *)NULL );

	UTIL_SetOrigin( pRocket->pev, vecOrigin );
	pRocket->pev->angles = vecAngles;
	pRocket->Spawn();
	pRocket->SetTouch( &CLawsRocket::RocketTouch );

	pRocket->m_pLauncher = pLauncher;// remember what launcher fired me.
	pRocket->pev->owner = pOwner->edict();

	return pRocket;
}

void CLawsRocket::Spawn( void )
{
	Precache( );

	pev->movetype = MOVETYPE_BOUNCE;
	pev->solid = SOLID_BBOX;

	SET_MODEL(ENT(pev), "models/lawrocket.mdl");
	UTIL_SetSize(pev, Vector( 0, 0, 0), Vector(0, 0, 0));
	UTIL_SetOrigin( pev, pev->origin );

	pev->classname = MAKE_STRING("laws_rocket");

	SetThink( &CLawsRocket::IgniteThink );
	SetTouch( &CLawsRocket::ExplodeTouch );

	pev->angles.x -= 30;
	UTIL_MakeVectors( pev->angles );
	pev->angles.x = -(pev->angles.x + 30);

	pev->velocity = gpGlobals->v_forward * 250;
	pev->gravity = 0.5;

	pev->nextthink = gpGlobals->time;

	pev->dmg = 125;
}

void CLawsRocket::RocketTouch( CBaseEntity *pOther )
{
	STOP_SOUND( edict(), CHAN_VOICE, "weapons/rocket1.wav" );
	SetThink( &CGrenade::Detonate3 );
}

void CLawsRocket::Precache( void )
{
	PRECACHE_MODEL("models/lawrocket.mdl");
	m_iTrail = PRECACHE_MODEL("sprites/smoke.spr");
	PRECACHE_SOUND ("weapons/rocket1.wav");
}

void CLawsRocket::IgniteThink( void  )
{

	pev->movetype = MOVETYPE_FLY;
	pev->effects |= EF_LIGHT;

	EMIT_SOUND( ENT(pev), CHAN_VOICE, "weapons/rocket1.wav", 1, 0.5 );

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );

		WRITE_BYTE( TE_BEAMFOLLOW );
		WRITE_SHORT(entindex());	// entity
		WRITE_SHORT(m_iTrail );	// model
		WRITE_BYTE( 40 ); // life
		WRITE_BYTE( 5 );  // width
		WRITE_BYTE( 224 );   // r, g, b
		WRITE_BYTE( 224 );   // r, g, b
		WRITE_BYTE( 255 );   // r, g, b
		WRITE_BYTE( 255 );	// brightness

	MESSAGE_END();  // move PHS/PVS data sending into here (SEND_ALL, SEND_PVS, SEND_PHS)

	m_flIgniteTime = gpGlobals->time;

	SetThink( &CLawsRocket::FollowThink );
	pev->nextthink = gpGlobals->time + 0.1;
}

void CLawsRocket::FollowThink( void  )
{
	CBaseEntity *pOther = NULL;
	Vector vecTarget;
	Vector vecDir;
	float flDist, flMax, flDot;
	TraceResult tr;

	UTIL_MakeAimVectors( pev->angles );

	vecTarget = gpGlobals->v_forward;
	flMax = 4096;

	pev->angles = UTIL_VecToAngles( vecTarget );

	float flSpeed = pev->velocity.Length();
	if (gpGlobals->time - m_flIgniteTime < 1.0)
	{
		pev->velocity = pev->velocity * 0.2 + vecTarget * (flSpeed * 0.8 + 400);
		if (pev->waterlevel == 3)
		{

			if (pev->velocity.Length() > 300)
			{
				pev->velocity = pev->velocity.Normalize() * 300;
			}
			UTIL_BubbleTrail( pev->origin - pev->velocity * 0.1, pev->origin, 4 );
		}
		else
		{
			if (pev->velocity.Length() > 2000)
			{
				pev->velocity = pev->velocity.Normalize() * 2000;
			}
		}
	}
	else
	{
		if (pev->effects & EF_LIGHT)
		{
			pev->effects = 0;
			STOP_SOUND( ENT(pev), CHAN_VOICE, "weapons/rocket1.wav" );
		}
		pev->velocity = pev->velocity * 0.2 + vecTarget * flSpeed * 0.798;
		if (pev->waterlevel == 0 && pev->velocity.Length() < 1500)
		{
			Detonate( );
		}
	}

	pev->nextthink = gpGlobals->time + 0.1;
}
#endif

void CLaws::Spawn( void )
{
	SET_MODEL( ENT( pev ), "models/w_law.mdl" );
	pev->frame = 0;
	pev->body = 3;
	pev->sequence = 0;
	pev->framerate = 0;

	pev->classname = MAKE_STRING( "weapon_laws" );
	Precache();
	m_iId = ACCESSORY_LAWS;
	m_iDefaultAmmo = 1;
	m_iClip = -1;
	m_bIsAccessory = TRUE;

	FallInit();
	pev->nextthink = UTIL_WeaponTimeBase() + 0.1;
}

void CLaws::Precache( void )
{
	PRECACHE_MODEL( "models/w_law.mdl" );
	PRECACHE_MODEL( "models/v_law.mdl" );
	PRECACHE_SOUND( "items/9mmclip1.wav" );
	UTIL_PrecacheOther( "laws_rocket" );
	PRECACHE_SOUND( "weapons/rocketfire1.wav" );
	PRECACHE_SOUND( "weapons/glauncher.wav" );
	m_usFireLaws = PRECACHE_EVENT( 1, "events/laws.sc" );
}

int CLaws::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "66mm";
	p->iMaxAmmo1 = 1;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = 0;
	p->iSlot = 4;
	p->iPosition = 7;
	p->iFlags = 24;
	p->iId = m_iId = ACCESSORY_LAWS;
	p->iWeight = 2;
	p->bIsAccessory = TRUE;
	m_iPlayEmptySound = 1;

	return 1;
}

BOOL CLaws::Deploy( void )
{
	const unsigned short returnValue = DefaultDeploy( "models/v_law.mdl", NULL, LAWS_DRAW, "laws", UseDecrement() ? 1 : 0 );
	SetWeaponState( LAWS_DRAW );
	return returnValue;
}

void CLaws::Holster( int skiplocal )
{
	SetWeaponState( LAWS_DRAW );
}

void CLaws::SetWeaponState( const unsigned short weaponState )
{
	float duration = 0;
	float nextAttack = 0;

	switch ( weaponState )
	{
	case LAWS_IDLE:
		duration = 20;
		nextAttack = 0;
		break;
	case LAWS_DRAW:
		duration = 3.266;
		nextAttack = 3.266;
		break;
	case LAWS_SHOOT:
		duration = 1.1;
		nextAttack = 1.1;
		break;
	case LAWS_HOLSTER:
		duration = 1.666;
		nextAttack = 1.666;
		break;
	}

	SendWeaponAnim( weaponState, UseDecrement() ? 1 : 0 );
	m_WeaponState = weaponState;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + duration;
	m_pPlayer->m_flNextAttack = nextAttack;
}

void CLaws::PrimaryAttack( void )
{
	if ( GetWeaponState() != LAWS_IDLE )
		return;

	SetWeaponState( LAWS_SHOOT );
	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;

#ifndef CLIENT_DLL
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	Vector vecSrc = m_pPlayer->GetGunPosition() + gpGlobals->v_forward * 16 + gpGlobals->v_right * 8 + gpGlobals->v_up * -8;
	CLawsRocket *pRocket = CLawsRocket::CreateLawsRocket( vecSrc, m_pPlayer->pev->v_angle, m_pPlayer, this );

	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	pRocket->pev->velocity = pRocket->pev->velocity + gpGlobals->v_forward * DotProduct( m_pPlayer->pev->velocity, gpGlobals->v_forward );
#endif

	PLAYBACK_EVENT( 0, m_pPlayer->edict(), m_usFireLaws );
	m_pPlayer->m_rgAmmo[m_pPlayer->GetAmmoIndex( "66mm" )] = 0;
	m_pPlayer->m_iAccessoryBits &= ~( 1 << ACCESSORY_LAWS );
}

void CLaws::SecondaryAttack( void )
{

}

void CLaws::WeaponIdle( void )
{
	if ( m_flTimeWeaponIdle > gpGlobals->time )
		return;

	switch ( GetWeaponState() )
	{
	case LAWS_IDLE:
		SetWeaponState( LAWS_IDLE );
		break;
	case LAWS_DRAW:
		SetWeaponState( LAWS_IDLE );
		break;
	case LAWS_SHOOT:
		SetWeaponState( LAWS_HOLSTER );
		break;
	case LAWS_HOLSTER:
		RetireWeapon();
		DestroyItem();
		break;
	}
}
