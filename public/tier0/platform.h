#ifndef TIER0_PLATFORM_H
#define TIER0_PLATFORM_H
#ifdef _WIN32
#pragma once
#endif

#include "wchartypes.h"

#if defined( _WIN32 )
#define PLATFORM_CLASS __declspec( dllexport )
#elif defined( __GNUC__ ) || defined( __clang__ )
#define PLATFORM_CLASS __attribute__( ( visibility( "default" ) ) )
#else
#define PLATFORM_CLASS
#endif
#define PLATFORM_INTERFACE extern "C" PLATFORM_CLASS

typedef int int32;
typedef unsigned short uint16;
typedef unsigned int uint32;
typedef unsigned int DWORD;
typedef long long int64;
typedef unsigned long long uint64;

struct CPUInformation
{
	int m_Size;
	bool m_bRDTSC : 1;
	bool m_bCMOV : 1;
	bool m_bFCMOV : 1;
	bool m_bSSE : 1;
	bool m_bSSE2 : 1;
	bool m_b3DNow : 1;
	bool m_bMMX : 1;
	bool m_bHT : 1;
	uint8 m_nLogicalProcessors;
	uint8 m_nPhysicalProcessors;
	int64 m_Speed;
	tchar *m_szProcessorID;
};

const CPUInformation &GetCPUInformation();

extern PLATFORM_CLASS unsigned long Plat_PrimaryThreadID;
PLATFORM_INTERFACE void Plat_SetThreadName( unsigned long dwThreadID, const char8 *pName );
PLATFORM_INTERFACE unsigned long Plat_RegisterThread( const tchar *pName );
PLATFORM_INTERFACE unsigned long Plat_RegisterPrimaryThread();
PLATFORM_INTERFACE unsigned long Plat_GetCurrentThreadID();

typedef void ( *Plat_AllocErrorFn )( unsigned long size );
PLATFORM_INTERFACE void Plat_DefaultAllocErrorFn( unsigned long size );
PLATFORM_INTERFACE double Plat_FloatTime();
PLATFORM_INTERFACE unsigned long Plat_MSTime();
PLATFORM_INTERFACE bool vtune( bool resume );
PLATFORM_INTERFACE void *Plat_Alloc( unsigned long size );
PLATFORM_INTERFACE void *Plat_Realloc( void *ptr, unsigned long size );
PLATFORM_INTERFACE void Plat_Free( void *ptr );
PLATFORM_INTERFACE void Plat_SetAllocErrorFn( Plat_AllocErrorFn fn );
PLATFORM_INTERFACE void Plat_SetCommandLine( const char *cmdLine );
PLATFORM_INTERFACE void Plat_SetCommandLineArgs( char **argv, int argc );
PLATFORM_INTERFACE const tchar *Plat_GetCommandLine();
PLATFORM_INTERFACE bool Is64BitOS();
PLATFORM_INTERFACE unsigned long GetAvailableRAM();
PLATFORM_INTERFACE const char *GetCRunTimeVersion();
PLATFORM_INTERFACE unsigned long GetInstalledRAM();

#endif // TIER0_PLATFORM_H
