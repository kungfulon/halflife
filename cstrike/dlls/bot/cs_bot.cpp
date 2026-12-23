#include "extdll.h"
#include "../../../common/compiler.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"
#include "hostage.h"

CBaseEntity *g_pSelectedZombieSpawn;

int GetBotFollowCount( CBasePlayer *leader )
{
	int count = 0;
	for ( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBaseEntity *entity = UTIL_PlayerByIndex( i );
		if ( !entity )
			continue;
		if ( FNullEnt( entity->pev ) )
			continue;
		if ( !STRING( entity->pev->netname )[0] )
			continue;

		CBasePlayer *player = static_cast<CBasePlayer *>( entity );
		if ( !player->IsBot() )
			continue;
		if ( !player->IsAlive() )
			continue;

		CCSBot *bot = static_cast<CCSBot *>( player );
		if ( bot->GetFollowLeader() == leader )
			++count;
	}

	return count;
}

void CCSBot::Walk( void )
{
	if ( m_mustRunTimer.IsElapsed() )
		CBot::Walk();
	else
		Run();
}

bool CCSBot::Jump( bool mustJump )
{
	if ( m_lastKnownArea && (m_lastKnownArea->GetAttributes() & NAV_CROUCH) &&
		 !(m_lastKnownArea->GetAttributes() & NAV_JUMP) )
		return false;

	return CBot::Jump( mustJump );
}

int CCSBot::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	CBaseEntity *attacker = GetClassPtr( (CBaseEntity *)pevInflictor );
	if ( attacker->IsPlayer() )
	{
		CBasePlayer *player = static_cast<CBasePlayer *>( attacker );
		if ( player->m_iTeam == m_iTeam && !player->IsBot() )
			GetChatter()->FriendlyFire();
	}

	if ( attacker->IsPlayer() && IsEnemy( attacker ) )
	{
		CBasePlayer *lastAttacker = m_attacker;
		float lastAttackedTimestamp = m_attackedTimestamp;

		m_attacker = static_cast<CBasePlayer *>( attacker );
		m_attackedTimestamp = gpGlobals->time;

		AdjustSafeTime();

		if ( !IsSurprised() )
		{
			CBasePlayer *enemy = m_attacker;
			bool panic = false;
			if ( lastAttacker != m_attacker || lastAttackedTimestamp != m_attackedTimestamp )
			{
				if ( !IsVisible( enemy, true ) )
				{
					if ( !IsAttacking() || !IsEnemyVisible() )
					{
						panic = true;
					}
					else
					{
						float invSkill = 1.0f - GetProfile()->GetSkill();
						float panicChance = 50.0f * invSkill * invSkill;
						if ( RANDOM_FLOAT( 0, 100 ) < panicChance )
							panic = true;
					}
				}
			}

			if ( panic )
				Panic( m_attacker );
		}
	}

	return CBasePlayer::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

void CCSBot::Killed( entvars_t *pevAttacker, int iGib )
{
	PrintIfWatched( "Killed( attacker = %s )\n", STRING( pevAttacker->netname ) );
	GetChatter()->OnDeath();

	const float deathDanger = 1.0f;
	const float deathDangerRadius = 500.0f;
	IncreaseDangerNearby( m_iTeam - 1, deathDanger, m_lastKnownArea, &pev->origin, deathDangerRadius );

	EndVoiceFeedback( true );
	CBasePlayer::Killed( pevAttacker, iGib );
}

inline bool IsIntersectingBox( const Vector *start, const Vector *end, const Vector *boxMin, const Vector *boxMax )
{
	unsigned char startFlags = 0;
	unsigned char endFlags = 0;

	if ( start->x < boxMin->x )
		startFlags |= 2;
	if ( start->x > boxMax->x )
		startFlags |= 1;
	if ( start->y < boxMin->y )
		startFlags |= 8;
	if ( start->y > boxMax->y )
		startFlags |= 4;
	if ( start->z < boxMin->z )
		startFlags |= 32;
	if ( start->z > boxMax->z )
		startFlags |= 16;

	if ( end->x < boxMin->x )
		endFlags |= 2;
	if ( end->x > boxMax->x )
		endFlags |= 1;
	if ( end->y < boxMin->y )
		endFlags |= 8;
	if ( end->y > boxMax->y )
		endFlags |= 4;
	if ( end->z < boxMin->z )
		endFlags |= 32;
	if ( end->z > boxMax->z )
		endFlags |= 16;

	return !(startFlags & endFlags);
}

void CCSBot::BotTouch( CBaseEntity *other )
{
	if ( other->IsPlayer() )
	{
		if ( IsDefusingBomb() )
			return;

		CBasePlayer *player = static_cast<CBasePlayer *>( other );
		unsigned int otherPri = TheBots->GetPlayerPriority( player );
		unsigned int myPri = TheBots->GetPlayerPriority( this );
		if ( otherPri > myPri )
			return;

		if ( m_avoid )
		{
			unsigned int avoidPri = TheBots->GetPlayerPriority( (CBasePlayer *)(CBaseEntity *)m_avoid );
			if ( otherPri > avoidPri )
				return;
		}

		m_avoid = player;
		m_avoidTimestamp = gpGlobals->time;
	}
	else if ( other->pev->takedamage == DAMAGE_YES &&
			  !IsAttacking() &&
			  FClassnameIs( other->pev, "func_breakable" ) )
	{
		Vector center = (other->pev->absmin + other->pev->absmax) / 2.0f;
		Extent extent;
		extent.lo = other->pev->absmin;
		extent.hi = other->pev->absmax;

		bool breakIt = true;
		if ( HasPath() )
		{
			Vector goal = m_goalPosition;
			goal.z += HalfHumanHeight;
			if ( !IsIntersectingBox( &pev->origin, &goal, &extent.lo, &extent.hi ) )
				breakIt = false;
		}
		if ( breakIt )
		{
			SetLookAt( "Breakable", &center, PRIORITY_HIGH, 0.2f );
			if ( IsUsingGrenade() )
				EquipBestWeapon();
			else
				PrimaryAttack();
		}
	}
}

bool CCSBot::IsBusy( void ) const
{
	if ( IsAttacking() || IsBuying() || IsDefusingBomb() ||
		 GetTask() == PLANT_BOMB || GetTask() == RESCUE_HOSTAGES || IsSniping() )
		return true;
	return false;
}

void CCSBot::BotDeathThink( void )
{
}

CBasePlayer *CCSBot::FindNearbyPlayer( void )
{
	CBaseEntity *pEntity = NULL;
	Vector vecSrc = pev->origin;
	float flRadius = 800.0f;

	while ( (pEntity = UTIL_FindEntityInSphere( pEntity, vecSrc, flRadius )) != NULL )
	{
		if ( pEntity->IsPlayer() && !(pEntity->pev->flags & FL_FAKECLIENT) )
			return static_cast<CBasePlayer *>( pEntity );
	}
	return NULL;
}

void CCSBot::SetEnemy( CBasePlayer *enemy )
{
	if ( (CBaseEntity *)m_enemy != enemy )
	{
		m_enemy = enemy;
		m_currentEnemyAcquireTimestamp = gpGlobals->time;
	}
}

bool CCSBot::StayOnNavMesh( void )
{
	CNavArea *goalArea;

	// Only search for a nearby area when both cached areas are missing.
	if ( HLSDK_UNLIKELY( !m_currentArea && !m_lastKnownArea ) )
	{
		goalArea = TheNavAreaGrid.GetNearestNavArea( &pev->origin );
		PrintIfWatched( "Started off the nav mesh - moving to closest nav area...\n" );
	}
	else if ( !m_currentArea && m_lastKnownArea )
	{
		goalArea = m_lastKnownArea;
		PrintIfWatched( "Getting out of NULL area...\n" );
	}
	else
	{
		return true;
	}

	if ( goalArea )
	{
		Vector pos;
		goalArea->GetClosestPointOnArea( &pev->origin, &pos );

		Vector to = pos - pev->origin;
		to.NormalizeInPlace();

		const float stepInDist = 5.0f;
		pos = pos + stepInDist * to;
		MoveTowardsPosition( &pos );
	}

	if ( m_isStuck )
		Wiggle();

	return false;
}

void CCSBot::Panic( CBasePlayer *enemy )
{
	if ( IsSurprised() )
		return;

	Vector2D dir( BotCOS( pev->v_angle.y ), BotSIN( pev->v_angle.y ) );
	Vector2D perp( -dir.y, dir.x );

	Vector spot;
	if ( GetProfile()->GetSkill() < 0.5f )
	{
		const float offset = 200.0f;
		float side = 2.0f * RANDOM_FLOAT( -offset, offset );

		spot.x = pev->origin.x - offset * dir.x + side * perp.x;
		spot.y = pev->origin.y - offset * dir.y + side * perp.y;
		spot.z = pev->origin.z + RANDOM_FLOAT( -50.0f, 50.0f );
	}
	else
	{
		Vector2D toEnemy = enemy->pev->origin.Make2D() - pev->origin.Make2D();
		toEnemy.NormalizeInPlace();

		float along = DotProduct( dir, toEnemy );
		float c45 = 0.7071f;
		float size = 100.0f;
		float shift = RANDOM_FLOAT( -75.0f, 75.0f );

		if ( along > c45 )
		{
			spot.x = pev->origin.x + size * dir.x + shift * perp.x;
			spot.y = pev->origin.y + size * dir.y + shift * perp.y;
		}
		else if ( along < -c45 )
		{
			spot.x = pev->origin.x - size * dir.x + shift * perp.x;
			spot.y = pev->origin.y - size * dir.y + shift * perp.y;
		}
		else
		{
			float side = DotProduct( perp, toEnemy );
			if ( side > 0 )
			{
				spot.x = pev->origin.x + size * perp.x + shift * dir.x;
				spot.y = pev->origin.y + size * perp.y + shift * dir.y;
			}
			else
			{
				spot.x = pev->origin.x - size * perp.x + shift * dir.x;
				spot.y = pev->origin.y - size * perp.y + shift * dir.y;
			}
		}

		spot.z = pev->origin.z + RANDOM_FLOAT( -50.0f, 50.0f );
	}

	m_surpriseDelay = RANDOM_FLOAT( 0.1f, 0.2f );
	m_surpriseTimestamp = gpGlobals->time;

	SetLookAt( "Panic", &spot, PRIORITY_HIGH );
	PrintIfWatched( "Aaaah!\n" );
}

bool CCSBot::IsDoingScenario( void ) const
{
	return !(cv_bot_defer_to_human.value > 0.0f) || UTIL_HumansOnTeam( m_iTeam, true ) == 0;
}

bool CCSBot::NoticeLooseBomb( void ) const
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->GetScenario() != CCSBotManager::SCENARIO_DEFUSE_BOMB )
		return false;

	CBaseEntity *bomb = ctrl->GetLooseBomb();
	return bomb != NULL;
}

bool CCSBot::CanSeeLooseBomb( void ) const
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->GetScenario() != CCSBotManager::SCENARIO_DEFUSE_BOMB )
		return false;

	CBaseEntity *bomb = ctrl->GetLooseBomb();
	return bomb && IsVisible( &bomb->pev->origin, true );
}

bool CCSBot::CanSeePlantedBomb( void ) const
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->GetScenario() != CCSBotManager::SCENARIO_DEFUSE_BOMB )
		return false;

	if ( !GetGameState()->IsBombPlanted() )
		return false;

	const Vector *bombPos = GetGameState()->GetBombPosition();
	if ( bombPos && IsVisible( bombPos, true ) )
		return true;
	return false;
}

CBasePlayer *CCSBot::GetAttacker( void ) const
{
	if ( m_attacker && m_attacker->IsAlive() )
		return m_attacker;
	return NULL;
}

void CCSBot::GetOffLadder( void )
{
	if ( m_pathLadder )
	{
		Jump( true );
		DestroyPath();
	}
}

float CCSBot::GetHidingSpotCheckTimestamp( HidingSpot *spot ) const
{
	for ( int i = 0; i < m_checkedHidingSpotCount; ++i )
	{
		if ( m_checkedHidingSpot[i].spot->GetID() == spot->GetID() )
			return m_checkedHidingSpot[i].timestamp;
	}
	return -999999.9f;
}

void CCSBot::SetHidingSpotCheckTimestamp( HidingSpot *spot )
{
	int leastRecent = 0;
	float leastRecentTime = gpGlobals->time + 1.0f;

	for ( int i = 0; i < m_checkedHidingSpotCount; ++i )
	{
		if ( m_checkedHidingSpot[i].spot->GetID() == spot->GetID() )
		{
			m_checkedHidingSpot[i].timestamp = gpGlobals->time;
			return;
		}

		if ( m_checkedHidingSpot[i].timestamp < leastRecentTime )
		{
			leastRecent = i;
			leastRecentTime = m_checkedHidingSpot[i].timestamp;
		}
	}

	if ( m_checkedHidingSpotCount < 64 )
	{
		m_checkedHidingSpot[m_checkedHidingSpotCount].spot = spot;
		m_checkedHidingSpot[m_checkedHidingSpotCount].timestamp = gpGlobals->time;
		++m_checkedHidingSpotCount;
	}
	else
	{
		m_checkedHidingSpot[leastRecent].spot = spot;
		m_checkedHidingSpot[leastRecent].timestamp = gpGlobals->time;
	}
}

void CCSBot::UpdateHostageEscortCount( void )
{
	const float updateInterval = 1.0f;
	if ( !m_hostageEscortCount || gpGlobals->time - m_hostageEscortCountTimestamp < updateInterval )
		return;

	m_hostageEscortCountTimestamp = gpGlobals->time;
	m_hostageEscortCount = 0;

	CHostage *hostage;
	for ( hostage = (CHostage *)UTIL_FindEntityByClassname( NULL, "hostage_entity" ); hostage && !FNullEnt( hostage->edict() );
		hostage = (CHostage *)UTIL_FindEntityByClassname( hostage, "hostage_entity" ) )
	{
		if ( hostage->IsValid() && hostage->IsFollowing( this ) )
			++m_hostageEscortCount;
	}
}

bool CCSBot::IsOutnumbered( void ) const
{
	return GetNearbyFriendCount() < GetNearbyEnemyCount() - 1;
}

int CCSBot::OutnumberedCount( void ) const
{
	if ( IsOutnumbered() )
		return GetNearbyEnemyCount() - 1 - GetNearbyFriendCount();
	return 0;
}

CBasePlayer *CCSBot::GetImportantEnemy( bool checkVisibility ) const
{
	CCSBotManager *ctrl = TheCSBots();
	CBasePlayer *nearEnemy = NULL;
	float nearDist = 1e9f;

	for ( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBaseEntity *entity = UTIL_PlayerByIndex( i );
		if ( !entity )
			continue;
		if ( FNullEnt( entity->pev ) )
			continue;
		if ( !STRING( entity->pev->netname )[0] )
			continue;
		if ( !entity->IsPlayer() )
			continue;
		if ( !entity->IsAlive() )
			continue;

		CBasePlayer *player = static_cast<CBasePlayer *>( entity );
		if ( player->m_iTeam == m_iTeam )
			continue;
		if ( !ctrl->IsImportantPlayer( player ) )
			continue;

		Vector d = pev->origin - player->pev->origin;
		float distSq = d.LengthSquared();
		if ( distSq < nearDist )
		{
			if ( checkVisibility && !IsVisible( player, true ) )
				continue;
			nearDist = distSq;
			nearEnemy = player;
		}
	}
	return nearEnemy;
}

void CCSBot::SetDisposition( DispositionType disposition )
{
	m_disposition = disposition;
	if ( disposition != IGNORE_ENEMIES )
		m_ignoreEnemiesTimer.Invalidate();
}

CCSBot::DispositionType CCSBot::GetDisposition( void ) const
{
	if ( !m_ignoreEnemiesTimer.IsElapsed() )
		return IGNORE_ENEMIES;
	return m_disposition;
}

void CCSBot::IgnoreEnemies( float duration )
{
	m_ignoreEnemiesTimer.Start( duration );
}

void CCSBot::IncreaseMorale( void )
{
	if ( m_morale < EXCELLENT )
		m_morale = (MoraleType)(m_morale + 1);
}

void CCSBot::DecreaseMorale( void )
{
	if ( m_morale > TERRIBLE )
		m_morale = (MoraleType)(m_morale - 1);
}

bool CCSBot::IsRogue( void ) const
{
	CCSBotManager *ctrl = TheCSBots();
	if ( !ctrl->AllowRogues() )
		return false;

	if ( m_rogueTimer.IsElapsed() )
	{
		m_rogueTimer.Start( RANDOM_FLOAT( 10.0f, 30.0f ) );
		const float rogueChance = (1.0f - GetProfile()->GetTeamwork()) * 100.0f;
		m_isRogue = RANDOM_FLOAT( 0, 100 ) < rogueChance;
	}
	return m_isRogue;
}

bool CCSBot::IsHurrying( void ) const
{
	if ( !m_hurryTimer.IsElapsed() )
		return true;

	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->GetScenario() == CCSBotManager::SCENARIO_DEFUSE_BOMB && ctrl->IsBombPlanted() )
		return true;
	else if ( ctrl->GetScenario() == CCSBotManager::SCENARIO_RESCUE_HOSTAGES &&
			  m_iTeam == TERRORIST && GetGameState()->AreAllHostagesBeingRescued() )
		return true;
	return false;
}

bool CCSBot::IsSafe( void ) const
{
	CCSBotManager *ctrl = TheCSBots();
	return ctrl->GetElapsedRoundTime() < m_safeTime;
}

bool CCSBot::IsWellPastSafe( void ) const
{
	CCSBotManager *ctrl = TheCSBots();
	return ctrl->GetElapsedRoundTime() > 1.25f * m_safeTime;
}

bool CCSBot::IsEndOfSafeTime( void ) const
{
	return m_wasSafe && !IsSafe();
}

float CCSBot::GetSafeTimeRemaining( void ) const
{
	CCSBotManager *ctrl = TheCSBots();
	return m_safeTime - ctrl->GetElapsedRoundTime();
}

void CCSBot::AdjustSafeTime( void )
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->GetElapsedRoundTime() < m_safeTime )
		m_safeTime = ctrl->GetElapsedRoundTime() - 2.0f;
}

bool CCSBot::HasNotSeenEnemyForLongTime( void ) const
{
	const float longTime = 30.0f;
	return GetTimeSinceLastSawEnemy() > longTime;
}

bool CCSBot::GuardRandomZone( float range )
{
	CCSBotManager *ctrl = TheCSBots();
	const CCSBotManager::Zone *zone = ctrl->GetRandomZone();
	if ( zone )
	{
		CNavArea *rescueArea = ctrl->GetRandomAreaInZone( zone );
		if ( rescueArea )
		{
			Hide( rescueArea, -1.0f, range );
			return true;
		}
	}
	return false;
}

class CollectRetreatSpotsFunctor
{
public:
	CCSBot *m_me;
	float m_range;
	enum { MAX_SPOTS = 256 };
	const Vector *m_spot[MAX_SPOTS];
	int m_count;

	CollectRetreatSpotsFunctor( CCSBot *me, float range )
	{
		m_me = me;
		m_count = 0;
		m_range = range;
	}

	bool operator()( CNavArea *area )
	{
		const HidingSpotList *list = area->GetHidingSpotList();

		for ( HidingSpotList::const_iterator iter = list->begin(); iter != list->end() && m_count < MAX_SPOTS; ++iter )
		{
			const HidingSpot *spot = *iter;

			if ( m_range > 0.0f )
				if ( (*spot->GetPosition() - m_me->pev->origin).IsLengthGreaterThan( m_range ) )
					continue;
			if ( IsSpotOccupied( m_me, spot->GetPosition() ) )
				continue;
			if ( UTIL_IsVisibleToTeam( *spot->GetPosition() + Vector( 0, 0, HalfHumanHeight ),
				m_me->m_iTeam == TERRORIST ? CT : TERRORIST ) )
				continue;

			CBasePlayer *owner = UTIL_GetClosestPlayer( spot->GetPosition() );
			if ( owner && owner->m_iTeam != m_me->m_iTeam )
				continue;

			m_spot[m_count++] = spot->GetPosition();
		}

		if ( m_count == MAX_SPOTS )
			return false;
		return true;
	}
};

const Vector *FindNearbyRetreatSpot( CCSBot *me, float maxRange )
{
	CNavArea *area = me->GetLastKnownArea();
	if ( !area )
		return NULL;

	CollectRetreatSpotsFunctor collector( me, maxRange );
	SearchSurroundingAreas( area, &me->pev->origin, collector, maxRange );

	if ( collector.m_count == 0 )
		return NULL;

	int which = RANDOM_LONG( 0, collector.m_count - 1 );
	return collector.m_spot[which];
}

class FarthestHostage
{
public:
	const CCSBot *m_me;
	float m_farRange;

	FarthestHostage( const CCSBot *me )
	{
		m_me = me;
		m_farRange = -1.0f;
	}

	bool operator()( CHostage *hostage )
	{
		if ( hostage->IsFollowing( m_me ) )
		{
			float range = (hostage->Center() - m_me->pev->origin).Length();
			if ( range > m_farRange )
				m_farRange = range;
		}
		return true;
	}
};

float CCSBot::GetRangeToFarthestEscortedHostage( void ) const
{
	FarthestHostage away( this );
	g_pHostages->ForEachHostage( away );
	return away.m_farRange;
}
