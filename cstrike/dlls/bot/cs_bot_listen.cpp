#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"

bool CCSBot::ShouldInvestigateNoise( float *retNoiseDist )
{
	if ( m_isNoiseTravelRangeChecked )
		return false;
	if ( !IsWellPastSafe() )
		return false;
	if ( GetDisposition() != ENGAGE_AND_INVESTIGATE )
		return false;
	if ( IsNoiseHeard() )
	{
		const float noiseCheckInterval = 0.25f;
		if ( gpGlobals->time - m_noiseCheckTimestamp < noiseCheckInterval )
			return false;

		m_noiseCheckTimestamp = gpGlobals->time;

		Vector toNoise = m_noisePosition - pev->origin;
		float noiseDist = toNoise.Length();
		const float maxNoiseDist = 2000.0f;

		const float oneStoreyHeight = 120.0f;
		if ( abs( (int)toNoise.z ) > oneStoreyHeight )
		{
			PathCost pc( this, SAFEST_ROUTE );
			float travelDistToNoise = NavAreaTravelDistance( m_lastKnownArea, m_noiseArea, pc );
			m_isNoiseTravelRangeChecked = true;

			const float tooFar = 1500.0f;
			if ( travelDistToNoise < 0.0f || travelDistToNoise > tooFar )
				return false;

			noiseDist = max( noiseDist, travelDistToNoise );
		}

		if ( IsAtHidingSpot() && noiseDist > 100.0f + 400.0f * GetProfile()->GetAggression() )
			return false;

		float chance = 1.0f - noiseDist / maxNoiseDist;
		if ( GetFriendsRemaining() > 2 )
		{
			float friendFactor = GetFriendsRemaining() * 0.05f;
			if ( friendFactor > 0.5f )
				chance -= 0.5f;
			else
				chance -= friendFactor;
		}

		if ( RANDOM_FLOAT( 0, 1 ) <= chance )
		{
			if ( retNoiseDist )
				*retNoiseDist = noiseDist;
			return true;
		}
	}

	return false;
}

bool CCSBot::CanHearNearbyEnemyGunfire( float range ) const
{
	if ( gpGlobals->time - m_noiseTimestamp > 0.5f )
		return false;
	if ( m_noisePriority != PRIORITY_HIGH )
		return false;

	if ( range > 0.0f && (pev->origin - m_noisePosition).IsLengthGreaterThan( range ) )
		return false;

	if ( !CanSeeNoisePosition() )
		return false;

	if ( IsAttacking() && m_enemy )
	{
		float gunfireDistSq = (m_noisePosition - pev->origin).LengthSquared();
		float enemyDistSq = (m_enemy->pev->origin - pev->origin).LengthSquared();
		const float muchCloserSq = 100.0f * 100.0f;
		if ( gunfireDistSq > enemyDistSq - muchCloserSq )
			return false;
	}

	return true;
}

bool CCSBot::CanSeeNoisePosition( void ) const
{
	TraceResult result;
	UTIL_TraceLine( *GetEyePosition(), m_noisePosition + Vector( 0, 0, HalfHumanHeight ),
		ignore_monsters, ignore_glass, ENT( pev ), &result );
	return result.flFraction == 1.0f;
}

bool CCSBot::UpdateLookAtNoise( void )
{
	if ( !IsNoiseHeard() )
		return false;
	if ( gpGlobals->time - m_noiseTimestamp > 0.5f )
		return false;

	bool nearbyThreat = false;
	const float recentThreatTime = 5.0f;
	const float closeThreatRange = 750.0f;
	if ( GetTimeSinceLastSawEnemy() < recentThreatTime &&
		 (pev->origin - m_lastEnemyPosition).IsLengthLessThan( closeThreatRange ) )
	{
		nearbyThreat = true;
	}

	if ( IsAtHidingSpot() )
		nearbyThreat = false;

	Vector spot;

	if ( nearbyThreat || CanSeeNoisePosition() )
		spot = m_noisePosition;
	else if ( m_approachPointCount > 0 )
	{
		int nearIdx = -1;
		float nearRangeSq = 1.0e11f;
		for ( int i = 0; i < m_approachPointCount; ++i )
		{
			float distanceSq = (m_approachPoint[i] - m_noisePosition).LengthSquared();
			if ( distanceSq < nearRangeSq )
			{
				nearRangeSq = distanceSq;
				nearIdx = i;
			}
		}

		if ( nearIdx == -1 )
			return false;
		if ( !BendLineOfSight( &pev->origin, &m_approachPoint[nearIdx], &spot ) )
			return false;
	}
	else
		return false;

	spot.z += HalfHumanHeight;
	PriorityType pri = m_noisePriority == PRIORITY_HIGH ? PRIORITY_HIGH : PRIORITY_MEDIUM;
	if ( IsAtHidingSpot() )
	{
		if ( GetEnemiesRemaining() == 1 )
			SetLookAt( "Noise", &spot, pri, RANDOM_FLOAT( 5.0f, 15.0f ), true );
		else
			SetLookAt( "Noise", &spot, pri, RANDOM_FLOAT( 2.0f, 5.0f ), true );
	}
	else
		SetLookAt( "Noise", &spot, pri, RANDOM_FLOAT( 1.0f, 2.0f ), true );

	return true;
}
