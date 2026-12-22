#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"
#include "hostage.h"

CSGameState::CSGameState( CCSBot *owner )
{
	m_owner = owner;
	m_isRoundOver = false;
	m_bombState = MOVING;
	m_isPlantedBombPosKnown = false;
	m_plantedBombsite = UNKNOWN;
	m_bombsiteCount = 0;
	m_bombsiteSearchIndex = 0;

	for ( int i = 0; i < ARRAYSIZE( m_hostage ); ++i )
	{
		m_hostage[i].hostage = NULL;
		m_hostage[i].isValid = false;
		m_hostage[i].isAlive = false;
		m_hostage[i].isFree = true;
		m_hostage[i].knownPos = Vector( 0, 0, 0 );
	}
}

void CSGameState::Reset( void )
{
	m_isRoundOver = false;
	m_bombState = MOVING;
	m_lastSawBomber.Invalidate();
	m_lastSawLooseBomb.Invalidate();
	m_isPlantedBombPosKnown = false;
	m_plantedBombsite = UNKNOWN;

	CCSBotManager *ctrl = TheCSBots();
	m_bombsiteCount = ctrl->GetZoneCount();
	int i;
	for ( i = 0; i < m_bombsiteCount; ++i )
	{
		m_isBombsiteClear[i] = false;
		m_bombsiteSearchOrder[i] = i;
	}

	for ( i = 0; i < m_bombsiteCount; ++i )
	{
		int swap = m_bombsiteSearchOrder[i];
		int rnd = RANDOM_LONG( i, m_bombsiteCount - 1 );
		m_bombsiteSearchOrder[i] = m_bombsiteSearchOrder[rnd];
		m_bombsiteSearchOrder[rnd] = swap;
	}
	m_bombsiteSearchIndex = 0;

	InitializeHostageInfo();
}

void CSGameState::OnEvent( GameEventType event, CBaseEntity *entity, CBaseEntity *other )
{
	switch ( event )
	{
	case EVENT_BOMB_PLANTED:
		SetBombState( PLANTED );
		if ( m_owner->m_iTeam == TERRORIST && other )
			UpdatePlantedBomb( &other->pev->origin );
		break;
	case EVENT_BOMB_DEFUSED:
		SetBombState( DEFUSED );
		break;
	case EVENT_BOMB_EXPLODED:
		SetBombState( EXPLODED );
		break;
	case EVENT_ALL_HOSTAGES_RESCUED:
		m_allHostagesRescued = true;
		break;
	case EVENT_TERRORISTS_WIN:
	case EVENT_CTS_WIN:
	case EVENT_ROUND_DRAW:
		m_isRoundOver = true;
		break;
	}
}

bool CSGameState::IsRoundOver( void ) const
{
	return m_isRoundOver;
}

void CSGameState::SetBombState( BombState state )
{
	if ( m_bombState != state )
		m_bombState = state;
}

void CSGameState::UpdateLooseBomb( const Vector *pos )
{
	m_looseBombPos = *pos;
	m_lastSawLooseBomb.Start();
	SetBombState( LOOSE );
}

float CSGameState::TimeSinceLastSawLooseBomb( void ) const
{
	return m_lastSawLooseBomb.GetElapsedTime();
}

bool CSGameState::IsLooseBombLocationKnown( void ) const
{
	if ( !IsBombLoose() )
		return false;

	return m_lastSawLooseBomb.HasStarted();
}

void CSGameState::UpdateBomber( const Vector *pos )
{
	m_bomberPos = *pos;
	m_lastSawBomber.Start();
	SetBombState( MOVING );
}

float CSGameState::TimeSinceLastSawBomber( void ) const
{
	return m_lastSawBomber.GetElapsedTime();
}

bool CSGameState::IsPlantedBombLocationKnown( void ) const
{
	if ( !IsBombPlanted() )
		return false;

	return m_isPlantedBombPosKnown;
}

int CSGameState::GetPlantedBombsite( void ) const
{
	return IsBombPlanted() ? m_plantedBombsite : UNKNOWN;
}

bool CSGameState::IsAtPlantedBombsite( void ) const
{
	if ( !IsBombPlanted() )
		return false;

	const CCSBotManager::Zone *zone = TheCSBots()->GetClosestZone( &m_owner->pev->origin );
	if ( !zone )
		return false;

	return m_plantedBombsite == zone->m_index;
}

int CSGameState::GetNextBombsiteToSearch( void )
{
	if ( m_bombsiteCount <= 0 )
		return 0;

	int i;

	for ( i = m_bombsiteSearchIndex; i < m_bombsiteCount; ++i )
	{
		int z = m_bombsiteSearchOrder[i];
		if ( !m_isBombsiteClear[z] )
		{
			m_bombsiteSearchIndex = i;
			return z;
		}
	}

	for ( i = 0; i < m_bombsiteCount; ++i )
		m_isBombsiteClear[i] = false;
	m_bombsiteSearchIndex = 0;

	return GetNextBombsiteToSearch();
}

const Vector *CSGameState::GetBombPosition( void ) const
{
	switch ( GetBombState() )
	{
	case MOVING:
		if ( !m_lastSawBomber.HasStarted() )
			return NULL;
		return &m_bomberPos;

	case LOOSE:
		if ( IsLooseBombLocationKnown() )
			return &m_looseBombPos;
		else
			return NULL;

	case PLANTED:
		if ( IsPlantedBombLocationKnown() )
			return &m_plantedBombPos;
		else
			return NULL;
	}

	return NULL;
}

void CSGameState::UpdatePlantedBomb( const Vector *pos )
{
	CCSBotManager *ctrl = TheCSBots();
	const CCSBotManager::Zone *zone = ctrl->GetClosestZone( pos );
	if ( zone )
		m_plantedBombsite = zone->m_index;
	else
	{
		CONSOLE_ECHO( "ERROR: Bomb planted outside of a zone!\n" );
		m_plantedBombsite = UNKNOWN;
	}

	m_plantedBombPos = *pos;
	m_isPlantedBombPosKnown = true;
	SetBombState( PLANTED );
}

void CSGameState::MarkBombsiteAsPlanted( int zoneIndex )
{
	m_plantedBombsite = zoneIndex;
	SetBombState( PLANTED );
}

void CSGameState::ClearBombsite( int zoneIndex )
{
	if ( zoneIndex >= 0 && zoneIndex < m_bombsiteCount )
		m_isBombsiteClear[zoneIndex] = true;
}

bool CSGameState::IsBombsiteClear( int zoneIndex ) const
{
	if ( zoneIndex >= 0 && zoneIndex < m_bombsiteCount )
		return m_isBombsiteClear[zoneIndex];

	return false;
}

void CSGameState::InitializeHostageInfo( void )
{
	m_hostageCount = 0;
	m_allHostagesRescued = false;
	m_haveSomeHostagesBeenTaken = false;

	CBaseEntity *hostage;
	for ( hostage = UTIL_FindEntityByClassname( NULL, "hostage_entity" ); hostage;
		hostage = UTIL_FindEntityByClassname( hostage, "hostage_entity" ) )
	{
		if ( m_hostageCount >= 12 )
			break;

		if ( hostage->pev->takedamage == DAMAGE_YES )
		{
			m_hostage[m_hostageCount].hostage = static_cast<CHostage *>( hostage );
			m_hostage[m_hostageCount].knownPos = hostage->pev->origin;
			m_hostage[m_hostageCount].isValid = true;
			m_hostage[m_hostageCount].isAlive = true;
			m_hostage[m_hostageCount].isFree = true;
			++m_hostageCount;
		}
	}
}

CHostage *CSGameState::GetNearestFreeHostage( Vector *knowPos ) const
{
	if ( !m_owner )
		return NULL;

	CNavArea *startArea = m_owner->GetLastKnownArea();
	if ( !startArea )
		return NULL;

	CHostage *close = NULL;
	const Vector *closePos = NULL;
	float closeDistance = 1.0e10f;

	for ( int i = 0; i < m_hostageCount; ++i )
	{
		const Vector *hostagePos;

		if ( m_owner->m_iTeam == CT )
		{
			if ( !m_hostage[i].hostage->IsValid() )
				continue;

			if ( m_hostage[i].hostage->IsFollowingSomeone() )
				continue;

			hostagePos = &m_hostage[i].hostage->pev->origin;
		}
		else
		{
			if ( !m_hostage[i].isValid )
				continue;

			hostagePos = &m_hostage[i].knownPos;
		}

		CNavArea *hostageArea = TheNavAreaGrid.GetNearestNavArea( hostagePos );
		if ( hostageArea )
		{
			ShortestPathCost pc;
			float travelDistance = NavAreaTravelDistance( startArea, hostageArea, pc );
			if ( travelDistance < closeDistance )
			{
				closeDistance = travelDistance;
				close = m_hostage[i].hostage;
				closePos = hostagePos;
			}
		}
	}

	if ( knowPos && closePos )
		*knowPos = *closePos;

	return close;
}

const Vector *CSGameState::GetRandomFreeHostagePosition( void ) const
{
	if ( !m_owner )
		return NULL;

	const Vector *freePos[12];
	int freeCount = 0;

	for ( int i = 0; i < m_hostageCount; ++i )
	{
		const HostageInfo *info = &m_hostage[i];
		if ( m_owner->m_iTeam == CT )
		{
			if ( info->hostage->IsValid() && !info->hostage->IsFollowingSomeone() )
				freePos[freeCount++] = &info->hostage->pev->origin;
		}
		else if ( info->isValid )
			freePos[freeCount++] = &info->knownPos;
	}

	if ( freeCount )
		return freePos[RANDOM_LONG( 0, freeCount - 1 )];

	return NULL;
}

unsigned char CSGameState::ValidateHostagePositions( void )
{
	if ( !m_validateInterval.IsElapsed() )
		return NO_CHANGE;

	const float validateInterval = 0.5f;
	m_validateInterval.Start( validateInterval );

	TraceResult result;
	unsigned char status = NO_CHANGE;
	int i;
	int startValidCount = 0;
	for ( i = 0; i < m_hostageCount; ++i )
		if ( m_hostage[i].isValid )
			++startValidCount;

	for ( i = 0; i < m_hostageCount; ++i )
	{
		HostageInfo *info = &m_hostage[i];

		if ( m_owner->IsVisible( &info->hostage->pev->origin, true ) )
		{
			if ( !info->hostage->IsValid() )
			{
				info->isValid = false;
				if ( info->isAlive )
					status |= HOSTAGE_DIED;
				info->isAlive = false;
			}
			else if ( info->hostage->IsFollowingSomeone() )
			{
				info->isValid = false;
			}
			else
			{
				info->knownPos = info->hostage->pev->origin;
				info->isValid = true;
			}
		}
		else if ( info->isValid && m_owner->IsVisible( &info->knownPos, true ) )
		{
			if ( !info->hostage->IsValid() )
			{
				info->isAlive = false;
				info->isValid = false;
				status |= HOSTAGE_DIED;
			}
			else
			{
				const float tolerance = 50.0f;
				if ( info->hostage->IsFollowingSomeone() ||
					(info->hostage->pev->origin - info->knownPos).IsLengthGreaterThan( tolerance ) )
				{
					status |= HOSTAGE_GONE;
					info->isValid = false;
				}
			}
		}
	}

	int endValidCount = 0;
	for ( i = 0; i < m_hostageCount; ++i )
		if ( m_hostage[i].isValid )
			++endValidCount;

	if ( startValidCount > 0 && endValidCount == 0 )
	{
		status &= ~HOSTAGE_GONE;
		status |= HOSTAGES_ALL_GONE;
	}

	return status;
}

CHostage *CSGameState::GetNearestVisibleFreeHostage( void ) const
{
	CHostage *close = NULL;
	float closeRangeSq = 1.0e9f;
	float rangeSq;
	Vector pos;

	for ( int i = 0; i < m_hostageCount; ++i )
	{
		const HostageInfo *info = &m_hostage[i];
		if ( !info->hostage->IsValid() )
			continue;

		if ( info->hostage->IsFollowingSomeone() )
			continue;

		pos = info->hostage->pev->origin + Vector( 0, 0, 54 );
		rangeSq = ( pos - m_owner->pev->origin ).LengthSquared();
		if ( rangeSq < closeRangeSq )
		{
			if ( m_owner->IsVisible( &pos ) )
			{
				close = info->hostage;
				closeRangeSq = rangeSq;
			}
		}
	}

	return close;
}

bool CSGameState::AreAllHostagesBeingRescued( void ) const
{
	if ( m_allHostagesRescued )
		return false;

	bool isAllDead = true;
	for ( int i = 0; i < m_hostageCount; ++i )
	{
		const HostageInfo *info = &m_hostage[i];
		if ( m_owner->m_iTeam == CT )
		{
			if ( !info->hostage->IsValid() )
				continue;

			if ( !info->hostage->IsFollowingSomeone() )
				return false;

			isAllDead = false;
		}
		else
		{
			if ( info->isValid && info->isAlive )
				return false;

			if ( info->isAlive )
				isAllDead = false;
		}
	}

	return !isAllDead;
}

bool CSGameState::AreAllHostagesGone( void ) const
{
	if ( m_allHostagesRescued )
		return true;

	for ( int i = 0; i < m_hostageCount; ++i )
	{
		const HostageInfo *info = &m_hostage[i];
		if ( m_owner->m_iTeam == CT )
		{
			if ( info->hostage->pev->takedamage == DAMAGE_YES )
				return false;
		}
		else if ( info->isValid && info->isAlive )
			return false;
	}

	return true;
}

void CSGameState::AllHostagesGone( void )
{
	for ( int i = 0; i < m_hostageCount; ++i )
		m_hostage[i].isValid = false;
}
