#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum c4_e
{
	C4_IDLE1 = 0,
	C4_DRAW = 1,
	C4_DROP = 2,
	C4_ARM = 3,
};

LINK_ENTITY_TO_CLASS( weapon_c4, CC4 );

#ifndef CLIENT_DLL
TYPEDESCRIPTION CC4::m_SaveData[] =
{
	DEFINE_FIELD( CC4, m_bStartedArming, FIELD_BOOLEAN ),
	DEFINE_FIELD( CC4, m_bBombPlacedAnimation, FIELD_BOOLEAN ),
	DEFINE_FIELD( CC4, m_fArmedTime, FIELD_FLOAT ),
};

IMPLEMENT_SAVERESTORE( CC4, CBasePlayerWeapon )
#endif

void CC4::Spawn( void )
{
	SET_MODEL( ENT( pev ), "models/w_backpack.mdl" );
	pev->frame = 0;
	pev->body = 3;
	pev->sequence = 0;
	pev->framerate = 0;

	m_iId = ACCESSORY_C4;
	m_iDefaultAmmo = 1;
	m_bStartedArming = false;
	m_fArmedTime = 0;

	if ( pev->targetname )
	{
		pev->effects |= EF_NODRAW;
		DROP_TO_FLOOR( edict() );
	}
	else
	{
		m_bIsAccessory = TRUE;
		FallInit();
		m_pfnThink = static_cast<void (CBaseEntity::*)( void )>( &CBasePlayerItem::FallThink );
		pev->nextthink = UTIL_WeaponTimeBase() + 0.1;
	}
}

void CC4::Precache( void )
{
	PRECACHE_MODEL( "models/v_c4.mdl" );
	PRECACHE_MODEL( "models/w_backpack.mdl" );
	PRECACHE_SOUND( "weapons/c4_click.wav" );
}

int CC4::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "C4";
	p->iMaxAmmo1 = 1;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = -1;
	p->iSlot = 4;
	p->iPosition = 3;
	p->iId = m_iId = ACCESSORY_C4;
	p->iWeight = 3;
	p->iFlags = 24;
	p->bIsAccessory = TRUE;

	return 1;
}

BOOL CC4::Deploy( void )
{
	pev->body = 0;
	m_bStartedArming = false;
	m_fArmedTime = 0;

	return DefaultDeploy( "models/v_c4.mdl", NULL, C4_DRAW, "c4", UseDecrement() ? 1 : 0 );
}

void CC4::Holster( int skiplocal )
{
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;
	m_bStartedArming = false;

	if ( !m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
	{
		m_pPlayer->m_iAccessoryBits &= ~( 1 << ACCESSORY_C4 );
		DestroyItem();
	}

	SendWeaponAnim( C4_DRAW );
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "common/null.wav", 1.0, ATTN_NORM );
}

void CC4::PrimaryAttack( void )
{

}

void CC4::WeaponIdle( void )
{
	if ( m_bStartedArming == TRUE )
	{
#ifndef CLIENT_DLL
		m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 1.0;
#endif
		if ( m_bBombPlacedAnimation == TRUE )
			SendWeaponAnim( C4_DRAW, UseDecrement() ? 1 : 0 );
		else
			SendWeaponAnim( C4_IDLE1, UseDecrement() ? 1 : 0 );
	}

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	if ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		RetireWeapon();
	else
	{
		SendWeaponAnim( C4_DRAW, UseDecrement() ? 1 : 0 );
		SendWeaponAnim( C4_IDLE1, UseDecrement() ? 1 : 0 );
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 20;
	}
}

void CC4::KeyValue( KeyValueData *pkvd )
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

void CC4::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{

}
