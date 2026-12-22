#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"

void PlantBombState::OnEnter( CCSBot *me )
{
	me->Crouch();
	me->SetDisposition( CCSBot::SELF_DEFENSE );

	float yaw = me->pev->v_angle.y;
	Vector2D dir( BotCOS( yaw ), BotSIN( yaw ) );

	Vector down( me->pev->origin.x + 10.0f * dir.x, me->pev->origin.y + 10.0f * dir.y, me->GetFeetZ() );
	me->SetLookAt( "Plant bomb on floor", &down, PRIORITY_HIGH, -1.0f );
}

void PlantBombState::OnUpdate( CCSBot *me )
{
	CBasePlayerWeapon *gun = me->GetActiveWeapon();
	bool holdingC4 = gun && FClassnameIs( gun->pev, "weapon_c4" );

	if ( holdingC4 )
		me->PrimaryAttack();
	else
		me->SelectItem( "weapon_c4" );

	if ( !me->IsCarryingBomb() )
	{
		me->SetTask( CCSBot::GUARD_TICKING_BOMB );
		me->Hide();
	}

	const float timeout = 5.0f;
	if ( gpGlobals->time - me->GetStateTimestamp() > timeout )
		me->Idle();
}

void PlantBombState::OnExit( CCSBot *me )
{
	me->EquipBestWeapon();
	me->StandUp();
	me->ResetStuckMonitor();
	me->SetDisposition( CCSBot::ENGAGE_AND_INVESTIGATE );
	me->ClearLookAt();
}
