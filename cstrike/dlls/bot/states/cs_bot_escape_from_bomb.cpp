#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"

void EscapeFromBombState::OnEnter( CCSBot *me )
{
	me->StandUp();
	me->Run();
	me->DestroyPath();

	me->EquipKnife();
}

void EscapeFromBombState::OnUpdate( CCSBot *me )
{
	const Vector *bombPos = me->GetGameState()->GetBombPosition();
	if ( !bombPos )
	{
		me->Idle();
		return;
	}

	me->EquipKnife();
	me->UpdateLookAround();

	if ( me->UpdatePathMovement() != CCSBot::PROGRESSING )
	{
		FarAwayFromPositionFunctor func( bombPos );
		CNavArea *goalArea = FindMinimumCostArea( me->GetLastKnownArea(), func );
		me->ComputePath( goalArea, NULL, FASTEST_ROUTE );
	}
}

void EscapeFromBombState::OnExit( CCSBot *me )
{
	me->EquipBestWeapon();
}
