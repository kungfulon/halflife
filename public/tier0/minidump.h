#ifndef TIER0_MINIDUMP_H
#define TIER0_MINIDUMP_H
#ifdef _WIN32
#pragma once
#endif

#include "platform.h"
typedef void ( *FnWMain )( int, tchar ** );
typedef void ( *FnVoidPtrFn )( void * );
PLATFORM_INTERFACE void WriteMiniDump( const char *pchMsg, const char *pchFile, int nLine );
PLATFORM_INTERFACE void CatchAndWriteMiniDump( FnWMain pfn, int argc, tchar **argv );
PLATFORM_INTERFACE void CatchAndWriteMiniDumpForVoidPtrFn( FnVoidPtrFn pfn, void *pv, bool bExitQuietly );

#endif // TIER0_MINIDUMP_H
