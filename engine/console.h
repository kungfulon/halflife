#ifndef HL_ENGINE_CONSOLE_H
#define HL_ENGINE_CONSOLE_H

#include "conprint.h"
#include "con_nprint.h"

#ifdef __cplusplus
extern "C" {
#endif

extern cvar_t console;
extern int con_linewidth;
extern float con_cursorspeed;
extern qboolean con_forcedup;
extern int con_totallines;
extern int con_backscroll;
extern int con_current;
extern int con_x;
extern char *con_text;
extern cvar_t con_fastmode;
extern cvar_t con_notifytime;
extern cvar_t con_color;
extern cvar_t con_shifttoggleconsole;
extern cvar_t con_mono;
extern int con_num_times;
extern float *con_times;
extern int *con_notifypos;
extern int con_vislines;
extern int con_visrows;
extern qboolean con_debuglog;
extern qboolean con_initialized;
extern int con_notifylines;
extern qboolean flIsDebugPrint;

void Con_SetTimes_f( void );
void Con_HideConsole_f( void );
void Con_ToggleConsole_f( void );
void Con_Clear_f( void );
void Con_ClearNotify( void );
void Con_MessageMode_f( void );
void Con_MessageMode2_f( void );
void Con_CheckResize( void );
void Con_Debug_f( void );
void Con_Init( void );
void Con_Shutdown( void );
void Con_Linefeed( void );
void Con_DebugLog( char *file, char *fmt, ... );
void Con_Printf( char *fmt, ... );
void Con_DPrintf( char *fmt, ... );
void Con_SafePrintf( char *fmt, ... );
void Con_DrawNotify( void );
void Con_DrawDebugArea( int idx );
void Con_DrawDebugAreas( void );
void Con_NPrintf( int idx, char *fmt, ... );
void Con_NXPrintf( struct con_nprint_s *info, char *fmt, ... );
int Con_IsVisible( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CONSOLE_H
