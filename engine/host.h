#ifndef HL_ENGINE_HOST_H
#define HL_ENGINE_HOST_H

#include "engine_common.h"
#include "cvardef.h"

typedef struct
{
	char *basedir;
	char *cachedir;
	int argc;
	char **argv;
	void *membase;
	int memsize;
} quakeparms_t;

#ifdef __cplusplus
extern "C" {
#endif

extern quakeparms_t host_parms;
extern cvar_t developer;
extern cvar_t host_limitlocal;
extern qboolean host_initialized;
extern double host_frametime;
int Host_Init( quakeparms_t *parms );
void Host_Shutdown( void );
int Host_Frame( float time, int iState, int *stateInfo );
void Host_ClearMemory( qboolean bQuiet );
void Host_InitCommands( void );
void Host_Error( char *error, ... );
void Host_Quit_f( void );
void Host_ClientCommands( char *fmt, ... );
void Host_ShutdownServer( qboolean crash );
qboolean Host_IsServerActive( void );
qboolean Host_IsSinglePlayerGame( void );
int Host_GetMaxClients( void );
void CL_AddVoiceToDatagram( qboolean bFinal );
void CL_VoiceIdle( void );
qboolean IsSafeFileToDownload( const char *filename );
extern double oldrealtime;
extern int host_framecount;
extern int host_hunklevel;
extern int minimum_memory;

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_HOST_H
