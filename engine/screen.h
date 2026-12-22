#ifndef HL_ENGINE_SCREEN_H
#define HL_ENGINE_SCREEN_H

#include "engine_common.h"
#include "cvardef.h"

#ifdef __cplusplus
extern "C" {
#endif

extern qboolean gfBackground;
extern int giSubState;
extern float scr_con_current;
#ifdef SW_ENGINE
extern int sb_lines;
#endif

extern int clearnotify;
extern qboolean scr_skipupdate;
extern qboolean scr_skiponeupdate;
extern cvar_t scr_viewsize;
extern int scr_copytop;
extern int scr_copyeverything;
extern cvar_t console;
extern vrect_t scr_vrect;

void SCR_CenterPrint( char *str );
void SCR_DrawCenterString( void );
void SCR_CheckDrawCenterString( void );
#ifndef SW_ENGINE
void SCR_CalcRefdef( void );
#endif
void SCR_SizeUp_f( void );
void SCR_SizeDown_f( void );
void SCR_Init( void );
void SCR_DrawPause( void );
void SCR_DrawLoading( void );
void SCR_SetUpToDrawConsole( void );
void SCR_DrawConsole( void );
void SCR_ScreenShot_f( void );
void SCR_BeginLoadingPlaque( qboolean reconnect );
void SCR_EndLoadingPlaque( void );
void SCR_TileClear( void );
void SCR_UpdateScreen( void );
void SCR_ConnectMsg( void );
void SCR_DrawDownloadText( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_SCREEN_H
