#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"

void InvestigateNoiseState::AttendCurrentNoise( CCSBot *me )
{
	if ( !me->IsNoiseHeard() )
		return;

	m_checkNoisePosition = *me->GetNoisePosition();

	if ( me->IsWellPastSafe() && me->HasNotSeenEnemyForLongTime() && me->GetNoisePriority() != PRIORITY_HIGH )
		me->GetChatter()->HeardNoise( me->GetNoisePosition() );

	me->PrintIfWatched( "Attending to noise...\n" );

	me->ComputePath( me->GetNoiseArea(), &m_checkNoisePosition, SAFEST_ROUTE );
	me->ForgetNoise();
}

void InvestigateNoiseState::OnEnter( CCSBot *me )
{
	AttendCurrentNoise( me );
}

void InvestigateNoiseState::OnUpdate( CCSBot *me )
{
	float newNoiseDist;
	if ( me->ShouldInvestigateNoise( &newNoiseDist ) )
	{
		Vector toOldNoise = m_checkNoisePosition - me->pev->origin;

		const float muchCloserDist = 100.0f;
		if ( toOldNoise.IsLengthGreaterThan( newNoiseDist + muchCloserDist ) )
			AttendCurrentNoise( me );
	}

	if ( !me->HasPath() )
	{
		me->Idle();
		return;
	}

	me->UpdateLookAround();

	float noiseDist = (m_checkNoisePosition - me->pev->origin).Length();

	const float closeToNoiseRange = 1500.0f;
	if ( me->IsUsingKnife() )
	{
		if ( me->IsHurrying() )
			me->Run();
		else
			me->Walk();
	}
	else
	{
		if ( noiseDist < closeToNoiseRange )
		{
			if ( me->GetFriendsRemaining() <= 2 && !me->IsHurrying() )
				me->Walk();
			else
				me->Run();
		}
		else
			me->Run();
	}

	const float nearDist = 200.0f;
	if ( noiseDist < nearDist && me->IsLookingAtPosition( &m_checkNoisePosition, 20.0f ) )
	{
		if ( me->IsVisible( &m_checkNoisePosition ) )
		{
			me->PrintIfWatched( "Noise location is clear.\n" );
			me->Idle();
			return;
		}
	}

	if ( me->UpdatePathMovement() != CCSBot::PROGRESSING )
		me->Idle();
}

void InvestigateNoiseState::OnExit( CCSBot *me )
{
	me->Run();
}
