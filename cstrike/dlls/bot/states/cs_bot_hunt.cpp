#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"
#include "hostage.h"

void HuntState::OnEnter( CCSBot *me )
{
	if ( me->IsUsingKnife() && me->IsWellPastSafe() && !me->IsHurrying() )
		me->Walk();
	else
		me->Run();

	me->StandUp();
	me->SetDisposition( CCSBot::ENGAGE_AND_INVESTIGATE );
	me->SetTask( CCSBot::SEEK_AND_DESTROY );

	me->DestroyPath();
}

void HuntState::OnUpdate( CCSBot *me )
{
	CCSBotManager *ctrl = TheCSBots();

	const float huntingTooLongTime = 30.0f;
	if ( gpGlobals->time - me->GetStateTimestamp() > huntingTooLongTime )
	{
		me->PrintIfWatched( "Giving up hunting, and being a rogue\n" );
		me->SetRogue( false );
		me->Idle();
		return;
	}

	if ( ctrl->GetScenario() == CCSBotManager::SCENARIO_DEFUSE_BOMB )
	{
		if ( me->m_iTeam == TERRORIST )
		{
			if ( me->IsCarryingBomb() )
			{
				const float safeTime = 3.0f;
				if ( ctrl->IsTimeToPlantBomb() || (me->IsAtBombsite() && me->GetTimeSinceLastSawEnemy() > safeTime) )
				{
					me->Idle();
					return;
				}
			}

			if ( me->NoticeLooseBomb() )
			{
				me->FetchBomb();
				return;
			}

			if ( !me->IsRogue() && me->GetGameState()->IsBombPlanted() && me->GetGameState()->GetBombPosition() )
			{
				me->SetTask( CCSBot::GUARD_TICKING_BOMB );
				me->Hide( TheNavAreaGrid.GetNavArea( me->GetGameState()->GetBombPosition() ) );
				return;
			}
		}
		else
		{
			if ( !me->IsRogue() && me->CanSeeLooseBomb() )
			{
				me->SetTask( CCSBot::GUARD_LOOSE_BOMB );
				me->Hide( ctrl->GetLooseBombArea() );
				me->GetChatter()->AnnouncePlan( "GoingToGuardLooseBomb", ctrl->GetLooseBombArea()->GetPlace() );
				return;
			}

			if ( ctrl->IsBombPlanted() )
			{
				if ( !me->IsRogue() || !ctrl->GetBombDefuser() )
				{
					me->Idle();
					return;
				}
			}
		}
	}
	else if ( ctrl->GetScenario() == CCSBotManager::SCENARIO_RESCUE_HOSTAGES )
	{
		if ( me->m_iTeam == TERRORIST )
		{
			if ( me->GetGameState()->AreAllHostagesBeingRescued() )
			{
				if ( me->GuardRandomZone( 500.0f ) )
				{
					me->SetTask( CCSBot::GUARD_HOSTAGE_RESCUE_ZONE );
					me->PrintIfWatched( "Trying to beat them to an escape zone!\n" );
					me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );
					me->GetChatter()->GuardingHostageEscapeZone( true );
					return;
				}
			}

			if ( !me->IsRogue() && !me->IsSafe() )
			{
				CHostage *hostage = me->GetGameState()->GetNearestVisibleFreeHostage();
				if ( hostage )
				{
					CNavArea *area = TheNavAreaGrid.GetNearestNavArea( &hostage->pev->origin );
					if ( area )
					{
						me->SetTask( CCSBot::GUARD_HOSTAGES );
						me->Hide( area );
						me->PrintIfWatched( "I'm guarding hostages\n" );
						me->GetChatter()->GuardingHostages( area->GetPlace(), true );
						return;
					}
				}
			}
		}
	}

	if ( me->ShouldInvestigateNoise() )
	{
		me->InvestigateNoise();
		return;
	}

	me->UpdateLookAround();

	if ( m_huntArea == me->GetLastKnownArea() || me->UpdatePathMovement() != CCSBot::PROGRESSING )
	{
		m_huntArea = NULL;
		float oldest = 0.0f;

		int areaCount = 0;
		const float minSize = 150.0f;
		NavAreaList::iterator iter;
		for ( iter = TheNavAreaList.begin(); iter != TheNavAreaList.end(); ++iter )
		{
			CNavArea *area = *iter;
			++areaCount;

			const Extent *extent = area->GetExtent();
			if ( extent->hi.x - extent->lo.x < minSize || extent->hi.y - extent->lo.y < minSize )
				continue;

			float age = gpGlobals->time - area->GetClearedTimestamp( me->m_iTeam - 1 );
			if ( age > oldest )
			{
				oldest = age;
				m_huntArea = area;
			}
		}

		// The current server always makes the random selection after the age scan.
		int which = RANDOM_LONG( 0, areaCount - 1 );
		for ( iter = TheNavAreaList.begin(); iter != TheNavAreaList.end(); ++iter )
		{
			m_huntArea = *iter;
			if ( which == 0 )
				break;

			--which;
		}

		me->ComputePath( m_huntArea, NULL, SAFEST_ROUTE );
	}
}

void HuntState::OnExit( CCSBot *me )
{
}
