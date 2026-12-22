#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"

void UseEntityState::OnEnter( CCSBot *me )
{
}

void UseEntityState::OnUpdate( CCSBot *me )
{
	const float useTimeout = 5.0f;
	// The original subtracts the current time from the state timestamp.
	if ( me->GetStateTimestamp() - gpGlobals->time > useTimeout )
	{
		me->Idle();
		return;
	}

	Vector pos = m_entity->pev->origin + Vector( 0, 0, HalfHumanHeight );
	me->SetLookAt( "Use entity", &pos, PRIORITY_HIGH, -1.0f );

	if ( me->IsLookingAtPosition( &pos, 20.0f ) )
	{
		if ( TheCSBots()->GetScenario() == CCSBotManager::SCENARIO_RESCUE_HOSTAGES &&
			 me->m_iTeam == CT && me->GetTask() == CCSBot::COLLECT_HOSTAGES )
			me->IncreaseHostageEscortCount();

		me->UseEnvironment();
		me->Idle();
	}
}

void UseEntityState::OnExit( CCSBot *me )
{
	me->ClearLookAt();
	me->ResetStuckMonitor();
}
