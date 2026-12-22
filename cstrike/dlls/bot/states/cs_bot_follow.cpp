#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"

void FollowState::OnEnter( CCSBot *me )
{
	me->StandUp();
	me->Run();
	me->DestroyPath();

	m_isStopped = false;
	m_stoppedTimestamp = 0.0f;
	m_lastLeaderPos = Vector( -1.0e8f, -1.0e8f, -1.0e8f );
	m_lastSawLeaderTime = 0.0f;
	m_repathInterval.Invalidate();
	m_isSneaking = false;

	m_walkTime.Invalidate();
	m_isAtWalkSpeed = false;
	m_leaderMotionState = INVALID;
	m_idleTimer.Start( RANDOM_FLOAT( 2.0f, 5.0f ) );
}

void FollowState::ComputeLeaderMotionState( float leaderSpeed )
{
	const float runWalkThreshold = 140.0f;
	const float walkStopThreshold = 10.0f;
	LeaderMotionStateType prevState = m_leaderMotionState;

	if ( leaderSpeed > runWalkThreshold )
	{
		m_leaderMotionState = RUNNING;
		m_isAtWalkSpeed = false;
	}
	else if ( leaderSpeed > walkStopThreshold )
	{
		if ( !m_isAtWalkSpeed )
		{
			m_walkTime.Start();
			m_isAtWalkSpeed = true;
		}

		const float minWalkTime = 0.25f;
		if ( m_walkTime.GetElapsedTime() > minWalkTime )
			m_leaderMotionState = WALKING;
	}
	else
	{
		m_leaderMotionState = STOPPED;
		m_isAtWalkSpeed = false;
	}

	if ( prevState != m_leaderMotionState )
	{
		m_leaderMotionStateTime.Start();
		m_waitTime = RANDOM_FLOAT( 1.0f, 3.0f );
	}
}

class FollowTargetCollector
{
public:
	FollowTargetCollector( CBasePlayer *player )
	{
		m_player = player;

		m_forward.x = player->pev->velocity.x;
		m_forward.y = player->pev->velocity.y;
		float speed = m_forward.NormalizeInPlace();

		const float walkSpeed = 100.0f;
		if ( speed < walkSpeed )
		{
			m_cutoff.x = player->pev->origin.x;
			m_cutoff.y = player->pev->origin.y;
			m_forward.x = 0;
			m_forward.y = 0;
		}
		else
		{
			const float k = 1.5f;
			float trimSpeed = min( speed, 200.0f );
			m_cutoff.x = player->pev->origin.x + k * trimSpeed * m_forward.x;
			m_cutoff.y = player->pev->origin.y + k * trimSpeed * m_forward.y;
		}
		m_targetAreaCount = 0;
	}

	bool operator()( CNavArea *area )
	{
		if ( m_targetAreaCount >= MAX_TARGET_AREAS )
			return false;

		if ( !area->GetParent() || area->IsConnected( area->GetParent(), NUM_DIRECTIONS ) )
		{
			if ( m_forward.IsZero() )
			{
				m_targetArea[m_targetAreaCount++] = area;
			}
			else
			{
				Vector2D to = area->GetCenter()->Make2D() - m_cutoff;
				to.NormalizeInPlace();
				if ( DotProduct( to, m_forward ) > 0.7071f )
					m_targetArea[m_targetAreaCount++] = area;
			}
		}

		return m_targetAreaCount < MAX_TARGET_AREAS;
	}

	CBasePlayer *m_player;
	Vector2D m_forward;
	Vector2D m_cutoff;
	enum { MAX_TARGET_AREAS = 128 };
	CNavArea *m_targetArea[MAX_TARGET_AREAS];
	int m_targetAreaCount;
};

void FollowState::OnUpdate( CCSBot *me )
{
	if ( !m_leader || !m_leader->IsAlive() )
	{
		me->Idle();
		return;
	}

	if ( me->IsCarryingBomb() && me->IsAtBombsite() )
	{
		me->SetTask( CCSBot::PLANT_BOMB );
		me->PlantBomb();
		me->GetChatter()->PlantingTheBomb( me->GetPlace() );
		return;
	}

	me->UpdateLookAround();

	if ( !me->IsNotMoving() )
		m_idleTimer.Start( RANDOM_FLOAT( 2.0f, 5.0f ) );

	float leaderSpeed = Vector2D( m_leader->pev->velocity.x, m_leader->pev->velocity.y ).Length();
	ComputeLeaderMotionState( leaderSpeed );

	bool isLeaderVisible = false;
	if ( me->IsVisible( &m_leader->pev->origin ) )
	{
		isLeaderVisible = true;
		m_lastSawLeaderTime = gpGlobals->time;
	}

	const float farAwayRange = 750.0f;
	if ( (m_leader->pev->origin - me->pev->origin).IsLengthGreaterThan( farAwayRange ) )
	{
		m_isSneaking = false;
	}
	else if ( isLeaderVisible )
	{
		if ( m_leaderMotionState == WALKING )
			m_isSneaking = true;

		if ( m_isSneaking && m_leaderMotionState == RUNNING )
			m_isSneaking = false;
	}

	const float longTime = 20.0f;
	if ( gpGlobals->time - m_lastSawLeaderTime > longTime )
		m_isSneaking = false;

	if ( m_isSneaking )
		me->Walk();
	else
		me->Run();

	bool repath = false;
	const float nearLeaderRange = 250.0f;
	if ( !me->HasPath() && m_leaderMotionState == STOPPED && m_leaderMotionStateTime.GetElapsedTime() > m_waitTime )
	{
		m_waitTime += RANDOM_FLOAT( 1.0f, 3.0f );

		if ( (m_leader->pev->origin - me->pev->origin).IsLengthLessThan( nearLeaderRange ) )
		{
			const float hideRange = 250.0f;
			if ( me->TryToHide( NULL, -1.0f, hideRange, false, true ) )
			{
				me->ResetStuckMonitor();
				return;
			}
		}
	}

	if ( m_idleTimer.IsElapsed() )
	{
		m_isSneaking = true;
		repath = true;
	}

	if ( leaderSpeed > 100.0f && m_leaderMotionState != STOPPED )
		repath = true;

	if ( me->UpdatePathMovement( false ) != CCSBot::PROGRESSING )
		me->DestroyPath();

	if ( repath && m_repathInterval.IsElapsed() )
	{
		m_lastLeaderPos = m_leader->pev->origin;
		me->ResetStuckMonitor();

		const float runSpeed = 200.0f;
		const float collectRange = leaderSpeed > runSpeed ? 600.0f : 400.0f;
		FollowTargetCollector collector( (CBasePlayer *)(CBaseEntity *)m_leader );
		SearchSurroundingAreas( TheNavAreaGrid.GetNearestNavArea( &m_lastLeaderPos ), &m_lastLeaderPos, collector, collectRange );

		if ( cv_bot_debug.value > 0.0f )
		{
			for ( int i = 0; i < collector.m_targetAreaCount; ++i )
				collector.m_targetArea[i]->Draw( 255, 0, 0, 2 );
		}

		if ( collector.m_targetAreaCount )
		{
			CNavArea *target = NULL;
			Vector targetPos;

			if ( m_idleTimer.IsElapsed() )
			{
				target = collector.m_targetArea[RANDOM_LONG( 0, collector.m_targetAreaCount - 1 )];
				me->PrintIfWatched( "%4.1f: Bored. Repathing to a new nearby area\n", gpGlobals->time );
			}
			else
			{
				me->PrintIfWatched( "%4.1f: Repathing to stay with leader.\n", gpGlobals->time );

				CNavArea *area;
				float closeRangeSq = 1.0e10f;
				Vector close;

				for ( int a = 0; a < collector.m_targetAreaCount; ++a )
				{
					area = collector.m_targetArea[a];
					area->GetClosestPointOnArea( &me->pev->origin, &close );

					float rangeSq = (me->pev->origin - close).LengthSquared();
					if ( rangeSq < closeRangeSq )
					{
						target = area;
						closeRangeSq = rangeSq;
					}
				}
			}

			if ( !me->ComputePath( target, NULL, FASTEST_ROUTE ) )
				me->PrintIfWatched( "Pathfind to leader failed.\n" );

			m_repathInterval.Start( 0.5f );
			m_idleTimer.Reset();
		}
	}
}

void FollowState::OnExit( CCSBot *me )
{
}
