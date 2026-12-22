#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"
#include "hostage.h"

void MoveToState::OnEnter( CCSBot *me )
{
	if ( me->IsUsingKnife() && me->IsWellPastSafe() && !me->IsHurrying() )
		me->Walk();
	else
		me->Run();

	RouteType route;
	switch ( me->GetTask() )
	{
	case CCSBot::MOVE_TO_LAST_KNOWN_ENEMY_POSITION:
	case CCSBot::FIND_TICKING_BOMB:
	case CCSBot::DEFUSE_BOMB:
		route = FASTEST_ROUTE;
		break;

	default:
		route = SAFEST_ROUTE;
		break;
	}

	me->ComputePath( TheNavAreaGrid.GetNavArea( &m_goalPosition ), &m_goalPosition, route );

	m_radioedPlan = false;
	m_askedForCover = false;
}

void MoveToState::OnUpdate( CCSBot *me )
{
	if ( me->GetTask() == CCSBot::MOVE_TO_LAST_KNOWN_ENEMY_POSITION )
	{
		CBasePlayer *victim = static_cast<CBasePlayer *>( me->GetTaskEntity() );
		if ( !victim || !victim->IsAlive() )
		{
			me->PrintIfWatched( "The enemy I was chasing was killed - giving up.\n" );
			me->Idle();
			return;
		}
	}

	me->UpdateLookAround();

	CCSBotManager *ctrl = TheCSBots();
	switch ( ctrl->GetScenario() )
	{
	case CCSBotManager::SCENARIO_DEFUSE_BOMB:
		if ( me->GetTask() == CCSBot::FIND_TICKING_BOMB )
		{
			if ( !me->GetGameState()->IsBombPlanted() )
			{
				me->Idle();
				return;
			}

			if ( me->GetGameState()->GetPlantedBombsite() != CSGameState::UNKNOWN )
			{
				me->Idle();
				return;
			}

			for ( int z = 0; z < ctrl->GetZoneCount(); ++z )
			{
				if ( me->GetGameState()->IsBombsiteClear( z ) )
					continue;

				if ( ctrl->GetZone( z )->m_extent.Contains( &me->pev->origin ) )
				{
					me->GetGameState()->ClearBombsite( z );

					if ( me->m_iTeam == CT )
						me->GetChatter()->BombsiteClear( z );

					me->Idle();
					return;
				}
			}
		}
		else if ( me->m_iTeam == CT )
		{
			if ( me->GetGameState()->IsBombPlanted() )
			{
				if ( me->GetTask() != CCSBot::DEFUSE_BOMB )
				{
					me->Idle();
					return;
				}

				if ( me->CanSeePlantedBomb() && ctrl->GetBombDefuser() )
				{
					me->GetChatter()->Say( "CoveringFriend" );
					me->Idle();
					return;
				}
			}
		}
		else
		{
			if ( me->GetTask() == CCSBot::PLANT_BOMB && me->GetFriendsRemaining() )
			{
				if ( !m_askedForCover )
				{
					const float nearPlantSite = 50.0f;
					if ( me->IsAtBombsite() && me->GetPathDistanceRemaining() < nearPlantSite )
					{
						me->GetChatter()->PlantingTheBomb( me->GetPlace() );
						m_askedForCover = true;
					}

					if ( !m_radioedPlan )
					{
						const float radioTime = 2.0f;
						if ( gpGlobals->time - me->GetStateTimestamp() > radioTime )
						{
							me->GetChatter()->GoingToPlantTheBomb( TheNavAreaGrid.GetPlace( &m_goalPosition ) );
							m_radioedPlan = true;
						}
					}
				}
			}
		}
		break;

	case CCSBotManager::SCENARIO_RESCUE_HOSTAGES:
		if ( me->GetTask() == CCSBot::COLLECT_HOSTAGES )
		{
			CHostage *hostage = static_cast<CHostage *>( me->GetGoalEntity() );
			if ( !hostage || !hostage->IsValid() || hostage->IsFollowingSomeone() )
			{
				me->Idle();
				return;
			}

			const float repathToleranceSq = 75.0f * 75.0f;
			float error = (hostage->pev->origin - m_goalPosition).LengthSquared();
			if ( error > repathToleranceSq )
			{
				m_goalPosition = hostage->pev->origin;
				me->ComputePath( TheNavAreaGrid.GetNavArea( &m_goalPosition ), &m_goalPosition, SAFEST_ROUTE );
			}

			if ( !me->IsUsingLadder() )
			{
				Vector pos = hostage->pev->origin + Vector( 0, 0, 54.0f );
				Vector to = pos - me->pev->origin;

				const float watchHostageRange = 100.0f;
				if ( to.IsLengthLessThan( watchHostageRange ) )
				{
					me->SetLookAt( "Hostage", &pos, PRIORITY_LOW, 0.5f );

					NavRelativeDirType dir = (NavRelativeDirType)RANDOM_LONG( FORWARD, LEFT );
					switch ( dir )
					{
					case FORWARD: me->MoveForward(); break;
					case RIGHT: me->StrafeRight(); break;
					case BACKWARD: me->MoveBackward(); break;
					case LEFT: me->StrafeLeft(); break;
					}

					const float useRange = 50.0f;
					if ( to.IsLengthLessThan( useRange ) )
					{
						me->UseEntity( me->GetGoalEntity() );
						return;
					}
				}
			}
		}
		else if ( me->GetTask() == CCSBot::RESCUE_HOSTAGES )
		{
			if ( !me->GetHostageEscortCount() )
			{
				me->Idle();
				return;
			}
		}
		break;
	}

	if ( me->UpdatePathMovement() != CCSBot::PROGRESSING )
	{
		switch ( me->GetTask() )
		{
		case CCSBot::PLANT_BOMB:
			if ( me->IsAtBombsite() && me->IsCarryingBomb() )
			{
				me->PlantBomb();
				return;
			}
			break;

		case CCSBot::DEFUSE_BOMB:
			{
				if ( me->IsActiveWeaponReloading() )
					return;

				const Vector *bombPos = me->GetGameState()->GetBombPosition();
				if ( bombPos )
				{
					Vector toBomb;
					toBomb.x = bombPos->x - me->pev->origin.x;
					toBomb.y = bombPos->y - me->pev->origin.y;
					toBomb.z = bombPos->z - me->GetFeetZ();

					const float defuseRange = 100.0f;
					if ( toBomb.IsLengthLessThan( defuseRange ) )
					{
						me->DefuseBomb();
						return;
					}
				}
			}
			break;

		case CCSBot::MOVE_TO_LAST_KNOWN_ENEMY_POSITION:
			{
				CBasePlayer *victim = static_cast<CBasePlayer *>( me->GetTaskEntity() );
				if ( victim && victim->IsAlive() )
					me->GetChatter()->Say( "LostEnemy" );
			}
			break;
		}

		me->Idle();
	}
}

void MoveToState::OnExit( CCSBot *me )
{
	me->Run();
	me->SetDisposition( CCSBot::ENGAGE_AND_INVESTIGATE );
}
