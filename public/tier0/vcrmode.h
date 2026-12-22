#ifndef TIER0_VCRMODE_H
#define TIER0_VCRMODE_H
#ifdef _WIN32
#pragma once
#endif

#include "platform.h"
#include "vcr_shared.h"
#include <time.h>

// The Linux module calls only the first helper slot.
class IVCRHelpers
{
public:
	virtual void ErrorMessage( const char *message ) = 0;
};
struct tagMSG;
struct sockaddr;
struct tagPOINT;

typedef enum
{
	VCR_Disabled = 0,
	VCR_Record = 1,
	VCR_Playback = 2,
} VCRMode;
class IVCRTrace
{
public:
	virtual VCREvent ReadEvent( void ) = 0;
	virtual void Read( void *, int ) = 0;
};
struct VCR_s
{
	int ( *Start )( const tchar *, bool, IVCRHelpers * );
	void ( *End )();
	IVCRTrace *( *GetVCRTraceInterface )();
	VCRMode ( *GetMode )();
	void ( *SetEnabled )( int );
	void ( *SyncToken )( const tchar * );
	double ( *Hook_Sys_FloatTime )( double );
	int ( *Hook_PeekMessage )( tagMSG *, void *, unsigned int, unsigned int, unsigned int );
	void ( *Hook_RecordGameMsg )( unsigned int, unsigned int, long );
	void ( *Hook_RecordEndGameMsg )();
	bool ( *Hook_PlaybackGameMsg )( unsigned int &, unsigned int &, long & );
	int ( *Hook_recvfrom )( int, char *, int, int, sockaddr *, int * );
	void ( *Hook_GetCursorPos )( tagPOINT * );
	void ( *Hook_ScreenToClient )( void *, tagPOINT * );
	void ( *Hook_Cmd_Exec )( tchar ** );
	tchar *( *Hook_GetCommandLine )();
	long ( *Hook_RegOpenKeyEx )( void *, const tchar *, unsigned long, unsigned long, void * );
	long ( *Hook_RegSetValueEx )( void *, const tchar *, unsigned long, unsigned long, const uint8 *, unsigned long );
	long ( *Hook_RegQueryValueEx )(
	    void *, const tchar *, unsigned long *, unsigned long *, uint8 *, unsigned long * );
	long ( *Hook_RegCreateKeyEx )(
	    void *, const tchar *, unsigned long, tchar *, unsigned long, unsigned long, void *, void *, unsigned long * );
	void ( *Hook_RegCloseKey )( void * );
	int ( *Hook_GetNumberOfConsoleInputEvents )( void *, unsigned long * );
	int ( *Hook_ReadConsoleInput )( void *, void *, int, unsigned long * );
	void ( *Hook_LocalTime )( tm * );
	short ( *Hook_GetKeyState )( int );
	int ( *Hook_recv )( int, char *, int, int );
	int ( *Hook_send )( int, const char *, int, int );
	void ( *GenericRecord )( const tchar *, const void *, int );
	int ( *GenericPlayback )( const tchar *, void *, int, bool );
	void ( *GenericValue )( const tchar *, void *, int );
	double ( *GetPercentCompleted )();
	void *( *Hook_CreateThread )( void *, unsigned long, void *, void *, unsigned long, unsigned long * );
	unsigned long ( *Hook_WaitForSingleObject )( void *, unsigned long );
	void ( *Hook_EnterCriticalSection )( void * );
	void ( *Hook_Time )( time_t * );
	void ( *GenericString )( const char *, const char * );
	void ( *GenericValueVerify )( const tchar *, const void *, int );
	unsigned long ( *Hook_WaitForMultipleObjects )( uint32, const void **, int, uint32 );
};

typedef VCR_s VCR_t;
extern PLATFORM_CLASS VCR_t *g_pVCR;

#endif // TIER0_VCRMODE_H
