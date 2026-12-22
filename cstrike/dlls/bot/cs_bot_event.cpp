#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "effects.h"
#include "gamerules.h"
#include "cs_bot.h"

void CCSBot::OnEvent( GameEventType event, CBaseEntity *entity, CBaseEntity *other )
{
	GetGameState()->OnEvent( event, entity, other );
	GetChatter()->OnEvent( event, entity, other );

	switch ( event )
	{
	case EVENT_TERRORISTS_WIN:
		if ( m_iTeam == CT )
			DecreaseMorale();
		else
			IncreaseMorale();
		break;

	case EVENT_CTS_WIN:
		if ( m_iTeam == CT )
			IncreaseMorale();
		else
			DecreaseMorale();
		break;
	}

	if ( !IsAlive() )
		return;

	CCSBotManager *ctrl = TheCSBots();
	CBasePlayer *player = NULL;
	if ( entity && entity->IsPlayer() )
		player = static_cast<CBasePlayer *>( entity );

	if ( !IsAttacking() && (GetDisposition() == ENGAGE_AND_INVESTIGATE || GetDisposition() == OPPORTUNITY_FIRE) )
	{
		if ( event == EVENT_PLAYER_DIED && player->m_iTeam == m_iTeam )
		{
			if ( other && other->IsPlayer() )
			{
				CBasePlayer *killer = static_cast<CBasePlayer *>( other );
				if ( killer->m_iTeam != m_iTeam )
				{
					if ( IsVisible( &player->pev->origin ) )
					{
						Hurry( RANDOM_FLOAT( 10.0f, 15.0f ) );

						const float knifeAmbushChance = 50.0f;
						if ( !IsHiding() || !IsUsingKnife() || RANDOM_FLOAT( 0, 100 ) < knifeAmbushChance )
						{
							PrintIfWatched( "Attacking our friend's killer!\n" );
							Attack( killer );
							return;
						}
					}
				}
			}
		}
	}

	switch ( event )
	{
	case EVENT_PLAYER_DIED:
	{
		CBasePlayer *victim = player;
		CBasePlayer *killer = other->IsPlayer() ? static_cast<CBasePlayer *>( other ) : NULL;

		if ( ((CHalfLifeMultiplay *)g_pGameRules)->IsCareer() && !victim->IsBot() && victim->m_iTeam == m_iTeam )
			GetChatter()->Say( "CommanderDown", 20.0f );

		if ( killer == this )
			m_lastVictimID = victim->entindex();

		if ( victim->m_iTeam == m_iTeam )
		{
			if ( killer && !killer->IsBot() && killer->m_iTeam == m_iTeam && killer != this )
				GetChatter()->KilledFriend();

			if ( IsHunting() )
			{
				PrintIfWatched( "Rethinking hunt due to teammate death\n" );
				Idle();
				return;
			}

			if ( IsAttacking() )
			{
				if ( GetTimeSinceLastSawEnemy() > 0.4f )
				{
					PrintIfWatched( "Rethinking my attack due to teammate death\n" );
					IgnoreEnemies( 1.0f );
					SetTask( MOVE_TO_LAST_KNOWN_ENEMY_POSITION, GetEnemy() );
					MoveTo( GetLastKnownEnemyPosition(), SAFEST_ROUTE );
					return;
				}
			}
		}
		else if ( killer && killer->m_iTeam == m_iTeam )
		{
			if ( GetNearbyEnemyCount() <= 1 )
			{
				GetChatter()->EnemiesRemaining();
				if ( IsVisible( &victim->pev->origin, true ) )
				{
					if ( killer != this )
					{
						float delay = RANDOM_FLOAT( 2.0f, 3.0f );
						if ( killer->IsBot() )
						{
							if ( RANDOM_FLOAT( 0, 100 ) < 40.0f )
								GetChatter()->Say( "NiceShot", 3.0f, delay );
						}
						else if ( ((CHalfLifeMultiplay *)g_pGameRules)->IsCareer() )
							GetChatter()->Say( "NiceShotCommander", 3.0f, delay );
						else
							GetChatter()->Say( "NiceShotSir", 3.0f, delay );
					}
				}
			}
		}
		return;
	}

	case EVENT_TERRORISTS_WIN:
		if ( m_iTeam == TERRORIST )
			GetChatter()->CelebrateWin();
		return;

	case EVENT_CTS_WIN:
		if ( m_iTeam == CT )
			GetChatter()->CelebrateWin();
		return;

	case EVENT_BOMB_DEFUSED:
		if ( m_iTeam == CT )
		{
			if ( ctrl->GetBombTimeLeft() < 2.0f )
				GetChatter()->Say( "BarelyDefused" );
		}
		return;

	case EVENT_BOMB_PICKED_UP:
		if ( m_iTeam == CT )
		{
			const float bombPickupHearRangeSq = 1000.0f * 1000.0f;
			if ( (pev->origin - entity->pev->origin).LengthSquared() < bombPickupHearRangeSq )
				GetChatter()->TheyPickedUpTheBomb();
		}
		return;

	case EVENT_BOMB_BEEP:
		if ( !GetGameState()->IsPlantedBombLocationKnown() )
		{
			const float bombBeepHearRangeSq = 1000.0f * 1000.0f;
			if ( (pev->origin - entity->pev->origin).LengthSquared() < bombBeepHearRangeSq )
			{
				if ( m_iTeam == CT && GetGameState()->GetPlantedBombsite() == -1 )
				{
					const CCSBotManager::Zone *zone = ctrl->GetZone( &entity->pev->origin );
					if ( zone )
						GetChatter()->FoundPlantedBomb( zone->m_index );
				}
				GetGameState()->UpdatePlantedBomb( &entity->pev->origin );
			}
		}
		return;

	case EVENT_BOMB_PLANTED:
		if ( m_iTeam == CT )
			Idle();

		if ( IsFollowing() )
		{
			StopFollowing();
			Idle();
		}

		OnEvent( EVENT_BOMB_BEEP, other, NULL );
		return;

	case EVENT_BOMB_DEFUSE_ABORTED:
		PrintIfWatched( "BOMB DEFUSE ABORTED\n" );
		return;

	case EVENT_WEAPON_FIRED:
	case EVENT_WEAPON_FIRED_ON_EMPTY:
	case EVENT_WEAPON_RELOADED:
		if ( player == GetEnemy() && IsUsingKnife() )
			ForceRun( 5.0f );
		break;
	}

	if ( player && player->m_iTeam == m_iTeam && event > EVENT_START_RADIO_1 && event < EVENT_END_RADIO )
	{
		if ( event != EVENT_RADIO_AFFIRMATIVE && event != EVENT_RADIO_NEGATIVE && event != EVENT_RADIO_REPORTING_IN )
		{
			m_lastRadioCommand = event;
			m_lastRadioRecievedTimestamp = gpGlobals->time;
			m_radioSubject = player;
			m_radioPosition = player->pev->origin;
		}
		return;
	}

	if ( !entity )
		return;

	if ( !IsRogue() && event == EVENT_HOSTAGE_CALLED_FOR_HELP )
	{
		if ( m_iTeam == CT )
		{
			if ( IsHunting() )
			{
				const float hearCallRange = 1000.0f;
				if ( (entity->pev->origin - pev->origin).IsLengthGreaterThan( hearCallRange ) )
					return;

				Vector vecCenter = entity->Center();
				if ( IsVisible( &vecCenter ) )
				{
					SetTask( COLLECT_HOSTAGES );
					Run();
					SetGoalEntity( entity );
					RouteType route = GetHostageEscortCount() ? FASTEST_ROUTE : SAFEST_ROUTE;
					MoveTo( &entity->pev->origin, route );
					PrintIfWatched( "I'm fetching a hostage that called out to me\n" );
					return;
				}
			}
		}
	}

	if ( !player )
		return;

	if ( !IsEnemy( player ) )
		return;

	float range;
	PriorityType priority;
	bool isHostile;
	if ( !IsGameEventAudible( event, entity, other, &range, &priority, &isHostile ) )
		return;

	if ( event == EVENT_HOSTAGE_USED )
	{
		if ( m_iTeam != TERRORIST )
			return;

		if ( (player->pev->origin - pev->origin).IsLengthGreaterThan( range ) )
			return;

		GetChatter()->HostagesBeingTaken();
		if ( !GetGameState()->GetNearestVisibleFreeHostage() )
		{
			if ( GetTask() != GUARD_HOSTAGE_RESCUE_ZONE )
			{
				if ( GuardRandomZone( 500.0f ) )
				{
					SetTask( GUARD_HOSTAGE_RESCUE_ZONE );
					SetDisposition( OPPORTUNITY_FIRE );
					PrintIfWatched( "Trying to beat them to an escape zone!\n" );
				}
			}
		}
	}

	const Vector *newNoisePosition = &player->pev->origin;
	float newNoiseDist = (pev->origin - *newNoisePosition).Length();
	if ( newNoiseDist < range )
	{
		if ( (IsLocalPlayerWatchingMe() && cv_bot_debug.value == 3) || cv_bot_debug.value == 4 )
			PrintIfWatched( "Heard noise (%sfrom %s, pri %s, time %3.1f)\n", (event == EVENT_WEAPON_FIRED) ? "Weapon fire " : "",
				STRING( player->pev->netname ), priority == PRIORITY_HIGH ? "HIGH" : (priority == PRIORITY_MEDIUM ? "MEDIUM" : "LOW"), gpGlobals->time );

		if ( event == EVENT_PLAYER_FOOTSTEP && IsUsingSniperRifle() )
		{
			const float veryCloseRange = 300.0f;
			if ( newNoiseDist < veryCloseRange )
				EquipPistol();
		}

		if ( m_noiseTimestamp > 0.0f )
		{
			const float shortTermMemoryTime = 3.0f;
			if ( gpGlobals->time - m_noiseTimestamp < shortTermMemoryTime )
			{
				if ( priority < m_noisePriority )
					return;

				float oldNoiseDist = (pev->origin - m_noisePosition).Length();
				if ( newNoiseDist >= oldNoiseDist )
					return;
			}
		}

		CNavArea *noiseArea = TheNavAreaGrid.GetNavArea( newNoisePosition );
		if ( !noiseArea )
		{
			noiseArea = TheNavAreaGrid.GetNearestNavArea( newNoisePosition );
			if ( !noiseArea )
			{
				PrintIfWatched( "  *** Noise occurred off the nav mesh - ignoring!\n" );
				return;
			}
		}

		m_noiseArea = noiseArea;
		m_noisePriority = priority;

		const float maxErrorRadius = 400.0f;
		const float maxHearingRange = 2000.0f;
		float errorRadius = newNoiseDist * maxErrorRadius / maxHearingRange;
		m_noisePosition.x = newNoisePosition->x + RANDOM_FLOAT( -errorRadius, errorRadius );
		m_noisePosition.y = newNoisePosition->y + RANDOM_FLOAT( -errorRadius, errorRadius );
		m_noiseArea->GetClosestPointOnArea( &m_noisePosition, &m_noisePosition );

		m_noiseTimestamp = gpGlobals->time;
		m_isNoiseTravelRangeChecked = false;
	}
}
