#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"

void DefuseBombState::OnEnter( CCSBot *me )
{
	me->Crouch();
	me->SetDisposition( CCSBot::SELF_DEFENSE );

	me->GetChatter()->Say( "DefusingBomb" );
}

void DefuseBombState::OnUpdate( CCSBot *me )
{
	const Vector *bombPos = me->GetGameState()->GetBombPosition();
	if ( !bombPos )
	{
		me->PrintIfWatched( "In Defuse state, but don't know where the bomb is!\n" );
		me->Idle();
		return;
	}

	me->SetLookAt( "Defuse bomb", bombPos, PRIORITY_HIGH, -1.0f );
	me->UseEnvironment();

	CCSBotManager *ctrl = TheCSBots();
	if ( gpGlobals->time - me->GetStateTimestamp() > 1.0f )
	{
		if ( !ctrl->GetBombDefuser() )
		{
			me->PrintIfWatched( "Failed to start defuse, giving up\n" );
			me->Idle();
			return;
		}

		if ( ctrl->GetBombDefuser() != me )
		{
			me->PrintIfWatched( "Someone else started defusing, givin up\n" );
			me->Idle();
			return;
		}
	}

	if ( !ctrl->IsBombPlanted() )
		me->Idle();
}

void DefuseBombState::OnExit( CCSBot *me )
{
	me->StandUp();
	me->ResetStuckMonitor();
	me->SetTask( CCSBot::SEEK_AND_DESTROY );
	me->SetDisposition( CCSBot::ENGAGE_AND_INVESTIGATE );
	me->ClearLookAt();
}
