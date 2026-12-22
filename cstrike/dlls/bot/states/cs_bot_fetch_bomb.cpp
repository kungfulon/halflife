#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"

void FetchBombState::OnEnter( CCSBot *me )
{
	me->DestroyPath();
}

void FetchBombState::OnUpdate( CCSBot *me )
{
	CCSBotManager *ctrl = TheCSBots();

	CBaseEntity *bomb = ctrl->GetLooseBomb();
	if ( bomb )
	{
		if ( !me->HasPath() )
		{
			if ( !me->ComputePath( TheNavAreaGrid.GetNavArea( &bomb->pev->origin ), &bomb->pev->origin, SAFEST_ROUTE ) )
			{
				me->PrintIfWatched( "Fetch bomb pathfind failed\n" );
				me->Idle();
			}
		}
	}
	else
	{
		me->PrintIfWatched( "Bomb not loose\n" );
		me->Idle();
		return;
	}

	me->UpdateLookAround();
	if ( me->UpdatePathMovement() != CCSBot::PROGRESSING )
		me->Idle();
}
