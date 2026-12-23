#include "extdll.h"
#include "../../../common/compiler.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"

extern void DropPrimary( CBasePlayer *pPlayer );

void CCSBot::FireWeaponAtEnemy( void )
{
	CBasePlayer *enemy = GetEnemy();
	if ( !enemy )
	{
		StopRapidFire();
		return;
	}

	if ( IsUsingSniperRifle() && !IsNotMoving() )
		return;

	if ( gpGlobals->time > m_fireWeaponTimestamp &&
		GetTimeSinceAcquiredCurrentEnemy() >= GetProfile()->GetAttackDelay() &&
		GetTimeSinceAcquiredCurrentEnemy() >= GetSurpriseDelay() )
	{
		ClearSurpriseDelay();

		if ( (!IsRecognizedEnemyProtectedByShield() || !IsPlayerFacingMe( enemy )) &&
			!IsActiveWeaponReloading() &&
			!IsActiveWeaponClipEmpty() &&
			IsEnemyVisible() )
		{
			Vector2D toAimSpot( m_aimSpot.x - pev->origin.x, m_aimSpot.y - pev->origin.y );
			float rangeToEnemy = toAimSpot.NormalizeInPlace();

			float yaw = pev->v_angle.y;
			Vector2D dir( cos( yaw * (M_PI / 180.0) ), sin( yaw * (M_PI / 180.0) ) );
			float onTarget = DotProduct( toAimSpot, dir );

			const float halfSize = IsUsingSniperRifle() ? 16.0f : 32.0f;
			const float halfPI = M_PI / 2;
			float aimTolerance = cos( atan( halfSize / rangeToEnemy ) );

			if ( onTarget > aimTolerance )
			{
				CCSBotManager *ctrl = TheCSBots();
				bool doAttack = true;
				if ( ctrl->AllowFriendlyFireDamage() )
				{
					if ( IsFriendInLineOfFire() )
						doAttack = false;
				}

				if ( doAttack )
				{
					if ( IsUsingKnife() )
					{
						const float knifeRange = 75.0f;
						if ( rangeToEnemy < knifeRange )
						{
							ForceRun( 5.0f );
							const float knifeStabChance = 33.3f;
							if ( !IsPlayerFacingMe( enemy ) )
								SecondaryAttack();
							else if ( RANDOM_FLOAT( 0, 100 ) < knifeStabChance )
								SecondaryAttack();
							else
								PrimaryAttack();
						}
					}
					else
						PrimaryAttack();
				}

				if ( IsUsingPistol() )
				{
					const float closePistolRange = 999999.9f;
					if ( GetProfile()->GetSkill() > 0.75f && rangeToEnemy < closePistolRange )
					{
						m_fireWeaponTimestamp = 0.0f;
						StartRapidFire();
					}
					else
						m_fireWeaponTimestamp = RANDOM_FLOAT( 0.15f, 0.4f );
				}
				else if ( GetProfile()->GetSkill() < 0.5f )
					m_fireWeaponTimestamp = 0.0f;
				else
				{
					const float sprayRange = 400.0f;
					if ( rangeToEnemy < sprayRange || IsUsingMachinegun() )
						m_fireWeaponTimestamp = 0.0f;
					else
					{
						const float distantTargetRange = 800.0f;
						if ( !IsUsingSniperRifle() && rangeToEnemy > distantTargetRange )
							m_fireWeaponTimestamp = RANDOM_FLOAT( 0.3f, 0.7f );
						else
							m_fireWeaponTimestamp = RANDOM_FLOAT( 0.15f, 0.5f );
					}
				}

				m_fireWeaponTimestamp -= g_flBotFullThinkInterval;
				m_fireWeaponTimestamp += gpGlobals->time;
			}
		}
	}
}

void CCSBot::SetAimOffset( float accuracy )
{
	if ( accuracy < 1.0f )
	{
		if ( IsViewMoving( 100.0f ) )
			m_aimSpreadTimestamp = gpGlobals->time;

		const float focusTime = max( 5.0f * (1.0f - accuracy), 2.0f );
		float focusInterval = gpGlobals->time - m_aimSpreadTimestamp;
		float focusAccuracy = focusInterval / focusTime;

		const float maxFocusAccuracy = 0.75f;
		if ( focusAccuracy > maxFocusAccuracy )
			focusAccuracy = maxFocusAccuracy;

		if ( focusAccuracy > accuracy )
			accuracy = focusAccuracy;
	}

	PrintIfWatched( "Accuracy = %4.3f\n", accuracy );

	float range = (m_lastEnemyPosition - pev->origin).Length();
	const float maxOffset = 0.1f * (m_iFOV / 90.0f);
	float error = range * maxOffset * (1.0f - accuracy);

	m_aimOffsetGoal.x = RANDOM_FLOAT( -error, error );
	m_aimOffsetGoal.y = RANDOM_FLOAT( -error, error );
	m_aimOffsetGoal.z = RANDOM_FLOAT( -error, error );
	m_aimOffsetTimestamp = gpGlobals->time + RANDOM_FLOAT( 0.25f, 1.0f );
}

void CCSBot::UpdateAimOffset( void )
{
	if ( gpGlobals->time >= m_aimOffsetTimestamp )
		SetAimOffset( GetProfile()->GetSkill() );

	Vector d = m_aimOffsetGoal - m_aimOffset;
	const float stiffness = 0.1f;
	m_aimOffset.x += stiffness * d.x;
	m_aimOffset.y += stiffness * d.y;
	m_aimOffset.z += stiffness * d.z;
}

bool CCSBot::AdjustZoom( float range )
{
	if ( IsUsingSniperRifle() )
	{
		const float sniperZoomRange = 300.0f;
		const float sniperFarZoomRange = 1500.0f;

		if ( range <= sniperZoomRange )
		{
			if ( GetZoomLevel() != NO_ZOOM )
			{
				SecondaryAttack();
				return true;
			}
		}
		else if ( range < sniperFarZoomRange )
		{
			if ( GetZoomLevel() != LOW_ZOOM )
			{
				SecondaryAttack();
				return true;
			}
		}
		else if ( GetZoomLevel() != HIGH_ZOOM )
		{
			SecondaryAttack();
			return true;
		}
	}
	else if ( GetZoomLevel() != NO_ZOOM )
	{
		SecondaryAttack();
		return true;
	}

	return false;
}

bool CCSBot::IsUsingAWP( void ) const
{
	return GetActiveWeapon() && GetActiveWeapon()->m_iId == WEAPON_AWP;
}

bool CCSBot::DoesActiveWeaponHaveSilencer( void ) const
{
	if ( !GetActiveWeapon() )
		return false;

	if ( GetActiveWeapon()->m_iId == WEAPON_M4A1 || GetActiveWeapon()->m_iId == WEAPON_USP )
		return true;

	return false;
}

inline bool isSniperRifle( CBasePlayerItem *item )
{
	if ( !item )
		return false;
	switch ( item->m_iId )
	{
	case WEAPON_AWP:
	case WEAPON_SCOUT:
	case WEAPON_G3SG1:
	case WEAPON_SG550:
		return true;
	}
	return false;
}

bool CCSBot::IsUsingSniperRifle( void ) const
{
	if ( !GetActiveWeapon() )
		return false;
	return isSniperRifle( m_pActiveItem );
}

bool CCSBot::IsSniper( void ) const
{
	for ( int i = 0; i < MAX_ITEM_TYPES; ++i )
	{
		for ( CBasePlayerItem *item = m_rgpPlayerItems[i]; item; item = item->m_pNext )
			if ( isSniperRifle( item ) )
				return true;
	}
	return false;
}

bool CCSBot::IsSniping( void ) const
{
	return GetTask() == MOVE_TO_SNIPER_SPOT || GetTask() == SNIPING;
}

bool CCSBot::IsUsingShotgun( void ) const
{
	if ( GetActiveWeapon() )
	{
		switch ( GetActiveWeapon()->m_iId )
		{
		case WEAPON_XM1014:
		case WEAPON_M3:
			return true;
		}
	}
	return false;
}

bool CCSBot::IsUsingMachinegun( void ) const
{
	return GetActiveWeapon() && GetActiveWeapon()->m_iId == WEAPON_M249;
}

bool CCSBot::IsPrimaryWeaponEmpty( void ) const
{
	CBasePlayerWeapon *gun = static_cast<CBasePlayerWeapon *>( m_rgpPlayerItems[PRIMARY_WEAPON_SLOT] );
	if ( !gun )
		return true;

	return gun->m_iClip == 0 && m_rgAmmo[gun->m_iPrimaryAmmoType] <= 0;
}

bool CCSBot::IsPistolEmpty( void ) const
{
	CBasePlayerWeapon *gun = static_cast<CBasePlayerWeapon *>( m_rgpPlayerItems[PISTOL_SLOT] );
	if ( !gun )
		return true;

	return gun->m_iClip == 0 && m_rgAmmo[gun->m_iPrimaryAmmoType] <= 0;
}

bool CCSBot::DoEquip( CBasePlayerWeapon *gun )
{
	if ( !gun )
		return false;
	if ( gun->m_iClip == 0 && m_rgAmmo[gun->m_iPrimaryAmmoType] <= 0 )
		return false;

	SelectItem( STRING( gun->pev->classname ) );
	m_equipTimer.Start();
	return true;
}

void CCSBot::EquipBestWeapon( bool mustEquip )
{
	if ( !mustEquip && m_equipTimer.GetElapsedTime() < 5.0f )
		return;

	CCSBotManager *ctrl = TheCSBots();
	CBasePlayerWeapon *primary = static_cast<CBasePlayerWeapon *>( m_rgpPlayerItems[PRIMARY_WEAPON_SLOT] );
	if ( primary )
	{
		int weaponClass = WeaponIDToWeaponClass( primary->m_iId );
		// Model the default weapon permissions on Scout so both pistol paths survive.
		if ( (HLSDK_LIKELY( ctrl->AllowShotguns() ) && weaponClass == WEAPONCLASS_SHOTGUN) ||
			(HLSDK_LIKELY( ctrl->AllowMachineGuns() ) && weaponClass == WEAPONCLASS_MACHINEGUN) ||
			(ctrl->AllowRifles() && weaponClass == WEAPONCLASS_RIFLE) ||
			(ctrl->AllowSnipers() && weaponClass == WEAPONCLASS_SNIPERRIFLE) ||
			(ctrl->AllowSubMachineGuns() && weaponClass == WEAPONCLASS_SUBMACHINEGUN) ||
			(ctrl->AllowTacticalShield() && primary->m_iId == WEAPON_SHIELDGUN) )
		{
			if ( DoEquip( static_cast<CBasePlayerWeapon *>( m_rgpPlayerItems[PRIMARY_WEAPON_SLOT] ) ) )
				return;
		}
	}

	if ( ctrl->AllowPistols() && DoEquip( static_cast<CBasePlayerWeapon *>( m_rgpPlayerItems[PISTOL_SLOT] ) ) )
		return;

	EquipKnife();
}

void CCSBot::EquipPistol( void )
{
	if ( m_equipTimer.GetElapsedTime() < 5.0f )
		return;

	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->AllowPistols() && !IsUsingPistol() )
		DoEquip( static_cast<CBasePlayerWeapon *>( m_rgpPlayerItems[PISTOL_SLOT] ) );
}

void CCSBot::EquipKnife( void )
{
	if ( !IsUsingKnife() && m_rgpPlayerItems[KNIFE_SLOT] )
		SelectItem( STRING( m_rgpPlayerItems[KNIFE_SLOT]->pev->classname ) );
}

bool CCSBot::HasGrenade( void ) const
{
	return m_rgpPlayerItems[GRENADE_SLOT] != NULL;
}

bool CCSBot::EquipGrenade( bool noSmoke )
{
	if ( IsSniper() )
		return false;

	if ( IsUsingGrenade() )
		return true;
	if ( !HasGrenade() )
		return false;

	if ( noSmoke && m_rgpPlayerItems[GRENADE_SLOT]->m_iId == WEAPON_SMOKEGRENADE )
		return false;

	SelectItem( STRING( m_rgpPlayerItems[GRENADE_SLOT]->pev->classname ) );
	return true;
}

bool CCSBot::IsUsingKnife( void ) const
{
	CBasePlayerWeapon *gun = GetActiveWeapon();
	if ( !gun )
		return false;

	if ( gun->m_iId == WEAPON_KNIFE )
		return true;

	return false;
}

bool CCSBot::IsUsingPistol( void ) const
{
	CBasePlayerWeapon *gun = GetActiveWeapon();
	if ( !gun )
		return false;

	if ( gun->IsPistol() )
		return true;

	return false;
}

bool CCSBot::IsUsingGrenade( void ) const
{
	CBasePlayerWeapon *gun = GetActiveWeapon();
	if ( !gun )
		return false;

	if ( gun->m_iId == WEAPON_HEGRENADE || gun->m_iId == WEAPON_SMOKEGRENADE || gun->m_iId == WEAPON_FLASHBANG )
		return true;

	return false;
}

bool CCSBot::IsUsingHEGrenade( void ) const
{
	CBasePlayerWeapon *gun = GetActiveWeapon();
	if ( !gun )
		return false;

	if ( gun->m_iId == WEAPON_HEGRENADE )
		return true;

	return false;
}

void CCSBot::ThrowGrenade( const Vector *target )
{
	if ( IsUsingGrenade() && !IsThrowingGrenade() )
	{
		SetLookAt( "GrenadeThrow", target, PRIORITY_UNINTERRUPTABLE, 3.0f, false, 1.0f );
		m_isWaitingToTossGrenade = true;
		m_tossGrenadeTimer.Start( 3.0f );
	}
}

bool CCSBot::FindGrenadeTossPathTarget( Vector *pos )
{
	if ( !HasPath() )
		return false;

	int i;
	for ( i = m_pathIndex; i < m_pathLength; ++i )
	{
		if ( !FVisible( m_path[i].pos + Vector( 0, 0, 36 ) ) )
			break;
	}

	if ( i == m_pathIndex )
		return false;

	// The server also uses the next slot when all remaining segments are visible.
	Vector dir = m_path[i].pos - m_path[i-1].pos;
	float length = dir.NormalizeInPlace();

	const float inc = 25.0f;
	Vector p;
	Vector visibleSpot = m_path[i-1].pos;
	for ( float t = 0.0f; t < length; t += inc )
	{
		p = m_path[i-1].pos + t * dir;
		p.z += 36.0f;
		if ( !FVisible( p ) )
			break;
		visibleSpot = p;
	}

	visibleSpot.z += 10.0f;
	const float bufferRange = 50.0f;
	TraceResult result;
	Vector check;

	check = visibleSpot + Vector( 999.9f, 0, 0 );
	UTIL_TraceLine( visibleSpot, check, dont_ignore_monsters, ignore_glass, edict(), &result );
	if ( result.flFraction < 1.0f )
	{
		float range = result.vecEndPos.x - visibleSpot.x;
		if ( range < bufferRange )
			visibleSpot.x = result.vecEndPos.x - bufferRange;
	}

	check = visibleSpot + Vector( -999.9f, 0, 0 );
	UTIL_TraceLine( visibleSpot, check, dont_ignore_monsters, ignore_glass, edict(), &result );
	if ( result.flFraction < 1.0f )
	{
		float range = visibleSpot.x - result.vecEndPos.x;
		if ( range < bufferRange )
			visibleSpot.x = result.vecEndPos.x + bufferRange;
	}

	check = visibleSpot + Vector( 0, 999.9f, 0 );
	UTIL_TraceLine( visibleSpot, check, dont_ignore_monsters, ignore_glass, edict(), &result );
	if ( result.flFraction < 1.0f )
	{
		float range = result.vecEndPos.y - visibleSpot.y;
		if ( range < bufferRange )
			visibleSpot.y = result.vecEndPos.y - bufferRange;
	}

	check = visibleSpot + Vector( 0, -999.9f, 0 );
	UTIL_TraceLine( visibleSpot, check, dont_ignore_monsters, ignore_glass, edict(), &result );
	if ( result.flFraction < 1.0f )
	{
		float range = visibleSpot.y - result.vecEndPos.y;
		if ( range < bufferRange )
			visibleSpot.y = result.vecEndPos.y + bufferRange;
	}

	*pos = visibleSpot;
	return true;
}

void CCSBot::ReloadCheck( void )
{
	const float safeReloadWaitTime = 3.0f;
	const float reloadAmmoRatio = 0.6f;

	if ( GetEnemiesRemaining() == 0 )
		return;
	if ( IsDefusingBomb() || IsActiveWeaponReloading() )
		return;

	if ( IsActiveWeaponClipEmpty() )
	{
		if ( GetProfile()->GetSkill() > 0.5f && IsAttacking() )
		{
			if ( !GetActiveWeapon()->IsPistol() && !IsPistolEmpty() )
			{
				EquipPistol();
				return;
			}
		}
	}
	else
	{
		if ( !(GetTimeSinceLastSawEnemy() > safeReloadWaitTime && GetActiveWeaponAmmoRatio() <= reloadAmmoRatio) )
			return;
		if ( GetProfile()->GetSkill() > 0.5f && IsAttacking() )
			return;
	}

	if ( IsUsingAWP() && !IsActiveWeaponClipEmpty() )
		return;

	Reload();

	if ( GetNearbyEnemyCount() )
	{
		const float hideChance = 25.0f + 100.0f * GetProfile()->GetSkill();
		if ( !IsHiding() && RANDOM_FLOAT( 0.0f, 100.0f ) < hideChance )
		{
			const float safeTime = 5.0f;
			if ( GetTimeSinceLastSawEnemy() < safeTime )
			{
				PrintIfWatched( "Retreating to a safe spot to reload!\n" );
				const Vector *spot = FindNearbyRetreatSpot( this, 1000.0f );
				if ( spot )
				{
					IgnoreEnemies( 10.0f );
					Run();
					StandUp();
					Hide( spot, 0.0f );
				}
			}
		}
	}
}

void CCSBot::SilencerCheck( void )
{
	const float safeSilencerWaitTime = 3.5f;

	if ( IsDefusingBomb() || IsActiveWeaponReloading() || IsAttacking() )
		return;

	if ( !DoesActiveWeaponHaveSilencer() )
		return;

	if ( GetNearbyEnemyCount() )
		return;

	bool isSilencerOn = false;

	CBasePlayerWeapon *myGun = GetActiveWeapon();
	if ( !myGun )
		return;

	if ( myGun->m_iWeaponState & (WPNSTATE_USP_SILENCED | WPNSTATE_M4A1_SILENCED) )
		isSilencerOn = true;

	if ( isSilencerOn != GetProfile()->PrefersSilencer() && !m_bOwnsShield )
	{
		PrintIfWatched( "%s silencer!\n", isSilencerOn ? "Unequipping" : "Equipping" );
		myGun->SecondaryAttack();
	}
}

void CCSBot::OnTouchingWeapon( CWeaponBox *box )
{
	CBasePlayerItem *droppedGun = box->m_rgpPlayerItems[PRIMARY_WEAPON_SLOT];
	if ( !droppedGun )
		return;

	CBasePlayerWeapon *myGun = static_cast<CBasePlayerWeapon *>( m_rgpPlayerItems[PRIMARY_WEAPON_SLOT] );
	if ( !myGun || droppedGun->m_iId == myGun->m_iId )
		return;

	if ( !GetProfile()->HasPrimaryPreference() )
		return;

	const float safeTime = 2.5f;
	if ( GetTimeSinceLastSawEnemy() < safeTime )
		return;

	// In cs.so the back edge tests the count itself, without comparing i.
	for ( int i = 0; GetProfile()->GetWeaponPreferenceCount(); ++i )
	{
		int prefID = GetProfile()->GetWeaponPreference( i );
		if ( !IsPrimaryWeapon( prefID ) )
			continue;
		if ( myGun->m_iId == prefID )
			return;
		if ( droppedGun->m_iId == prefID )
		{
			DropPrimary( this );
			return;
		}
	}
}

bool CCSBot::IsFriendInLineOfFire( void )
{
	UTIL_MakeVectors( pev->v_angle + pev->punchangle );
	Vector aimDir = gpGlobals->v_forward;
	TraceResult result;
	Vector target = GetGunPosition() + 10000.0f * aimDir;
	UTIL_TraceLine( GetGunPosition(), target, dont_ignore_monsters, ignore_glass, edict(), &result );

	if ( result.pHit )
	{
		CBaseEntity *victim = CBaseEntity::Instance( result.pHit );
		if ( victim && victim->IsPlayer() && victim->IsAlive() )
			return ((CBasePlayer *)victim)->m_iTeam == m_iTeam;
	}
	return false;
}

float CCSBot::ComputeWeaponSightRange( void )
{
	UTIL_MakeVectors( pev->v_angle + pev->punchangle );
	Vector aimDir = gpGlobals->v_forward;
	TraceResult result;
	Vector target = GetGunPosition() + 10000.0f * aimDir;
	UTIL_TraceLine( GetGunPosition(), target, dont_ignore_monsters, ignore_glass, edict(), &result );

	return (GetGunPosition() - result.vecEndPos).Length();
}
