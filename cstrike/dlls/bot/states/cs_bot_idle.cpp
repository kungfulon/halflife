#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"
#include "hostage.h"

const float sniperHideRange = 2000.0f;

void IdleState::OnEnter( CCSBot *me )
{
	me->DestroyPath();
	me->SetEnemy( NULL );

	if ( me->IsUsingKnife() && me->IsWellPastSafe() && !me->IsHurrying() )
		me->Walk();

	me->SetTask( CCSBot::SEEK_AND_DESTROY );
	me->SetDisposition( CCSBot::ENGAGE_AND_INVESTIGATE );
}

void IdleState::OnUpdate( CCSBot *me )
{
	if ( !me->GetLastKnownArea() && !me->StayOnNavMesh() )
		return;

	if ( cv_bot_zombie.value > 0.0f )
	{
		me->ResetStuckMonitor();
		return;
	}

	CCSBotManager *ctrl = TheCSBots();

	if ( me->IsSafe() )
	{
		if ( !me->EquipGrenade() )
		{
			if ( me->GetProfile()->GetSkill() > 0.33f )
				me->EquipKnife();
		}
	}

	if ( me->GetGameState()->IsRoundOver() )
	{
		if ( me->GetHostageEscortCount() )
		{
			const CCSBotManager::Zone *zone = ctrl->GetClosestZone( me->GetLastKnownArea(), PathCost( me, FASTEST_ROUTE ) );
			me->SetTask( CCSBot::RESCUE_HOSTAGES );
			me->Run();
			me->SetDisposition( CCSBot::SELF_DEFENSE );
			me->MoveTo( ctrl->GetRandomPositionInZone( zone ), FASTEST_ROUTE );
			me->PrintIfWatched( "Trying to rescue hostages at the end of the round\n" );
		}
		else
		{
			me->Hunt();
		}
		return;
	}

	const float defenseSniperCampChance = 75.0f;
	const float offenseSniperCampChance = 10.0f;

	if ( me->IsFollowing() )
	{
		me->ContinueFollowing();
		return;
	}

	switch ( ctrl->GetScenario() )
	{
	case CCSBotManager::SCENARIO_DEFUSE_BOMB:
		if ( me->m_iTeam == TERRORIST )
		{
			if ( me->GetGameState()->IsBombPlanted() )
			{
				if ( me->GetGameState()->GetPlantedBombsite() != CSGameState::UNKNOWN )
				{
					const CCSBotManager::Zone *zone = ctrl->GetZone( me->GetGameState()->GetPlantedBombsite() );
					if ( zone )
					{
						me->SetTask( CCSBot::GUARD_TICKING_BOMB );

						Place place = TheNavAreaGrid.GetPlace( &zone->m_center );
						if ( place != UNDEFINED_PLACE )
						{
							const Vector *spot = FindRandomHidingSpot( me, place, me->IsSniper() );
							if ( spot )
							{
								me->Hide( spot );
								return;
							}
						}

						me->Hide( TheNavAreaGrid.GetNearestNavArea( &zone->m_center ) );
						return;
					}
				}
				else
				{
					me->GetChatter()->RequestBombLocation();

					int zoneIndex = me->GetGameState()->GetNextBombsiteToSearch();
					const Vector *pos = ctrl->GetRandomPositionInZone( ctrl->GetZone( zoneIndex ) );
					if ( pos )
					{
						me->SetTask( CCSBot::FIND_TICKING_BOMB );
						me->MoveTo( pos );
						return;
					}
				}
			}
			else if ( me->IsCarryingBomb() )
			{
				if ( me->IsAtBombsite() )
				{
					me->SetTask( CCSBot::PLANT_BOMB );
					me->PlantBomb();
					me->GetChatter()->PlantingTheBomb( me->GetPlace() );
					return;
				}

				if ( ctrl->IsTimeToPlantBomb() )
				{
					const CCSBotManager::Zone *zone = ctrl->GetClosestZone( me->GetLastKnownArea(), PathCost( me, SAFEST_ROUTE ) );
					if ( zone )
					{
						const Vector *pos = ctrl->GetRandomPositionInZone( zone );
						if ( pos )
						{
							me->SetTask( CCSBot::PLANT_BOMB );
							me->Run();
							me->MoveTo( pos );
							return;
						}
					}
				}
			}
			else
			{
				if ( me->GetFriendsRemaining() && me->IsSniper() && RANDOM_FLOAT( 0, 100 ) < offenseSniperCampChance )
				{
					me->SetTask( CCSBot::MOVE_TO_SNIPER_SPOT );
					me->Hide( me->GetLastKnownArea(), RANDOM_FLOAT( 10.0f, 30.0f ), sniperHideRange );
					me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );
					me->PrintIfWatched( "Sniping!\n" );
					return;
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
		}
		else
		{
			if ( me->GetGameState()->IsBombPlanted() )
			{
				const Vector *bombPos = me->GetGameState()->GetBombPosition();
				if ( bombPos )
				{
					if ( ctrl->GetBombDefuser() )
					{
						if ( !me->IsRogue() )
						{
							me->SetTask( CCSBot::GUARD_BOMB_DEFUSER );
							me->Hide( TheNavAreaGrid.GetNavArea( bombPos ) );
							return;
						}
					}
					else if ( me->IsDoingScenario() )
					{
						me->SetTask( CCSBot::DEFUSE_BOMB );
						me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );
						me->MoveTo( bombPos );
						return;
					}
					else
					{
						me->SetTask( CCSBot::GUARD_BOMB_ZONE );
						me->Hide( TheNavAreaGrid.GetNavArea( bombPos ) );
						me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );
						return;
					}
				}
				else if ( me->GetGameState()->GetPlantedBombsite() != CSGameState::UNKNOWN )
				{
					const CCSBotManager::Zone *zone = ctrl->GetZone( me->GetGameState()->GetPlantedBombsite() );
					if ( zone )
					{
						if ( me->IsDoingScenario() )
						{
							me->SetTask( CCSBot::DEFUSE_BOMB );
							me->MoveTo( &zone->m_center );
							me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );
							return;
						}
						else
						{
							me->SetTask( CCSBot::GUARD_BOMB_ZONE );
							me->Hide( TheNavAreaGrid.GetNavArea( &zone->m_center ) );
							me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );
							return;
						}
					}
				}
				else
				{
					const CCSBotManager::Zone *zone = NULL;
					float travelDistance = 1.0e7f;

					for ( int z = 0; z < ctrl->GetZoneCount(); ++z )
					{
						if ( !ctrl->GetZone( z )->m_areaCount )
							continue;
						if ( me->GetGameState()->IsBombsiteClear( z ) )
							continue;

						ShortestPathCost pathCost;
						float dist = NavAreaTravelDistance( me->GetLastKnownArea(),
							TheNavAreaGrid.GetNearestNavArea( &ctrl->GetZone( z )->m_center ), pathCost );
						if ( dist < travelDistance )
						{
							zone = ctrl->GetZone( z );
							travelDistance = dist;
						}
					}

					if ( zone )
					{
						const float farAwayRange = 2000.0f;
						if ( travelDistance > farAwayRange )
							zone = NULL;
					}

					if ( !zone )
					{
						int zoneIndex = me->GetGameState()->GetNextBombsiteToSearch();
						zone = ctrl->GetZone( zoneIndex );
					}

					if ( zone )
					{
						const Vector *pos = ctrl->GetRandomPositionInZone( zone );
						if ( pos )
						{
							me->SetTask( CCSBot::FIND_TICKING_BOMB );
							me->MoveTo( pos );
							return;
						}
					}
				}
			}

			if ( me->IsSniper() )
			{
				if ( RANDOM_FLOAT( 0, 100 ) <= defenseSniperCampChance )
				{
					CNavArea *snipingArea = NULL;

					if ( me->GetGameState()->IsLooseBombLocationKnown() )
					{
						snipingArea = TheNavAreaGrid.GetNearestNavArea( me->GetGameState()->GetBombPosition() );
						me->PrintIfWatched( "Sniping near loose bomb\n" );
					}
					else
					{
						const CCSBotManager::Zone *zone = ctrl->GetRandomZone();
						if ( zone )
						{
							snipingArea = ctrl->GetRandomAreaInZone( zone );
							me->PrintIfWatched( "Sniping near bombsite\n" );
						}
					}

					if ( snipingArea )
					{
						me->SetTask( CCSBot::MOVE_TO_SNIPER_SPOT );
						me->Hide( snipingArea, -1.0f, sniperHideRange );
						me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );
						return;
					}
				}
			}

			if ( !me->IsRogue() && !ctrl->IsDefenseRushing() && !me->GetGameState()->IsLooseBombLocationKnown() )
			{
				if ( me->IsSafe() || me->HasNotSeenEnemyForLongTime() )
				{
					float guardBombsiteChance = -34.0f * me->GetMorale();
					if ( RANDOM_FLOAT( 0, 100 ) < guardBombsiteChance )
					{
						CNavArea *area; // The older DWARF also declares area in the inner zone scope.
						float guardRange = 500.0f + (me->GetMorale() + 3) * 100.0f;
						const CCSBotManager::Zone *zone = ctrl->GetRandomZone();
						if ( zone )
						{
							CNavArea *area = ctrl->GetRandomAreaInZone( zone );
							if ( area )
							{
								me->PrintIfWatched( "I'm guarding a bombsite\n" );
								me->GetChatter()->AnnouncePlan( "GoingToDefendBombsite", area->GetPlace() );
								me->SetTask( CCSBot::GUARD_BOMB_ZONE );
								me->Hide( area, -1.0f, guardRange );
								me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );
								return;
							}
						}
					}
				}
			}
		}
		break;

	case CCSBotManager::SCENARIO_ESCORT_VIP:
		if ( me->m_iTeam == TERRORIST )
		{
			if ( me->IsSniper() )
			{
				if ( RANDOM_FLOAT( 0, 100 ) <= defenseSniperCampChance )
				{
					const CCSBotManager::Zone *zone = ctrl->GetRandomZone();
					if ( zone )
					{
						CNavArea *area = ctrl->GetRandomAreaInZone( zone );
						if ( area )
						{
							me->SetTask( CCSBot::MOVE_TO_SNIPER_SPOT );
							me->Hide( area, -1.0f, sniperHideRange );
							me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );
							me->PrintIfWatched( "Sniping near escape zone\n" );
							return;
						}
					}
				}
			}

			if ( !me->IsRogue() && !ctrl->IsDefenseRushing() )
			{
				float guardEscapeZoneChance = -34.0f * me->GetMorale();
				if ( RANDOM_FLOAT( 0, 100 ) < guardEscapeZoneChance )
				{
					const CCSBotManager::Zone *zone = ctrl->GetRandomZone();
					if ( zone )
					{
						CNavArea *area = ctrl->GetRandomAreaInZone( zone );
						if ( area )
						{
							me->SetTask( CCSBot::GUARD_VIP_ESCAPE_ZONE );
							me->PrintIfWatched( "I'm guarding an escape zone\n" );

							float escapeGuardRange = 750.0f + 250.0f * (me->GetMorale() + 3);
							me->Hide( area, -1.0f, escapeGuardRange );
							me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );
							return;
						}
					}
				}
			}
		}
		else if ( me->m_bIsVIP )
		{
			const float earlyTime = 20.0f;
			const CCSBotManager::Zone *zone;
			if ( ctrl->GetElapsedRoundTime() < earlyTime )
				zone = ctrl->GetRandomZone();
			else
				zone = ctrl->GetClosestZone( me->GetLastKnownArea(), PathCost( me, SAFEST_ROUTE ) );

			if ( zone )
			{
				const Vector *pos = ctrl->GetRandomPositionInZone( zone );
				if ( pos )
				{
					me->SetTask( CCSBot::VIP_ESCAPE );
					me->Run();
					me->MoveTo( pos );

					const float repeatTime = 30.0f;
					if ( me->GetFriendsRemaining() &&
						 ctrl->GetRadioMessageInterval( EVENT_RADIO_FOLLOW_ME, me->m_iTeam ) > repeatTime )
						me->SendRadioMessage( EVENT_RADIO_FOLLOW_ME );
					return;
				}
			}
		}
		else
		{
			if ( me->GetFriendsRemaining() && me->IsSniper() && RANDOM_FLOAT( 0, 100 ) < offenseSniperCampChance )
			{
				me->SetTask( CCSBot::MOVE_TO_SNIPER_SPOT );
				me->Hide( me->GetLastKnownArea(), RANDOM_FLOAT( 10.0f, 30.0f ), sniperHideRange );
				me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );
				me->PrintIfWatched( "Sniping!\n" );
				return;
			}
		}
		break;

	case CCSBotManager::SCENARIO_RESCUE_HOSTAGES:
		if ( me->m_iTeam == TERRORIST )
		{
			bool campHostages = true;
			if ( !me->IsSafe() )
			{
				if ( me->GetGameState()->HaveSomeHostagesBeenTaken() || me->GetGameState()->AreAllHostagesBeingRescued() )
				{
					campHostages = false;
				}
				else
				{
					const float campZoneChance = (ctrl->GetElapsedRoundTime() - me->GetSafeTime()) * 100.0f / 120.0f;
					campHostages = RANDOM_FLOAT( 0, 100 ) > campZoneChance;
				}
			}

			if ( me->IsSniper() )
			{
				if ( RANDOM_FLOAT( 0, 100 ) <= defenseSniperCampChance )
				{
					const Vector *hostagePos = me->GetGameState()->GetRandomFreeHostagePosition();
					if ( hostagePos && campHostages )
					{
						me->SetTask( CCSBot::MOVE_TO_SNIPER_SPOT );
						me->PrintIfWatched( "Sniping near hostages\n" );
						me->Hide( TheNavAreaGrid.GetNearestNavArea( hostagePos ), -1.0f, sniperHideRange );
						me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );
						return;
					}

					if ( me->GuardRandomZone( 2000.0f ) )
					{
						me->SetTask( CCSBot::MOVE_TO_SNIPER_SPOT );
						me->PrintIfWatched( "Sniping near a rescue zone\n" );
						me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );
						return;
					}
				}
			}

			if ( !me->IsSafe() && !me->IsRogue() )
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

			const float huntChance = 70.0f + me->GetMorale() * 25.0f;
			if ( me->GetFriendsRemaining() )
			{
				if ( me->IsRogue() || ctrl->IsDefenseRushing() ||
					 RANDOM_FLOAT( 0, 100 ) < huntChance )
				{
					me->Hunt();
					return;
				}
			}

			const Vector *hostagePos = me->GetGameState()->GetRandomFreeHostagePosition();
			if ( hostagePos && campHostages )
			{
				CNavArea *area = TheNavAreaGrid.GetNearestNavArea( hostagePos );
				if ( area )
				{
					me->SetTask( CCSBot::GUARD_HOSTAGES );
					me->PrintIfWatched( "I'm guarding hostages\n" );

					float hostageGuardRange = 750.0f + 250.0f * (me->GetMorale() + 3);
					me->Hide( area, -1.0f, hostageGuardRange );
					me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );

					if ( RANDOM_FLOAT( 0, 100 ) < 50.0f )
						me->GetChatter()->GuardingHostages( area->GetPlace(), true );
					return;
				}
			}

			if ( me->GuardRandomZone( 500.0f ) )
			{
				me->SetTask( CCSBot::GUARD_HOSTAGE_RESCUE_ZONE );
				me->PrintIfWatched( "I'm guarding a rescue zone\n" );
				me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );
				me->GetChatter()->GuardingHostageEscapeZone( true );
				return;
			}
		}
		else
		{
			if ( !me->GetHostageEscortCount() )
			{
				if ( me->GetFriendsRemaining() && me->IsSniper() && RANDOM_FLOAT( 0, 100 ) < offenseSniperCampChance )
				{
					me->SetTask( CCSBot::MOVE_TO_SNIPER_SPOT );
					me->Hide( me->GetLastKnownArea(), RANDOM_FLOAT( 10.0f, 30.0f ), sniperHideRange );
					me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );
					me->PrintIfWatched( "Sniping!\n" );
					return;
				}

				const float huntChance = 33.3f;
				if ( me->GetFriendsRemaining() && !me->GetHostageEscortCount() )
				{
					if ( me->IsRogue() || RANDOM_FLOAT( 0, 100 ) < huntChance )
					{
						me->Hunt();
						return;
					}
				}
			}

			CHostage *hostage = me->GetGameState()->GetNearestFreeHostage( NULL );

			if ( !me->IsDoingScenario() )
			{
				if ( hostage )
				{
					CNavArea *area = TheNavAreaGrid.GetNearestNavArea( &hostage->pev->origin );
					if ( area )
					{
						me->SetTask( CCSBot::GUARD_HOSTAGES );
						me->Hide( area );
						me->PrintIfWatched( "I'm securing the hostages for a human to rescue\n" );
						return;
					}
				}
				me->Hunt();
				return;
			}

			me->SetGoalEntity( NULL );

			bool fetchHostages = false;
			bool rescueHostages = false;
			const CCSBotManager::Zone *zone = NULL;

			if ( me->GetHostageEscortCount() )
				zone = ctrl->GetClosestZone( me->GetLastKnownArea(), PathCost( me, FASTEST_ROUTE ) );

			if ( hostage )
			{
				if ( zone )
				{
					PathCost pathCost( me, FASTEST_ROUTE );
					float toZone = NavAreaTravelDistance( me->GetLastKnownArea(), zone->m_area[0], pathCost );
					float toHostage = NavAreaTravelDistance( me->GetLastKnownArea(),
						TheNavAreaGrid.GetNearestNavArea( &hostage->pev->origin ), pathCost );

					if ( toHostage < 0.0f )
					{
						rescueHostages = true;
					}
					else if ( toHostage > toZone )
					{
						rescueHostages = true;
					}
					else
					{
						fetchHostages = true;
					}
				}
				else
				{
					fetchHostages = true;
				}
			}
			else if ( zone )
			{
				rescueHostages = true;
			}

			if ( fetchHostages )
			{
				me->SetTask( CCSBot::COLLECT_HOSTAGES );
				me->Run();
				me->SetGoalEntity( hostage );
				me->ResetWaitForHostagePatience();

				RouteType route = me->GetHostageEscortCount() ? FASTEST_ROUTE : SAFEST_ROUTE;
				me->MoveTo( &hostage->pev->origin, route );
				me->PrintIfWatched( "I'm collecting hostages\n" );
				return;
			}

			if ( rescueHostages )
			{
				me->SetTask( CCSBot::RESCUE_HOSTAGES );
				me->Run();
				me->SetDisposition( CCSBot::SELF_DEFENSE );
				me->MoveTo( ctrl->GetRandomPositionInZone( zone ), FASTEST_ROUTE );
				me->PrintIfWatched( "I'm rescuing hostages\n" );
				me->GetChatter()->EscortingHostages();
				return;
			}
		}
		break;

	default:
		if ( me->GetFriendsRemaining() && me->IsSniper() && RANDOM_FLOAT( 0, 100 ) < offenseSniperCampChance )
		{
			me->SetTask( CCSBot::MOVE_TO_SNIPER_SPOT );
			me->Hide( me->GetLastKnownArea(), RANDOM_FLOAT( 10.0f, 30.0f ), sniperHideRange );
			me->SetDisposition( CCSBot::OPPORTUNITY_FIRE );
			me->PrintIfWatched( "Sniping!\n" );
			return;
		}
		break;
	}

	me->Hunt();
}
