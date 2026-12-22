#ifndef TIER0_DBG_H
#define TIER0_DBG_H
#ifdef _WIN32
#pragma once
#endif

#include <stdarg.h>
#include "platform.h"

PLATFORM_INTERFACE bool ShouldUseNewAssertDialog();
PLATFORM_INTERFACE bool DoNewAssertDialog( const tchar *pFilename, int line, const tchar *pExpression );
PLATFORM_INTERFACE void SetInAssert( bool bState );
PLATFORM_INTERFACE bool IsInAssert();
enum SpewType_t
{
	SPEW_MESSAGE = 0,
	SPEW_WARNING = 1,
	SPEW_ASSERT = 2,
	SPEW_ERROR = 3,
	SPEW_LOG = 4,
	SPEW_INPUT = 5,
	SPEW_TYPE_COUNT = 6,
};
enum SpewRetval_t
{
	SPEW_DEBUGGER = 0,
	SPEW_CONTINUE = 1,
	SPEW_ABORT = 2,
};

typedef SpewRetval_t ( *SpewOutputFunc_t )( SpewType_t, const tchar * );
typedef void ( *FlushLogFunc_t )();
typedef void ( *AssertFailedNotifyFunc_t )();
PLATFORM_INTERFACE void _AssertValidReadPtr( const void *ptr, int count );
PLATFORM_INTERFACE void _AssertValidWritePtr( void *ptr, int count );
PLATFORM_INTERFACE void _AssertValidReadWritePtr( void *ptr, int count );
PLATFORM_INTERFACE void AssertValidStringPtr( const tchar *ptr, int maxchar = 0xFFFFFF );
template <class T> inline void AssertValidReadPtr( T *ptr, int count = 1 )
{
	_AssertValidReadPtr( ptr, count );
}
template <class T> inline void AssertValidWritePtr( T *ptr, int count = 1 )
{
	_AssertValidWritePtr( ptr, count );
}
PLATFORM_INTERFACE void SpewOutputFunc( SpewOutputFunc_t func );
PLATFORM_INTERFACE SpewOutputFunc_t GetSpewOutputFunc();
PLATFORM_INTERFACE void SetFlushLogFunc( FlushLogFunc_t func );
PLATFORM_INTERFACE void CallFlushLogFunc();
PLATFORM_INTERFACE void SetAssertFailedNotifyFunc( AssertFailedNotifyFunc_t func );
PLATFORM_INTERFACE void CallAssertFailedNotifyFunc();
PLATFORM_INTERFACE void _ExitOnFatalAssert( const tchar *pFile, int line );
PLATFORM_INTERFACE void _SpewInfo( SpewType_t type, const tchar *pFile, int line );
PLATFORM_INTERFACE SpewRetval_t _SpewMessageType( SpewType_t spewType, const tchar *pMsgFormat, va_list args );
PLATFORM_INTERFACE SpewRetval_t _SpewMessage( const tchar *pMsgFormat, ... );
PLATFORM_INTERFACE SpewRetval_t _DSpewMessage( const tchar *pGroupName, int level, const tchar *pMsgFormat, ... );
PLATFORM_INTERFACE void Msg( const tchar *pMsgFormat, ... );
PLATFORM_INTERFACE void _DMsg( const tchar *pGroupName, int level, const tchar *pMsgFormat, ... );
PLATFORM_INTERFACE void Warning( const tchar *pMsgFormat, ... );
PLATFORM_INTERFACE void DWarning( const tchar *pGroupName, int level, const tchar *pMsgFormat, ... );
PLATFORM_INTERFACE void Log( const tchar *pMsgFormat, ... );
PLATFORM_INTERFACE void DLog( const tchar *pGroupName, int level, const tchar *pMsgFormat, ... );
PLATFORM_INTERFACE void Error( const tchar *pMsgFormat, ... );
PLATFORM_INTERFACE void SpewActivate( const tchar *pGroupName, int level );
PLATFORM_INTERFACE void SpewChangeIfStillDefault( const tchar *pGroupName, int level, int leveldefault );
PLATFORM_INTERFACE void SpewAndLogChangeIfStillDefault(
    const tchar *pGroupName, int level, int leveldefault, int logLevel, int logLevelDefault );
PLATFORM_INTERFACE bool IsSpewActive( const tchar *pGroupName, int level );
PLATFORM_INTERFACE bool IsLogActive( const tchar *pGroupName, int iLogLevel );
PLATFORM_INTERFACE float CrackSmokingCompiler( float a );
PLATFORM_INTERFACE void *Plat_SimpleLog( const tchar *file, int line );
PLATFORM_INTERFACE void SpewAndLogActivate( const tchar *pGroupName, int level, int logLevel );

#endif // TIER0_DBG_H
