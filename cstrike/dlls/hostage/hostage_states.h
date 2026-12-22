#ifndef HOSTAGE_STATES_H
#define HOSTAGE_STATES_H

#include "simple_state_machine.h"
#include "improv.h"

class CHostageImprov;

class HostageState : public SimpleState<CHostageImprov*>, public IImprovEvent
{
public:
	virtual void UpdateStationaryAnimation( CHostageImprov *improv ) { }
};

class HostageStateMachine : public SimpleStateMachine<CHostageImprov*, HostageState>, public IImprovEvent
{
public:
	virtual void OnMoveToSuccess( const Vector &goal )
	{
		if ( m_state )
			m_state->OnMoveToSuccess( goal );
	}
	virtual void OnMoveToFailure( const Vector &goal, MoveToFailureType reason )
	{
		if ( m_state )
			m_state->OnMoveToFailure( goal, reason );
	}
	virtual void OnInjury( float amount )
	{
		if ( m_state )
			m_state->OnInjury( amount );
	}
	void UpdateStationaryAnimation( CHostageImprov *improv )
	{
		if ( m_state )
			m_state->UpdateStationaryAnimation( improv );
	}
};

class HostageIdleState : public HostageState
{
	CountdownTimer m_waveTimer;
	CountdownTimer m_fleeTimer;
	CountdownTimer m_disagreeTimer;
	CountdownTimer m_escapeTimer;
	CountdownTimer m_askTimer;
	IntervalTimer m_intimidatedTimer;
	CountdownTimer m_pleadTimer;
	enum { NotMoving, Moving, MoveDone, MoveFailed } m_moveState;
	bool m_mustFlee;

public:
	virtual void OnEnter(CHostageImprov *);
	virtual void OnUpdate(CHostageImprov *);
	virtual void OnExit(CHostageImprov *);
	virtual const char *GetName( void ) const { return "Idle"; }
	virtual void OnMoveToSuccess( const Vector &goal ) { m_moveState = MoveDone; }
	virtual void OnMoveToFailure( const Vector &goal, MoveToFailureType reason ) { m_moveState = MoveFailed; }
	virtual void OnInjury( float amount ) { m_fleeTimer.Invalidate(); m_mustFlee = true; }
	virtual void UpdateStationaryAnimation(CHostageImprov *);
};

class HostageEscapeToCoverState : public HostageState
{
	Vector m_rescueGoal;
	Vector m_spot;
	bool m_canEscape;

public:
	virtual void OnEnter(CHostageImprov *);
	virtual void OnUpdate(CHostageImprov *);
	virtual void OnExit(CHostageImprov *);
	virtual void OnMoveToFailure(const Vector &, IImprovEvent::MoveToFailureType);
	virtual const char *GetName( void ) const { return "Escape:ToCover"; }
	void SetRescueGoal( const Vector &goal ) { m_rescueGoal = goal; }
};

class HostageEscapeLookAroundState : public HostageState
{
	CountdownTimer m_timer;

public:
	virtual void OnEnter(CHostageImprov *);
	virtual void OnUpdate(CHostageImprov *);
	virtual void OnExit(CHostageImprov *);
	virtual const char *GetName( void ) const { return "Escape:LookAround"; }
};

class HostageEscapeState : public HostageState
{
	HostageEscapeToCoverState m_toCoverState;
	HostageEscapeLookAroundState m_lookAroundState;
	HostageStateMachine m_behavior;
	bool m_canEscape;
	CountdownTimer m_runTimer;

public:
	HostageEscapeState( void )
	{
		m_toCoverState.SetParent( this );
		m_lookAroundState.SetParent( this );
	}
	virtual void OnEnter(CHostageImprov *);
	virtual void OnUpdate(CHostageImprov *);
	virtual void OnExit(CHostageImprov *);
	virtual void OnMoveToFailure( const Vector &goal, MoveToFailureType reason )
	{
		m_behavior.OnMoveToFailure( goal, reason );
	}
	virtual const char *GetName( void ) const { return "Escape"; }
	void ToCover( void ) { m_behavior.SetState( &m_toCoverState ); }
	void LookAround( void ) { m_behavior.SetState( &m_lookAroundState ); }
};

class HostageRetreatState : public HostageState
{
public:
	virtual void OnEnter(CHostageImprov *);
	virtual void OnUpdate(CHostageImprov *);
	virtual void OnExit(CHostageImprov *);
	virtual const char *GetName( void ) const { return "Retreat"; }
};

class HostageFollowState : public HostageState
{
	mutable EHANDLE m_leader;
	Vector m_lastLeaderPos;
	bool m_isWaiting;
	float m_stopRange;
	CountdownTimer m_makeWayTimer;
	CountdownTimer m_impatientTimer;
	CountdownTimer m_repathTimer;
	bool m_isWaitingForFriend;
	CountdownTimer m_waitForFriendTimer;

public:
	virtual void OnEnter(CHostageImprov *);
	virtual void OnUpdate(CHostageImprov *);
	virtual void OnExit(CHostageImprov *);
	virtual void UpdateStationaryAnimation(CHostageImprov *);
	virtual const char *GetName( void ) const { return "Follow"; }
	void SetLeader( CBaseEntity *leader ) { m_leader = leader; }
	CBaseEntity *GetLeader( void ) const { return m_leader; }
};

class HostageAnimateState : public HostageState
{
public:
	enum { MAX_SEQUENCES = 8 };

	enum PerformanceType
	{
		None = 0,
		Walk = 1,
		Run = 2,
		Jump = 3,
		Fall = 4,
		Crouch = 5,
		CrouchWalk = 6,
		Calm = 7,
		Anxious = 8,
		Afraid = 9,
		Sitting = 10,
		GettingUp = 11,
		Waving = 12,
		LookingAround = 13,
		Disagreeing = 14,
		Flinching = 15,
	};

	struct SeqInfo
	{
		int seqID;
		float holdTime;
		float rate;
	};

private:
	HostageAnimateState::SeqInfo m_sequence[8];
	int m_sequenceCount;
	int m_currentSequence;
	HostageAnimateState::PerformanceType m_performance;
	bool m_isHolding;
	CountdownTimer m_holdTimer;

public:
	HostageAnimateState( void ) { Reset(); }
	virtual void OnEnter(CHostageImprov *);
	virtual void OnUpdate(CHostageImprov *);
	virtual void OnExit(CHostageImprov *);
	virtual const char *GetName( void ) const { return "Animate"; }
	void Reset( void );
	void AddSequence(CHostageImprov *, const char *, float = -1, float = 1 );
	void AddSequence(CHostageImprov *, int, float = -1, float = 1 );
	bool IsBusy( void ) const { return m_sequenceCount > 0; }
	bool IsPlaying(CHostageImprov *, const char *) const;
	int GetCurrentSequenceID( void ) { return m_sequence[m_currentSequence].seqID; }
	HostageAnimateState::PerformanceType GetPerformance( void ) const { return m_performance; }
	void SetPerformance( PerformanceType performance ) { m_performance = performance; }

private:
	void StartSequence(CHostageImprov *, const HostageAnimateState::SeqInfo *);
	bool IsDoneHolding( void );
};

#endif // HOSTAGE_STATES_H
