#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "nav.h"
#include "cs_bot.h"

bool CCSBot::ComputePathPositions( void )
{
	if (m_pathLength == 0)
		return false;
	m_path[0].pos = *m_path[0].area->GetCenter();
	m_path[0].ladder = NULL;
	m_path[0].how = NUM_TRAVERSE_TYPES;

	for ( int i=1; i<m_pathLength; ++i )
	{
		const ConnectInfo *from = &m_path[ i-1 ];
		ConnectInfo *to = &m_path[ i ];

		if (to->how <= GO_WEST)
		{
			to->ladder = NULL;
			from->area->ComputeClosestPointInPortal( to->area, (NavDirType)to->how, &from->pos, &to->pos );
			const float stepInDist = 5.0f;
			AddDirectionVector( &to->pos, (NavDirType)to->how, stepInDist );
			to->pos.z = from->area->GetZ( &to->pos );
			if (to->area->IsConnected( from->area, NUM_DIRECTIONS ) == false)
			{
				Vector2D dir;
				DirectionToVector2D( (NavDirType)to->how, &dir );
				const float pushDist = 25.0f;
				to->pos.x += pushDist * dir.x;
				to->pos.y += pushDist * dir.y;
				if (m_pathLength < (int)ARRAYSIZE( m_path )-1)
				{
					for ( int j=m_pathLength; j>i; --j )
						m_path[j] = m_path[j-1];
					++m_pathLength;
					++i;

					m_path[i].pos.x = to->pos.x + pushDist * dir.x;
					m_path[i].pos.y = to->pos.y + pushDist * dir.y;
					m_path[i].pos.z = to->area->GetZ( &m_path[i].pos );
				}
			}
		}
		else if (to->how == GO_LADDER_UP)
		{
			const NavLadderList *list = from->area->GetLadderList( LADDER_UP );
			NavLadderList::const_iterator iter;
			for ( iter = list->begin(); iter != list->end(); ++iter )
			{
				CNavLadder *ladder = *iter;
				if (ladder->m_topForwardArea == to->area ||
						ladder->m_topLeftArea == to->area ||
						ladder->m_topRightArea == to->area)
				{
					to->ladder = ladder;
					to->pos = ladder->m_bottom;
					AddDirectionVector( &to->pos, ladder->m_dir, 2.0f*HalfHumanWidth );
					break;
				}
			}

			if (iter == list->end())
			{
				PrintIfWatched( "ERROR: Can't find ladder in path\n" );
				return false;
			}
		}
		else if (to->how == GO_LADDER_DOWN)
		{
			const NavLadderList *list = from->area->GetLadderList( LADDER_DOWN );
			NavLadderList::const_iterator iter;
			for ( iter = list->begin(); iter != list->end(); ++iter )
			{
				CNavLadder *ladder = *iter;

				if (ladder->m_bottomArea == to->area)
				{
					to->ladder = ladder;
					to->pos = ladder->m_top;
					AddDirectionVector( &to->pos, OppositeDirection( ladder->m_dir ), 2.0f*HalfHumanWidth );
					break;
				}
			}

			if (iter == list->end())
			{
				PrintIfWatched( "ERROR: Can't find ladder in path\n" );
				return false;
			}
		}
	}

	return true;
}

void CCSBot::SetupLadderMovement( void )
{
	if ( m_pathIndex <= 0 || m_pathLength == 0 )
		return;

	const ConnectInfo *to = &m_path[m_pathIndex];
	if ( !to->ladder )
		return;

	m_spotEncounter = NULL;
	m_areaEnteredTimestamp = gpGlobals->time;

	m_pathLadder = to->ladder;
	m_pathLadderTimestamp = gpGlobals->time;

	if ( to->how == GO_LADDER_UP )
	{
		m_pathLadderState = APPROACH_ASCENDING_LADDER;
		m_pathLadderFaceIn = true;
		PrintIfWatched( "APPROACH_ASCENDING_LADDER\n" );

		m_goalPosition = m_pathLadder->m_bottom;
		AddDirectionVector( &m_goalPosition, m_pathLadder->m_dir, 2.0f * HalfHumanWidth );
		m_lookAheadAngle = DirectionToAngle( OppositeDirection( m_pathLadder->m_dir ) );
	}
	else
	{
		m_goalPosition = m_pathLadder->m_top;
		AddDirectionVector( &m_goalPosition, OppositeDirection( m_pathLadder->m_dir ), 2.0f * HalfHumanWidth );

		TraceResult result;
		Vector from = m_pathLadder->m_top;
		Vector to = m_goalPosition;
		UTIL_TraceLine( from, to, ignore_monsters, m_pathLadder->m_entity->edict(), &result );

		if ( result.flFraction == 1.0f )
		{
			PrintIfWatched( "APPROACH_DESCENDING_LADDER (face out)\n" );
			m_pathLadderState = APPROACH_DESCENDING_LADDER;
			m_pathLadderFaceIn = false;
			m_lookAheadAngle = DirectionToAngle( m_pathLadder->m_dir );
		}
		else
		{
			PrintIfWatched( "APPROACH_DESCENDING_LADDER (face in)\n" );
			m_pathLadderState = APPROACH_DESCENDING_LADDER;
			m_pathLadderFaceIn = true;
			m_lookAheadAngle = DirectionToAngle( OppositeDirection( m_pathLadder->m_dir ) );

			m_goalPosition = m_pathLadder->m_top;
			AddDirectionVector( &m_goalPosition, m_pathLadder->m_dir, HalfHumanWidth );
		}
	}
}

void CCSBot::ComputeLadderEndpoint( bool isAscending )
{
	TraceResult result;
	if ( isAscending )
	{
		Vector from( m_pathLadder->m_bottom.x, m_pathLadder->m_bottom.y, pev->origin.z );
		UTIL_TraceLine( from, m_pathLadder->m_top, ignore_monsters, m_pathLadder->m_entity->edict(), &result );
		if ( result.flFraction == 1.0f )
		{
			m_pathLadderEnd = m_pathLadder->m_top.z;
			return;
		}
		m_pathLadderEnd = from.z + result.flFraction * (m_pathLadder->m_top.z - from.z);
	}
	else
	{
		Vector from( m_pathLadder->m_top.x, m_pathLadder->m_top.y, pev->origin.z );
		UTIL_TraceLine( from, m_pathLadder->m_bottom, ignore_monsters, m_pathLadder->m_entity->edict(), &result );
		if ( result.flFraction == 1.0f )
		{
			m_pathLadderEnd = m_pathLadder->m_bottom.z;
			return;
		}
		m_pathLadderEnd = from.z + result.flFraction * (m_pathLadder->m_bottom.z - from.z);
	}
}

bool CCSBot::UpdateLadderMovement( void )
{
	if ( !m_pathLadder )
		return false;

	bool giveUp = false;
	const float ladderTimeoutDuration = 10.0f;
	if ( gpGlobals->time - m_pathLadderTimestamp > ladderTimeoutDuration )
	{
		PrintIfWatched( "Ladder timeout!\n" );
		giveUp = true;
	}
	else if ( m_pathLadderState == APPROACH_ASCENDING_LADDER || m_pathLadderState == APPROACH_DESCENDING_LADDER ||
			  m_pathLadderState == ASCEND_LADDER || m_pathLadderState == DESCEND_LADDER ||
			  m_pathLadderState == DISMOUNT_ASCENDING_LADDER || m_pathLadderState == MOVE_TO_DESTINATION )
	{
		if ( m_isStuck )
		{
			PrintIfWatched( "Giving up ladder - stuck\n" );
			giveUp = true;
		}
	}

	if ( giveUp )
	{
		Jump( true );
		Wiggle();
		ResetStuckMonitor();
		DestroyPath();
		Run();
		return false;
	}

	ResetStuckMonitor();

	if ( m_pathLadderState == MOUNT_ASCENDING_LADDER || m_pathLadderState == MOUNT_DESCENDING_LADDER ||
		 m_pathLadderState == ASCEND_LADDER || m_pathLadderState == DESCEND_LADDER )
	{
		const float farAway = 200.0f;
		if ( (m_pathLadder->m_top.Make2D() - pev->origin.Make2D()).IsLengthGreaterThan( farAway ) )
		{
			PrintIfWatched( "Missed ladder\n" );
			Jump( true );
			DestroyPath();
			Run();
			return false;
		}
	}

	m_areaEnteredTimestamp = gpGlobals->time;

	const float tolerance = 10.0f;
	const float closeToGoal = 25.0f;

	switch ( m_pathLadderState )
	{
	case APPROACH_ASCENDING_LADDER:
		{
			bool approached = false;
			Vector2D d( pev->origin.x - m_goalPosition.x, pev->origin.y - m_goalPosition.y );
			if ( d.x * m_pathLadder->m_dirVector.x + d.y * m_pathLadder->m_dirVector.y < 0.0f )
			{
				Vector2D perp( -m_pathLadder->m_dirVector.y, m_pathLadder->m_dirVector.x );
				if ( abs( (int)(d.x * perp.x + d.y * perp.y) ) < tolerance && d.Length() < closeToGoal )
					approached = true;
			}

			const float walkRange = 50.0f;
			if ( d.IsLengthLessThan( walkRange ) )
			{
				Walk();
				StandUp();
			}

			if ( IsOnLadder() )
			{
				m_pathLadderState = ASCEND_LADDER;
				PrintIfWatched( "ASCEND_LADDER\n" );
				ComputeLadderEndpoint( true );
			}
			else if ( approached )
			{
				m_pathLadderState = FACE_ASCENDING_LADDER;
				PrintIfWatched( "FACE_ASCENDING_LADDER\n" );
			}
			else
				MoveTowardsPosition( &m_goalPosition );
			break;
		}

	case APPROACH_DESCENDING_LADDER:
		{
			if ( GetFeetZ() <= m_pathLadder->m_bottom.z + HalfHumanHeight )
			{
				PrintIfWatched( "Fell from ladder.\n" );
				m_pathLadderState = MOVE_TO_DESTINATION;
				m_path[m_pathIndex].area->GetClosestPointOnArea( &m_pathLadder->m_bottom, &m_goalPosition );
				AddDirectionVector( &m_goalPosition, m_pathLadder->m_dir, HalfHumanWidth );
				PrintIfWatched( "MOVE_TO_DESTINATION\n" );
				break;
			}

			bool approached = false;
			Vector2D d( pev->origin.x - m_goalPosition.x, pev->origin.y - m_goalPosition.y );
			if ( d.x * m_pathLadder->m_dirVector.x + d.y * m_pathLadder->m_dirVector.y > 0.0f )
			{
				Vector2D perp( -m_pathLadder->m_dirVector.y, m_pathLadder->m_dirVector.x );
				if ( abs( (int)(d.x * perp.x + d.y * perp.y) ) < tolerance && d.Length() < closeToGoal )
					approached = true;
			}

			if ( m_pathLadder->m_topBehindArea != m_lastKnownArea )
			{
				const float walkRange = 150.0f;
				if ( !IsCrouching() && d.IsLengthLessThan( walkRange ) )
					Walk();
			}

			if ( IsOnLadder() )
			{
				m_pathLadderState = DESCEND_LADDER;
				Run();
				PrintIfWatched( "DESCEND_LADDER\n" );
				ComputeLadderEndpoint( false );
			}
			else if ( approached )
			{
				m_pathLadderState = FACE_DESCENDING_LADDER;
				PrintIfWatched( "FACE_DESCENDING_LADDER\n" );
			}
			else
				MoveTowardsPosition( &m_goalPosition );
			break;
		}

	case FACE_ASCENDING_LADDER:
		{
			Vector to = m_pathLadder->m_bottom - pev->origin;
			Vector idealAngle = UTIL_VecToAngles( to );
			if ( AnglesAreEqual( pev->v_angle.y, idealAngle.y ) )
			{
				Run();
				ResetStuckMonitor();
				m_pathLadderState = MOUNT_ASCENDING_LADDER;
				PrintIfWatched( "MOUNT_ASCENDING_LADDER\n" );
			}
			break;
		}

	case FACE_DESCENDING_LADDER:
		{
			Vector to = m_pathLadder->m_top - pev->origin;
			Vector idealAngle = UTIL_VecToAngles( to );
			if ( AnglesAreEqual( pev->v_angle.y, idealAngle.y ) )
			{
				m_pathLadderState = MOUNT_DESCENDING_LADDER;
				ResetStuckMonitor();
				PrintIfWatched( "MOUNT_DESCENDING_LADDER\n" );
			}
			break;
		}

	case MOUNT_ASCENDING_LADDER:
		if ( IsOnLadder() )
		{
			m_pathLadderState = ASCEND_LADDER;
			PrintIfWatched( "ASCEND_LADDER\n" );
			ComputeLadderEndpoint( true );
		}
		MoveForward();
		break;

	case MOUNT_DESCENDING_LADDER:
		if ( GetFeetZ() <= m_pathLadder->m_bottom.z + HalfHumanHeight )
		{
			PrintIfWatched( "Fell from ladder.\n" );
			m_pathLadderState = MOVE_TO_DESTINATION;
			m_path[m_pathIndex].area->GetClosestPointOnArea( &m_pathLadder->m_bottom, &m_goalPosition );
			AddDirectionVector( &m_goalPosition, m_pathLadder->m_dir, HalfHumanWidth );
			PrintIfWatched( "MOVE_TO_DESTINATION\n" );
			break;
		}
		if ( IsOnLadder() )
		{
			m_pathLadderState = DESCEND_LADDER;
			PrintIfWatched( "DESCEND_LADDER\n" );
			ComputeLadderEndpoint( false );
		}
		MoveForward();
		break;

	case ASCEND_LADDER:
		Run();
		if ( m_path[m_pathIndex].area->GetAttributes() & NAV_CROUCH )
			Crouch();

		if ( GetFeetZ() >= m_pathLadderEnd )
		{
			m_pathLadderState = DISMOUNT_ASCENDING_LADDER;
			PrintIfWatched( "DISMOUNT_ASCENDING_LADDER\n" );

			if ( m_path[m_pathIndex].area == m_pathLadder->m_topForwardArea )
				m_pathLadderDismountDir = FORWARD;
			else if ( m_path[m_pathIndex].area == m_pathLadder->m_topLeftArea )
				m_pathLadderDismountDir = LEFT;
			else if ( m_path[m_pathIndex].area == m_pathLadder->m_topRightArea )
				m_pathLadderDismountDir = RIGHT;

			m_pathLadderDismountTimestamp = gpGlobals->time;
		}
		else if ( !IsOnLadder() )
		{
			DestroyPath();
			return false;
		}
		MoveForward();
		break;

	case DESCEND_LADDER:
		Run();
		if ( !IsOnLadder() || GetFeetZ() <= m_pathLadderEnd + HalfHumanHeight )
		{
			m_pathLadderState = MOVE_TO_DESTINATION;
			m_path[m_pathIndex].area->GetClosestPointOnArea( &m_pathLadder->m_bottom, &m_goalPosition );
			AddDirectionVector( &m_goalPosition, m_pathLadder->m_dir, HalfHumanWidth );
			PrintIfWatched( "MOVE_TO_DESTINATION\n" );
		}
		MoveForward();
		break;

	case DISMOUNT_ASCENDING_LADDER:
		if ( gpGlobals->time - m_pathLadderDismountTimestamp >= 0.4f )
		{
			m_pathLadderState = MOVE_TO_DESTINATION;
			m_path[m_pathIndex].area->GetClosestPointOnArea( &pev->origin, &m_goalPosition );
			PrintIfWatched( "MOVE_TO_DESTINATION\n" );
		}

		if ( m_pathLadderFaceIn )
		{
			switch ( m_pathLadderDismountDir )
			{
			case FORWARD: MoveForward(); break;
			case LEFT: StrafeLeft(); break;
			case RIGHT: StrafeRight(); break;
			}
		}
		else
		{
			switch ( m_pathLadderDismountDir )
			{
			case FORWARD: MoveBackward(); break;
			case LEFT: StrafeRight(); break;
			case RIGHT: StrafeLeft(); break;
			}
		}
		break;

	case MOVE_TO_DESTINATION:
		if ( m_path[m_pathIndex].area->Contains( &pev->origin ) )
		{
			PrintIfWatched( "Ladder traversed.\n" );
			m_pathLadder = NULL;
			SetPathIndex( m_pathIndex + 1 );
			return false;
		}
		MoveTowardsPosition( &m_goalPosition );
		break;
	}

	return true;
}

bool CCSBot::FindClosestPointOnPath( const Vector *worldPos, int startIndex, int endIndex, Vector *close ) const
{
	if (!HasPath() || close == NULL)
		return false;

	Vector along, toWorldPos;
	Vector pos;
	const Vector *from, *to;
	float length;
	float closeLength;
	float closeDistSq = 9999999999.9;
	float distSq;

	for ( int i=startIndex; i<=endIndex; ++i )
	{
		from = &m_path[i-1].pos;
		to = &m_path[i].pos;
		along = *to - *from;
		length = along.NormalizeInPlace();
		toWorldPos = *worldPos - *from;
		closeLength = DotProduct( toWorldPos, along );
		if (closeLength <= 0.0f)
			pos = *from;
		else if (closeLength >= length)
			pos = *to;
		else
			pos = *from + closeLength * along;

		distSq = (pos - *worldPos).LengthSquared();
		if (distSq < closeDistSq)
		{
			closeDistSq = distSq;
			*close = pos;
		}
	}

	return true;
}

int CCSBot::FindOurPositionOnPath( Vector *close, bool local ) const
{
	if (!HasPath())
		return -1;

	Vector along, toFeet;
	Vector feet( pev->origin.x, pev->origin.y, GetFeetZ() );
	Vector eyes = feet + Vector( 0, 0, HalfHumanHeight );
	Vector pos;
	const Vector *from, *to;
	float length;
	float closeLength;
	float closeDistSq = 9999999999.9;
	int closeIndex = -1;
	float distSq;

	int start, end;

	if (local)
	{
		start = m_pathIndex - 3;
		if (start < 1)
			start = 1;

		end = m_pathIndex + 3;
		if (end > m_pathLength)
			end = m_pathLength;
	}
	else
	{
		start = 1;
		end = m_pathLength;
	}

	for ( int i=start; i<end; ++i )
	{
		from = &m_path[i-1].pos;
		to = &m_path[i].pos;
		along = *to - *from;
		length = along.NormalizeInPlace();
		toFeet = feet - *from;
		closeLength = DotProduct( toFeet, along );
		if (closeLength <= 0.0f)
			pos = *from;
		else if (closeLength >= length)
			pos = *to;
		else
			pos = *from + closeLength * along;

		distSq = (pos - feet).LengthSquared();
		if (distSq < closeDistSq)
		{
			Vector probe = pos + Vector( 0, 0, HalfHumanHeight );
			if (!IsWalkableTraceLineClear( eyes, probe, WALK_THRU_DOORS | WALK_THRU_BREAKABLES ))
				continue;

			if ( !IsStraightLinePathWalkable( &pos ) )
				continue;

			closeDistSq = distSq;
			if (close)
				*close = pos;
			closeIndex = i-1;
		}
	}

	return closeIndex;
}

bool CCSBot::IsStraightLinePathWalkable( const Vector *goal ) const
{
	return true;
}

int CCSBot::FindPathPoint( float aheadRange, Vector *point, int *prevIndex )
{
	int afterIndex;
	Vector close;
	int startIndex = FindOurPositionOnPath( &close, true );

	if (prevIndex)
		*prevIndex = startIndex;

	if (startIndex <= 0)
	{
		return m_pathIndex;
	}
	if (IsCrouching())
	{
		int index = startIndex+1;
		if (index >= m_pathLength)
			index = m_pathLength-1;

		*point = m_path[index].pos;
		const float closeEpsilon = 20.0f;
		while ((*point - close).Make2D().IsLengthLessThan( closeEpsilon ))
		{
			++index;

			if (index >= m_pathLength)
			{
				index = m_pathLength-1;
				break;
			}

			*point = m_path[index].pos;
		}

		return index;
	}
	while (startIndex < m_pathLength-1)
	{
		Vector pos = m_path[startIndex+1].pos;
		const float closeEpsilon = 20.0f;
		if ((pos - close).Make2D().IsLengthLessThan( closeEpsilon ))
		{
			++startIndex;
		}
		else
		{
			break;
		}
	}
	if (startIndex > m_pathIndex && startIndex < m_pathLength &&
			(m_path[startIndex].ladder || m_path[startIndex].area->GetAttributes() & NAV_JUMP))
	{
		*point = m_path[startIndex].pos;
		return startIndex;
	}
	++startIndex;
	if (startIndex >= m_pathLength)
		startIndex = m_pathLength-1;
	if (startIndex < m_pathLength &&
		(m_path[startIndex].ladder || m_path[startIndex].area->GetAttributes() & NAV_JUMP))
	{
		*point = m_path[startIndex].pos;
		return startIndex;
	}
	Vector initDir = m_path[startIndex].pos - m_path[startIndex-1].pos;
	initDir.NormalizeInPlace();

	Vector feet( pev->origin.x, pev->origin.y, GetFeetZ() );
	Vector eyes = feet + Vector( 0, 0, HalfHumanHeight );
	float rangeSoFar = 0;
	bool visible = true;

	Vector prevDir = initDir;
	bool isCorner = false;
	int i;
	for ( i=startIndex; i<m_pathLength; ++i )
	{
		Vector pos = m_path[i].pos;
		Vector to = pos - m_path[i-1].pos;
		Vector dir = to.Normalize();
		if (DotProduct( dir, initDir ) < 0.0f)
		{
			--i;
			break;
		}
		if (DotProduct( dir, prevDir ) < 0.5f)
		{
			isCorner = true;
			--i;
			break;
		}
		prevDir = dir;
		Vector probe = pos + Vector( 0, 0, HalfHumanHeight );
		if (!IsWalkableTraceLineClear( eyes, probe, WALK_THRU_BREAKABLES ))
		{
			visible = false;
			break;
		}
		if (i < m_pathLength &&
			(m_path[i].ladder || m_path[i].area->GetAttributes() & NAV_JUMP))
			break;

		Vector along = (i == startIndex) ? (pos - feet) : (pos - m_path[i-1].pos);
		rangeSoFar += along.Length2D();
		if (rangeSoFar >= aheadRange)
			break;
	}

	if (i < startIndex)
		afterIndex = startIndex;
	else if (i < m_pathLength)
		afterIndex = i;
	else
		afterIndex = m_pathLength-1;
	if (afterIndex == 0)
	{
		*point = m_path[0].pos;
	}
	else
	{
		const Vector *afterPoint = &m_path[afterIndex].pos;
		const Vector *beforePoint = &m_path[afterIndex-1].pos;

		Vector to = *afterPoint - *beforePoint;
		float length = to.Length2D();

		float t = 1.0f - ((rangeSoFar - aheadRange) / length);

		if (t < 0.0f)
			t = 0.0f;
		else if (t > 1.0f)
			t = 1.0f;

		*point = *beforePoint + t * to;
		if (!visible)
		{
			const float sightStepSize = 25.0f;
			float dt = sightStepSize / length;

			Vector probe = *point + Vector( 0, 0, HalfHumanHeight );
			while ( t > 0.0f && !IsWalkableTraceLineClear( eyes,  probe, WALK_THRU_BREAKABLES ) )
			{
				t -= dt;
				*point = *beforePoint + t * to;
			}

			if (t <= 0.0f)
				*point = *beforePoint;
		}
	}
	if (!isCorner)
	{
		const float epsilon = 50.0f;
		Vector2D toPoint;

		toPoint.x = point->x - pev->origin.x;
		toPoint.y = point->y - pev->origin.y;

		if (DotProduct( toPoint, initDir.Make2D() ) < 0.0f || toPoint.IsLengthLessThan( epsilon ))
		{
			int i;
			for ( i=startIndex; i<m_pathLength; ++i )
			{
				toPoint.x = m_path[i].pos.x - pev->origin.x;
				toPoint.y = m_path[i].pos.y - pev->origin.y;
				if (m_path[i].ladder || m_path[i].area->GetAttributes() & NAV_JUMP || toPoint.IsLengthGreaterThan( epsilon ))
				{
					*point = m_path[i].pos;
					startIndex = i;
					break;
				}
			}

			if (i == m_pathLength)
			{
				*point = *GetPathEndpoint();
				startIndex = m_pathLength-1;
			}
		}
	}

	return startIndex;
}

void CCSBot::SetPathIndex( int newIndex )
{
	m_pathIndex = min( newIndex, m_pathLength - 1 );
	m_areaEnteredTimestamp = gpGlobals->time;
	if ( m_path[m_pathIndex].ladder )
	{
		SetupLadderMovement();
	}
	else
	{
		if ( m_pathIndex < m_pathLength && m_pathIndex > 1 )
			m_spotEncounter = m_path[m_pathIndex-1].area->GetSpotEncounter( m_path[m_pathIndex-2].area, m_path[m_pathIndex].area );
		else
			m_spotEncounter = NULL;

		m_pathLadder = NULL;
	}
}

bool CCSBot::IsNearJump( void ) const
{
	if ( !m_pathIndex || m_pathIndex >= m_pathLength )
		return false;

	// The jump check spans just the segment entering the current point.
	for ( int i = m_pathIndex - 1; i < m_pathIndex; ++i )
	{
		if ( m_path[i].area->GetAttributes() & NAV_JUMP )
		{
			float dz = m_path[i+1].pos.z - m_path[i].pos.z;

			if ( dz > 0 )
				return true;
		}
	}

	return false;
}

float CCSBot::GetApproximateFallDamage( float height ) const
{
	const float slope = 0.2178f;
	const float intercept = 26.0f;

	float damage = slope * height - intercept;
	if ( damage < 0 )
		return 0;
	return damage;
}

bool CCSBot::IsFriendInTheWay( const Vector *goalPos ) const
{
	if ( !m_avoidFriendTimer.IsElapsed() )
		return m_isFriendInTheWay;

	const float avoidFriendInterval = 0.5f;
	m_avoidFriendTimer.Start( avoidFriendInterval );

	Vector moveDir = *goalPos - pev->origin;
	float length = moveDir.NormalizeInPlace();

	m_isFriendInTheWay = false;
	for ( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBasePlayer *player = static_cast<CBasePlayer *>( UTIL_PlayerByIndex( i ) );
		if ( !player )
			continue;

		if ( FNullEnt( player->pev ) )
			continue;

		if ( !player->IsAlive() )
			continue;

		if ( player->m_iTeam != m_iTeam )
			continue;

		if ( player == this )
			continue;

		Vector toFriend = player->pev->origin - pev->origin;
		const float personalSpace = 100.0f;
		if ( toFriend.IsLengthGreaterThan( personalSpace ) )
			continue;

		float friendDistAlong = DotProduct( toFriend, moveDir );
		if ( friendDistAlong <= 0.0f )
			continue;

		Vector pos;
		if ( friendDistAlong >= length )
			pos = *goalPos;
		else
			pos = pev->origin + friendDistAlong * moveDir;

		const float friendRadius = 30.0f;
		if ( (pos - player->pev->origin).IsLengthLessThan( friendRadius ) )
		{
			m_isFriendInTheWay = true;
			return true;
		}
	}
	return m_isFriendInTheWay;
}

void CCSBot::FeelerReflexAdjustment( Vector *goalPosition )
{
	if ( m_lastKnownArea && (m_lastKnownArea->GetAttributes() & NAV_PRECISE) )
		return;

	Vector dir( BotCOS( m_forwardAngle ), BotSIN( m_forwardAngle ), 0.0f );
	Vector lat( -dir.y, dir.x, 0.0f );

	const float feelerOffset = IsCrouching() ? 15.0f : 20.0f;
	const float feelerLengthRun = 50.0f;
	const float feelerLengthWalk = 30.0f;
	const float feelerHeight = StepHeight + 0.1f;

	float feelerLength = IsRunning() ? feelerLengthRun : feelerLengthWalk;
	if ( IsCrouching() )
		feelerLength = 20.0f;

	float ground;
	Vector normal;
	m_eyePos = pev->origin + pev->view_ofs;
	if ( !GetSimpleGroundHeightWithFloor( &m_eyePos, &ground, &normal ) )
		return;

	dir = CrossProduct( lat, normal );
	lat = CrossProduct( dir, normal );

	Vector feet( pev->origin.x, pev->origin.y, GetFeetZ() + feelerHeight );
	Vector from = feet + feelerOffset * lat;
	Vector to = from + feelerLength * dir;
	bool leftClear = IsWalkableTraceLineClear( from, to, WALK_THRU_DOORS | WALK_THRU_BREAKABLES );

	if ( (cv_bot_traceview.value == 1 && IsLocalPlayerWatchingMe()) || cv_bot_traceview.value == 10 )
	{
		if ( leftClear )
			UTIL_DrawBeamPoints( from, to, 1, 0, 255, 0 );
		else
			UTIL_DrawBeamPoints( from, to, 1, 255, 0, 0 );
	}

	from = feet - feelerOffset * lat;
	to = from + feelerLength * dir;
	bool rightClear = IsWalkableTraceLineClear( from, to, WALK_THRU_DOORS | WALK_THRU_BREAKABLES );

	if ( (cv_bot_traceview.value == 1 && IsLocalPlayerWatchingMe()) || cv_bot_traceview.value == 10 )
	{
		if ( rightClear )
			UTIL_DrawBeamPoints( from, to, 1, 0, 255, 0 );
		else
			UTIL_DrawBeamPoints( from, to, 1, 255, 0, 0 );
	}

	const float avoidRange = IsCrouching() ? 150.0f : 300.0f;
	if ( !rightClear )
	{
		if ( leftClear )
			*goalPosition = *goalPosition + avoidRange * lat;
	}
	else if ( !leftClear )
		*goalPosition = *goalPosition - avoidRange * lat;
}

CCSBot::PathResult CCSBot::UpdatePathMovement( bool allowSpeedChange )
{
	if ( !HasPath() )
		return PATH_FAILURE;

	if ( cv_bot_walk.value )
		Walk();

	if ( UpdateLadderMovement() )
		return PROGRESSING;

	if ( !HasPath() )
		return PATH_FAILURE;

	if ( IsOnLadder() )
		Jump( true );

	bool nearEndOfPath = false;
	if ( m_pathIndex >= m_pathLength - 1 )
	{
		Vector toEnd;
		toEnd.x = m_path[m_pathLength-1].pos.x - pev->origin.x;
		toEnd.y = m_path[m_pathLength-1].pos.y - pev->origin.y;
		toEnd.z = m_path[m_pathLength-1].pos.z - ( IsCrouching() ? pev->origin.z - HalfHumanHeight / 2 : pev->origin.z - HalfHumanHeight );

		Vector d = toEnd;

		const float walkRange = 200.0f;
		if ( d.IsLengthLessThan( walkRange ) )
		{
			if ( allowSpeedChange && !IsCrouching() )
				Walk();

			const float nearEndRange = 50.0f;
			if ( d.IsLengthLessThan( nearEndRange ) )
				nearEndOfPath = true;

			const float closeEpsilon = 20.0f;
			if ( d.IsLengthLessThan( closeEpsilon ) )
			{
				DestroyPath();
				if ( allowSpeedChange )
					Run();
				return END_OF_PATH;
			}
		}
	}

	int prevIndex = 0;
	const float aheadRange = 300.0f;
	int newIndex = FindPathPoint( aheadRange, &m_goalPosition, &prevIndex );

	const float nearCornerRange = 100.0f;
	if ( m_pathIndex < m_pathLength - 1 && (m_goalPosition - pev->origin).IsLengthLessThan( nearCornerRange ) )
	{
		ClearLookAt();
		InhibitLookAround( 0.5f );
	}

	if ( newIndex > m_pathIndex )
		SetPathIndex( newIndex );

	if ( !IsUsingLadder() )
	{
		const float crouchRange = 50.0f;
		bool didCrouch = false;
		for ( int i = prevIndex; i < m_pathLength; ++i )
		{
			const CNavArea *to = m_path[i].area;
			if ( to->GetAttributes() & NAV_JUMP )
				break;

			Vector close;
			to->GetClosestPointOnArea( &pev->origin, &close );
			if ( (close - pev->origin).Make2D().IsLengthGreaterThan( crouchRange ) )
				break;

			if ( to->GetAttributes() & NAV_CROUCH )
			{
				Crouch();
				didCrouch = true;
				break;
			}
		}

		if ( !didCrouch && !IsJumping() )
			StandUp();
	}

	m_forwardAngle = UTIL_VecToYaw( m_goalPosition - pev->origin );

	Vector toGoal;
	if ( m_pathIndex == 0 )
		toGoal = m_path[1].pos;
	else if ( m_pathIndex < m_pathLength )
	{
		toGoal = m_path[m_pathIndex].pos - pev->origin;

		const float lookAheadRange = 500.0f;
		if ( !m_path[m_pathIndex].ladder && !IsNearJump() && toGoal.Make2D().IsLengthLessThan( lookAheadRange ) )
		{
			float along = toGoal.Length2D();
			int i;
			for ( i = m_pathIndex + 1; i < m_pathLength; ++i )
			{
				Vector delta = m_path[i].pos - m_path[i-1].pos;
				float segmentLength = delta.Length2D();

				if ( along + segmentLength >= lookAheadRange )
				{
					float t = (lookAheadRange - along) / (along + segmentLength);
					Vector target;
					if ( t <= 0.0f )
						target = m_path[i-1].pos;
					else if ( t >= 1.0f )
						target = m_path[i].pos;
					else
						target = m_path[i-1].pos + t * delta;

					toGoal = target - pev->origin;
					break;
				}

				if ( m_path[i].ladder || (m_path[i].area->GetAttributes() & NAV_JUMP) )
				{
					toGoal = m_path[i].pos - pev->origin;
					break;
				}
				along += segmentLength;
			}

			if ( i == m_pathLength )
				toGoal = *GetPathEndpoint() - pev->origin;
		}
	}
	else
		toGoal = m_path[m_pathLength-1].pos - pev->origin;

	m_lookAheadAngle = UTIL_VecToYaw( toGoal );

	Vector adjustedGoal = m_goalPosition;
	if ( !nearEndOfPath && !IsNearJump() && !IsJumping() )
		FeelerReflexAdjustment( &adjustedGoal );

	if ( (cv_bot_traceview.value == 1 && IsLocalPlayerWatchingMe()) || cv_bot_traceview.value == 10 )
	{
		DrawPath();
		const Vector *pos = &m_path[m_pathIndex].pos;
		UTIL_DrawBeamPoints( *pos, *pos + Vector( 0, 0, 50 ), 1, 255, 255, 0 );
		UTIL_DrawBeamPoints( adjustedGoal, adjustedGoal + Vector( 0, 0, 50 ), 1, 255, 0, 255 );
		UTIL_DrawBeamPoints( pev->origin, adjustedGoal + Vector( 0, 0, 50 ), 1, 255, 0, 255 );
	}

	if ( !IsAttacking() && IsFriendInTheWay( &m_goalPosition ) )
	{
		if ( !m_isWaitingBehindFriend )
		{
			m_isWaitingBehindFriend = true;
			const float politeDuration = 5.0f - 3.0f * GetProfile()->GetAggression();
			m_politeTimer.Start( politeDuration );
		}
		else if ( m_politeTimer.IsElapsed() )
		{
			m_isWaitingBehindFriend = false;
			ResetStuckMonitor();
			DestroyPath();
		}
	}
	else if ( m_isWaitingBehindFriend )
	{
		m_isWaitingBehindFriend = false;
		ResetStuckMonitor();
	}

	if ( !m_isWaitingBehindFriend || m_politeTimer.IsElapsed() )
	{
		MoveTowardsPosition( &adjustedGoal );
		if ( m_isStuck && !IsJumping() )
			Wiggle();
	}

	bool didFall = false;
	if ( m_goalPosition.z - GetFeetZ() > JumpCrouchHeight )
	{
		const float closeRange = 75.0f;
		Vector2D to = pev->origin.Make2D() - m_goalPosition.Make2D();
		if ( to.IsLengthLessThan( closeRange ) )
		{
			if ( m_pathIndex < m_pathLength - 1 )
			{
				if ( m_path[m_pathIndex+1].pos.z - GetFeetZ() > JumpCrouchHeight )
					didFall = true;
			}
			else
				didFall = true;
		}
	}

	const float giveUpDuration = 5.0f;
	if ( didFall || gpGlobals->time - m_areaEnteredTimestamp > giveUpDuration )
	{
		if ( didFall )
			PrintIfWatched( "I fell off!\n" );
		if ( m_pathIndex < m_pathLength - 1 )
			PrintIfWatched( "Giving up trying to get to area #%d\n", m_path[m_pathIndex].area->GetID() );
		else
			PrintIfWatched( "Giving up trying to get to end of path\n" );

		Run();
		StandUp();
		DestroyPath();
		return PATH_FAILURE;
	}

	return PROGRESSING;
}

void CCSBot::BuildTrivialPath( const Vector *goal )
{
	m_pathIndex = 1;
	m_pathLength = 2;

	m_path[0].area = m_lastKnownArea;
	m_path[0].pos = pev->origin;
	m_path[0].pos.z = m_lastKnownArea->GetZ( &pev->origin );
	m_path[0].ladder = NULL;
	m_path[0].how = NUM_TRAVERSE_TYPES;

	m_path[1].area = m_lastKnownArea;
	m_path[1].pos = *goal;
	m_path[1].pos.z = m_lastKnownArea->GetZ( goal );
	m_path[1].ladder = NULL;
	m_path[1].how = NUM_TRAVERSE_TYPES;

	m_areaEnteredTimestamp = gpGlobals->time;
	m_spotEncounter = NULL;
	m_pathLadder = NULL;
	m_goalPosition = *goal;
}

bool CCSBot::ComputePath( CNavArea *goalArea, const Vector *goal, RouteType route )
{
	if ( !m_repathTimer.IsElapsed() )
		return false;

	m_repathTimer.Start( RANDOM_FLOAT( 0.4f, 0.6f ) );
	DestroyPath();

	CNavArea *startArea = m_lastKnownArea;
	if ( !startArea )
		return false;

	if ( !goalArea && !goal )
		return false;

	Vector pathEndPosition = goal ? *goal : *goalArea->GetCenter();
	if ( goalArea )
		pathEndPosition.z = goalArea->GetZ( &pathEndPosition );
	else
		GetGroundHeight( &pathEndPosition, &pathEndPosition.z );

	if ( startArea == goalArea )
	{
		BuildTrivialPath( &pathEndPosition );
		return true;
	}

	CNavArea *closestArea;
	PathCost pathCost( this, route );
	bool pathToGoalExists = NavAreaBuildPath( startArea, goalArea, goal, pathCost, &closestArea );

	CNavArea *effectiveGoalArea = pathToGoalExists ? goalArea : closestArea;
	int count = 0;
	CNavArea *area;
	for ( area = effectiveGoalArea; area; area = area->GetParent() )
		++count;

	// Leave space for the point at which to stop in the final area.
	if ( count > (int)ARRAYSIZE( m_path ) - 1 )
		count = ARRAYSIZE( m_path ) - 1;
	if ( count == 0 )
		return false;
	if ( count == 1 )
	{
		BuildTrivialPath( &pathEndPosition );
		return true;
	}

	m_pathLength = count;
	for ( area = effectiveGoalArea; count && area; area = area->GetParent() )
	{
		--count;
		m_path[count].area = area;
		m_path[count].how = area->GetParentHow();
	}

	if ( !ComputePathPositions() )
	{
		PrintIfWatched( "Error building path\n" );
		DestroyPath();
		return false;
	}

	if ( !goal )
	{
		switch ( m_path[m_pathLength-1].how )
		{
		case GO_NORTH:
		case GO_SOUTH:
			pathEndPosition.x = m_path[m_pathLength-1].pos.x;
			pathEndPosition.y = effectiveGoalArea->GetCenter()->y;
			break;
		case GO_EAST:
		case GO_WEST:
			pathEndPosition.x = effectiveGoalArea->GetCenter()->x;
			pathEndPosition.y = m_path[m_pathLength-1].pos.y;
			break;
		}

		GetGroundHeight( &pathEndPosition, &pathEndPosition.z );
	}

	m_path[m_pathLength].area = effectiveGoalArea;
	m_path[m_pathLength].pos = pathEndPosition;
	m_path[m_pathLength].ladder = NULL;
	m_path[m_pathLength].how = NUM_TRAVERSE_TYPES;
	++m_pathLength;

	m_pathIndex = 1;
	m_areaEnteredTimestamp = gpGlobals->time;
	m_spotEncounter = NULL;
	m_goalPosition = m_path[m_pathIndex].pos;
	if ( m_path[m_pathIndex].ladder )
		SetupLadderMovement();
	else
		m_pathLadder = NULL;
	return true;
}

float CCSBot::GetPathDistanceRemaining( void ) const
{
	if ( !HasPath() )
		return -1.0f;

	int idx = (m_pathIndex < m_pathLength) ? m_pathIndex : m_pathLength - 1;
	float dist = 0.0f;
	const Vector *prevCenter = m_path[m_pathIndex].area->GetCenter();

	for ( int i = idx + 1; i < m_pathLength; ++i )
	{
		dist += (*m_path[i].area->GetCenter() - *prevCenter).Length();
		prevCenter = m_path[i].area->GetCenter();
	}

	return dist;
}

void CCSBot::DrawPath( void )
{
	if ( !HasPath() )
		return;

	for ( int i = 1; i < m_pathLength; ++i )
		UTIL_DrawBeamPoints( m_path[i-1].pos + Vector( 0, 0, HalfHumanHeight ),
							m_path[i].pos + Vector( 0, 0, HalfHumanHeight ), 2, 255, 75, 0 );

	Vector close;
	if ( FindOurPositionOnPath( &close, true ) >= 0 )
	{
		close.z += cv_bot_nav_zdraw.value;
		UTIL_DrawBeamPoints( close + Vector( 0, 0, 25 ), close, 1, 0, 255, 0 );
		UTIL_DrawBeamPoints( close + Vector( 25, 0, 0 ), close + Vector( -25, 0, 0 ), 1, 0, 255, 0 );
		UTIL_DrawBeamPoints( close + Vector( 0, 25, 0 ), close + Vector( 0, -25, 0 ), 1, 0, 255, 0 );
	}
}
