#include "Sys_Utils.h"
#include <errno.h>

extern const unsigned int SYS_NO_ERROR = 0;
extern const unsigned int SYS_ERROR_INVALID_HANDLE = 0xFFFFFFFFu;
extern const unsigned int SYS_WAIT_OBJECT_0 = 0;
extern const unsigned int SYS_WAIT_ABANDONED = 0xFFFFFFFFu;

void Sys_SetLastError( unsigned long error ) { errno = error; }
unsigned long Sys_GetLastError() { return errno; }
WHANDLE Sys_CreateMutex( const char *mutexName ) { return 0; }
void Sys_ReleaseMutex( WHANDLE mutexHandle ) { }
unsigned int Sys_WaitForSingleObject( WHANDLE mutexHandle, int milliseconds ) { return SYS_WAIT_ABANDONED; }
unsigned int Sys_RegisterWindowMessage( const char *msgName ) { return 0; }
WHANDLE Sys_FindWindow( const char *className, const char *windowName ) { return 0; }
void Sys_EnumWindows( void *callbackFunction, int lparam ) { }
void Sys_GetWindowText( WHANDLE wnd, char *buffer, int bufferSize ) { }
void Sys_PostMessage( WHANDLE wnd, unsigned int msg, unsigned int wParam, unsigned int lParam ) { }
void Sys_SetCursorPos( int x, int y ) { }
WHANDLE Sys_CreateWindowEx( const char *windowName ) { return 1; }
void Sys_DestroyWindow( WHANDLE wnd ) { }
