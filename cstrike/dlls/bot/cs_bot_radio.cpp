#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"

extern int gmsgBotVoice;

bool CCSBot::IsRadioCommand( GameEventType event ) const
{
	if ( event == EVENT_RADIO_AFFIRMATIVE || event == EVENT_RADIO_NEGATIVE ||
		event == EVENT_RADIO_ENEMY_SPOTTED || event == EVENT_RADIO_SECTOR_CLEAR ||
		event == EVENT_RADIO_REPORT_IN_TEAM || event == EVENT_RADIO_REPORTING_IN || event == EVENT_RADIO_ENEMY_DOWN )
		return false;

	return true;
}

void CCSBot::RespondToRadioCommands( void )
{
	if ( m_radioSubject && m_radioSubject->IsPlayer() )
	{
		CBasePlayer *player = (CBasePlayer *)(CBaseEntity *)m_radioSubject;
		if ( player->IsBot() )
		{
			m_lastRadioCommand = EVENT_INVALID;
			return;
		}
	}

	if ( m_lastRadioCommand == EVENT_INVALID )
		return;

	GetChatter()->ResetRadioSilenceDuration();
	if ( m_lastRadioCommand != EVENT_RADIO_REPORT_IN_TEAM )
	{
		if ( IsBusy() )
		{
			m_lastRadioCommand = EVENT_INVALID;
			return;
		}
	}

	float respondTime = 1.0f + 2.0f * GetProfile()->GetReactionTime();
	if ( IsRogue() )
		respondTime += 2.0f;
	if ( gpGlobals->time - m_lastRadioRecievedTimestamp < respondTime )
		return;

	if ( !IsFollowing() && IsRogue() )
	{
		if ( IsRadioCommand( m_lastRadioCommand ) )
			GetChatter()->Negative();

		m_lastRadioCommand = EVENT_INVALID;
		return;
	}

	CBasePlayer *player = (CBasePlayer *)(CBaseEntity *)m_radioSubject;
	if ( !player )
		return;

	CCSBotManager *ctrl = TheCSBots();
	bool canDo = false;
	const float inhibitAutoFollowDuration = 60.0f;
	switch ( m_lastRadioCommand )
	{
	case EVENT_RADIO_REPORT_IN_TEAM:
		GetChatter()->ReportingIn();
		break;

	case EVENT_RADIO_COVER_ME:
	case EVENT_RADIO_REGROUP_TEAM:
	case EVENT_RADIO_FOLLOW_ME:
	case EVENT_RADIO_STICK_TOGETHER_TEAM:
		if ( !IsFollowing() )
		{
			Follow( player );
			player->AllowAutoFollow();
			canDo = true;
		}
		break;

	case EVENT_RADIO_TAKING_FIRE:
	case EVENT_RADIO_ENEMY_SPOTTED:
	case EVENT_RADIO_NEED_BACKUP:
		if ( !IsFollowing() )
		{
			Follow( player );
			GetChatter()->Say( "OnMyWay" );
			player->AllowAutoFollow();
		}
		break;

	case EVENT_RADIO_TEAM_FALL_BACK:
		if ( TryToRetreat() )
			canDo = true;
		break;

	case EVENT_RADIO_HOLD_THIS_POSITION:
		SetTask( HOLD_POSITION );
		StopFollowing();
		player->InhibitAutoFollow( inhibitAutoFollowDuration );
		Hide( TheNavAreaGrid.GetNearestNavArea( &m_radioPosition ) );
		canDo = true;
		break;

	case EVENT_RADIO_GO_GO_GO:
	case EVENT_RADIO_STORM_THE_FRONT:
		StopFollowing();
		Hunt();
		player->InhibitAutoFollow( inhibitAutoFollowDuration );
		canDo = true;
		break;

	case EVENT_RADIO_GET_OUT_OF_THERE:
		if ( ctrl->IsBombPlanted() )
		{
			EscapeFromBomb();
			player->InhibitAutoFollow( inhibitAutoFollowDuration );
			canDo = true;
		}
		break;

	case EVENT_RADIO_SECTOR_CLEAR:
		if ( ctrl->GetScenario() == CCSBotManager::SCENARIO_DEFUSE_BOMB )
		{
			if ( m_iTeam == CT && ctrl->IsBombPlanted() )
			{
				const CCSBotManager::Zone *zone = ctrl->GetClosestZone( player );
				if ( zone )
				{
					GetGameState()->ClearBombsite( zone->m_index );
					if ( GetTask() == FIND_TICKING_BOMB )
						Idle();
					canDo = true;
				}
			}
		}
		break;

	default:
		return;
	}

	if ( canDo )
	{
		GetChatter()->Affirmative();
		if ( IsRadioCommand( m_lastRadioCommand ) && IsUsingGrenade() )
			EquipBestWeapon();
	}

	m_lastRadioCommand = EVENT_INVALID;
}

void CCSBot::StartVoiceFeedback( float duration )
{
	m_voiceFeedbackStartTimestamp = gpGlobals->time;
	m_voiceFeedbackEndTimestamp = gpGlobals->time + duration;

	CBasePlayer *pPlayer = NULL;
	while ( (pPlayer = GetNextRadioRecipient( pPlayer )) != NULL )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgBotVoice, NULL, pPlayer->pev );
			WRITE_BYTE( 1 );
			WRITE_BYTE( ENTINDEX( edict() ) );
		MESSAGE_END();
	}
}

void CCSBot::EndVoiceFeedback( bool force )
{
	if ( !force && m_voiceFeedbackEndTimestamp == 0.0f )
		return;

	m_voiceFeedbackEndTimestamp = 0;
	MESSAGE_BEGIN( MSG_ALL, gmsgBotVoice );
		WRITE_BYTE( 0 );
		WRITE_BYTE( ENTINDEX( edict() ) );
	MESSAGE_END();
}

bool CCSBot::RespondToHelpRequest( CBasePlayer *them, Place place, float maxRange )
{
	if ( IsRogue() )
		return false;

	if ( IsBusy() )
		return false;

	if ( maxRange > 0.0f )
	{
		PathCost pc( this, SAFEST_ROUTE );
		float travelDistance = NavAreaTravelDistance( m_lastKnownArea, TheNavAreaGrid.GetNearestNavArea( &them->pev->origin ), pc );
		if ( travelDistance < 0.0f )
			return false;

		if ( travelDistance > maxRange )
			return false;
	}

	if ( place == UNDEFINED_PLACE )
	{
		float rangeSq = (them->pev->origin - pev->origin).LengthSquared();
		const float close = 750.0f;
		if ( rangeSq < close * close )
			return true;

		MoveTo( &them->pev->origin, FASTEST_ROUTE );
	}
	else
	{
		if ( place == GetPlace() )
			return true;

		const Vector *pos = GetRandomSpotAtPlace( place );
		if ( !pos )
			MoveTo( &them->pev->origin, FASTEST_ROUTE );
		else
			MoveTo( pos, FASTEST_ROUTE );
	}

	GetChatter()->Say( "OnMyWay" );
	return true;
}

void CCSBot::SendRadioMessage( GameEventType event )
{
	if ( event <= EVENT_START_RADIO_1 || event >= EVENT_END_RADIO )
		return;

	PrintIfWatched( "%3.1f: SendRadioMessage( %s )\n", gpGlobals->time, GameEventName[event] );

	CCSBotManager *ctrl = TheCSBots();
	ctrl->SetRadioMessageTimestamp( event, m_iTeam );
	m_lastRadioSentTimestamp = gpGlobals->time;

	char slot[2];
	slot[1] = '\0';
	if ( event > EVENT_START_RADIO_1 && event < EVENT_START_RADIO_2 )
	{
		slot[0] = '0' + event - EVENT_START_RADIO_1;
		ClientCommand( "radio1" );
		ClientCommand( "menuselect", slot );
		ClientCommand( "menuselect", "10" );
	}
	else if ( event > EVENT_START_RADIO_2 && event < EVENT_START_RADIO_3 )
	{
		slot[0] = '0' + event - EVENT_START_RADIO_2;
		ClientCommand( "radio2" );
		ClientCommand( "menuselect", slot );
		ClientCommand( "menuselect", "10" );
	}
	else
	{
		slot[0] = '0' + event - EVENT_START_RADIO_3;
		ClientCommand( "radio3" );
		ClientCommand( "menuselect", slot );
		ClientCommand( "menuselect", "10" );
	}
}
