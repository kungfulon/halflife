#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"

void AttackState::OnEnter( CCSBot *me )
{
	CBasePlayer *enemy = me->GetEnemy();

	me->PushPostureContext();
	me->DestroyPath();

	if ( enemy && me->IsUsingKnife() && !me->IsPlayerFacingMe( enemy ) )
		me->Walk();
	else
		me->Run();

	me->GetOffLadder();
	me->ResetStuckMonitor();
	m_repathTimer.Invalidate();

	m_haveSeenEnemy = me->IsEnemyVisible();
	m_nextDodgeStateTimestamp = 0.0f;
	m_firstDodge = true;
	m_isEnemyHidden = false;
	m_reacquireTimestamp = 0.0f;
	m_pinnedDownTimestamp = gpGlobals->time + RANDOM_FLOAT( 7.0f, 10.0f );
	m_shieldToggleTimestamp = gpGlobals->time + RANDOM_FLOAT( 2.0f, 10.0f );
	m_shieldForceOpen = false;

	if ( me->IsEscapingFromBomb() )
		me->EquipBestWeapon();

	if ( me->IsUsingKnife() )
	{
		m_crouchAndHold = false;
		me->StandUp();
	}
	else
	{
		if ( !m_crouchAndHold && enemy )
		{
			const float crouchFarRange = 750.0f;
			float crouchChance;
			if ( me->IsUsingSniperRifle() )
				crouchChance = 50.0f;
			else if ( (me->pev->origin - enemy->pev->origin).IsLengthGreaterThan( crouchFarRange ) )
				crouchChance = 50.0f;
			else
				crouchChance = (1.0f - me->GetProfile()->GetAggression()) * 20.0f;

			if ( RANDOM_FLOAT( 0, 100 ) < crouchChance )
			{
				TraceResult result;

				Vector origin = me->pev->origin;
				if ( !me->IsCrouching() )
					origin.z -= 20.0f;

				UTIL_TraceLine( origin, enemy->EyePosition(), ignore_monsters, ignore_glass, me->edict(), &result );
				if ( result.flFraction == 1.0f )
					m_crouchAndHold = true;
			}
		}

		if ( m_crouchAndHold )
		{
			me->Crouch();
			me->PrintIfWatched( "Crouch and hold attack!\n" );
		}
	}

	m_scopeTimestamp = 0.0f;
	m_didAmbushCheck = false;

	float skill = me->GetProfile()->GetSkill();

	float dodgeChance = 80.0f * skill;
	if ( me->IsUsingKnife() )
		dodgeChance *= 2.0f;
	if ( skill > 0.5f && me->IsOutnumbered() )
		dodgeChance = 100.0f;

	m_dodge = RANDOM_FLOAT( 0, 100 ) < dodgeChance;
	m_isCoward = RANDOM_FLOAT( 0, 100 ) > 100.0f * me->GetProfile()->GetAggression();
}

void AttackState::StopAttacking( CCSBot *me )
{
	if ( me->GetTask() == CCSBot::SNIPING )
		me->Hide( me->GetLastKnownArea(), -1.0f, 50.0f );
	else
		me->StopAttacking();
}

void AttackState::OnUpdate( CCSBot *me )
{
	me->ResetStuckMonitor();

	me->StopRapidFire();

	CBasePlayerWeapon *weapon = me->GetActiveWeapon();
	if ( weapon )
	{
		if ( weapon->m_iId == WEAPON_C4 ||
			 weapon->m_iId == WEAPON_HEGRENADE ||
			 weapon->m_iId == WEAPON_FLASHBANG ||
			 weapon->m_iId == WEAPON_SMOKEGRENADE )
			me->EquipBestWeapon();
	}

	CBasePlayer *enemy = me->GetEnemy();
	if ( !enemy )
	{
		StopAttacking( me );
		return;
	}

	if ( !m_haveSeenEnemy )
		m_haveSeenEnemy = me->IsEnemyVisible();

	if ( m_retreatTimer.IsElapsed() )
	{
		bool isPinnedDown = gpGlobals->time > m_pinnedDownTimestamp;
		if ( isPinnedDown || (me->IsOutnumbered() && m_isCoward) ||
			 (me->OutnumberedCount() > 1 && me->GetProfile()->GetAggression() < 1.0f) )
		{
			if ( isPinnedDown )
				me->GetChatter()->PinnedDown();
			else
				me->GetChatter()->Scared();

			m_retreatTimer.Start( RANDOM_FLOAT( 3.0f, 15.0f ) );

			if ( me->TryToRetreat() )
			{
				if ( me->IsUsingSniperRifle() )
					me->EquipPistol();
			}
			else
			{
				me->PrintIfWatched( "I want to retreat, but no safe spots nearby!\n" );
			}
		}
	}

	if ( me->IsUsingKnife() )
	{
		m_crouchAndHold = false;
		me->StandUp();

		if ( me->IsPlayerFacingMe( enemy ) )
		{
			me->ForceRun( 5.0f );
			me->Hurry( 10.0f );
		}
		else
		{
			me->Walk();
		}

		me->FireWeaponAtEnemy();

		bool repath = false;
		if ( !me->HasPath() )
			repath = true;
		else
		{
			const float repathRange = 100.0f;
			if ( (*me->GetPathEndpoint() - enemy->pev->origin).IsLengthGreaterThan( repathRange ) )
				repath = true;
		}

		if ( repath && m_repathTimer.IsElapsed() )
		{
			me->ComputePath( TheNavAreaGrid.GetNearestNavArea( &enemy->pev->origin ), &enemy->pev->origin, FASTEST_ROUTE );
			m_repathTimer.Start( 0.5f );
		}

		if ( me->UpdatePathMovement( false ) != CCSBot::PROGRESSING )
			me->DestroyPath();

		return;
	}

	if ( me->HasShield() )
	{
		if ( me->IsEnemyVisible() && !m_shieldForceOpen )
		{
			if ( !me->IsRecognizedEnemyReloading() && !me->IsReloading() && me->IsPlayerLookingAtMe( enemy ) )
			{
				if ( !me->IsProtectedByShield() )
					me->SecondaryAttack();
			}
			else
			{
				if ( me->IsProtectedByShield() )
					me->SecondaryAttack();
			}
		}
		else
		{
			if ( me->IsProtectedByShield() )
				me->SecondaryAttack();
		}

		if ( gpGlobals->time > m_shieldToggleTimestamp )
		{
			m_shieldToggleTimestamp = gpGlobals->time + RANDOM_FLOAT( 0.5f, 2.0f );
			m_shieldForceOpen = !m_shieldForceOpen;
		}
	}

	if ( me->IsUsingSniperRifle() )
	{
		const float sniperMinRange = 310.0f;
		if ( (enemy->pev->origin - me->pev->origin).IsLengthLessThan( sniperMinRange ) )
			me->EquipPistol();
	}
	else if ( me->IsUsingShotgun() )
	{
		const float shotgunMaxRange = 1000.0f;
		if ( (enemy->pev->origin - me->pev->origin).IsLengthGreaterThan( shotgunMaxRange ) )
			me->EquipPistol();
	}

	if ( me->IsUsingSniperRifle() )
	{
		if ( me->m_bResumeZoom )
		{
			m_scopeTimestamp = gpGlobals->time;
			return;
		}

		Vector toAimSpot3D = me->m_aimSpot - me->pev->origin;
		float targetRange = toAimSpot3D.Length();

		if ( me->GetZoomLevel() == CCSBot::NO_ZOOM )
		{
			if ( me->AdjustZoom( targetRange ) )
				m_scopeTimestamp = gpGlobals->time;
		}

		const float waitScopeTime = me->GetProfile()->GetReactionTime() + 0.2f;
		if ( gpGlobals->time - m_scopeTimestamp < waitScopeTime )
			return;
	}

	if ( me->IsAwareOfEnemyDeath() )
	{
		if ( me->GetLastVictimID() == enemy->entindex() && me->GetNearbyEnemyCount() <= 1 )
			me->GetChatter()->KilledMyEnemy( enemy->entindex() );

		StopAttacking( me );
		return;
	}

	float notSeenEnemyTime = gpGlobals->time - me->GetLastSawEnemyTimestamp();
	if ( !me->IsEnemyVisible() )
	{
		if ( notSeenEnemyTime > 0.5f && me->CanHearNearbyEnemyGunfire( -1.0f ) )
		{
			StopAttacking( me );
			me->SetLookAt( "Nearby enemy gunfire", me->GetNoisePosition(), PRIORITY_HIGH );
			me->PrintIfWatched( "Checking nearby threatening enemy gunfire!\n" );
			return;
		}

		if ( notSeenEnemyTime > 0.25f )
			m_isEnemyHidden = true;

		if ( notSeenEnemyTime > 0.1f )
		{
			if ( me->GetDisposition() == CCSBot::ENGAGE_AND_INVESTIGATE )
			{
				if ( m_haveSeenEnemy && !m_didAmbushCheck )
				{
					float hideChance = 33.3f;
					if ( RANDOM_FLOAT( 0, 100 ) < hideChance )
					{
						float ambushTime = RANDOM_FLOAT( 3.0f, 15.0f );

						const Vector *spot = FindNearbyRetreatSpot( me, 200.0f );
						if ( spot )
						{
							me->IgnoreEnemies( 1.0f );
							me->Run();
							me->StandUp();
							me->Hide( spot, ambushTime, true );
							return;
						}
					}

					m_didAmbushCheck = true;
				}
			}
			else
			{
				StopAttacking( me );
				return;
			}
		}
	}
	else
	{
		m_didAmbushCheck = false;
		if ( m_isEnemyHidden )
		{
			m_reacquireTimestamp = gpGlobals->time + me->GetProfile()->GetReactionTime();
			m_isEnemyHidden = false;
		}
	}

	float chaseTime = 2.0f + 2.0f * (1.0f - me->GetProfile()->GetAggression());
	if ( me->IsUsingSniperRifle() )
		chaseTime += 3.0f;
	else if ( me->IsCrouching() )
		chaseTime += 1.0f;

	if ( !me->IsEnemyVisible() && (notSeenEnemyTime > chaseTime || !m_haveSeenEnemy) )
	{
		if ( me->GetTask() == CCSBot::SNIPING )
		{
			StopAttacking( me );
			return;
		}

		me->SetTask( CCSBot::MOVE_TO_LAST_KNOWN_ENEMY_POSITION, enemy );
		me->MoveTo( me->GetLastKnownEnemyPosition(), SAFEST_ROUTE );
		return;
	}

	const float hurtRecentlyTime = 3.0f;
	if ( !me->IsEnemyVisible() &&
		 me->GetTimeSinceAttacked() < hurtRecentlyTime &&
		 me->GetAttacker() &&
		 me->GetAttacker() != me->GetEnemy() )
	{
		if ( me->IsVisible( me->GetAttacker(), true ) )
		{
			me->Attack( me->GetAttacker() );
			me->PrintIfWatched( "Switching targets to retaliate against new attacker!\n" );
		}
		return;
	}

	if ( gpGlobals->time > m_reacquireTimestamp )
		me->FireWeaponAtEnemy();

	if ( m_dodge && !me->IsUsingSniperRifle() && !m_crouchAndHold )
	{
		Vector toEnemy = enemy->pev->origin - me->pev->origin;
		float range = toEnemy.Length2D();

		const float hysterisRange = 125.0f;
		float minRange = me->GetCombatRange() - hysterisRange;
		float maxRange = me->GetCombatRange() + hysterisRange;

		if ( me->GetProfile()->GetSkill() < 0.66f || !me->IsEnemyVisible() )
		{
			if ( range > maxRange )
				me->MoveForward();
			else if ( range < minRange )
				me->MoveBackward();
		}

		const float dodgeRange = 2000.0f;
		if ( range > dodgeRange || !me->IsPlayerFacingMe( enemy ) )
		{
			m_dodgeState = STEADY_ON;
			m_nextDodgeStateTimestamp = 0.0f;
		}
		else if ( gpGlobals->time >= m_nextDodgeStateTimestamp )
		{
			int next;
			do
			{
				const float jumpChance = 33.3f;
				if ( m_firstDodge && me->GetProfile()->GetSkill() > 0.5f &&
					 RANDOM_FLOAT( 0, 100 ) < jumpChance && !me->IsNotMoving() )
					next = RANDOM_LONG( STEADY_ON, JUMP );
				else
					next = RANDOM_LONG( STEADY_ON, SLIDE_RIGHT );
			}
			while ( !m_firstDodge && next == m_dodgeState );

			m_dodgeState = (DodgeStateType)next;
			m_nextDodgeStateTimestamp = gpGlobals->time + RANDOM_FLOAT( 0.3f, 1.0f );
			m_firstDodge = false;
		}

		switch ( m_dodgeState )
		{
		case STEADY_ON:
			break;
		case SLIDE_LEFT:
			me->StrafeLeft();
			break;
		case SLIDE_RIGHT:
			me->StrafeRight();
			break;
		case JUMP:
			if ( me->IsEnemyVisible() )
				me->Jump( false );
			break;
		}
	}
}

void AttackState::OnExit( CCSBot *me )
{
	me->PrintIfWatched( "AttackState:OnExit()\n" );
	m_crouchAndHold = false;

	me->ForgetNoise();
	me->ResetStuckMonitor();
	me->PopPostureContext();

	if ( me->IsProtectedByShield() )
		me->SecondaryAttack();

	me->StopRapidFire();
	me->ClearSurpriseDelay();
}
