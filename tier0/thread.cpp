#include <tier0/platform.h>
#include <pthread.h>

unsigned long Plat_CurrentThreadID;
unsigned long Plat_PrimaryThreadID;
void Plat_SetThreadName( unsigned long dwThreadID, const char8 *pName ) {}

unsigned long Plat_RegisterThread( const tchar *pName )
{
	return pthread_self();
}

unsigned long Plat_RegisterPrimaryThread()
{
	return Plat_PrimaryThreadID = Plat_RegisterThread( "Main Thread" );
}

unsigned long Plat_GetCurrentThreadID()
{
	return Plat_CurrentThreadID;
}
