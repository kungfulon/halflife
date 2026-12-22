#include <tier0/vcrmode.h>
#include <tier0/dbg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/socket.h>

bool g_bExpectingWindowProcCalls;
IVCRHelpers *g_pHelpers;
FILE *g_pVCRFile;
VCRMode g_VCRMode;
VCRMode g_OldVCRMode = (VCRMode)-1;
int g_iCurEvent;
int g_CurFilePos;
int g_FileLen;
VCREvent g_LastReadEvent = (VCREvent)-1;
int g_bVCREnabled;

static void VCR_Error( const char *pFormat, ... )
{
	char str[256];
	va_list marker;
	va_start( marker, pFormat );
	// The original passes marker as a single variadic argument.
	snprintf( str, sizeof( str ), pFormat, marker );
	va_end( marker );
	g_pHelpers->ErrorMessage( str );
	g_pVCR->End();
}
static void VCR_RuntimeAssertFn( int bAssert, const char *pStr )
{
	if ( !bAssert )
		VCR_Error( "*** VCR ASSERT FAILED: %s ***\n", pStr );
}
static void VCR_Read( void *pDest, int size )
{
	if ( !g_pVCRFile )
	{
		memset( pDest, 0, size );
		return;
	}
	fread( pDest, 1, size, g_pVCRFile );
	g_CurFilePos += size;
	VCR_RuntimeAssertFn( g_CurFilePos <= g_FileLen, "g_CurFilePos <= g_FileLen" );
	if ( g_CurFilePos >= g_FileLen )
		g_pVCR->End();
}
template <class T> static void VCR_ReadVal( T &val )
{
	VCR_Read( &val, sizeof( val ) );
}
static void VCR_Write( const void *pSrc, int size )
{
	fwrite( pSrc, 1, size, g_pVCRFile );
	fflush( g_pVCRFile );
}
template <class T> static void VCR_WriteVal( T &val )
{
	VCR_Write( &val, sizeof( val ) );
}
bool g_bTraceRead;

void OutputDebugStringFormat( const char *pMsg, ... )
{
	char msg[4096];
	va_list marker;
	va_start( marker, pMsg );
	vsnprintf( msg, sizeof( msg ) - 1, pMsg, marker );
	va_end( marker );
	int len = strlen( msg );
	if ( g_bTraceRead )
	{
		char tempData[4096];
		uint tempLen;
		VCR_ReadVal( tempLen );
		VCR_RuntimeAssertFn( tempLen <= sizeof( tempData ), "tempLen <= sizeof( tempData )" );
		VCR_Read( tempData, tempLen );
		tempData[tempLen] = 0;
		fprintf( stderr, "FILE: " );
		fprintf( stderr, "%s", tempData );
		VCR_RuntimeAssertFn( memcmp( msg, tempData, len ) == 0, "memcmp( msg, tempData, len ) == 0" );
	}
	else
	{
		VCR_WriteVal( len );
		VCR_Write( msg, len );
	}
}
static VCREvent VCR_ReadEvent()
{
	g_bTraceRead = true;
	char event;
	VCR_Read( &event, sizeof( event ) );
	g_LastReadEvent = (VCREvent)event;
	return g_LastReadEvent;
}
static void VCR_WriteEvent( VCREvent event )
{
	g_bTraceRead = false;
	char cEvent = (char)event;
	VCR_Write( &cEvent, sizeof( cEvent ) );
}
static void VCR_IncrementEvent()
{
	++g_iCurEvent;
}
static void VCR_Event( VCREvent type )
{
	if ( g_VCRMode == VCR_Disabled )
		return;
	VCR_IncrementEvent();
	if ( g_VCRMode == VCR_Record )
		VCR_WriteEvent( type );
	else
	{
		VCREvent currentEvent = VCR_ReadEvent();
		VCR_RuntimeAssertFn( currentEvent == type, "currentEvent == type" );
	}
}
class CVCRTrace : public IVCRTrace
{
public:
	virtual VCREvent ReadEvent()
	{
		return VCR_ReadEvent();
	}
	virtual void Read( void *pDest, int size )
	{
		VCR_Read( pDest, size );
	}
};
static CVCRTrace g_VCRTrace;

static int VCR_Start( const char *pFilename, bool bRecord, IVCRHelpers *pHelpers )
{
	unsigned long version;
	g_pHelpers = pHelpers;
	g_pVCR->End();
	g_OldVCRMode = (VCRMode)-1;
	if ( bRecord )
	{
		g_pVCRFile = fopen( pFilename, "wb" );
		if ( !g_pVCRFile )
			return 0;
		version = 2;
		VCR_Write( &version, sizeof( version ) );
		g_VCRMode = VCR_Record;
	}
	else
	{
		g_pVCRFile = fopen( pFilename, "rb" );
		if ( !g_pVCRFile )
			return 0;
		fseek( g_pVCRFile, 0, SEEK_END );
		g_FileLen = ftell( g_pVCRFile );
		fseek( g_pVCRFile, 0, SEEK_SET );
		g_CurFilePos = 0;
		VCR_Read( &version, sizeof( version ) );
		if ( version != 2 )
		{
			g_pVCR->End();
			return 0;
		}
		g_VCRMode = VCR_Playback;
	}
	return 1;
}

static void VCR_End()
{
	if ( g_pVCRFile )
	{
		fclose( g_pVCRFile );
		g_pVCRFile = NULL;
	}
	g_VCRMode = VCR_Disabled;
}

static IVCRTrace *VCR_GetVCRTraceInterface()
{
	return &g_VCRTrace;
}

static VCRMode VCR_GetMode()
{
	return g_VCRMode;
}

static void VCR_SetEnabled( int bEnabled )
{
	if ( bEnabled )
	{
		VCR_RuntimeAssertFn( g_OldVCRMode != (VCRMode)-1, "g_OldVCRMode != (VCRMode)-1" );
		g_VCRMode = g_OldVCRMode;
		g_OldVCRMode = (VCRMode)-1;
	}
	else
	{
		VCR_RuntimeAssertFn( g_OldVCRMode == (VCRMode)-1, "g_OldVCRMode == (VCRMode)-1" );
		g_OldVCRMode = g_VCRMode;
		g_VCRMode = VCR_Disabled;
	}
}

static void VCR_SyncToken( const char *pToken )
{
	unsigned char len;
	VCR_Event( VCREvent_SyncToken );
	if ( g_VCRMode == VCR_Record )
	{
		int intLen = strlen( pToken );
		len = (unsigned char)intLen;
		VCR_Write( &len, sizeof( len ) );
		VCR_Write( pToken, len );
	}
	else if ( g_VCRMode == VCR_Playback )
	{
		char test[256];
		VCR_Read( &len, sizeof( len ) );
		VCR_Read( test, len );
		VCR_RuntimeAssertFn( len == (unsigned char)strlen( pToken ), "len == (unsigned char)strlen(pToken)" );
		VCR_RuntimeAssertFn( memcmp( pToken, test, len ) == 0, "memcmp(pToken, test, len) == 0" );
	}
}

static double VCR_Hook_Sys_FloatTime( double time )
{
	VCR_Event( VCREvent_Sys_FloatTime );
	if ( g_VCRMode == VCR_Record )
		VCR_Write( &time, sizeof( time ) );
	else if ( g_VCRMode == VCR_Playback )
		VCR_Read( &time, sizeof( time ) );
	return time;
}

static int VCR_Hook_PeekMessage(
    tagMSG *msg, void *hWnd, unsigned int wMsgFilterMin, unsigned int wMsgFilterMax, unsigned int wRemoveMsg )
{
	return -1;
}

void VCR_Hook_RecordGameMsg( unsigned int uMsg, unsigned int wParam, long int lParam )
{
	if ( g_VCRMode == VCR_Record )
	{
		VCR_Event( VCREvent_GameMsg );
		char val = 1;
		VCR_WriteVal( val );
		VCR_WriteVal( uMsg );
		VCR_WriteVal( wParam );
		VCR_WriteVal( lParam );
	}
}

void VCR_Hook_RecordEndGameMsg()
{
	if ( g_VCRMode == VCR_Record )
	{
		VCR_Event( VCREvent_GameMsg );
		char val = 0;
		VCR_WriteVal( val );
	}
}

bool VCR_Hook_PlaybackGameMsg( unsigned int &uMsg, unsigned int &wParam, long int &lParam )
{
	if ( g_VCRMode == VCR_Playback )
	{
		VCR_Event( VCREvent_GameMsg );
		char bMsg;
		VCR_ReadVal( bMsg );
		if ( bMsg )
		{
			VCR_ReadVal( uMsg );
			VCR_ReadVal( wParam );
			VCR_ReadVal( lParam );
			return true;
		}
	}
	return false;
}

static void VCR_Hook_GetCursorPos( tagPOINT *pt ) {}
static void VCR_Hook_ScreenToClient( void *hWnd, tagPOINT *pt ) {}

static int VCR_Hook_recvfrom( int s, char *buf, int len, int flags, sockaddr *from, int *fromlen )
{
	VCR_Event( VCREvent_recvfrom );
	int ret;
	if ( g_VCRMode == VCR_Playback )
	{
		VCR_Read( &ret, sizeof( ret ) );
		if ( ret == -1 )
		{
			int err;
			VCR_ReadVal( err );
			errno = err;
		}
		else
		{
			VCR_Read( buf, ret );
			char bFrom;
			VCR_ReadVal( bFrom );
			if ( bFrom )
				VCR_Read( from, *fromlen );
		}
	}
	else
	{
		ret = recvfrom( s, buf, len, flags, from, (socklen_t *)fromlen );
		if ( g_VCRMode == VCR_Record )
		{
			VCR_Write( &ret, sizeof( ret ) );
			if ( ret == -1 )
				VCR_WriteVal( errno );
			else
			{
				VCR_Write( buf, ret );
				char bFrom = from != NULL;
				VCR_WriteVal( bFrom );
				if ( bFrom )
					VCR_Write( from, *fromlen );
			}
		}
	}
	return ret;
}

static void VCR_Hook_Cmd_Exec( char **f )
{
	VCR_Event( VCREvent_Cmd_Exec );
	if ( g_VCRMode == VCR_Playback )
	{
		int len;
		VCR_Read( &len, sizeof( len ) );
		if ( len == -1 )
			*f = NULL;
		else
		{
			*f = (char *)malloc( len );
			VCR_Read( *f, len );
		}
	}
	else if ( g_VCRMode == VCR_Record )
	{
		int len;
		char *str = *f;
		if ( str )
		{
			len = strlen( str ) + 1;
			VCR_Write( &len, sizeof( len ) );
			VCR_Write( str, len );
		}
		else
		{
			len = -1;
			VCR_Write( &len, sizeof( len ) );
		}
	}
}

static char linuxCmdline[512 + 7];
void BuildCmdLine( int argc, char **argv )
{
	int len = 0;
	int i;
	for ( i = 0; i < argc; i++ )
		len += strlen( argv[i] );
	if ( len > 512 )
	{
		printf( "command line too long, %i max\n", 512 );
		exit( -1 );
	}
	linuxCmdline[0] = 0;
	for ( i = 0; i < argc; i++ )
	{
		if ( i > 0 )
			strcat( linuxCmdline, " " );
		strcat( linuxCmdline, argv[i] );
	}
	strcat( linuxCmdline, " -steam" );
}

char *GetCommandLine()
{
	return linuxCmdline;
}

static char *VCR_Hook_GetCommandLine()
{
	VCR_Event( VCREvent_CmdLine );
	int len;
	char *ret;
	if ( g_VCRMode == VCR_Playback )
	{
		VCR_Read( &len, sizeof( len ) );
		ret = new char[len];
		VCR_Read( ret, len );
	}
	else
	{
		ret = GetCommandLine();
		if ( g_VCRMode == VCR_Record )
		{
			len = strlen( ret ) + 1;
			VCR_WriteVal( len );
			VCR_Write( ret, len );
		}
	}
	return ret;
}

static long int VCR_Hook_RegOpenKeyEx(
    void *hKey, const char *lpSubKey, unsigned long ulOptions, unsigned long samDesired, void *pHKey )
{
	return 0;
}

static long int VCR_Hook_RegSetValueEx( void *hKey, const char *lpValueName, unsigned long Reserved,
    unsigned long dwType, const unsigned char *lpData, unsigned long cbData )
{
	return 0;
}

static long int VCR_Hook_RegQueryValueEx( void *hKey, const char *lpValueName, unsigned long *lpReserved,
    unsigned long *lpType, unsigned char *lpData, unsigned long *lpcbData )
{
	return 0;
}

static long int VCR_Hook_RegCreateKeyEx( void *hKey, const char *lpSubKey, unsigned long Reserved, char *lpClass,
    unsigned long dwOptions, unsigned long samDesired, void *lpSecurityAttributes, void *phkResult,
    unsigned long *lpdwDisposition )
{
	return 0;
}

static void VCR_Hook_RegCloseKey( void *hKey ) {}

int VCR_Hook_GetNumberOfConsoleInputEvents( void *hInput, unsigned long *pNumEvents )
{
	VCR_Event( VCREvent_GetNumberOfConsoleInputEvents );
	char ret;
	if ( g_VCRMode == VCR_Playback )
	{
		VCR_ReadVal( ret );
		VCR_ReadVal( *pNumEvents );
	}
	else
	{
		ret = 1;
		if ( g_VCRMode == VCR_Record )
		{
			VCR_WriteVal( ret );
			VCR_WriteVal( *pNumEvents );
		}
	}
	return ret;
}

int VCR_Hook_ReadConsoleInput( void *hInput, void *pRecs, int nMaxRecs, unsigned long *pNumRead )
{
	return 0;
}

void VCR_Hook_LocalTime( tm *today )
{
	time_t ltime;
	time( &ltime );
	tm *pTime = localtime( &ltime );
	memcpy( today, pTime, sizeof( tm ) );
}

short VCR_Hook_GetKeyState( int nVirtKey )
{
	return 0;
}

void VCR_GenericRecord( const char *pEventName, const void *pData, int len )
{
	VCR_Event( VCREvent_Generic );
	if ( g_VCRMode != VCR_Record )
		Error( "VCR_GenericRecord( %s ): not recording a VCR file", pEventName );
	int nameLen = 255;
	if ( pEventName )
	{
		nameLen = strlen( pEventName ) + 1;
		if ( nameLen > 254 )
		{
			VCR_Error( "VCR_GenericRecord( %s ): nameLen too long (%d)", pEventName, nameLen );
			return;
		}
	}
	unsigned char ucNameLen = (unsigned char)nameLen;
	VCR_WriteVal( ucNameLen );
	VCR_Write( pEventName, ucNameLen );
	VCR_WriteVal( len );
	VCR_Write( pData, len );
}

int VCR_GenericPlayback( const char *pEventName, void *pOutData, int maxLen, bool bForceSameLen )
{
	VCR_Event( VCREvent_Generic );
	if ( g_VCRMode != VCR_Playback )
		Error( "VCR_Playback( %s ): not playing back a VCR file", pEventName );
	unsigned char nameLen;
	VCR_ReadVal( nameLen );
	if ( nameLen != 255 )
	{
		char testName[512];
		VCR_Read( testName, nameLen );
		if ( strcmp( pEventName, testName ) )
		{
			VCR_Error( "VCR_GenericPlayback( %s ) - event name does not match '%s'", pEventName, testName );
			return 0;
		}
	}
	int dataLen;
	VCR_ReadVal( dataLen );
	if ( dataLen > maxLen )
	{
		VCR_Error( "VCR_GenericPlayback( %s ) - generic data too long (greater than maxLen: %d)", pEventName, maxLen );
		return 0;
	}
	if ( bForceSameLen && dataLen != maxLen )
	{
		VCR_Error( "VCR_GenericPlayback( %s ) - data size in file (%d) different than desired (%d)", pEventName,
		    dataLen, maxLen );
		return 0;
	}
	VCR_Read( pOutData, dataLen );
	return dataLen;
}

void VCR_GenericValue( const char *pEventName, void *pData, int maxLen )
{
	if ( g_VCRMode == VCR_Record )
		VCR_GenericRecord( pEventName, pData, maxLen );
	else if ( g_VCRMode == VCR_Playback )
		VCR_GenericPlayback( pEventName, pData, maxLen, true );
}

static int VCR_Hook_recv( int s, char *buf, int len, int flags )
{
	VCR_Event( VCREvent_recv );
	int ret;
	if ( g_VCRMode == VCR_Playback )
	{
		VCR_Read( &ret, sizeof( ret ) );
		if ( ret == -1 )
		{
			int err;
			VCR_ReadVal( err );
			errno = err;
		}
		else
			VCR_Read( buf, ret );
	}
	else
	{
		ret = recv( s, buf, len, flags );
		if ( g_VCRMode == VCR_Record )
		{
			VCR_Write( &ret, sizeof( ret ) );
			if ( ret == -1 )
				VCR_WriteVal( errno );
			else
				VCR_Write( buf, ret );
		}
	}
	return ret;
}

static int VCR_Hook_send( int s, const char *buf, int len, int flags )
{
	VCR_Event( VCREvent_send );
	int ret;
	if ( g_VCRMode == VCR_Playback )
	{
		VCR_Read( &ret, sizeof( ret ) );
		if ( ret == -1 )
		{
			int err;
			VCR_ReadVal( err );
			errno = err;
		}
	}
	else
	{
		ret = send( s, buf, len, flags );
		if ( g_VCRMode == VCR_Record )
		{
			VCR_Write( &ret, sizeof( ret ) );
			if ( ret == -1 )
				VCR_WriteVal( errno );
		}
	}
	return ret;
}

VCR_t g_VCR = { VCR_Start, VCR_End, VCR_GetVCRTraceInterface, VCR_GetMode, VCR_SetEnabled, VCR_SyncToken,
    VCR_Hook_Sys_FloatTime, VCR_Hook_PeekMessage, VCR_Hook_RecordGameMsg, VCR_Hook_RecordEndGameMsg,
    VCR_Hook_PlaybackGameMsg, VCR_Hook_recvfrom, VCR_Hook_GetCursorPos, VCR_Hook_ScreenToClient, VCR_Hook_Cmd_Exec,
    VCR_Hook_GetCommandLine, VCR_Hook_RegOpenKeyEx, VCR_Hook_RegSetValueEx, VCR_Hook_RegQueryValueEx,
    VCR_Hook_RegCreateKeyEx, VCR_Hook_RegCloseKey, VCR_Hook_GetNumberOfConsoleInputEvents, VCR_Hook_ReadConsoleInput,
    VCR_Hook_LocalTime, VCR_Hook_GetKeyState, VCR_Hook_recv, VCR_Hook_send, VCR_GenericRecord, VCR_GenericPlayback,
    VCR_GenericValue };
VCR_t *g_pVCR = &g_VCR;
