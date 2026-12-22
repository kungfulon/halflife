#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"

void CCSBot::SetState( BotState *state )
{
	PrintIfWatched( "SetState: %s -> %s\n", m_state ? m_state->GetName() : "NULL", state->GetName() );

	if ( IsAttacking() )
		StopAttacking();

	if ( m_state )
		m_state->OnExit( this );

	state->OnEnter( this );
	m_state = state;
	m_stateTimestamp = gpGlobals->time;
}

void CCSBot::Idle( void )
{
	SetTask( SEEK_AND_DESTROY );
	SetState( &m_idleState );
}

void CCSBot::EscapeFromBomb( void )
{
	SetTask( ESCAPE_FROM_BOMB );
	SetState( &m_escapeFromBombState );
}

void CCSBot::Follow( CBasePlayer *player )
{
	if ( !player )
		return;

	if ( !IsFollowing() || player != GetFollowLeader() )
		m_followTimestamp = gpGlobals->time;

	m_isFollowing = true;
	m_leader = player;

	SetTask( FOLLOW );
	m_followState.SetLeader( player );
	SetState( &m_followState );
}

void CCSBot::ContinueFollowing( void )
{
	SetTask( FOLLOW );

	CBasePlayer *leader = GetFollowLeader();
	m_followState.SetLeader( leader );
	SetState( &m_followState );
}

void CCSBot::StopFollowing( void )
{
	m_isFollowing = false;
	m_leader = NULL;

	m_allowAutoFollowTime = gpGlobals->time + 10.0f;
}

void CCSBot::RescueHostages( void )
{
	SetTask( RESCUE_HOSTAGES );
}

void CCSBot::UseEntity( CBaseEntity *entity )
{
	m_useEntityState.SetEntity( entity );
	SetState( &m_useEntityState );
}

void CCSBot::Hide( CNavArea *searchFromArea, float duration, float hideRange, bool holdPosition )
{
	DestroyPath();

	CNavArea *source;
	Vector sourcePos;

	if ( searchFromArea )
	{
		source = searchFromArea;
		sourcePos = *searchFromArea->GetCenter();
	}
	else
	{
		source = GetLastKnownArea();
		sourcePos = pev->origin;
	}

	if ( !source )
	{
		PrintIfWatched( "Hide from area is NULL.\n" );
		Idle();
		return;
	}

	m_hideState.SetSearchArea( source );
	m_hideState.SetSearchRange( hideRange );
	m_hideState.SetDuration( duration );
	m_hideState.SetHoldPosition( holdPosition );

	const Vector *pos = FindNearbyHidingSpot( this, &sourcePos, source, hideRange, IsSniper() );
	if ( !pos )
	{
		PrintIfWatched( "No available hiding spots.\n" );
		pos = &pev->origin;
	}

	m_hideState.SetHidingSpot( pos );

	if ( !ComputePath( TheNavAreaGrid.GetNavArea( pos ), pos, FASTEST_ROUTE ) )
	{
		PrintIfWatched( "Can't pathfind to hiding spot\n" );
		Idle();
		return;
	}

	SetState( &m_hideState );
}

void CCSBot::Hide( const Vector *hidingSpot, float duration, bool holdPosition )
{
	CNavArea *hideArea = TheNavAreaGrid.GetNearestNavArea( hidingSpot );
	if ( !hideArea )
	{
		PrintIfWatched( "Hiding spot off nav mesh\n" );
		Idle();
		return;
	}

	DestroyPath();

	m_hideState.SetSearchArea( hideArea );
	m_hideState.SetSearchRange( 750.0f );
	m_hideState.SetDuration( duration );
	m_hideState.SetHoldPosition( holdPosition );
	m_hideState.SetHidingSpot( hidingSpot );

	if ( !ComputePath( hideArea, hidingSpot, FASTEST_ROUTE ) )
	{
		PrintIfWatched( "Can't pathfind to hiding spot\n" );
		Idle();
		return;
	}

	SetState( &m_hideState );
}

bool CCSBot::TryToHide( CNavArea *searchFromArea, float duration, float hideRange, bool holdPosition, bool useNearest )
{
	CNavArea *source;
	Vector sourcePos;

	if ( searchFromArea )
	{
		source = searchFromArea;
		sourcePos = *searchFromArea->GetCenter();
	}
	else
	{
		source = GetLastKnownArea();
		sourcePos = pev->origin;
	}

	if ( !source )
	{
		PrintIfWatched( "Hide from area is NULL.\n" );
		return false;
	}

	m_hideState.SetSearchArea( source );
	m_hideState.SetSearchRange( hideRange );
	m_hideState.SetDuration( duration );
	m_hideState.SetHoldPosition( holdPosition );

	const Vector *pos = FindNearbyHidingSpot( this, &sourcePos, source, hideRange, IsSniper(), useNearest );
	if ( !pos )
	{
		PrintIfWatched( "No available hiding spots.\n" );
		return false;
	}

	m_hideState.SetHidingSpot( pos );

	if ( !ComputePath( TheNavAreaGrid.GetNavArea( pos ), pos, FASTEST_ROUTE ) )
	{
		PrintIfWatched( "Can't pathfind to hiding spot\n" );
		return false;
	}

	SetState( &m_hideState );
	return true;
}

bool CCSBot::TryToRetreat( void )
{
	const Vector *spot = FindNearbyRetreatSpot( this, 1000.0f );
	if ( !spot )
		return false;

	IgnoreEnemies( 10.0f );

	float holdTime = RANDOM_FLOAT( 3.0f, 15.0f );
	StandUp();
	Run();
	Hide( spot, holdTime );

	PrintIfWatched( "Retreating to a safe spot!\n" );
	return true;
}

void CCSBot::Hunt( void )
{
	SetState( &m_huntState );
}

void CCSBot::Attack( CBasePlayer *victim )
{
	if ( !victim || cv_bot_zombie.value > 0 )
		return;

	if ( IsActiveWeaponReloading() )
		return;

	SetEnemy( victim );

	if ( IsAttacking() )
		return;

	if ( IsAtHidingSpot() )
		m_attackState.SetCrouchAndHold( RANDOM_FLOAT( 0, 100 ) < 60.0f );
	else
		m_attackState.SetCrouchAndHold( false );

	PrintIfWatched( "ATTACK BEGIN (reaction time = %g (+ update time), surprise time = %g, attack delay = %g)\n",
		GetProfile()->GetReactionTime(), m_surpriseDelay, GetProfile()->GetAttackDelay() );

	m_isAttacking = true;
	m_attackState.OnEnter( this );

	m_lastEnemyPosition = victim->pev->origin;
	m_lastSawEnemyTimestamp = gpGlobals->time;
	m_aimSpreadTimestamp = gpGlobals->time;

	Vector toEnemy = victim->pev->origin - pev->origin;
	Vector idealAngle = UTIL_VecToAngles( toEnemy );
	float deltaYaw = abs( (int)(m_lookYaw - idealAngle.y) );
	while ( deltaYaw > 180.0f )
		deltaYaw -= 360.0f;
	if ( deltaYaw < 0.0f )
		deltaYaw = -deltaYaw;

	float turn = deltaYaw / 180.0f;
	float accuracy = GetProfile()->GetSkill() / (turn + 1.0f);
	SetAimOffset( accuracy );
	m_aimOffsetTimestamp = gpGlobals->time + RANDOM_FLOAT( turn + 0.25f, 1.5f );
}

void CCSBot::StopAttacking( void )
{
	PrintIfWatched( "ATTACK END\n" );
	m_attackState.OnExit( this );
	m_isAttacking = false;

	if ( IsFollowing() )
		Idle();
}

bool CCSBot::IsAttacking( void ) const
{
	return m_isAttacking;
}

bool CCSBot::IsEscapingFromBomb( void ) const
{
	return m_state == &m_escapeFromBombState;
}

bool CCSBot::IsDefusingBomb( void ) const
{
	return m_state == &m_defuseBombState;
}

bool CCSBot::IsHiding( void ) const
{
	if ( m_state == &m_hideState )
		return true;
	return false;
}

bool CCSBot::IsAtHidingSpot( void ) const
{
	if ( !IsHiding() )
		return false;
	return m_hideState.IsAtSpot();
}

bool CCSBot::IsHunting( void ) const
{
	return m_state == &m_huntState;
}

bool CCSBot::IsMovingTo( void ) const
{
	return m_state == &m_moveToState;
}

bool CCSBot::IsBuying( void ) const
{
	return m_state == &m_buyState;
}

void CCSBot::MoveTo( const Vector *pos, RouteType route )
{
	m_moveToState.SetGoalPosition( pos );
	m_moveToState.SetRouteType( route );
	SetState( &m_moveToState );
}

void CCSBot::PlantBomb( void )
{
	SetState( &m_plantBombState );
}

void CCSBot::FetchBomb( void )
{
	SetState( &m_fetchBombState );
}

void CCSBot::DefuseBomb( void )
{
	SetState( &m_defuseBombState );
}

void CCSBot::InvestigateNoise( void )
{
	SetState( &m_investigateNoiseState );
}
