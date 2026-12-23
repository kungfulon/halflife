#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "nav.h"
#include "cs_bot.h"

inline float StayOnLadderLine( CCSBot *me, const CNavLadder *ladder )
{
	NavDirType faceDir = AngleToDirection( me->pev->v_angle.y );
	const float stiffness = 1.0f;
	switch ( faceDir )
	{
	case NORTH: return stiffness * ( ladder->m_top.x - me->pev->origin.x );
	case SOUTH: return -stiffness * ( ladder->m_top.x - me->pev->origin.x );
	case EAST: return stiffness * ( ladder->m_top.y - me->pev->origin.y );
	case WEST: return -stiffness * ( ladder->m_top.y - me->pev->origin.y );
	}
	return 0.0f;
}

void CCSBot::UpdateLookAngles( void )
{
	const float deltaT = g_flBotCommandInterval;
	float maxAccel = 3000.0f;
	float stiffness;
	float damping;

	if ( IsAttacking() )
	{
		stiffness = 300.0f;
		damping = 30.0f;
	}
	else
	{
		stiffness = 200.0f;
		damping = 25.0f;
	}

	float useYaw = m_lookYaw;
	float usePitch = m_lookPitch;

	if ( IsUsingLadder() )
	{
		Vector to = m_pathLadder->m_top - pev->origin;
		float idealYaw = UTIL_VecToYaw( to );

		NavDirType faceDir;
		if ( m_pathLadderFaceIn )
			faceDir = OppositeDirection( m_pathLadder->m_dir );
		else
			faceDir = m_pathLadder->m_dir;
		const float lookAlongLadderRange = 100.0f;
		const float ladderPitch = 60.0f;
		switch ( m_pathLadderState )
		{
		case APPROACH_ASCENDING_LADDER:
			{
				Vector to = m_goalPosition - pev->origin;
				useYaw = idealYaw;
				if ( to.IsLengthLessThan( lookAlongLadderRange ) )
					usePitch = -ladderPitch;
				break;
			}
		case APPROACH_DESCENDING_LADDER:
			{
				Vector to = m_goalPosition - pev->origin;
				useYaw = idealYaw;
				if ( to.IsLengthLessThan( lookAlongLadderRange ) )
					usePitch = ladderPitch;
				break;
			}
		case FACE_ASCENDING_LADDER:
			useYaw = idealYaw;
			usePitch = -ladderPitch;
			break;
		case FACE_DESCENDING_LADDER:
			useYaw = idealYaw;
			usePitch = ladderPitch;
			break;
		case MOUNT_ASCENDING_LADDER:
		case ASCEND_LADDER:
			useYaw = DirectionToAngle( faceDir ) + StayOnLadderLine( this, m_pathLadder );
			usePitch = -ladderPitch;
			break;
		case MOUNT_DESCENDING_LADDER:
		case DESCEND_LADDER:
			useYaw = DirectionToAngle( faceDir ) + StayOnLadderLine( this, m_pathLadder );
			usePitch = ladderPitch;
			break;
		case DISMOUNT_ASCENDING_LADDER:
		case DISMOUNT_DESCENDING_LADDER:
			useYaw = DirectionToAngle( faceDir );
			break;
		}
	}

	float angleDiff = NormalizeAngle( useYaw - pev->v_angle.y );

	const float onTargetTolerance = 1.0f;
	if ( angleDiff < onTargetTolerance && angleDiff > -onTargetTolerance )
	{
		m_lookYawVel = 0;
		pev->v_angle.y = useYaw;
	}
	else
	{
		float accel = stiffness * angleDiff - damping * m_lookYawVel;
		if ( accel > maxAccel )
			accel = maxAccel;
		else if ( accel < -maxAccel )
			accel = -maxAccel;
		m_lookYawVel += deltaT * accel;
		pev->v_angle.y += deltaT * m_lookYawVel;
	}

	angleDiff = NormalizeAngle( usePitch - pev->v_angle.x );
	{
		float accel = 2.0f * stiffness * angleDiff - damping * m_lookPitchVel;
		if ( accel > maxAccel )
			accel = maxAccel;
		else if ( accel < -maxAccel )
			accel = -maxAccel;
		m_lookPitchVel += deltaT * accel;
		pev->v_angle.x += deltaT * m_lookPitchVel;
	}

	if ( pev->v_angle.x < -89.0f )
		pev->v_angle.x = -89.0f;
	else if ( pev->v_angle.x > 89.0f )
		pev->v_angle.x = 89.0f;
	pev->v_angle.z = 0;
}

bool CCSBot::IsVisible( const Vector *pos, bool testFOV ) const
{
	if ( IsBlind() )
		return false;

	if ( testFOV && !const_cast<CCSBot *>( this )->FInViewCone( const_cast<Vector *>( pos ) ) )
		return false;

	const Vector *eye = GetEyePosition();

	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->IsLineBlockedBySmoke( GetEyePosition(), pos ) )
		return false;

	TraceResult result;
	UTIL_TraceLine( *eye, *pos, ignore_monsters, ignore_glass, ENT( pev ), &result );
	return result.flFraction == 1.0f;
}

bool CCSBot::IsVisible( CBasePlayer *player, bool testFOV, unsigned char *visParts ) const
{
	const float topOfHead = 25.0f;
	const float standFeet = -34.0f;
	const float crouchFeet = -14.0f;
	unsigned char testVisParts = NONE;

	if ( IsVisible( &player->pev->origin, testFOV ) )
		testVisParts |= CHEST;

	Vector spot( player->pev->origin.x, player->pev->origin.y, player->pev->origin.z + topOfHead );
	if ( IsVisible( &spot, testFOV ) )
		testVisParts |= HEAD;

	spot.z = player->pev->origin.z + ( (player->pev->flags & FL_DUCKING) ? crouchFeet : standFeet );
	if ( IsVisible( &spot, testFOV ) )
		testVisParts |= FEET;

	Vector2D dir( player->pev->origin.x - pev->origin.x, player->pev->origin.y - pev->origin.y );
	dir.NormalizeInPlace();
	Vector2D perp( -dir.y, dir.x );
	const float edgeOffset = 13.0f;
	spot.x = player->pev->origin.x + edgeOffset * perp.x;
	spot.y = player->pev->origin.y + edgeOffset * perp.y;
	spot.z = player->pev->origin.z;
	if ( IsVisible( &spot, testFOV ) )
		testVisParts |= LEFT_SIDE;

	spot.x = player->pev->origin.x - edgeOffset * perp.x;
	spot.y = player->pev->origin.y - edgeOffset * perp.y;
	if ( IsVisible( &spot, testFOV ) )
		testVisParts |= RIGHT_SIDE;

	if ( visParts )
		*visParts = testVisParts;
	if ( testVisParts == NONE )
		return false;
	return true;
}

void CCSBot::UpdateLookAt( void )
{
	Vector to = m_lookAtSpot - (pev->origin + pev->view_ofs);
	Vector idealAngle = UTIL_VecToAngles( to );
	SetLookAngles( idealAngle.y, 360.0f - idealAngle.x );
}

void CCSBot::SetLookAt( const char *desc, const Vector *pos, PriorityType pri, float duration,
	bool clearIfClose, float angleTolerance )
{
	if ( pos == NULL )
		return;

	if ( m_lookAtSpotState != NOT_LOOKING_AT_SPOT && m_lookAtSpotPriority > pri )
		return;

	const float tolerance = 10.0f;
	if ( m_lookAtSpotState != NOT_LOOKING_AT_SPOT && VectorsAreEqual( pos, &m_lookAtSpot, tolerance ) )
	{
		m_lookAtSpotDuration = duration;
		if ( pri > m_lookAtSpotPriority )
			m_lookAtSpotPriority = pri;
	}
	else
	{
		m_lookAtSpot = *pos;
		m_lookAtSpotState = LOOK_TOWARDS_SPOT;
		m_lookAtSpotDuration = duration;
		m_lookAtSpotPriority = pri;
	}

	m_lookAtSpotClearIfClose = clearIfClose;
	m_lookAtSpotAngleTolerance = angleTolerance;
	m_lookAtDesc = desc;
}

void CCSBot::InhibitLookAround( float duration )
{
	m_inhibitLookAroundTimestamp = gpGlobals->time + duration;
}

void CCSBot::UpdatePeripheralVision( void )
{
	const float peripheralUpdateInterval = 0.29f;
	if ( gpGlobals->time - m_peripheralTimestamp < peripheralUpdateInterval )
		return;

	m_peripheralTimestamp = gpGlobals->time;
	if ( !m_spotEncounter )
		return;

	const SpotOrder *spotOrder;
	Vector pos;
	SpotOrderList::const_iterator iter;
	for ( iter = m_spotEncounter->spotList.begin(); iter != m_spotEncounter->spotList.end(); ++iter )
	{
		spotOrder = &(*iter);
		const Vector *spotPos = spotOrder->spot->GetPosition();
		pos.x = spotPos->x;
		pos.y = spotPos->y;
		pos.z = spotPos->z + HalfHumanHeight;
		if ( IsVisible( &pos, CHECK_FOV ) )
			SetHidingSpotCheckTimestamp( spotOrder->spot );
	}
}

void CCSBot::UpdateLookAround( bool updateNow )
{
	if ( m_inhibitLookAroundTimestamp > gpGlobals->time )
		return;

	const float noiseStartleRange = 1000.0f;
	if ( !IsEnemyVisible() && CanHearNearbyEnemyGunfire( noiseStartleRange ) )
	{
		Vector spot = m_noisePosition;
		spot.z += HalfHumanHeight;
		SetLookAt( "Check dangerous noise", &spot, PRIORITY_HIGH, 0.25f );
		InhibitLookAround( RANDOM_FLOAT( 2.0f, 4.0f ) );
		return;
	}

	const float recentThreatTime = 0.25f;
	if ( !IsLookingAtSpot( PRIORITY_MEDIUM ) && GetTimeSinceLastSawEnemy() < recentThreatTime )
	{
		ClearLookAt();

		Vector spot = m_lastEnemyPosition;
		if ( GetSimpleGroundHeight( &m_lastEnemyPosition, &spot.z ) )
		{
			spot.z += HalfHumanHeight;
			SetLookAt( "Last Enemy Position", &spot, PRIORITY_MEDIUM, RANDOM_FLOAT( 2.0f, 3.0f ), true );
			return;
		}
	}

	if ( UpdateLookAtNoise() )
		return;

	if ( IsNotMoving() )
	{
		if ( IsUsingSniperRifle() )
		{
			if ( GetProfile()->GetSkill() > 0.4f )
			{
				if ( !IsViewMoving( 1.0f ) )
				{
					float range = ComputeWeaponSightRange();
					AdjustZoom( range );
				}
				else if ( GetZoomLevel() != NO_ZOOM )
					SecondaryAttack();
			}
		}

		if ( !m_lastKnownArea )
			return;
		if ( m_lookAroundStateTimestamp > gpGlobals->time )
			return;

		if ( IsUsingSniperRifle() )
			m_lookAroundStateTimestamp = gpGlobals->time + RANDOM_FLOAT( 5.0f, 10.0f );
		else
			m_lookAroundStateTimestamp = gpGlobals->time + RANDOM_FLOAT( 1.0f, 2.0f );

		if ( !m_approachPointCount )
			ClearLookAt();
		else
		{
			int which = RANDOM_LONG( 0, m_approachPointCount - 1 );
			Vector spot = m_approachPoint[which];
			spot.z += HalfHumanHeight;
			SetLookAt( "Approach Point (Hiding)", &spot, PRIORITY_LOW, -1.0f );
		}
	}
	else if ( m_spotEncounter )
	{
		if ( !IsSafe() && !IsLookingAtSpot( PRIORITY_LOW ) )
		{
			if ( m_spotCheckTimestamp > gpGlobals->time )
				return;

			float asleep = 1.0f - GetProfile()->GetSkill();
			asleep *= asleep;
			asleep *= asleep;
			m_spotCheckTimestamp = gpGlobals->time + asleep * RANDOM_FLOAT( 10.0f, 30.0f );

			Vector delta = m_spotEncounter->path.to - m_spotEncounter->path.from;
			float length = delta.Length();
			float adx = abs( (int)delta.x );
			float ady = abs( (int)delta.y );
			float t;
			if ( adx > ady )
				t = (pev->origin.x - m_spotEncounter->path.from.x) / delta.x;
			else
				t = (pev->origin.y - m_spotEncounter->path.from.y) / delta.y;

			const float leadCheckRange = 50.0f;
			t += leadCheckRange / length;
			if ( t < 0.0f )
				t = 0.0f;
			else if ( t > 1.0f )
				t = 1.0f;

			HidingSpot *dangerSpot[8];
			int dangerSpotCount = 0;
			int dangerIndex = 0;

			const float checkTime = 10.0f;
			const SpotOrder *spotOrder;
			for ( SpotOrderList::iterator iter = m_spotEncounter->spotList.begin(); iter != m_spotEncounter->spotList.end(); ++iter )
			{
				spotOrder = &(*iter);
				if ( gpGlobals->time - GetHidingSpotCheckTimestamp( spotOrder->spot ) <= checkTime )
					continue;

				if ( spotOrder->t > t )
					break;

				dangerSpot[dangerIndex++] = spotOrder->spot;
				if ( dangerIndex >= 8 )
					dangerIndex = 0;
				if ( dangerSpotCount < 8 )
					++dangerSpotCount;
			}

			if ( dangerSpotCount )
			{
				int which = RANDOM_LONG( 0, dangerSpotCount - 1 );
				const Vector *checkSpot = dangerSpot[which]->GetPosition();
				Vector pos = *checkSpot + Vector( 0, 0, HalfHumanHeight );
				SetLookAt( "Encounter Spot", &pos, PRIORITY_LOW, 0.0f, true, 10.0f );
				SetHidingSpotCheckTimestamp( dangerSpot[which] );
			}
		}
	}
}

bool CCSBot::BendLineOfSight( const Vector *eye, const Vector *point, Vector *bend ) const
{
	TraceResult result;
	UTIL_TraceLine( *eye, *point + Vector( 0, 0, HalfHumanHeight ), ignore_monsters, ENT( pev ), &result );
	if ( result.flFraction == 1.0f && !result.fStartSolid )
	{
		*bend = *point;
		return true;
	}

	Vector v = *point - *eye;
	float startAngle = UTIL_VecToYaw( v );
	float length = v.Length2D();

	const float angleInc = 10.0f;
	for ( float angle = angleInc; angle < 135.0f; angle += angleInc )
	{
		for ( int side = 0; side < 2; ++side )
		{
			float actualAngle;
			if ( side )
				actualAngle = startAngle + angle;
			else
				actualAngle = startAngle - angle;
			float dx = BotCOS( actualAngle );
			float dy = BotSIN( actualAngle );

			Vector rotPoint( eye->x + length * dx, eye->y + length * dy, point->z );

			TraceResult result;
			UTIL_TraceLine( *eye, rotPoint + Vector( 0, 0, HalfHumanHeight ), ignore_monsters, ENT( pev ), &result );
			if ( result.fStartSolid )
				continue;

			Vector ray = rotPoint - *eye;
			float rayLength = ray.NormalizeInPlace();
			float visibleLength = rayLength * result.flFraction;

			const float bendStepSize = 50.0f;
			for ( float bendLength = bendStepSize; bendLength <= visibleLength; bendLength += bendStepSize )
			{
				Vector rayPoint = *eye + ray * bendLength;

				UTIL_TraceLine( rayPoint, *point + Vector( 0, 0, HalfHumanHeight ), ignore_monsters, ENT( pev ), &result );
				if ( result.flFraction == 1.0f && !result.fStartSolid )
				{
					if ( !GetGroundHeight( &rayPoint, &rayPoint.z ) )
						rayPoint.z = point->z;

					*bend = rayPoint;
					return true;
				}
			}
		}
	}

	*bend = *point;
	return false;
}

CBasePlayer *CCSBot::FindMostDangerousThreat( void )
{
	struct CloseInfo
	{
		CBasePlayer *enemy;
		float range;
	};

	CloseInfo threat[16];
	int threatCount = 0;

	m_bomber = NULL;
	m_closestVisibleFriend = NULL;
	float closeFriendRange = 1.0e11f;

	m_closestVisibleHumanFriend = NULL;
	float closeHumanFriendRange = 1.0e11f;

	int i;
	for ( i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBaseEntity *entity = UTIL_PlayerByIndex( i );
		if ( !entity )
			continue;
		if ( FNullEnt( entity->pev ) )
			continue;
		if ( FStrEq( STRING( entity->pev->netname ), "" ) )
			continue;
		if ( !entity->IsPlayer() )
			continue;

		CBasePlayer *player = static_cast<CBasePlayer *>( entity );
		if ( player->entindex() == entindex() )
			continue;
		if ( !player->IsAlive() )
			continue;

		if ( player->m_iTeam == m_iTeam )
		{
			TraceResult result;
			UTIL_TraceLine( *GetEyePosition(), player->pev->origin, ignore_monsters, ignore_glass, edict(), &result );
			if ( result.flFraction == 1.0f )
			{
				int idx = player->entindex() - 1;
				m_watchInfo[idx].timestamp = gpGlobals->time;
				m_watchInfo[idx].isEnemy = false;

				Vector to = pev->origin - player->pev->origin;
				float rangeSq = to.LengthSquared();
				if ( rangeSq < closeFriendRange )
				{
					m_closestVisibleFriend = player;
					closeFriendRange = rangeSq;
				}

				if ( !player->IsBot() && rangeSq < closeHumanFriendRange )
				{
					m_closestVisibleHumanFriend = player;
					closeHumanFriendRange = rangeSq;
				}
			}

			continue;
		}

		if ( !IsVisible( player, CHECK_FOV ) )
			continue;

		int idx = player->entindex() - 1;
		m_watchInfo[idx].timestamp = gpGlobals->time;
		m_watchInfo[idx].isEnemy = true;

		if ( player->IsBombGuy() )
			m_bomber = player;

		Vector d = pev->origin - player->pev->origin;
		float distSq = d.LengthSquared();

		if ( threatCount == 0 )
		{
			threat[0].enemy = player;
			threat[0].range = distSq;
			threatCount = 1;
		}
		else
		{
			int j;
			for ( j = 0; j < threatCount; ++j )
				if ( distSq < threat[j].range )
					break;

			// The current build assumes at most 16 opposing players.
			for ( int k = threatCount - 1; k >= j; --k )
				threat[k+1] = threat[k];

			threat[j].enemy = player;
			threat[j].range = distSq;
			if ( threatCount < 16 )
				++threatCount;
		}
	}

	int prevEnemies = m_nearbyEnemyCount;
	int prevFriends = m_nearbyFriendCount;
	m_nearbyEnemyCount = 0;
	m_nearbyFriendCount = 0;

	for ( i = 0; i < 32; ++i )
	{
		const float recentTime = 3.0f;
		if ( m_watchInfo[i].timestamp <= 0.0f )
			continue;

		if ( gpGlobals->time - m_watchInfo[i].timestamp < recentTime )
		{
			if ( m_watchInfo[i].isEnemy )
				++m_nearbyEnemyCount;
			else
				++m_nearbyFriendCount;
		}
	}

	if ( !prevEnemies && m_nearbyEnemyCount )
		m_firstSawEnemyTimestamp = gpGlobals->time;

	if ( prevEnemies != m_nearbyEnemyCount || prevFriends != m_nearbyFriendCount )
		PrintIfWatched( "Nearby friends = %d, enemies = %d\n", m_nearbyFriendCount, m_nearbyEnemyCount );

	struct PlaceRank
	{
		unsigned int place;
		int count;
	};

	static PlaceRank placeRank[64];
	int locCount = 0;

	PlaceRank common = { UNDEFINED_PLACE, 0 };
	for ( i = 0; i < threatCount; ++i )
	{
		CNavArea *area;
		if ( threat[i].enemy->IsBot() )
			area = static_cast<CCSBot *>( threat[i].enemy )->GetLastKnownArea();
		else
			area = TheNavAreaGrid.GetNearestNavArea( &threat[i].enemy->pev->origin );
		if ( !area )
			continue;

		unsigned int threatLoc = area->GetPlace();
		if ( threatLoc == UNDEFINED_PLACE )
			continue;

		int j;
		for ( j = 0; j < locCount; ++j )
			if ( placeRank[j].place == threatLoc )
				break;

		if ( j == locCount )
		{
			if ( locCount < 64 )
			{
				placeRank[locCount].place = threatLoc;
				placeRank[locCount].count = 1;

				if ( common.count == 0 )
					common = placeRank[locCount];

				++locCount;
			}
		}
		else
		{
			++placeRank[j].count;
			if ( placeRank[j].count > common.count )
				common = placeRank[j];
		}
	}

	m_enemyPlace = common.place;

	if ( !threatCount )
		return NULL;

	for ( int t = 0; t < threatCount; ++t )
		if ( !threat[t].enemy->IsProtectedByShield() )
			return threat[t].enemy;

	return threat[0].enemy;
}

void CCSBot::UpdateReactionQueue( void )
{
	if ( cv_bot_zombie.value > 0.0f )
		return;

	CBasePlayer *threat = FindMostDangerousThreat();
	int now = m_enemyQueueIndex;
	if ( threat )
	{
		m_enemyQueue[now].player = threat;
		m_enemyQueue[now].isReloading = threat->IsReloading();
		m_enemyQueue[now].isProtectedByShield = threat->IsProtectedByShield();
	}
	else
	{
		m_enemyQueue[now].player = NULL;
		m_enemyQueue[now].isReloading = false;
		m_enemyQueue[now].isProtectedByShield = false;
	}

	++m_enemyQueueIndex;
	if ( m_enemyQueueIndex >= ARRAYSIZE( m_enemyQueue ) )
		m_enemyQueueIndex = 0;
	if ( m_enemyQueueCount < ARRAYSIZE( m_enemyQueue ) )
		++m_enemyQueueCount;

	float reactionTime = GetProfile()->GetReactionTime();
	float maxReactionTime = ARRAYSIZE( m_enemyQueue ) * g_flBotFullThinkInterval - 0.01f;
	if ( reactionTime > maxReactionTime )
		reactionTime = maxReactionTime;

	int reactionTimeSteps = (int)(reactionTime / g_flBotFullThinkInterval + 0.5f);
	int i = now - reactionTimeSteps;
	if ( i < 0 )
		i += (int)ARRAYSIZE( m_enemyQueue );
	m_enemyQueueAttendIndex = i;
}

CBasePlayer *CCSBot::GetRecognizedEnemy( void )
{
	if ( m_enemyQueueAttendIndex >= m_enemyQueueCount )
		return NULL;

	return (CBasePlayer *)(CBaseEntity *)m_enemyQueue[m_enemyQueueAttendIndex].player;
}

bool CCSBot::IsRecognizedEnemyReloading( void )
{
	if ( m_enemyQueueAttendIndex >= m_enemyQueueCount )
		return false;

	return m_enemyQueue[m_enemyQueueAttendIndex].isReloading;
}

bool CCSBot::IsRecognizedEnemyProtectedByShield( void )
{
	if ( m_enemyQueueAttendIndex >= m_enemyQueueCount )
		return false;

	return m_enemyQueue[m_enemyQueueAttendIndex].isProtectedByShield;
}

float CCSBot::GetRangeToNearestRecognizedEnemy( void )
{
	const CBasePlayer *enemy = GetRecognizedEnemy();
	if ( !enemy )
		return 1.0e8f;
	return (pev->origin - enemy->pev->origin).Length();
}

void CCSBot::Blind( float duration, float holdTime, float fadeTime, int alpha )
{
	CBasePlayer::Blind( duration, holdTime, fadeTime, alpha );
	PrintIfWatched( "I'm blind!\n" );

	if ( RANDOM_FLOAT( 0, 100 ) < 33.3f )
		GetChatter()->Say( "Blinded", 1.0f );

	m_blindMoveDir = (NavRelativeDirType)RANDOM_LONG( RIGHT, DOWN );
	m_blindFire = RANDOM_FLOAT( 0, 100 ) < 10.0f;

	AdjustSafeTime();
}
