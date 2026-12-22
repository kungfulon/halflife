#ifndef HL_ENGINE_SV_LOG_H
#define HL_ENGINE_SV_LOG_H

#include "cvardef.h"

#ifdef __cplusplus
extern "C" {
#endif

void Log_Printf( char *fmt, ... );
void Log_Close( void );
void Log_Open( void );
void Log_PrintServerVars( void );
extern cvar_t mp_logfile;
extern cvar_t mp_logecho;
extern cvar_t sv_log_onefile;
extern cvar_t sv_log_singleplayer;
extern cvar_t sv_logsecret;

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_SV_LOG_H
