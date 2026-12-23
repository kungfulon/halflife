#include "extdll.h"
#include "../../common/compiler.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "event_flags.h"

enum knife_e
{
	KNIFE_IDLE = 0,
	KNIFE_ATTACK1HIT = 1,
	KNIFE_ATTACK2HIT = 2,
	KNIFE_DRAW = 3,
	KNIFE_STABHIT = 4,
	KNIFE_STABMISS = 5,
	KNIFE_MIDATTACK1HIT = 6,
	KNIFE_MIDATTACK2HIT = 7,
};

LINK_ENTITY_TO_CLASS( weapon_knife, CKnife );

void CKnife::Spawn( void )
{
	Precache();
	m_iId = ACCESSORY_KNIFE;
	SET_MODEL( ENT( pev ), "models/w_knife.mdl" );
	m_iClip = -1;
	m_bIsAccessory = TRUE;

	FallInit();
}

void CKnife::Precache( void )
{
	PRECACHE_MODEL( "models/v_knife.mdl" );
	PRECACHE_MODEL( "models/w_knife.mdl" );
	PRECACHE_SOUND( "weapons/knife_deploy1.wav" );
	PRECACHE_SOUND( "weapons/knife_hit1.wav" );
	PRECACHE_SOUND( "weapons/knife_hit2.wav" );
	PRECACHE_SOUND( "weapons/knife_hit3.wav" );
	PRECACHE_SOUND( "weapons/knife_hit4.wav" );
	PRECACHE_SOUND( "weapons/knife_slash1.wav" );
	PRECACHE_SOUND( "weapons/knife_slash2.wav" );
	PRECACHE_SOUND( "weapons/knife_stab.wav" );
	PRECACHE_SOUND( "weapons/knife_hitwall1.wav" );
	m_usKnife = PRECACHE_EVENT( 1, "events/knife.sc" );
}

int CKnife::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = NULL;
	p->iMaxAmmo1 = -1;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = -1;
	p->iSlot = 2;
	p->iPosition = 1;
	p->iId = ACCESSORY_KNIFE;
	p->iWeight = 0;
	p->bIsAccessory = TRUE;

	return 1;
}

BOOL CKnife::Deploy( void )
{
	EMIT_SOUND( m_pPlayer->edict(), CHAN_ITEM, "weapons/knife_deploy1.wav", 0.3, 2.4 );
	m_iSwing = 0;
	return DefaultDeploy( "models/v_knife.mdl", NULL, KNIFE_DRAW, "knife", UseDecrement() ? 1 : 0 );
}

void CKnife::Holster( int skiplocal )
{
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;
}

void CKnife::WeaponAnimation( int iAnimation )
{

}

void FindHullIntersection( const Vector &vecSrc, TraceResult &tr, float *mins, float *maxs, edict_t *pEntity )
{
	int			i, j, k;
	float		distance;
	float		*minmaxs[2] = {mins, maxs};
	TraceResult tmpTrace;
	Vector		vecHullEnd = tr.vecEndPos;
	Vector		vecEnd;

	distance = 1e6f;

	vecHullEnd = vecSrc + ((vecHullEnd - vecSrc)*2);
	UTIL_TraceLine( vecSrc, vecHullEnd, dont_ignore_monsters, pEntity, &tmpTrace );
	if ( tmpTrace.flFraction < 1.0 )
	{
		tr = tmpTrace;
		return;
	}

	for ( i = 0; i < 2; i++ )
	{
		for ( j = 0; j < 2; j++ )
		{
			for ( k = 0; k < 2; k++ )
			{
				vecEnd.x = vecHullEnd.x + minmaxs[i][0];
				vecEnd.y = vecHullEnd.y + minmaxs[j][1];
				vecEnd.z = vecHullEnd.z + minmaxs[k][2];

				UTIL_TraceLine( vecSrc, vecEnd, dont_ignore_monsters, pEntity, &tmpTrace );
				if ( tmpTrace.flFraction < 1.0 )
				{
					float thisDistance = (tmpTrace.vecEndPos - vecSrc).Length();
					if ( thisDistance < distance )
					{
						tr = tmpTrace;
						distance = thisDistance;
					}
				}
			}
		}
	}
}

void CKnife::PrimaryAttack( void )
{
	Swing( 1 );
}

void CKnife::SecondaryAttack( void )
{
	Stab( 1 );
	pev->nextthink = UTIL_WeaponTimeBase() + 0.35;
}

void CKnife::Smack( void )
{

}

void CKnife::SwingAgain( void )
{
	Swing( 0 );
}

int CKnife::Swing( int fFirst )
{
	int fDidHit = FALSE;
	TraceResult tr;

	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecEnd = vecSrc + gpGlobals->v_forward * 48;

	UTIL_TraceLine( vecSrc, vecEnd, dont_ignore_monsters, m_pPlayer->edict(), &tr );

	if ( tr.flFraction >= 1.0 )
	{
		UTIL_TraceHull( vecSrc, vecEnd, dont_ignore_monsters, head_hull, m_pPlayer->edict(), &tr );
		if ( tr.flFraction < 1.0 )
		{
			CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
			if ( !pHit || pHit->IsBSPModel() )
				FindHullIntersection( vecSrc, tr, VEC_DUCK_HULL_MIN, VEC_DUCK_HULL_MAX, m_pPlayer->edict() );

			vecEnd = tr.vecEndPos;
		}
	}

	if ( tr.flFraction >= 1.0 )
	{
		if ( fFirst )
		{
			switch ( m_iSwing++ % 2 )
			{
			case 0:
				SetWeaponState( KNIFE_MIDATTACK1HIT );
				break;
			case 1:
				SetWeaponState( KNIFE_MIDATTACK2HIT );
				break;
			}

			if ( RANDOM_LONG( 0, 1 ) )
				EMIT_SOUND_DYN( m_pPlayer->edict(), CHAN_WEAPON, "weapons/knife_slash1.wav", 1, ATTN_NORM, 0, 94 );
			else
				EMIT_SOUND_DYN( m_pPlayer->edict(), CHAN_WEAPON, "weapons/knife_slash2.wav", 1, ATTN_NORM, 0, 94 );

			m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
		}
	}
	else
	{
		fDidHit = TRUE;
		switch ( m_iSwing++ % 2 )
		{
		case 0:
			SetWeaponState( KNIFE_MIDATTACK1HIT );
			break;
		case 1:
			SetWeaponState( KNIFE_MIDATTACK2HIT );
			break;
		}

		float flVol = 1.0;
		int fHitWorld = TRUE;

#ifndef CLIENT_DLL
		CBaseEntity *pEntity = CBaseEntity::Instance( tr.pHit );
		m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

		ClearMultiDamage();
		if ( m_flNextPrimaryAttack + 0.4 < UTIL_WeaponTimeBase() )
			pEntity->TraceAttack( m_pPlayer->pev, 20, gpGlobals->v_forward, &tr, DMG_BULLET | DMG_NEVERGIB );
		else
			pEntity->TraceAttack( m_pPlayer->pev, 15, gpGlobals->v_forward, &tr, DMG_BULLET | DMG_NEVERGIB );
		ApplyMultiDamage( m_pPlayer->pev, m_pPlayer->pev );

		if ( pEntity )
		{
			if ( pEntity->Classify() != CLASS_NONE && pEntity->Classify() != CLASS_MACHINE )
			{
				switch ( RANDOM_LONG( 0, 3 ) )
				{
				case 0:
					EMIT_SOUND( m_pPlayer->edict(), CHAN_WEAPON, "weapons/knife_hit1.wav", 1, ATTN_NORM );
					break;
				case 1:
					EMIT_SOUND( m_pPlayer->edict(), CHAN_WEAPON, "weapons/knife_hit2.wav", 1, ATTN_NORM );
					break;
				case 2:
					EMIT_SOUND( m_pPlayer->edict(), CHAN_WEAPON, "weapons/knife_hit3.wav", 1, ATTN_NORM );
					break;
				case 3:
					EMIT_SOUND( m_pPlayer->edict(), CHAN_WEAPON, "weapons/knife_hit4.wav", 1, ATTN_NORM );
					break;
				}
				m_pPlayer->m_iWeaponVolume = 128;
				if ( !pEntity->IsAlive() )
					return TRUE;

				flVol = 0.1;
				fHitWorld = FALSE;
			}
		}
#endif

		if ( fHitWorld )
		{
#ifndef CLIENT_DLL
			float fvolbar = TEXTURETYPE_PlaySound( &tr, vecSrc, vecSrc + (vecEnd - vecSrc) * 2, BULLET_PLAYER_CROWBAR );
			fvolbar = 1;
			switch ( RANDOM_LONG( 0, 1 ) )
			{
			case 0:
				EMIT_SOUND_DYN( m_pPlayer->edict(), CHAN_ITEM, "weapons/knife_hitwall1.wav", fvolbar, ATTN_NORM, 0, 98 + RANDOM_LONG( 0, 3 ) );
				break;
			case 1:
				EMIT_SOUND_DYN( m_pPlayer->edict(), CHAN_ITEM, "weapons/knife_hitwall1.wav", fvolbar, ATTN_NORM, 0, 98 + RANDOM_LONG( 0, 3 ) );
				break;
			}
#endif
		}

		m_trHit = tr;
		SetThink( &CKnife::Smack );
		pev->nextthink = UTIL_WeaponTimeBase() + 0.2;

		m_pPlayer->m_iWeaponVolume = flVol * 512;
	}

	return fDidHit;
}

#if defined( __GNUC__ ) && !defined( CLIENT_DLL )
// The server keeps Stab out of line. The client folds it into SecondaryAttack.
HLSDK_NO_INLINE
#endif
int CKnife::Stab( int fFirst )
{
	int fDidHit = FALSE;
	TraceResult tr;

	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecEnd = vecSrc + gpGlobals->v_forward * 32;

	UTIL_TraceLine( vecSrc, vecEnd, dont_ignore_monsters, m_pPlayer->edict(), &tr );

	if ( tr.flFraction >= 1.0 )
	{
		UTIL_TraceHull( vecSrc, vecEnd, dont_ignore_monsters, head_hull, m_pPlayer->edict(), &tr );
		if ( tr.flFraction < 1.0 )
		{
			CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
			if ( !pHit || pHit->IsBSPModel() )
				FindHullIntersection( vecSrc, tr, VEC_DUCK_HULL_MIN, VEC_DUCK_HULL_MAX, m_pPlayer->edict() );

			vecEnd = tr.vecEndPos;
		}
	}

	if ( tr.flFraction >= 1.0 )
	{
		if ( fFirst )
		{
			SetWeaponState( KNIFE_STABMISS );

			if ( RANDOM_LONG( 0, 1 ) )
				EMIT_SOUND_DYN( m_pPlayer->edict(), CHAN_WEAPON, "weapons/knife_slash1.wav", 1, ATTN_NORM, 0, 94 );
			else
				EMIT_SOUND_DYN( m_pPlayer->edict(), CHAN_WEAPON, "weapons/knife_slash2.wav", 1, ATTN_NORM, 0, 94 );

			m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
		}
	}
	else
	{
		fDidHit = TRUE;
		SetWeaponState( KNIFE_STABHIT );

		float flVol = 1.0;
		int fHitWorld = TRUE;

#ifndef CLIENT_DLL
		CBaseEntity *pEntity = CBaseEntity::Instance( tr.pHit );
		m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

		ClearMultiDamage();
		pEntity->TraceAttack( m_pPlayer->pev, 65, gpGlobals->v_forward, &tr, DMG_BULLET | DMG_NEVERGIB );
		ApplyMultiDamage( m_pPlayer->pev, m_pPlayer->pev );

		if ( pEntity && pEntity->Classify() != CLASS_NONE && pEntity->Classify() != CLASS_MACHINE )
		{
			EMIT_SOUND( m_pPlayer->edict(), CHAN_WEAPON, "weapons/knife_stab.wav", 1, ATTN_NORM );
			m_pPlayer->m_iWeaponVolume = 128;
			if ( !pEntity->IsAlive() )
				return TRUE;

			flVol = 0.1;
			fHitWorld = FALSE;
		}
#endif

		if ( fHitWorld )
		{
#ifndef CLIENT_DLL
			float fvolbar = TEXTURETYPE_PlaySound( &tr, vecSrc, vecSrc + (vecEnd - vecSrc) * 2, BULLET_PLAYER_CROWBAR );
			fvolbar = 1;
			switch ( RANDOM_LONG( 0, 1 ) )
			{
			case 0:
				EMIT_SOUND_DYN( m_pPlayer->edict(), CHAN_ITEM, "weapons/knife_hitwall1.wav", fvolbar, ATTN_NORM, 0, 98 + RANDOM_LONG( 0, 3 ) );
				break;
			case 1:
				EMIT_SOUND_DYN( m_pPlayer->edict(), CHAN_ITEM, "weapons/knife_hitwall1.wav", fvolbar, ATTN_NORM, 0, 98 + RANDOM_LONG( 0, 3 ) );
				break;
			}
#endif
		}

		m_trHit = tr;
		SetThink( &CKnife::Smack );
		pev->nextthink = UTIL_WeaponTimeBase() + 0.2;

		m_pPlayer->m_iWeaponVolume = flVol * 512;
	}

	return fDidHit;
}

void CKnife::SetWeaponState( const unsigned short weaponState )
{
	float duration = 0;
	float nextAttack = 0;
	float nextSecondaryAttack = 0;

	switch ( weaponState )
	{
	case KNIFE_IDLE:
		duration = 0.133;
		nextAttack = 0;
		nextSecondaryAttack = 0;
		break;
	case KNIFE_ATTACK1HIT:
		duration = 0.81;
		nextAttack = 0.81;
		nextSecondaryAttack = 0.81;
		break;
	case KNIFE_ATTACK2HIT:
		duration = 0.81;
		nextAttack = 0.81;
		nextSecondaryAttack = 0.81;
		break;
	case KNIFE_DRAW:
		duration = 1;
		nextAttack = 1;
		nextSecondaryAttack = 1;
		break;
	case KNIFE_STABHIT:
		duration = 1.189;
		nextAttack = 1.189;
		nextSecondaryAttack = 1.189;
		break;
	case KNIFE_STABMISS:
		duration = 0.81;
		nextAttack = 0.81;
		nextSecondaryAttack = 0.81;
		break;
	case KNIFE_MIDATTACK1HIT:
		duration = 0.675;
		nextAttack = 0.675;
		nextSecondaryAttack = 0.825;
		break;
	case KNIFE_MIDATTACK2HIT:
		duration = 0.675;
		nextAttack = 0.675;
		nextSecondaryAttack = 0.825;
		break;
	}

	SendWeaponAnim( weaponState, UseDecrement() ? 1 : 0 );
	m_WeaponState = weaponState;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + duration;
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + nextAttack;
	m_flNextSecondaryAttack = nextSecondaryAttack;
}

void CKnife::WeaponIdle( void )
{
	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	switch ( GetWeaponState() )
	{
	case KNIFE_IDLE:
		SetWeaponState( KNIFE_IDLE );
		break;
	case KNIFE_ATTACK1HIT:
		SetWeaponState( KNIFE_IDLE );
		break;
	case KNIFE_ATTACK2HIT:
		SetWeaponState( KNIFE_IDLE );
		break;
	case KNIFE_DRAW:
		SetWeaponState( KNIFE_IDLE );
		break;
	case KNIFE_STABHIT:
		SetWeaponState( KNIFE_IDLE );
		break;
	case KNIFE_STABMISS:
		SetWeaponState( KNIFE_IDLE );
		break;
	case KNIFE_MIDATTACK1HIT:
		SetWeaponState( KNIFE_IDLE );
		break;
	case KNIFE_MIDATTACK2HIT:
		SetWeaponState( KNIFE_IDLE );
		break;
	}
}
