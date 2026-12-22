#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"

void CCSBot::ResetStuckMonitor( void )
{
	if ( m_isStuck && IsLocalPlayerWatchingMe() && cv_bot_debug.value > 0 )
		EMIT_SOUND( ENT( pev ), CHAN_ITEM, "buttons/bell1.wav", 1.0f, ATTN_NORM );

	m_isStuck = false;
	m_stuckTimestamp = 0;
	m_stuckJumpTimestamp = 0;
	m_avgVelIndex = 0;
	m_avgVelCount = 0;
	m_areaEnteredTimestamp = gpGlobals->time;
}

void CCSBot::StuckCheck( void )
{
	if ( m_isStuck )
	{
		Vector delta = pev->origin - m_stuckSpot;
		const float unstuckRange = 75.0f;
		if ( delta.IsLengthGreaterThan( unstuckRange ) )
		{
			ResetStuckMonitor();
			PrintIfWatched( "UN-STUCK\n" );
		}
	}
	else
	{
		Vector vel = pev->origin - m_lastOrigin;
		if ( IsJumping() )
			vel.z = 0.0f;

		float moveDist = vel.Length();
		float deltaT = g_flBotFullThinkInterval;
		m_avgVel[m_avgVelIndex++] = moveDist / deltaT;
		if ( m_avgVelIndex == 5 )
			m_avgVelIndex = 0;

		if ( m_avgVelCount < 5 )
			++m_avgVelCount;
		else
		{
			float avgVel = 0;
			for ( int t = 0; t < m_avgVelCount; ++t )
				avgVel += m_avgVel[t];

			avgVel /= 5.0f;

			float stuckVel = IsUsingLadder() ? 10.0f : 20.0f;
			if ( avgVel < stuckVel )
			{
				m_stuckTimestamp = gpGlobals->time;
				m_stuckSpot = pev->origin;
				m_stuckJumpTimestamp = m_stuckTimestamp + RANDOM_FLOAT( 0.0f, 0.5f );
				PrintIfWatched( "STUCK\n" );
				if ( IsLocalPlayerWatchingMe() && cv_bot_debug.value > 0 )
					EMIT_SOUND( ENT( pev ), CHAN_ITEM, "buttons/button11.wav", 1.0f, ATTN_NORM );

				m_isStuck = true;
			}
		}
	}

	m_lastOrigin = pev->origin;
}

bool CCSBot::DiscontinuityJump( float ground, bool onlyJumpDown, bool mustJump )
{
	if ( m_isJumpCrouching )
		return false;

	float dz = ground - GetFeetZ();
	if ( dz > StepHeight && !onlyJumpDown )
	{
		if ( Jump( true ) )
		{
			m_isJumpCrouching = true;
			m_isJumpCrouched = false;
			StandUp();
			m_jumpCrouchTimestamp = gpGlobals->time;
			return true;
		}
	}
	else if ( !IsUsingLadder() && dz < -JumpHeight )
	{
		if ( Jump( mustJump ) )
		{
			m_isJumpCrouching = true;
			m_isJumpCrouched = false;
			StandUp();
			m_jumpCrouchTimestamp = gpGlobals->time;
			return true;
		}
	}

	return false;
}

bool CCSBot::GetSimpleGroundHeightWithFloor( const Vector *pos, float *height, Vector *normal )
{
	if ( !GetSimpleGroundHeight( pos, height, normal ) )
		return false;

	if ( m_lastKnownArea && m_lastKnownArea->IsOverlapping( pos ) )
		*height = max( *height, m_lastKnownArea->GetZ( pos ) );

	return true;
}

Place CCSBot::GetPlace( void ) const
{
	return m_lastKnownArea ? m_lastKnownArea->GetPlace() : UNDEFINED_PLACE;
}

void CCSBot::MoveTowardsPosition( const Vector *pos )
{
	if ( (!m_lastKnownArea || !(m_lastKnownArea->GetAttributes() & NAV_NO_JUMP)) &&
		!IsOnLadder() && !m_isJumpCrouching )
	{
		float ground;
		Vector aheadRay( pos->x - pev->origin.x, pos->y - pev->origin.y, 0 );
		aheadRay.NormalizeInPlace();

		bool jumped = false;
		if ( IsRunning() )
		{
			const float farLookAheadRange = 80.0f;
			Vector normal;
			Vector stepAhead = pev->origin + farLookAheadRange * aheadRay;
			stepAhead.z += HalfHumanHeight;

			if ( GetSimpleGroundHeightWithFloor( &stepAhead, &ground, &normal ) )
			{
				if ( normal.z > 0.9f )
					jumped = DiscontinuityJump( ground, true, false );
			}
		}

		if ( !jumped )
		{
			const float lookAheadRange = 30.0f;
			Vector stepAhead = pev->origin + lookAheadRange * aheadRay;
			stepAhead.z += HalfHumanHeight;
			if ( GetSimpleGroundHeightWithFloor( &stepAhead, &ground, NULL ) )
				jumped = DiscontinuityJump( ground, false, false );
		}

		if ( !jumped )
		{
			const float lookAheadRange = 10.0f;
			Vector stepAhead = pev->origin + lookAheadRange * aheadRay;
			stepAhead.z += HalfHumanHeight;
			if ( GetSimpleGroundHeightWithFloor( &stepAhead, &ground, NULL ) )
				DiscontinuityJump( ground, true, true );
		}
	}

	float angle = pev->v_angle.y;
	Vector2D dir( BotCOS( angle ), BotSIN( angle ) );
	Vector2D lat( -dir.y, dir.x );

	Vector2D to( pos->x - pev->origin.x, pos->y - pev->origin.y );
	to.NormalizeInPlace();

	float toProj = DotProduct( to, dir );
	float latProj = DotProduct( to, lat );

	const float c = 0.25f;
	if ( toProj > c )
		MoveForward();
	else if ( toProj < -c )
		MoveBackward();

	if ( m_avoid )
		return;

	if ( latProj >= c )
		StrafeLeft();
	else if ( latProj <= -c )
		StrafeRight();
}

void CCSBot::MoveAwayFromPosition( const Vector *pos )
{
	float angle = pev->v_angle.y;
	Vector2D dir( BotCOS( angle ), BotSIN( angle ) );
	Vector2D lat( -dir.y, dir.x );

	Vector2D to( pos->x - pev->origin.x, pos->y - pev->origin.y );
	to.NormalizeInPlace();

	float toProj = DotProduct( to, dir );
	float latProj = DotProduct( to, lat );

	const float c = 0.5f;
	if ( toProj > c )
		MoveBackward();
	else if ( toProj < -c )
		MoveForward();

	if ( latProj >= c )
		StrafeRight();
	else if ( latProj <= -c )
		StrafeLeft();
}

void CCSBot::StrafeAwayFromPosition( const Vector *pos )
{
	float angle = pev->v_angle.y;
	Vector2D dir( BotCOS( angle ), BotSIN( angle ) );
	Vector2D lat( -dir.y, dir.x );

	Vector2D to( pos->x - pev->origin.x, pos->y - pev->origin.y );
	to.NormalizeInPlace();

	float latProj = DotProduct( to, lat );

	if ( latProj >= 0.0f )
		StrafeRight();
	else
		StrafeLeft();
}

void CCSBot::Wiggle( void )
{
	if ( IsCrouching() )
	{
		ResetStuckMonitor();
		return;
	}

	if ( gpGlobals->time >= m_wiggleTimestamp )
	{
		m_wiggleDirection = (NavRelativeDirType)RANDOM_LONG( 0, 3 );
		m_wiggleTimestamp = gpGlobals->time + RANDOM_FLOAT( 0.5f, 1.5f );
	}

	switch ( m_wiggleDirection )
	{
	case LEFT:	StrafeLeft(); break;
	case RIGHT:	StrafeRight(); break;
	case FORWARD:	MoveForward(); break;
	case BACKWARD:	MoveBackward(); break;
	}

	if ( gpGlobals->time >= m_stuckJumpTimestamp )
	{
		if ( Jump( false ) )
			m_stuckJumpTimestamp = gpGlobals->time + RANDOM_FLOAT( 1.0f, 2.0f );
	}
}

void CCSBot::ComputeApproachPoints( void )
{
	m_approachPointCount = 0;
	if ( !m_lastKnownArea )
		return;

	Vector eye = pev->origin;
	Vector ap;
	float halfWidth;
	for ( int i = 0; i < m_lastKnownArea->GetApproachInfoCount() && m_approachPointCount < 16; ++i )
	{
		const CNavArea::ApproachInfo *info = m_lastKnownArea->GetApproachInfo( i );
		if ( !info->here.area || !info->prev.area )
			continue;

		if ( info->prevToHereHow <= GO_WEST )
		{
			info->prev.area->ComputePortal( info->here.area, (NavDirType)info->prevToHereHow, &ap, &halfWidth );
			ap.z = info->here.area->GetZ( &ap );
		}
		else
			ap = *info->here.area->GetCenter();

		Vector bendPoint;
		if ( BendLineOfSight( &eye, &ap, &bendPoint ) )
			m_approachPoint[m_approachPointCount++] = bendPoint;
	}
}

void CCSBot::DrawApproachPoints( void )
{
	for ( int i = 0; i < m_approachPointCount; ++i )
		UTIL_DrawBeamPoints( m_approachPoint[i], m_approachPoint[i] + Vector( 0, 0, 50 ), 3, 0, 255, 255 );
}

bool CCSBot::FindApproachPointNearestPath( Vector *pos )
{
	if ( !HasPath() )
		return false;

	ComputeApproachPoints();
	if ( !m_approachPointCount )
		return false;

	Vector target, close;
	float targetRangeSq = 0;
	bool found = false;
	int start = m_pathIndex;
	int end = m_pathLength;

	const float nearPathSq = 100.0f * 100.0f;
	for ( int i = 0; i < m_approachPointCount; ++i )
	{
		if ( !FindClosestPointOnPath( &m_approachPoint[i], start, end, &close ) )
			continue;

		float rangeSq = (m_approachPoint[i] - close).LengthSquared();
		if ( rangeSq > nearPathSq )
			continue;

		if ( rangeSq > targetRangeSq )
		{
			target = close;
			targetRangeSq = rangeSq;
			found = true;
		}
	}

	if ( found )
	{
		*pos = target + Vector( 0, 0, HalfHumanHeight );
		return true;
	}

	return false;
}
