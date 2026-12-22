#ifndef TUTOR_CS_STATES_H
#define TUTOR_CS_STATES_H

#include "tutor_base_states.h"

enum TutorStateType
{
	TUTORSTATE_UNDEFINED = 0,
	TUTORSTATE_LOOKING_FOR_HOSTAGE = 1,
	TUTORSTATE_ESCORTING_HOSTAGE = 2,
	TUTORSTATE_LOOKING_FOR_LOST_HOSTAGE = 3,
	TUTORSTATE_FOLLOWING_HOSTAGE_ESCORT = 4,
	TUTORSTATE_MOVING_TO_BOMBSITE = 5,
	TUTORSTATE_LOOKING_FOR_BOMB_CARRIER = 6,
	TUTORSTATE_GUARDING_LOOSE_BOMB = 7,
	TUTORSTATE_DEFUSING_BOMB = 8,
	TUTORSTATE_GUARDING_HOSTAGE = 9,
	TUTORSTATE_MOVING_TO_INTERCEPT_ENEMY = 10,
	TUTORSTATE_LOOKING_FOR_HOSTAGE_ESCORT = 11,
	TUTORSTATE_ATTACKING_HOSTAGE_ESCORT = 12,
	TUTORSTATE_ESCORTING_BOMB_CARRIER = 13,
	TUTORSTATE_MOVING_TO_BOMB_SITE = 14,
	TUTORSTATE_PLANTING_BOMB = 15,
	TUTORSTATE_GUARDING_BOMB = 16,
	TUTORSTATE_LOOKING_FOR_LOOSE_BOMB = 17,
	TUTORSTATE_RUNNING_AWAY_FROM_TICKING_BOMB = 18,
	TUTORSTATE_BUYTIME = 19,
	TUTORSTATE_WAITING_FOR_START = 20,
};


class CCSTutorStateSystem : public CBaseTutorStateSystem
{
public:
	CCSTutorStateSystem( void );
	virtual ~CCSTutorStateSystem( void );
	virtual bool UpdateState(GameEventType, CBaseEntity *, CBaseEntity *);
	virtual char *GetCurrentStateString( void );

protected:
	virtual CBaseTutorState *ConstructNewState(int);
};


class CCSTutorUndefinedState : public CBaseTutorState
{
public:
	CCSTutorUndefinedState( void );
	virtual ~CCSTutorUndefinedState( void );
	virtual int CheckForStateTransition(GameEventType, CBaseEntity *, CBaseEntity *);
	virtual char *GetStateString( void );

protected:
	int HandlePlayerSpawned(CBaseEntity *, CBaseEntity *);
};


class CCSTutorWaitingForStartState : public CBaseTutorState
{
public:
	CCSTutorWaitingForStartState( void );
	virtual ~CCSTutorWaitingForStartState( void );
	virtual int CheckForStateTransition(GameEventType, CBaseEntity *, CBaseEntity *);
	virtual char *GetStateString( void );

protected:
	int HandlePlayerSpawned(CBaseEntity *, CBaseEntity *);
	int HandleBuyTimeStart(CBaseEntity *, CBaseEntity *);
};


class CCSTutorBuyMenuState : public CBaseTutorState
{
public:
	CCSTutorBuyMenuState( void );
	virtual ~CCSTutorBuyMenuState( void );
	virtual int CheckForStateTransition(GameEventType, CBaseEntity *, CBaseEntity *);
	virtual char *GetStateString( void );

protected:
	int HandleRoundStart(CBaseEntity *, CBaseEntity *);
};

#endif // TUTOR_CS_STATES_H
