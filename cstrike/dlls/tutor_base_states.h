#ifndef TUTOR_BASE_STATES_H
#define TUTOR_BASE_STATES_H

#include "GameEvent.h"

class CBaseTutorState
{
protected:
	int m_type;

public:
	CBaseTutorState( void );
	virtual ~CBaseTutorState( void );
	virtual int CheckForStateTransition(GameEventType, CBaseEntity *, CBaseEntity *) = 0;
	virtual char *GetStateString( void ) = 0;
	int GetType( void );
};

class CBaseTutorStateSystem
{
protected:
	CBaseTutorState *m_currentState;

public:
	CBaseTutorStateSystem( void );
	virtual ~CBaseTutorStateSystem( void );
	virtual bool UpdateState(GameEventType, CBaseEntity *, CBaseEntity *) = 0;
	virtual char *GetCurrentStateString( void ) = 0;
	int GetCurrentStateType( void );

protected:
	virtual CBaseTutorState *ConstructNewState(int) = 0;
};

#endif // TUTOR_BASE_STATES_H
