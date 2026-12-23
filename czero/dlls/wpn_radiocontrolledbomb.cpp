#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "event_flags.h"
#include "triggers.h"

enum radiocontrolledbomb_e
{
	RADIO_CONTROLLED_BOMB_IDLE_BOMB = 0,
	RADIO_CONTROLLED_BOMB_IDLE_DETONATOR = 1,
	RADIO_CONTROLLED_BOMB_DRAW_BOMB = 2,
	RADIO_CONTROLLED_BOMB_DRAW_DETONATOR = 3,
	RADIO_CONTROLLED_BOMB_HOLSTER_BOMB = 4,
	RADIO_CONTROLLED_BOMB_HOLSTER_DETONATOR = 5,
	RADIO_CONTROLLED_BOMB_PLANT = 6,
	RADIO_CONTROLLED_BOMB_DETONATE = 7,
};

#ifndef CLIENT_DLL
LINK_ENTITY_TO_CLASS( bomb, CBomb );

CBomb *CBomb::CreateBomb( Vector vecOrigin, Vector vecAngles, CBaseEntity *pOwner )
{
	CBomb *pRocket = GetClassPtr( (CBomb *)NULL );
	CBasePlayer *player = pOwner->IsPlayer() ? (CBasePlayer *)pOwner : NULL;
	CBaseEntity *bombloc;

	if ( !player || !player->m_toolTrigger )
		return NULL;

	bombloc = player->m_toolTrigger->GetRCBombTarget();
	if ( !bombloc )
	{
		UTIL_SetOrigin( pRocket->pev, vecOrigin );
		pRocket->pev->angles = vecAngles;
		pRocket->Spawn();
		pRocket->SetTouch( &CBomb::BombTouch );
		pRocket->pev->owner = pOwner->edict();
	}
	else
	{
		pRocket->Spawn();
		pRocket->SetTouch( NULL );
		pRocket->pev->owner = pOwner->edict();
		pRocket->pev->movetype = MOVETYPE_FLY;
		pRocket->pev->angles = bombloc->pev->angles;
		pRocket->pev->origin = bombloc->pev->origin;
		bombloc->SUB_Remove();
	}

	return pRocket;
}

void CBomb::Spawn( void )
{
	Precache();
	pev->movetype = MOVETYPE_TOSS;
	pev->solid = SOLID_BBOX;
	SET_MODEL( ENT( pev ), "models/w_rcontrolbomb_bomb.mdl" );
	UTIL_SetSize( pev, Vector( -6, -6, 0 ), Vector( 6, 6, 4 ) );
	pev->classname = MAKE_STRING( "bomb" );

	SetThink( &CBomb::BombThink );
	SetTouch( &CBomb::BombTouch );
	UTIL_MakeVectors( pev->angles );
	pev->origin.x += gpGlobals->v_forward.x * 4.0;
	pev->origin.y += gpGlobals->v_forward.y * 4.0;
	pev->origin.z += gpGlobals->v_forward.z * 4.0;
	pev->origin.z -= 16;
	UTIL_SetOrigin( pev, pev->origin );
	pev->angles.x = 0;
	pev->angles.y = 0;
	pev->angles.z = 0;
	pev->gravity = 1;
	pev->nextthink = gpGlobals->time;
	pev->dmg = 100;
}

void CBomb::BombThink( void )
{
}

void CBomb::BombTouch( CBaseEntity *pOther )
{
	BounceSound();
}

void CBomb::Precache( void )
{
	PRECACHE_MODEL( "models/w_rcontrolbomb_bomb.mdl" );
}
#endif

LINK_ENTITY_TO_CLASS( weapon_radiocontrolledbomb, CRadioControlledBomb );

#ifndef CLIENT_DLL
TYPEDESCRIPTION CRadioControlledBomb::m_SaveData[] =
{
	DEFINE_ARRAY( CRadioControlledBomb, m_BombList, FIELD_CLASSPTR, 20 ),
};

IMPLEMENT_SAVERESTORE( CRadioControlledBomb, CBasePlayerWeapon )
#endif

CRadioControlledBomb::CRadioControlledBomb()
{
	ClearBombArray();
}

void CRadioControlledBomb::ClearBombArray( void )
{
	for ( int i = 0; i < 20; ++i )
		m_BombList[i] = NULL;
}

BOOL CRadioControlledBomb::BombArrayIsEmpty( void )
{
	for ( int i = 0; i < 20; ++i )
	{
		if ( m_BombList[i] )
			return FALSE;
	}
	return TRUE;
}

BOOL CRadioControlledBomb::AddToBombArray( CBomb *bomb )
{
	if ( !bomb )
		return FALSE;

	for ( int i = 0; i < 20; ++i )
	{
		if ( !m_BombList[i] )
		{
			m_BombList[i] = bomb;
			return TRUE;
		}
	}
	return FALSE;
}

void CRadioControlledBomb::Spawn( void )
{
	SET_MODEL( ENT( pev ), "models/w_rcontrolbomb.mdl" );
	pev->frame = 0;
	pev->body = 3;
	pev->sequence = 0;
	pev->framerate = 0;
	pev->classname = MAKE_STRING( "weapon_radiocontrolledbomb" );
	Precache();
	m_iId = ACCESSORY_RADIOCONTROLLEDBOMB;
	m_iDefaultAmmo = 5;

	if ( pev->targetname )
	{
		pev->effects |= EF_NODRAW;
		DROP_TO_FLOOR( ENT( pev ) );
	}
	else
	{
		m_bIsAccessory = TRUE;
		FallInit();
		SetThink( &CBasePlayerItem::FallThink );
		pev->nextthink = UTIL_WeaponTimeBase() + 0.1;
	}
}

void CRadioControlledBomb::Precache( void )
{
	PRECACHE_MODEL( "models/v_rcontrolbomb.mdl" );
	PRECACHE_MODEL( "models/w_rcontrolbomb.mdl" );
	UTIL_PrecacheOther( "bomb" );
	PRECACHE_SOUND( "weapons/rc_detonate.wav" );
	PRECACHE_SOUND( "weapons/rc_draw_detonator.wav" );
}

int CRadioControlledBomb::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "bomb";
	p->iMaxAmmo1 = 5;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = -1;
	p->iSlot = 4;
	p->iPosition = 6;
	p->iId = m_iId = ACCESSORY_RADIOCONTROLLEDBOMB;
	p->iWeight = 3;
	p->iFlags = 24;
	p->bIsAccessory = TRUE;
	m_iPlayEmptySound = 1;

	return 1;
}

BOOL CRadioControlledBomb::Deploy( void )
{
	if ( !BombArrayIsEmpty() )
	{
		SetWeaponState( RADIO_CONTROLLED_BOMB_IDLE_DETONATOR );
		return DefaultDeploy( "models/v_rcontrolbomb.mdl", NULL, RADIO_CONTROLLED_BOMB_DRAW_DETONATOR, "radiocontrolledbomb", UseDecrement() ? 1 : 0 );
	}
	return DefaultDeploy( "models/v_rcontrolbomb.mdl", NULL, RADIO_CONTROLLED_BOMB_DRAW_BOMB, "radiocontrolledbomb", UseDecrement() ? 1 : 0 );
}

BOOL CRadioControlledBomb::PlantBomb( void )
{
#ifndef CLIENT_DLL
	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	Vector vecSrc = m_pPlayer->GetGunPosition() + gpGlobals->v_forward * 16 + gpGlobals->v_right * 8 + gpGlobals->v_up * -8;
	CBomb *bomb = CBomb::CreateBomb( vecSrc, m_pPlayer->pev->v_angle, m_pPlayer );
	if ( !bomb )
		return FALSE;

	AddToBombArray( bomb );
	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	m_pPlayer->m_rgAmmo[m_pPlayer->GetAmmoIndex( "bomb" )]--;
#endif
	if ( m_pPlayer->m_toolTrigger )
		m_pPlayer->m_toolTrigger->FireUseTarget( m_pPlayer, NULL, USE_SET, 0 );
	return TRUE;
}

void CRadioControlledBomb::DetonateBombs( void )
{
#ifndef CLIENT_DLL
	for ( int i = 0; i < 20; ++i )
	{
		if ( m_BombList[i] )
		{
			m_BombList[i]->SetThink( &CGrenade::Detonate3 );
			m_BombList[i]->pev->nextthink = gpGlobals->time + 0.1;
		}
	}
	ClearBombArray();
#endif
}

void CRadioControlledBomb::SetWeaponState( const unsigned short weaponState )
{
	float duration = 0;
	float nextAttack = 0;

	switch ( weaponState )
	{
	case RADIO_CONTROLLED_BOMB_IDLE_BOMB:
		duration = 20;
		nextAttack = 0;
		break;
	case RADIO_CONTROLLED_BOMB_IDLE_DETONATOR:
		duration = 20;
		nextAttack = 0;
		break;
	case RADIO_CONTROLLED_BOMB_DRAW_BOMB:
		duration = 1;
		nextAttack = 1;
		break;
	case RADIO_CONTROLLED_BOMB_DRAW_DETONATOR:
		duration = 1.333;
		nextAttack = 1.333;
		break;
	case RADIO_CONTROLLED_BOMB_HOLSTER_BOMB:
		duration = 0.666;
		nextAttack = 0.666;
		break;
	case RADIO_CONTROLLED_BOMB_HOLSTER_DETONATOR:
		duration = 1.2;
		nextAttack = 1.2;
		break;
	case RADIO_CONTROLLED_BOMB_PLANT:
		duration = 1.06;
		nextAttack = 1.06;
		break;
	case RADIO_CONTROLLED_BOMB_DETONATE:
		if ( BombArrayIsEmpty() )
		{
			PlayEmptySound();
			return;
		}
		duration = 1.5;
		nextAttack = 1.5;
		break;
	}

	SendWeaponAnim( weaponState, UseDecrement() ? 1 : 0 );
	m_WeaponState = weaponState;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + duration;
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + nextAttack;
}

float CRadioControlledBomb::GetMaxSpeed( void )
{
	float speed = 0;

	switch ( m_WeaponState )
	{
	case RADIO_CONTROLLED_BOMB_IDLE_BOMB:
	case RADIO_CONTROLLED_BOMB_IDLE_DETONATOR:
	case RADIO_CONTROLLED_BOMB_DRAW_BOMB:
	case RADIO_CONTROLLED_BOMB_DRAW_DETONATOR:
	case RADIO_CONTROLLED_BOMB_HOLSTER_BOMB:
	case RADIO_CONTROLLED_BOMB_HOLSTER_DETONATOR:
	case RADIO_CONTROLLED_BOMB_DETONATE:
		speed = 225;
		break;
	case RADIO_CONTROLLED_BOMB_PLANT:
		speed = 1;
		break;
	}

	return speed;
}

void CRadioControlledBomb::Holster( int skiplocal )
{
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;
	if ( !m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] && BombArrayIsEmpty() )
	{
		m_pPlayer->m_iAccessoryBits &= ~( 1 << ACCESSORY_RADIOCONTROLLEDBOMB );
		DestroyItem();
	}

	SetWeaponState( RADIO_CONTROLLED_BOMB_DRAW_BOMB );
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "common/null.wav", 1, ATTN_NORM );
}

void CRadioControlledBomb::PrimaryAttack( void )
{
	switch ( GetWeaponState() )
	{
	case RADIO_CONTROLLED_BOMB_IDLE_BOMB:
		if ( m_pPlayer && m_pPlayer->m_toolTrigger && m_pPlayer->m_toolTrigger->IsPlayerInPositionUsingProperTool() && !m_pPlayer->m_toolTrigger->GetBombPlanted() )
			SetWeaponState( RADIO_CONTROLLED_BOMB_PLANT );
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

			UTIL_HudMessageAll( hudTextParms, "#RCBOMB_MESSAGE" );
		}
		break;
	case RADIO_CONTROLLED_BOMB_IDLE_DETONATOR:
		SetWeaponState( RADIO_CONTROLLED_BOMB_DETONATE );
		break;
	}
}

void CRadioControlledBomb::SecondaryAttack( void )
{
	switch ( GetWeaponState() )
	{
	case RADIO_CONTROLLED_BOMB_IDLE_BOMB:
		SetWeaponState( RADIO_CONTROLLED_BOMB_HOLSTER_BOMB );
		break;
	case RADIO_CONTROLLED_BOMB_IDLE_DETONATOR:
		if ( m_pPlayer->m_rgAmmo[m_pPlayer->GetAmmoIndex( "bomb" )] > 0 )
			SetWeaponState( RADIO_CONTROLLED_BOMB_HOLSTER_DETONATOR );
		break;
	}
}

void CRadioControlledBomb::WeaponIdle( void )
{
	BOOL planted;

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	switch ( GetWeaponState() )
	{
	case RADIO_CONTROLLED_BOMB_HOLSTER_BOMB:
		SetWeaponState( RADIO_CONTROLLED_BOMB_DRAW_DETONATOR );
		break;

	case RADIO_CONTROLLED_BOMB_DRAW_DETONATOR:
		SetWeaponState( RADIO_CONTROLLED_BOMB_IDLE_DETONATOR );
		break;

	case RADIO_CONTROLLED_BOMB_IDLE_DETONATOR:
		SetWeaponState( RADIO_CONTROLLED_BOMB_IDLE_DETONATOR );
		break;

	case RADIO_CONTROLLED_BOMB_DETONATE:
		DetonateBombs();
		SetWeaponState( RADIO_CONTROLLED_BOMB_HOLSTER_DETONATOR );
		break;

	case RADIO_CONTROLLED_BOMB_HOLSTER_DETONATOR:
		if ( m_pPlayer->m_rgAmmo[m_pPlayer->GetAmmoIndex( "bomb" )] > 0 )
			SetWeaponState( RADIO_CONTROLLED_BOMB_DRAW_BOMB );
		else
			RetireWeapon();
		break;

	case RADIO_CONTROLLED_BOMB_DRAW_BOMB:
		SetWeaponState( RADIO_CONTROLLED_BOMB_IDLE_BOMB );
		break;

	case RADIO_CONTROLLED_BOMB_IDLE_BOMB:
		SetWeaponState( RADIO_CONTROLLED_BOMB_IDLE_BOMB );
		break;

	case RADIO_CONTROLLED_BOMB_PLANT:
		planted = PlantBomb();
		if ( planted )
			SetWeaponState( RADIO_CONTROLLED_BOMB_DRAW_DETONATOR );
		else
			SetWeaponState( RADIO_CONTROLLED_BOMB_IDLE_BOMB );
		break;
	}
}

void CRadioControlledBomb::KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq( pkvd->szKeyName, "detonatedelay" ) )
	{
		pev->speed = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "detonatetarget" ) )
	{
		pev->noise1 = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "defusetarget" ) )
	{
		pev->target = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		pkvd->fHandled = FALSE;
}

void CRadioControlledBomb::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{

}
