#include "engine_common.h"
#include "model.h"
#include "sv_game.h"
#include "server.h"
#include "delta.h"
#include "common.h"
#include "client.h"
#include "client_api.h"
#include "keys.h"
#include "sys.h"
#include "mem.h"
#include "conprint.h"
#include "vgui_intwrap2.h"
#include "vgui_int.h"
#include "cvar.h"
#include "cmd.h"
#include "sound.h"
#include "GLQUAKE.H"
#include "cl_main.h"
#include "console.h"
#include "draw.h"
#include "host.h"
#include "screen.h"
#include "hud.h"
#include "SBAR.H"
#include "vid.h"
#include "view.h"
#include "ivideomode.h"
#include "vgui2/text_draw.h"

extern viddef_t vid;
extern int g_bIsCZeroRitual;

void COM_ExplainDisconnection( qboolean bPrint, char *fmt, ... );
extern keydest_t key_dest;
extern float g_LastScreenUpdateTime;
extern char gDownloadFile[256];
void VGui_Paint( void );
void SCR_DrawFPS( void );
void SCR_NetGraph( void );
extern RECT window_rect;
extern int bDoScaledFBO;
qpic_t *Draw_PicFromWad( char *name );
void Draw_TileClear( int x, int y, int w, int h );

int glx;
int gly;
int glwidth;
int glheight;
int scr_copytop;
int scr_copyeverything;
float scr_con_current;
float scr_conlines;
qboolean skiponeupdate = false;
float oldscreensize;
float oldfov;
cvar_t scr_viewsize = { "viewsize", "120", FCVAR_ARCHIVE };
float scr_fov_value = 90.0f;
cvar_t scr_centertime = { "scr_centertime", "2" };
cvar_t scr_showpause = { "showpause", "1" };
cvar_t scr_printspeed = { "scr_printspeed", "8" };
cvar_t scr_graphheight = { "graphheight", "64.0", FCVAR_ARCHIVE };
cvar_t scr_downloading = { "scr_downloading", "-1.0" };
cvar_t scr_connectmsg = { "scr_connectmsg", "0" };
cvar_t scr_connectmsg1 = { "scr_connectmsg1", "0" };
cvar_t scr_connectmsg2 = { "scr_connectmsg2", "0" };
qboolean scr_initialized;
qpic_t *scr_paused;
int scr_fullupdate;
int clearconsole;
int clearnotify;
int sb_lines;
vrect_t scr_vrect;
qboolean scr_drawloading;
char scr_centerstring[1024];
float scr_centertime_start;
float scr_centertime_off;
int scr_center_lines;
int scr_erase_lines;
int scr_erase_center;

void SCR_CenterPrint( char *str )
{
	Q_strncpy( scr_centerstring, str, sizeof( scr_centerstring ) - 1 );
	scr_centerstring[sizeof( scr_centerstring ) - 1] = 0;
	scr_centertime_off = scr_centertime.value;
	scr_centertime_start = cl.time;
	scr_center_lines = 1;
	while ( *str )
	{
		if ( *str == '\n' )
			scr_center_lines++;
		str++;
	}
}

void SCR_DrawCenterString( void )
{
	char *start;
	int l, j, x, y, remaining;
	int nFontHeight;

	if ( cl.intermission )
	{
		remaining = scr_printspeed.value * (cl.time - scr_centertime_start);
		if ( VGuiWrap2_IsInCareerMatch() )
			return;
	}
	else
		remaining = 9999;

	nFontHeight = VGUI2_MessageFontInfo( NULL, VGUI2_GetConsoleFont() );
	if ( nFontHeight <= 12 )
		nFontHeight = 12;

	Draw_GetDefaultColor();
	scr_erase_center = 0;
	start = scr_centerstring;
	if ( scr_center_lines <= 4 )
		y = glheight * 0.35;
	else
		y = nFontHeight * 4;

	do
	{
		char line[80];
		for ( l = 0; l < 40; l++ )
		{
			if ( start[l] == '\n' || !start[l] )
				break;
		}
		Q_strncpy( line, start, l );
		line[l] = 0;
		x = (glwidth - Draw_StringLen( line, VGUI2_GetConsoleFont() )) / 2;
		for ( j = 0; j < l; j++ )
		{
			x += Draw_Character( x, y, start[j], VGUI2_GetConsoleFont() );
			if ( !remaining-- )
				return;
		}

		y += nFontHeight;
		while ( *start && *start != '\n' )
			start++;
		if ( !*start )
			return;
		start++;
	} while ( 1 );
}

void SCR_CheckDrawCenterString( void )
{
	scr_copytop = 1;
	if ( scr_center_lines > scr_erase_lines )
		scr_erase_lines = scr_center_lines;
	scr_centertime_off -= host_frametime;
	if ( scr_centertime_off <= 0 && !cl.intermission )
		return;
	if ( key_dest != key_game )
		return;
	SCR_DrawCenterString();
}

void SCR_CalcRefdef( void )
{
	float size;
	int h;
	scr_fullupdate = 0;
	vid.recalc_refdef = 0;
	scr_viewsize.value = 120;
	if ( scr_fov_value < 10 )
		scr_fov_value = 10;
	if ( scr_fov_value > 150 )
		scr_fov_value = 150;
	sb_lines = 0;
	size = 1.0f;
	h = glheight - sb_lines;
	r_refdef.vrect.width = glwidth * size;
	if ( r_refdef.vrect.width < 96 )
	{
		size = 96.0 / r_refdef.vrect.width;
		r_refdef.vrect.width = 96;
	}
	r_refdef.vrect.height = glheight * size;
	if ( r_refdef.vrect.height > h )
		r_refdef.vrect.height = h;
	r_refdef.vrect.x = (glwidth - r_refdef.vrect.width) / 2;
	r_refdef.vrect.y = (h - r_refdef.vrect.height) / 2;
	scr_vrect = r_refdef.vrect;
}

void SCR_SizeUp_f( void )
{
	HudSizeUp();
	vid.recalc_refdef = 1;
}

void SCR_SizeDown_f( void )
{
	HudSizeDown();
	vid.recalc_refdef = 1;
}

void SCR_Init( void )
{
	Cvar_RegisterVariable( &scr_viewsize );
	Cvar_RegisterVariable( &scr_showpause );
	Cvar_RegisterVariable( &scr_centertime );
	Cvar_RegisterVariable( &scr_printspeed );
	Cvar_RegisterVariable( &scr_graphheight );
	Cvar_RegisterVariable( &scr_connectmsg );
	Cvar_RegisterVariable( &scr_connectmsg1 );
	Cvar_RegisterVariable( &scr_connectmsg2 );
	Cmd_AddCommand( "screenshot", SCR_ScreenShot_f );
	Cmd_AddCommand( "sizeup", SCR_SizeUp_f );
	Cmd_AddCommand( "sizedown", SCR_SizeDown_f );
	scr_paused = Draw_PicFromWad( "paused" );
	scr_initialized = true;
}

void Draw_CenterPic( qpic_t *pPic )
{
	int x, y;
	x = glwidth / 2;
	y = glheight / 2;
	x -= pPic->width / 2;
	y -= pPic->height / 2;
	Draw_Pic( x, y, pPic );
}

void SCR_DrawPause( void )
{
	if ( !scr_showpause.value || !cl.paused )
		return;
	if ( VGuiWrap2_IsGameUIVisible() )
		return;
	if ( g_bIsCZeroRitual )
	{
		if ( gGlobalVariables.mapname && pr_strings && !Q_stricmp( pr_strings + gGlobalVariables.mapname, "cz_worldmap" ) )
			return;
	}
	Draw_CenterPic( scr_paused );
}

void SCR_DrawLoading( void )
{
	if ( scr_drawloading )
		Draw_BeginDisc();
}

void SCR_SetUpToDrawConsole( void )
{
	Con_CheckResize();
}

void SCR_DrawConsole( void )
{
	Con_DrawNotify();
}

#pragma pack( push, 1 )
typedef struct _TargaHeader
{
	unsigned char id_length;
	unsigned char colormap_type;
	unsigned char image_type;
	unsigned short colormap_index;
	unsigned short colormap_length;
	unsigned char colormap_size;
	unsigned short x_origin;
	unsigned short y_origin;
	unsigned short width;
	unsigned short height;
	unsigned char pixel_size;
	unsigned char attributes;
} TargaHeader;

#pragma pack( pop )

void SCR_ScreenShot_f( void )
{
	byte *hp, b, *pBlue, *pRed;
	char tganame[80];
	int imageSize, i;
	FileHandle_t fp;
	TargaHeader targa_header;
	int width, height;

	if ( bDoScaledFBO > 0 || VideoMode_IsWindowed() )
	{
		width = window_rect.right - window_rect.left;
		height = window_rect.bottom - window_rect.top;
	}
	else
	{
		width = vid.width;
		height = vid.height;
	}

	Q_strcpy( tganame, "HalfLife__.tga" );
	for ( i = 0; i < 100; i++ )
	{
		tganame[8] = i / 10 + '0';
		tganame[9] = i % 10 + '0';
		if ( !FS_FileExists( tganame ) )
			break;
	}
	if ( i == 100 )
	{
		Con_Printf( "SCR_ScreenShot_f: Couldn't create a TGA file\n" );
		return;
	}

	imageSize = width * height * 3;
	fp = FS_OpenPathID( tganame, "wb", "GAMECONFIG" );
	if ( !fp )
		Sys_Error( "Couldn't create file for snapshot.\n" );

	memset( &targa_header, 0, sizeof( targa_header ) );
	targa_header.image_type = 2;
	targa_header.width = width;
	targa_header.height = height;
	targa_header.pixel_size = 24;
	if ( FS_Write( &targa_header, sizeof( targa_header ), 1, fp ) != sizeof( targa_header ) )
		Sys_Error( "Couldn't write tga header screenshot.\n" );

	hp = Mem_Malloc( imageSize );
	if ( !hp )
		Sys_Error( "Couldn't allocate bitmap header to snapshot.\n" );

	qglPixelStorei( GL_PACK_ALIGNMENT, 1 );
	qglReadPixels( 0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, hp );
	pRed = hp;
	pBlue = hp + 2;
	for ( i = 0; i < width * height; i++ )
	{
		b = *pRed;
		*pRed = *pBlue;
		*pBlue = b;
		pRed += 3;
		pBlue += 3;
	}
	if ( FS_Write( hp, imageSize, 1, fp ) != imageSize )
		Sys_Error( "Couldn't write bitmap data screenshot.\n" );
	Mem_Free( hp );
	FS_Close( fp );
	Con_Printf( "Wrote %s\n", tganame );
}

void SCR_BeginLoadingPlaque( qboolean reconnect )
{
	S_StopAllSounds( true );
	if ( cls.state != ca_connected && cls.state != ca_uninitialized && cls.state != ca_active )
		return;
	if ( cls.signon != 2 )
		return;

	Con_ClearNotify();
	scr_centertime_off = 0;
	scr_con_current = 0;
	scr_drawloading = true;
	scr_fullupdate = 0;

	StartLoadingProgressBar( "Connecting", PROGRESS_CLIENT_COMPLETE );
	SetLoadingProgressBarStatusText( "#GameUI_EstablishingConnection" );
	SCR_UpdateScreen();
	SCR_UpdateScreen();
	scr_fullupdate = 0;
	VGuiWrap2_LoadingStarted( "transition", "" );
}

void SCR_EndLoadingPlaque( void )
{
	scr_fullupdate = 0;
	scr_drawloading = false;
	Con_ClearNotify();
	VGuiWrap2_LoadingFinished( "transition", "" );
}

void SCR_TileClear( void )
{
	if ( r_refdef.vrect.x > 0 )
	{
		Draw_TileClear( 0, 0, r_refdef.vrect.x, 200 - 48 );
		Draw_TileClear( r_refdef.vrect.x + r_refdef.vrect.width, 0,
			320 - r_refdef.vrect.x + r_refdef.vrect.width, 200 - 48 );
	}
	if ( r_refdef.vrect.height < 200 - 48 )
	{
		Draw_TileClear( r_refdef.vrect.x, 0, r_refdef.vrect.width, r_refdef.vrect.y );
		Draw_TileClear( r_refdef.vrect.x, r_refdef.vrect.y + r_refdef.vrect.height,
			r_refdef.vrect.width, 200 - 48 - (r_refdef.vrect.y + r_refdef.vrect.height) );
	}
}

void GL_BreakOnError( void )
{
}

void SCR_UpdateScreen( void )
{
	float oldscr_viewsize; // Recorded in DWARF. No use survives in this build.
	static qboolean recursionGuard;
	double fCurrentTime;

	if ( recursionGuard )
		return;
	recursionGuard = true;

	V_CheckGamma();
	if ( gfBackground || scr_skipupdate )
	{
		recursionGuard = false;
		return;
	}
	if ( scr_skiponeupdate )
	{
		scr_skiponeupdate = false;
		recursionGuard = false;
		return;
	}

	scr_copytop = 0;
	scr_copyeverything = 0;
	if ( cls.state == ca_dedicated || !scr_initialized || !con_initialized )
	{
		recursionGuard = false;
		return;
	}

	fCurrentTime = Sys_FloatTime();
	if ( (cls.state == ca_connecting || cls.state == ca_connected || cls.state == ca_active) &&
		g_LastScreenUpdateTime > 0 && fCurrentTime - g_LastScreenUpdateTime > 120 )
	{
		Con_Printf( "load failed.\n" );
		COM_ExplainDisconnection( true, "Connection to server lost during level change." );
		CL_Disconnect();
	}
	if ( g_modfuncs.m_pfnFrameRender1 )
		g_modfuncs.m_pfnFrameRender1();
	V_UpdatePalette();
	GL_BeginRendering( &glx, &gly, &glwidth, &glheight );
	if ( vid.recalc_refdef )
		SCR_CalcRefdef();
	SCR_SetUpToDrawConsole();
	GLBeginHud();
	SCR_TileClear();

	if ( !scr_drawloading )
	{
		if ( cl.intermission == 1 && key_dest == key_game )
		{
		}
		else if ( cl.intermission == 2 && key_dest == key_game )
			SCR_CheckDrawCenterString();
		else if ( cl.intermission == 3 && key_dest == key_game )
			SCR_CheckDrawCenterString();
		else
		{
			GL_Bind( r_notexture_mip->gl_texturenum );
			if ( scr_con_current < vid.height )
				Sbar_Draw();
			if ( developer.value )
			{
				GL_Bind( r_notexture_mip->gl_texturenum );
				Con_DrawNotify();
			}
		}
	}
	SCR_ConnectMsg();
	VGui_Paint();
	GLFinishHud();
	GLBeginHud();
	SCR_DrawFPS();
	SCR_NetGraph();
	if ( !VGuiWrap2_IsGameUIVisible() )
	{
		SCR_DrawPause();
		SCR_CheckDrawCenterString();
	}
	GLFinishHud();
	if ( g_modfuncs.m_pfnFrameRender2 )
		g_modfuncs.m_pfnFrameRender2();
	GL_EndRendering();
	recursionGuard = false;
	g_LastScreenUpdateTime = fCurrentTime;
}

void D_FillRect( vrect_t *r, unsigned char *color )
{
	qglDisable( GL_TEXTURE_2D );
	qglEnable( GL_BLEND );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
	qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
	qglEnable( GL_ALPHA_TEST );
	qglColor4f( color[0] / 255.0, color[1] / 255.0, color[2] / 255.0, 1.0 );
	qglDisable( GL_DEPTH_TEST );
	qglBegin( GL_QUADS );
	qglVertex2f( r->x, r->y );
	qglVertex2f( r->x + r->width, r->y );
	qglVertex2f( r->x + r->width, r->y + r->height );
	qglVertex2f( r->x, r->y + r->height );
	qglEnd();
	qglDisable( GL_ALPHA_TEST );
	qglEnable( GL_DEPTH_TEST );
	qglColor3f( 1, 1, 1 );
	qglEnable( GL_TEXTURE_2D );
	qglDisable( GL_BLEND );
}

void SCR_ConnectMsg( void )
{
	int w, h, x, y;
	vrect_t rcFill;
	unsigned char color[3];
	int wid[3], i, r, g, b;

	if ( scr_connectmsg.string[0] == '0' )
		return;

	wid[0] = Draw_StringLen( scr_connectmsg.string, VGUI2_GetConsoleFont() );
	wid[1] = Draw_StringLen( scr_connectmsg1.string, VGUI2_GetConsoleFont() );
	wid[2] = Draw_StringLen( scr_connectmsg2.string, VGUI2_GetConsoleFont() );
	if ( scr_vrect.width <= 270 )
		w = scr_vrect.width - 2;
	else
	{
		w = -1;
		for ( i = 0; i < 3; i++ )
		{
			if ( wid[i] > w )
				w = wid[i];
		}
		if ( w == -1 )
			return;
		if ( w >= scr_vrect.width - 1 )
			w = scr_vrect.width - 2;
	}
	if ( scr_vrect.height <= 14 )
		h = scr_vrect.height - 2;
	else
		h = 14;

	x = scr_vrect.x + (scr_vrect.width - w) / 2 + 1;
	y = scr_vrect.height - 5 * h - h / 2;
	rcFill.x = x - 5;
	rcFill.y = y - h / 2;
	rcFill.width = w + 10;
	rcFill.height = 4 * h;
	color[0] = color[1] = color[2] = 0;
	D_FillRect( &rcFill, color );

	r = g = b = 192;
	Draw_SetTextColor( r, g, b );
	Draw_String( x, y, scr_connectmsg.string );
	if ( scr_connectmsg1.string[0] != '0' )
	{
		y += h;
		Draw_SetTextColor( r, g, b );
		Draw_String( x, y, scr_connectmsg1.string );
	}
	if ( scr_connectmsg2.string[0] != '0' )
	{
		y += h;
		Draw_SetTextColor( r, g, b );
		Draw_String( x, y, scr_connectmsg2.string );
	}
}

void SCR_DrawDownloadText( void )
{
	char szStatusText[128];
	int w, h, x, y;
	vrect_t rcFill;
	unsigned char color[3];

	if ( cls.state == ca_active || Q_strlen( gDownloadFile ) <= 0 )
		return;
	if ( vid.height <= 10 )
		h = vid.height - 2;
	else
		h = 14;

	snprintf( szStatusText, sizeof( szStatusText ), "Downloading %s", gDownloadFile );
	w = Draw_StringLen( szStatusText, VGUI2_GetConsoleFont() );
	x = (vid.width - w) / 2 + 1;
	y = vid.height - 40;
	if ( y <= 22 )
		y = 22;
	rcFill.x = x - 1;
	rcFill.y = y;
	rcFill.width = w + 2;
	rcFill.height = h;
	color[0] = color[1] = color[2] = 0;
	D_FillRect( &rcFill, color );
	Draw_SetTextColor( 0.9f, 0.9f, 0.9f );
	Draw_String( x, y, szStatusText );
}
