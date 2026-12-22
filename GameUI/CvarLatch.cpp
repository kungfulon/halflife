#include "CvarLatch.h"
#include "EngineInterface.h"
#include <wchar.h>
#include "shared_util.h"

CvarLatch::CvarLatch( const char *cvarName, const char *defaultValue )
{
	m_cvarName = CloneString( cvarName );
	if ( engine->pfnGetCvarPointer( m_cvarName ) )
	{
		m_oldValue = CloneString( engine->pfnGetCvarString( m_cvarName ) );
	}
	else if ( defaultValue )
	{
		m_oldValue = CloneString( defaultValue );
	}
	else
	{
		m_oldValue = NULL;
	}
}

CvarLatch::~CvarLatch()
{
	if ( m_oldValue )
	{
		engine->Cvar_Set( m_cvarName, m_oldValue );
		delete[] m_oldValue;
		m_oldValue = NULL;
	}
	delete[] m_cvarName;
}
