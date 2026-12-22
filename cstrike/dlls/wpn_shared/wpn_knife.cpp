#include "extdll.h"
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

enum knife_shield_e
{
	KNIFE_SHIELD_IDLE = 0,
	KNIFE_SHIELD_SLASH = 1,
	KNIFE_SHIELD_ATTACKHIT = 2,
	KNIFE_SHIELD_DRAW = 3,
	KNIFE_SHIELD_UPIDLE = 4,
	KNIFE_SHIELD_UP = 5,
	KNIFE_SHIELD_DOWN = 6,
};

LINK_ENTITY_TO_CLASS( weapon_knife, CKnife );

void CKnife::Spawn( void )
{
	Precache();
	m_iId = WEAPON_KNIFE;
	SET_MODEL( ENT( pev ), "models/w_knife.mdl" );
	m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
	m_iClip = WEAPON_NOCLIP;

	FallInit();
}

void CKnife::Precache( void )
{
	PRECACHE_MODEL( "models/v_knife.mdl" );
	PRECACHE_MODEL( "models/shield/v_shield_knife.mdl" );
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
	p->iMaxClip = WEAPON_NOCLIP;
	p->iSlot = 2;
	p->iPosition = 1;
	p->iId = WEAPON_KNIFE;
	p->iWeight = 0;

	return 1;
}

BOOL CKnife::Deploy( void )
{
	EMIT_SOUND( m_pPlayer->edict(), CHAN_ITEM, "weapons/knife_deploy1.wav", 0.3, 2.4 );
	m_iSwing = 0;
	m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
	m_fMaxSpeed = 250.0;
	m_pPlayer->m_bShieldDrawn = false;

	if ( m_pPlayer->HasShield() )
		return DefaultDeploy( "models/shield/v_shield_knife.mdl", "models/shield/p_shield_knife.mdl", KNIFE_SHIELD_DRAW, "shieldknife", UseDecrement() ? 1 : 0 );
	return DefaultDeploy( "models/v_knife.mdl", "models/p_knife.mdl", KNIFE_DRAW, "knife", UseDecrement() ? 1 : 0 );
}

void CKnife::Holster( int skiplocal )
{
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;
}

void CKnife::WeaponAnimation( int iAnimation )
{
	int flag = FEV_NOTHOST;
	PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usKnife, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
		0, 0, iAnimation, 2, 3, 4 );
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

void CKnife::SetPlayerShieldAnim( void )
{
	if ( m_pPlayer->HasShield() )
	{
		if ( m_iWeaponState & WPNSTATE_SHIELD_DRAWN )
			strcpy( m_pPlayer->m_szAnimExtention, "shield" );
		else
			strcpy( m_pPlayer->m_szAnimExtention, "shieldknife" );
	}
}

void CKnife::ResetPlayerShieldAnim( void )
{
	if ( !m_pPlayer->HasShield() )
		return;

	if ( m_iWeaponState & WPNSTATE_SHIELD_DRAWN )
		strcpy( m_pPlayer->m_szAnimExtention, "shieldknife" );
}

bool CKnife::ShieldSecondaryFire( int iUpAnim, int iDownAnim )
{
	if ( !m_pPlayer->HasShield() )
		return false;

	if ( !( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) )
	{
		m_iWeaponState |= WPNSTATE_SHIELD_DRAWN;
		SendWeaponAnim( iUpAnim, UseDecrement() ? 1 : 0 );
		strcpy( m_pPlayer->m_szAnimExtention, "shielded" );
		m_fMaxSpeed = 180;
		m_pPlayer->m_bShieldDrawn = true;
	}
	else
	{
		m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
		SendWeaponAnim( iDownAnim, UseDecrement() ? 1 : 0 );
		strcpy( m_pPlayer->m_szAnimExtention, "shieldknife" );
		m_fMaxSpeed = 250;
		m_pPlayer->m_bShieldDrawn = false;
	}

	m_pPlayer->UpdateShieldCrosshair( !( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) );
	m_pPlayer->ResetMaxSpeed();
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.4;
	m_flNextPrimaryAttack = GetNextAttackDelay( 0.4 );
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.6;
	return true;
}

void CKnife::SecondaryAttack( void )
{
	if ( ShieldSecondaryFire( KNIFE_SHIELD_UP, KNIFE_SHIELD_DOWN ) )
		return;

	Stab( 1 );
	pev->nextthink = UTIL_WeaponTimeBase() + 0.35;
}

void CKnife::Smack( void )
{
	DecalGunshot( &m_trHit, BULLET_PLAYER_CROWBAR, false, m_pPlayer->pev, false );
}

void CKnife::SwingAgain( void )
{
	Swing( 0 );
}

void CKnife::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	if ( m_pPlayer->m_bShieldDrawn )
		return;

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 20;
	SendWeaponAnim( KNIFE_IDLE, UseDecrement() ? 1 : 0 );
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
				FindHullIntersection( vecSrc, tr, VEC_DUCK_HULL_MIN, Vector( 16, 16, 32 ), m_pPlayer->edict() );

			vecEnd = tr.vecEndPos;
		}
	}

	if ( tr.flFraction >= 1.0 )
	{
		if ( fFirst )
		{
			if ( !m_pPlayer->HasShield() )
			{
				switch ( m_iSwing++ % 2 )
				{
				case 0:
					SendWeaponAnim( KNIFE_MIDATTACK1HIT, UseDecrement() ? 1 : 0 );
					break;
				case 1:
					SendWeaponAnim( KNIFE_MIDATTACK2HIT, UseDecrement() ? 1 : 0 );
					break;
				}

				m_flNextPrimaryAttack = GetNextAttackDelay( 0.35 );
				m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.5;
			}
			else
			{
				SendWeaponAnim( KNIFE_SHIELD_ATTACKHIT, UseDecrement() ? 1 : 0 );
				m_flNextPrimaryAttack = GetNextAttackDelay( 1.0 );
				m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 1.2;
			}

			m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 2.0;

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
		if ( !m_pPlayer->HasShield() )
		{
			switch ( m_iSwing++ % 2 )
			{
			case 0:
				SendWeaponAnim( KNIFE_MIDATTACK1HIT, UseDecrement() ? 1 : 0 );
				break;
			case 1:
				SendWeaponAnim( KNIFE_MIDATTACK2HIT, UseDecrement() ? 1 : 0 );
				break;
			}

			m_flNextPrimaryAttack = GetNextAttackDelay( 0.4 );
			m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.5;
		}
		else
		{
			SendWeaponAnim( KNIFE_SHIELD_ATTACKHIT, UseDecrement() ? 1 : 0 );
			m_flNextPrimaryAttack = GetNextAttackDelay( 1.0 );
			m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 1.2;
		}

		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 2.0;

		float flVol = 1.0;
		int fHitWorld = TRUE;

#ifndef CLIENT_DLL
		CBaseEntity *pEntity = CBaseEntity::Instance( tr.pHit );
		SetPlayerShieldAnim();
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
		m_pfnThink = static_cast<void (CBaseEntity::*)( void )>( &CKnife::Smack );
		pev->nextthink = UTIL_WeaponTimeBase() + 0.2;

		m_pPlayer->m_iWeaponVolume = flVol * 512;
		ResetPlayerShieldAnim();
	}

	return fDidHit;
}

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
				FindHullIntersection( vecSrc, tr, VEC_DUCK_HULL_MIN, Vector( 16, 16, 32 ), m_pPlayer->edict() );

			vecEnd = tr.vecEndPos;
		}
	}

	if ( tr.flFraction >= 1.0 )
	{
		if ( fFirst )
		{
			SendWeaponAnim( KNIFE_STABMISS, UseDecrement() ? 1 : 0 );
			m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 1.0;
			m_flNextPrimaryAttack = GetNextAttackDelay( 1.0 );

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
		SendWeaponAnim( KNIFE_STABHIT, UseDecrement() ? 1 : 0 );
		m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 1.1;
		m_flNextPrimaryAttack = GetNextAttackDelay( 1.1 );

		float flVol = 1.0;
		int fHitWorld = TRUE;

#ifndef CLIENT_DLL
		CBaseEntity *pEntity = CBaseEntity::Instance( tr.pHit );
		m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

		float flDamage = 65;
		if ( pEntity && pEntity->IsPlayer() )
		{
			Vector2D vec2LOS;
			float flDot;
			Vector vMyForward = gpGlobals->v_forward;

			UTIL_MakeVectors( pEntity->pev->angles );

			vec2LOS = vMyForward.Make2D().Normalize();
			flDot = DotProduct( vec2LOS, gpGlobals->v_forward.Make2D() );
			if ( flDot > 0.80f )
				flDamage *= 3;
		}

		UTIL_MakeVectors( m_pPlayer->pev->v_angle );
		ClearMultiDamage();
		pEntity->TraceAttack( m_pPlayer->pev, flDamage, gpGlobals->v_forward, &tr, DMG_BULLET | DMG_NEVERGIB );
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
		m_pfnThink = static_cast<void (CBaseEntity::*)( void )>( &CKnife::Smack );
		pev->nextthink = UTIL_WeaponTimeBase() + 0.2;

		m_pPlayer->m_iWeaponVolume = flVol * 512;
	}

	return fDidHit;
}
