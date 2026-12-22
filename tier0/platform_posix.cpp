#include <tier0/platform.h>
#include <tier0/vcrmode.h>
#include <sys/time.h>
#include <stdlib.h>
#include <string.h>

extern VCRMode g_VCRMode;
Plat_AllocErrorFn g_AllocError = Plat_DefaultAllocErrorFn;
static char g_CmdLine[2048];
double Plat_FloatTime()
{
	timeval tp;
	static int secbase;
	gettimeofday( &tp, NULL );
	if ( !secbase )
	{
		secbase = tp.tv_sec;
		return tp.tv_usec / 1000000.0;
	}
	if ( g_VCRMode == VCR_Disabled )
		return ( tp.tv_sec - secbase ) + tp.tv_usec / 1000000.0;
	return g_pVCR->Hook_Sys_FloatTime( ( tp.tv_sec - secbase ) + tp.tv_usec / 1000000.0 );
}

unsigned long Plat_MSTime()
{
	timeval tp;
	static int secbase;
	gettimeofday( &tp, NULL );
	if ( !secbase )
	{
		secbase = tp.tv_sec;
		return tp.tv_usec / 1000000.0;
	}
	return ( tp.tv_sec - secbase ) * 1000 + tp.tv_usec / 1000.0;
}

bool vtune( bool resume )
{
	return false;
}

void Plat_DefaultAllocErrorFn( unsigned long size ) {}

void *Plat_Alloc( unsigned long size )
{
	void *pRet = malloc( size );
	if ( pRet )
		return pRet;
	g_AllocError( size );
	return NULL;
}

void *Plat_Realloc( void *ptr, unsigned long size )
{
	void *pRet = realloc( ptr, size );
	if ( pRet )
		return pRet;
	g_AllocError( size );
	return NULL;
}

void Plat_Free( void *ptr )
{
	free( ptr );
}

void Plat_SetAllocErrorFn( Plat_AllocErrorFn fn )
{
	g_AllocError = fn;
}

void Plat_SetCommandLine( const char *cmdLine )
{
	strncpy( g_CmdLine, cmdLine, sizeof( g_CmdLine ) );
	g_CmdLine[sizeof( g_CmdLine ) - 1] = 0;
}

void Plat_SetCommandLineArgs( char **argv, int argc )
{
	g_CmdLine[0] = 0;
	for ( int i = 0; i < argc; i++ )
	{
		strncat( g_CmdLine, argv[i], sizeof( g_CmdLine ) - strlen( g_CmdLine ) );
		strncat( g_CmdLine, " ", sizeof( g_CmdLine ) - strlen( g_CmdLine ) );
	}
	g_CmdLine[sizeof( g_CmdLine ) - 1] = 0;
}

const tchar *Plat_GetCommandLine()
{
	return g_CmdLine;
}

bool Is64BitOS()
{
	return false;
}

unsigned long GetInstalledRAM()
{
	return 0;
}
unsigned long GetAvailableRAM()
{
	unsigned long ulAvailableRamMB = 0;
	return ulAvailableRamMB;
}

const char *GetCRunTimeVersion()
{
	return "unknown";
}
