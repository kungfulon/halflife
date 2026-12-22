#include <tier0/dbg.h>
#include <tier0/threadtools.h>
#include <tier0/testthread.h>
#include <tier0/minidump.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <math.h>

struct SpewGroup_t
{
	tchar m_GroupName[48];
	int m_Level;
	int m_LogLevel;
};

SpewRetval_t DefaultSpewFunc( SpewType_t type, const tchar *pMsg );

static SpewOutputFunc_t s_SpewOutputFunc = DefaultSpewFunc;
static FlushLogFunc_t s_FlushLogFunc;
static AssertFailedNotifyFunc_t s_AssertFailedNotifyFunc;
static const tchar *s_pFileName;
static int s_Line;
static SpewType_t s_SpewType;
static SpewGroup_t *s_pSpewGroups;
static int s_GroupCount;
static int s_DefaultLevel;
static int s_DefaultLogLevel;
bool FindSpewGroup( const tchar *pGroupName, int *pInd );

void _AssertValidReadPtr( const void *ptr, int count ) {}
void _AssertValidWritePtr( void *ptr, int count ) {}
void _AssertValidReadWritePtr( void *ptr, int count ) {}

void AssertValidStringPtr( const tchar *ptr, int maxchar ) {}

SpewRetval_t DefaultSpewFunc( SpewType_t type, const tchar *pMsg )
{
	printf( "%s", pMsg );
	if ( type == SPEW_ASSERT )
		return SPEW_DEBUGGER;
	if ( type == SPEW_ERROR )
		return SPEW_ABORT;
	return SPEW_CONTINUE;
}

void SpewOutputFunc( SpewOutputFunc_t func )
{
	s_SpewOutputFunc = func ? func : DefaultSpewFunc;
}

SpewOutputFunc_t GetSpewOutputFunc()
{
	return s_SpewOutputFunc ? s_SpewOutputFunc : DefaultSpewFunc;
}

void SetFlushLogFunc( FlushLogFunc_t func )
{
	s_FlushLogFunc = func;
}

void CallFlushLogFunc()
{
	if ( s_FlushLogFunc )
		s_FlushLogFunc();
}

void SetAssertFailedNotifyFunc( AssertFailedNotifyFunc_t func )
{
	s_AssertFailedNotifyFunc = func;
}

void CallAssertFailedNotifyFunc()
{
	if ( s_AssertFailedNotifyFunc )
		s_AssertFailedNotifyFunc();
}

void _ExitOnFatalAssert( const tchar *pFile, int line )
{
	_SpewMessage( "Fatal assert failed: %s, line %d.  Application exiting.\n", pFile, line );
	WriteMiniDump( "Fatal assert", pFile, line );
	_DMsg( "console", 1, "_ExitOnFatalAssert\n" );
	_exit( 1 );
}

void _SpewInfo( SpewType_t type, const tchar *pFile, int line )
{
	const tchar *pSlash = strrchr( pFile, '\\' );
	const tchar *pSlash2 = strrchr( pFile, '/' );
	if ( pSlash2 > pSlash )
		pSlash = pSlash2;
	s_pFileName = pSlash ? pSlash + 1 : pFile;
	s_Line = line;
	s_SpewType = type;
}

SpewRetval_t _SpewMessageType( SpewType_t spewType, const tchar *pMsgFormat, va_list args )
{
	static CThreadMutex autoMutex__;
	CAutoLock autoLock__( autoMutex__ );
	tchar pTempBuffer[5020];
	if ( spewType == SPEW_ASSERT || spewType == SPEW_ERROR )
		Test_SetFailed();
	int len = 0;
	if ( spewType == SPEW_ASSERT )
	{
		len = snprintf( pTempBuffer, sizeof( pTempBuffer ) - 1, "%s (%d) : ", s_pFileName, s_Line );
	}
	if ( len == -1 )
		return SPEW_ABORT;
	int val = vsnprintf( pTempBuffer + len, sizeof( pTempBuffer ) - len - 1, pMsgFormat, args );
	if ( val == -1 )
		return SPEW_ABORT;
	len += val;
	if ( spewType == SPEW_ASSERT )
		sprintf( pTempBuffer + len, "\n" );
	SpewRetval_t ret = s_SpewOutputFunc( spewType, pTempBuffer );
	switch ( ret )
	{
	case SPEW_DEBUGGER:
	{
		if ( spewType != SPEW_ASSERT )
			__asm__ __volatile__( "int3" );
	}
	break;
	case SPEW_ABORT:
	{
		_DMsg( "console", 1, "Exiting on SPEW_ABORT\n" );
		exit( 0 );
	}
	break;
	}
	return ret;
}

SpewRetval_t _SpewMessage( const tchar *pMsgFormat, ... )
{
	va_list args;
	va_start( args, pMsgFormat );
	SpewRetval_t ret = _SpewMessageType( s_SpewType, pMsgFormat, args );
	va_end( args );
	return ret;
}

SpewRetval_t _DSpewMessage( const tchar *pGroupName, int level, const tchar *pMsgFormat, ... )
{
	if ( !IsSpewActive( pGroupName, level ) )
		return SPEW_CONTINUE;
	va_list args;
	va_start( args, pMsgFormat );
	SpewRetval_t ret = _SpewMessageType( s_SpewType, pMsgFormat, args );
	va_end( args );
	return ret;
}

void Msg( const tchar *pMsgFormat, ... )
{
	va_list args;
	va_start( args, pMsgFormat );
	_SpewMessageType( SPEW_MESSAGE, pMsgFormat, args );
	va_end( args );
}

void _DMsg( const tchar *pGroupName, int level, const tchar *pMsgFormat, ... )
{
	if ( !IsSpewActive( pGroupName, level ) )
		return;
	va_list args;
	va_start( args, pMsgFormat );
	_SpewMessageType( SPEW_MESSAGE, pMsgFormat, args );
	va_end( args );
}

void Warning( const tchar *pMsgFormat, ... )
{
	va_list args;
	va_start( args, pMsgFormat );
	_SpewMessageType( SPEW_WARNING, pMsgFormat, args );
	va_end( args );
}

void DWarning( const tchar *pGroupName, int level, const tchar *pMsgFormat, ... )
{
	if ( !IsSpewActive( pGroupName, level ) )
		return;
	va_list args;
	va_start( args, pMsgFormat );
	_SpewMessageType( SPEW_WARNING, pMsgFormat, args );
	va_end( args );
}

void Log( const tchar *pMsgFormat, ... )
{
	va_list args;
	va_start( args, pMsgFormat );
	_SpewMessageType( SPEW_LOG, pMsgFormat, args );
	va_end( args );
}

void DLog( const tchar *pGroupName, int level, const tchar *pMsgFormat, ... )
{
	if ( !IsSpewActive( pGroupName, level ) )
		return;
	va_list args;
	va_start( args, pMsgFormat );
	_SpewMessageType( SPEW_LOG, pMsgFormat, args );
	va_end( args );
}

void Error( const tchar *pMsgFormat, ... )
{
	va_list args;
	va_start( args, pMsgFormat );
	_SpewMessageType( SPEW_ERROR, pMsgFormat, args );
	va_end( args );
}

bool FindSpewGroup( const tchar *pGroupName, int *pInd )
{
	int s = 0;
	if ( s_GroupCount )
	{
		int e = s_GroupCount - 1;
		while ( s <= e )
		{
			int m = ( s + e ) >> 1;
			int cmp = stricmp( pGroupName, s_pSpewGroups[m].m_GroupName );
			if ( cmp == 0 )
			{
				*pInd = m;
				return true;
			}
			if ( cmp < 0 )
				e = m - 1;
			else
				s = m + 1;
		}
	}
	*pInd = s;
	return false;
}

void SpewActivate( const tchar *pGroupName, int level )
{
	SpewAndLogActivate( pGroupName, level, level );
}

void SpewAndLogActivate( const tchar *pGroupName, int level, int logLevel )
{
	if ( pGroupName[0] == '*' && pGroupName[1] == 0 )
	{
		s_DefaultLevel = level;
		s_DefaultLogLevel = logLevel;
		return;
	}
	int ind;
	if ( !FindSpewGroup( pGroupName, &ind ) )
	{
		++s_GroupCount;
		if ( s_pSpewGroups )
		{
			s_pSpewGroups = (SpewGroup_t *)realloc( s_pSpewGroups, s_GroupCount * sizeof( SpewGroup_t ) );
			int numToMove = s_GroupCount - ind - 1;
			memmove( &s_pSpewGroups[ind + 1], &s_pSpewGroups[ind], numToMove * sizeof( SpewGroup_t ) );
		}
		else
		{
			s_pSpewGroups = (SpewGroup_t *)malloc( s_GroupCount * sizeof( SpewGroup_t ) );
		}
		strcpy( s_pSpewGroups[ind].m_GroupName, pGroupName );
	}
	s_pSpewGroups[ind].m_Level = level;
	s_pSpewGroups[ind].m_LogLevel = logLevel;
}

void SpewChangeIfStillDefault( const tchar *pGroupName, int level, int leveldefault )
{
	int ind;
	if ( FindSpewGroup( pGroupName, &ind ) )
	{
		if ( s_pSpewGroups[ind].m_Level == leveldefault )
			SpewAndLogActivate( pGroupName, level, level );
	}
}

void SpewAndLogChangeIfStillDefault(
    const tchar *pGroupName, int level, int leveldefault, int logLevel, int logLevelDefault )
{
	int ind;
	if ( FindSpewGroup( pGroupName, &ind ) )
	{
		if ( s_pSpewGroups[ind].m_Level == leveldefault && s_pSpewGroups[ind].m_LogLevel == logLevelDefault )
			SpewAndLogActivate( pGroupName, level, logLevel );
	}
}

bool IsSpewActive( const tchar *pGroupName, int level )
{
	int ind;
	if ( FindSpewGroup( pGroupName, &ind ) )
		return s_pSpewGroups[ind].m_Level >= level;
	return s_DefaultLevel >= level;
}

bool IsLogActive( const tchar *pGroupName, int iLogLevel )
{
	int iLogLevelRequired = s_DefaultLogLevel;
	int ind;
	if ( FindSpewGroup( pGroupName, &ind ) )
		iLogLevelRequired = s_pSpewGroups[ind].m_LogLevel;
	return iLogLevelRequired >= iLogLevel;
}

float CrackSmokingCompiler( float a )
{
	return fabs( a );
}

void *Plat_SimpleLog( const tchar *file, int line )
{
	FILE *f = fopen( "simple.log", "at+" );
	fprintf( f, "%s:%i\n", file, line );
	fclose( f );
	return NULL;
}
