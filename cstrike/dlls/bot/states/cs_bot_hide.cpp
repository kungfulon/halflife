#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"
#include "hostage.h"

void HideState::OnEnter( CCSBot *me )
{
	m_isAtSpot = false;

	if ( m_duration < 0.0f )
		m_duration = RANDOM_FLOAT( 30.0f, 60.0f );

	if ( RANDOM_FLOAT( 0, 100 ) < 50.0f )
		m_isHoldingPosition = true;

	if ( m_isHoldingPosition )
		m_holdPositionTime = RANDOM_FLOAT( 3.0f, 10.0f );
	else
		m_holdPositionTime = 0.0f;

	m_heardEnemy = false;
	m_firstHeardEnemyTime = 0.0f;
	m_retry = 0;

	if ( me->IsFollowing() )
		m_leaderAnchorPos = me->GetFollowLeader()->pev->origin;
}

void HideState::OnUpdate( CCSBot *me )
{
	CCSBotManager *ctrl = TheCSBots();

	if ( !me->IsActiveWeaponReloading() )
	{
		if ( gpGlobals->time - me->GetStateTimestamp() > m_duration )
		{
			if ( me->GetTask() == CCSBot::GUARD_LOOSE_BOMB )
			{
				me->Hide( ctrl->GetLooseBombArea() );
				return;
			}
			else if ( me->GetTask() == CCSBot::GUARD_BOMB_ZONE )
			{
				const CCSBotManager::Zone *zone = ctrl->GetClosestZone( &me->pev->origin );
				if ( zone )
				{
					CNavArea *area = ctrl->GetRandomAreaInZone( zone );
					if ( area )
					{
						me->Hide( area );
						return;
					}
				}
			}
			else if ( me->GetTask() == CCSBot::GUARD_HOSTAGE_RESCUE_ZONE )
			{
				if ( me->GuardRandomZone( 500.0f ) )
				{
					me->SetTask( CCSBot::GUARD_HOSTAGE_RESCUE_ZONE );
					me->PrintIfWatched( "Continuing to guard hostage rescue zones\n" );
					me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );
					me->GetChatter()->GuardingHostageEscapeZone( true );
					return;
				}
			}

			me->Idle();
			return;
		}

		if ( me->IsFollowing() )
		{
			CBasePlayer *leader = me->GetFollowLeader();

			float runThreshold = 200.0f;
			if ( leader->pev->velocity.IsLengthGreaterThan( runThreshold ) )
			{
				me->Follow( leader );
				return;
			}

			const float followRange = 250.0f;
			if ( (m_leaderAnchorPos - leader->pev->origin).IsLengthGreaterThan( followRange ) )
			{
				me->Follow( leader );
				return;
			}
		}

		switch ( ctrl->GetScenario() )
		{
		case CCSBotManager::SCENARIO_DEFUSE_BOMB:
			if ( me->m_iTeam == CT )
			{
				if ( me->GetTask() == CCSBot::HOLD_POSITION &&
					 ctrl->IsBombPlanted() && ctrl->GetBombPlantTimestamp() > me->GetStateTimestamp() )
				{
					me->Idle();
					return;
				}
				if ( me->GetTask() == CCSBot::GUARD_BOMB_DEFUSER && !ctrl->GetBombDefuser() )
				{
					me->Idle();
					return;
				}
				if ( me->GetTask() == CCSBot::GUARD_LOOSE_BOMB && !ctrl->GetLooseBomb() )
				{
					me->GetChatter()->TheyPickedUpTheBomb();
					me->Idle();
					return;
				}
				if ( me->GetTask() == CCSBot::GUARD_BOMB_ZONE && me->GetGameState()->IsLooseBombLocationKnown() )
				{
					me->Idle();
					return;
				}

				if ( me->IsDoingScenario() )
				{
					if ( me->GetTask() == CCSBot::GUARD_BOMB_ZONE && ctrl->IsBombPlanted() )
					{
						me->Idle();
						return;
					}
				}
			}
			else if ( ctrl->GetBombDefuser() )
			{
				Vector toDefuser = ctrl->GetBombDefuser()->pev->origin - me->pev->origin;

				const float hearDefuseRange = 2000.0f;
				if ( toDefuser.IsLengthLessThan( hearDefuseRange ) )
				{
					if ( me->CanSeePlantedBomb() )
					{
						me->Attack( ctrl->GetBombDefuser() );
					}
					else
					{
						me->MoveTo( &ctrl->GetBombDefuser()->pev->origin, FASTEST_ROUTE );
						me->InhibitLookAround( 10.0f );
					}
					return;
				}
			}
			break;

		case CCSBotManager::SCENARIO_RESCUE_HOSTAGES:
			if ( me->GetTask() == CCSBot::GUARD_HOSTAGES )
			{
				if ( me->GetGameState()->AreAllHostagesBeingRescued() || me->GetGameState()->AreAllHostagesGone() )
				{
					me->Idle();
					return;
				}
			}
			else if ( me->GetTask() == CCSBot::GUARD_HOSTAGE_RESCUE_ZONE )
			{
				CBaseEntity *hostage = me->GetGameState()->GetNearestVisibleFreeHostage();
				if ( hostage )
				{
					CNavArea *area = TheNavAreaGrid.GetNearestNavArea( &hostage->pev->origin );
					if ( area )
					{
						me->SetTask( CCSBot::GUARD_HOSTAGES );
						me->Hide( area );
						me->PrintIfWatched( "I'm guarding hostages I found\n" );
						return;
					}
				}
			}
			break;
		}

		bool isSettledInSniper = me->IsSniper() && m_isAtSpot;

		if ( !me->IsActiveWeaponReloading() && !isSettledInSniper &&
			 me->GetDisposition() == CCSBot::ENGAGE_AND_INVESTIGATE )
		{
			if ( m_isHoldingPosition && m_heardEnemy && gpGlobals->time - m_firstHeardEnemyTime > m_holdPositionTime )
			{
				me->InvestigateNoise();
				return;
			}

			if ( me->ShouldInvestigateNoise() )
			{
				if ( m_isAtSpot && m_isHoldingPosition )
				{
					if ( !m_heardEnemy )
					{
						m_heardEnemy = true;
						m_firstHeardEnemyTime = gpGlobals->time;
						me->PrintIfWatched( "Heard enemy, holding position for %f2.1 seconds...\n", m_holdPositionTime );
					}
				}
				else
				{
					me->InvestigateNoise();
					return;
				}
			}
		}
	}

	me->UpdateLookAround();

	if ( m_isAtSpot )
	{
		me->Crouch();

		if ( me->HasShield() && !me->IsProtectedByShield() )
			me->SecondaryAttack();

		const float hurtRecentlyTime = 1.0f;
		if ( !me->IsEnemyVisible() && me->GetTimeSinceAttacked() < hurtRecentlyTime )
		{
			me->Idle();
			return;
		}

		if ( !me->IsDoingScenario() )
		{
			if ( me->m_iTeam == CT )
			{
				if ( me->GetTask() == CCSBot::GUARD_BOMB_ZONE &&
					 me->IsAtHidingSpot() && ctrl->IsBombPlanted() )
				{
					if ( me->GetNearbyEnemyCount() == 0 )
					{
						const float someTime = 30.0f;
						const float littleTime = 11.0f;

						if ( ctrl->GetBombTimeLeft() > someTime )
							me->GetChatter()->Encourage( "BombsiteSecure", RANDOM_FLOAT( 10, 15 ), 3.0f );
						else if ( ctrl->GetBombTimeLeft() > littleTime )
							me->GetChatter()->Encourage( "WaitingForHumanToDefuseBomb", RANDOM_FLOAT( 5, 8 ), 3.0f );
						else
							me->GetChatter()->Encourage( "WaitingForHumanToDefuseBombPanic", RANDOM_FLOAT( 3, 4 ), 3.0f );
					}
				}

				if ( me->GetTask() == CCSBot::GUARD_HOSTAGES && me->IsAtHidingSpot() &&
					 me->GetNearbyEnemyCount() == 0 )
				{
					CHostage *hostage = me->GetGameState()->GetNearestVisibleFreeHostage();
					if ( hostage )
					{
						me->GetChatter()->Encourage( "WaitingForHumanToRescueHostages", RANDOM_FLOAT( 10, 15 ), 3.0f );
					}
				}
			}
		}
	}
	else
	{
		float range;
		CBasePlayer *camper = UTIL_GetClosestPlayer( &m_hidingSpot, &range );

		const float closeRange = 75.0f;
		if ( camper && camper != me && range < closeRange && me->IsVisible( camper, true ) )
		{
			me->PrintIfWatched( "Someone's in my hiding spot - picking another...\n" );

			const int maxRetries = 3;
			if ( m_retry++ >= maxRetries )
			{
				me->PrintIfWatched( "Can't find a free hiding spot, giving up.\n" );
				me->Idle();
				return;
			}

			me->Hide( TheNavAreaGrid.GetNavArea( &m_hidingSpot ) );
			return;
		}

		Vector toSpot;
		toSpot.x = m_hidingSpot.x - me->pev->origin.x;
		toSpot.y = m_hidingSpot.y - me->pev->origin.y;
		toSpot.z = m_hidingSpot.z - me->GetFeetZ();
		float dist = toSpot.Length();

		const float crouchDist = 200.0f;
		if ( dist < crouchDist )
			me->Crouch();

		const float atDist = 20.0f;
		if ( dist < atDist )
		{
			m_isAtSpot = true;
			me->ComputeApproachPoints();
			me->EquipBestWeapon( true );
			me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );

			if ( me->GetTask() == CCSBot::MOVE_TO_SNIPER_SPOT )
				me->SetTask( CCSBot::SNIPING );

			TraceResult result;
			float outAngle = 0.0f;
			float outAngleRange = 0.0f;
			for ( float angle = 0.0f; angle < 360.0f; angle += 45.0f )
			{
				UTIL_TraceLine( *me->GetEyePosition(), *me->GetEyePosition() + 1000.0f * Vector( BotCOS( angle ), BotSIN( angle ), 0 ),
					ignore_monsters, ignore_glass, me->edict(), &result );
				if ( result.flFraction > outAngleRange )
				{
					outAngleRange = result.flFraction;
					outAngle = angle;
				}
			}

			me->SetLookAheadAngle( outAngle );
		}

		if ( me->UpdatePathMovement() != CCSBot::PROGRESSING && !m_isAtSpot )
		{
			me->PrintIfWatched( "Can't get to my hiding spot - finding another...\n" );

			const Vector *pos = FindNearbyHidingSpot( me, &m_hidingSpot, m_searchFromArea, m_range, me->IsSniper() );
			if ( !pos )
			{
				me->PrintIfWatched( "No available hiding spots - hiding where I'm at.\n" );
				// Both stores in the original target the x component.
				m_hidingSpot.x = me->pev->origin.x;
				m_hidingSpot.x = me->pev->origin.y;
				m_hidingSpot.z = me->GetFeetZ();
			}
			else
				m_hidingSpot = *pos;

			if ( !me->ComputePath( TheNavAreaGrid.GetNavArea( &m_hidingSpot ), &m_hidingSpot, FASTEST_ROUTE ) )
			{
				me->PrintIfWatched( "Can't pathfind to hiding spot\n" );
				me->Idle();
				return;
			}
		}
	}
}

void HideState::OnExit( CCSBot *me )
{
	m_isHoldingPosition = false;
	me->StandUp();
	me->ResetStuckMonitor();
	me->ClearLookAt();
	me->ClearApproachPoints();

	if ( me->HasShield() && me->IsProtectedByShield() )
		me->SecondaryAttack();
}
