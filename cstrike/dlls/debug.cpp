#include "extdll.h"
#include "util.h"
#include "debug.h"
#include "shared_util.h"
#include <stdarg.h>

struct DebugOutputLevel
{
	const char *name;
	DebugOutputType value;
};


const int NUM_LEVELS = 6;
static DebugOutputLevel outputLevel[NUM_LEVELS] =
{
	{ "bot", DEBUG_BOT },
	{ "career", DEBUG_CAREER },
	{ "tutor", DEBUG_TUTOR },
	{ "stats", DEBUG_STATS },
	{ "hostage", DEBUG_HOSTAGE },
	{ "all", DEBUG_ALL },
};

static unsigned int theDebugOutputTypes = DEBUG_NONE;
const int DebugBufferSize = 1024;
static char theDebugBuffer[DebugBufferSize];

static bool IsDeveloper( void )
{
	return CVAR_GET_FLOAT( "developer" ) > 0;
}

void UTIL_DPrintf( DebugOutputType outputType, char *pszMsg, ... )
{
	if ( !IsDeveloper() )
		return;
	if ( !(theDebugOutputTypes & outputType) )
		return;

	va_list argptr;
	va_start( argptr, pszMsg );
	vsprintf( theDebugBuffer, pszMsg, argptr );
	va_end( argptr );
	g_engfuncs.pfnServerPrint( theDebugBuffer );
}

void UTIL_DPrintf( char *pszMsg, ... )
{
	if ( !IsDeveloper() )
		return;

	va_list argptr;
	va_start( argptr, pszMsg );
	vsprintf( theDebugBuffer, pszMsg, argptr );
	va_end( argptr );
	g_engfuncs.pfnServerPrint( theDebugBuffer );
}

static void PrintDebugFlags( void )
{
	char *tmp = theDebugBuffer;
	int remainder = DebugBufferSize;
	*tmp = 0;

	tmp = BufPrintf( tmp, remainder, "mp_debug:\n" );
	for ( int i = 0; i < NUM_LEVELS - 1; ++i )
	{
		DebugOutputLevel level = outputLevel[i];
		tmp = BufPrintf( tmp, remainder, "  %s: %s\n", level.name, (theDebugOutputTypes & level.value) ? "on" : "off" );
	}
	g_engfuncs.pfnServerPrint( theDebugBuffer );
}

static void SetDebugFlag( const char *flagStr, bool state )
{
	DebugOutputType flag = DEBUG_NONE;
	for ( int i = 0; i < NUM_LEVELS; ++i )
	{
		DebugOutputLevel level = outputLevel[i];
		if ( flagStr && FStrEq( flagStr, level.name ) )
		{
			flag = level.value;
			break;
		}
	}

	if ( flag == DEBUG_NONE )
	{
		g_engfuncs.pfnServerPrint( SharedVarArgs( "mp_debug: unknown variable '%s'\n", flagStr ) );
		return;
	}

	if ( state )
		theDebugOutputTypes |= flag;
	else
		theDebugOutputTypes &= ~flag;

	g_engfuncs.pfnServerPrint( SharedVarArgs( "mp_debug: %s is now %s\n", flagStr, state ? "on" : "off" ) );
}

void PrintDebugFlag( const char *flagStr )
{
	DebugOutputType flag = DEBUG_NONE;
	for ( int i = 0; i < NUM_LEVELS; ++i )
	{
		DebugOutputLevel level = outputLevel[i];
		if ( flagStr && FStrEq( flagStr, level.name ) )
		{
			flag = level.value;
			break;
		}
	}

	if ( flag == DEBUG_NONE )
	{
		g_engfuncs.pfnServerPrint( SharedVarArgs( "mp_debug: unknown variable '%s'\n", flagStr ) );
		return;
	}

	g_engfuncs.pfnServerPrint( SharedVarArgs( "mp_debug: %s is %s\n", flagStr, (theDebugOutputTypes & flag) ? "on" : "off" ) );
}

void UTIL_SetDprintfFlags( const char *flagStr )
{
	if ( !IsDeveloper() )
		return;

	if ( !flagStr || !flagStr[0] )
		PrintDebugFlags();
	else if ( flagStr[0] == '+' )
		SetDebugFlag( flagStr + 1, true );
	else if ( flagStr[0] == '-' )
		SetDebugFlag( flagStr + 1, false );
	else
		PrintDebugFlag( flagStr );
}

void UTIL_BotDPrintf( char *pszMsg, ... )
{
	if ( !IsDeveloper() )
		return;
	if ( !(theDebugOutputTypes & DEBUG_BOT) )
		return;

	va_list argptr;
	va_start( argptr, pszMsg );
	vsprintf( theDebugBuffer, pszMsg, argptr );
	va_end( argptr );
	g_engfuncs.pfnServerPrint( theDebugBuffer );
}

void UTIL_CareerDPrintf( char *pszMsg, ... )
{
	if ( !IsDeveloper() )
		return;
	if ( !(theDebugOutputTypes & DEBUG_CAREER) )
		return;

	va_list argptr;
	va_start( argptr, pszMsg );
	vsprintf( theDebugBuffer, pszMsg, argptr );
	va_end( argptr );
	g_engfuncs.pfnServerPrint( theDebugBuffer );
}

void UTIL_TutorDPrintf( char *pszMsg, ... )
{
	if ( !IsDeveloper() )
		return;
	if ( !(theDebugOutputTypes & DEBUG_TUTOR) )
		return;

	va_list argptr;
	va_start( argptr, pszMsg );
	vsprintf( theDebugBuffer, pszMsg, argptr );
	va_end( argptr );
	g_engfuncs.pfnServerPrint( theDebugBuffer );
}

void UTIL_StatsDPrintf( char *pszMsg, ... )
{
	if ( !IsDeveloper() )
		return;
	if ( !(theDebugOutputTypes & DEBUG_STATS) )
		return;

	va_list argptr;
	va_start( argptr, pszMsg );
	vsprintf( theDebugBuffer, pszMsg, argptr );
	va_end( argptr );
	g_engfuncs.pfnServerPrint( theDebugBuffer );
}

void UTIL_HostageDPrintf( char *pszMsg, ... )
{
	if ( !IsDeveloper() )
		return;
	if ( !(theDebugOutputTypes & DEBUG_HOSTAGE) )
		return;

	va_list argptr;
	va_start( argptr, pszMsg );
	vsprintf( theDebugBuffer, pszMsg, argptr );
	va_end( argptr );
	g_engfuncs.pfnServerPrint( theDebugBuffer );
}
