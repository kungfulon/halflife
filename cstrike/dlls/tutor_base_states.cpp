#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "tutor_base_states.h"

CBaseTutorStateSystem::CBaseTutorStateSystem( void )
{
}

CBaseTutorStateSystem::~CBaseTutorStateSystem( void )
{
}

int CBaseTutorStateSystem::GetCurrentStateType( void )
{
	if ( m_currentState )
		return m_currentState->GetType();

	return 0;
}

CBaseTutorState::CBaseTutorState( void )
{
}

CBaseTutorState::~CBaseTutorState( void )
{
}

int CBaseTutorState::GetType( void )
{
	return m_type;
}
