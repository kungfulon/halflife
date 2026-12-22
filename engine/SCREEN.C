#include "engine_common.h"
#include "model.h"
#include "client.h"
#include "cl_main.h"
#include "render.h"
#include "d_iface.h"
#include "vid.h"
#include "engine_files.h"
#define HL_ENGINE_SFX_LAYOUT_ONLY
#include "sound.h"
#undef HL_ENGINE_SFX_LAYOUT_ONLY
#include "keys.h"
#include "sys.h"
#include "mem.h"
#include "conprint.h"
#include "vgui_intwrap2.h"
#include "vgui_int.h"
#include "cvar.h"
#include "cmd.h"
#include "console.h"
#include "draw.h"
#include "host.h"
#include "screen.h"
#include "SBAR.H"
#include "view.h"
#include "vgui2/text_draw.h"

void HudSizeUp( void );
void HudSizeDown( void );
void S_StopAllSounds( qboolean clear );
extern keydest_t key_dest;
void SCR_DrawFPS( void );
void SCR_NetGraph( void );

int scr_copytop;
int scr_copyeverything;
float scr_con_current;
float scr_conlines;
float oldscreensize;
float oldfov;
cvar_t scr_viewsize = { "viewsize", "120", 1 };
float scr_fov_value = 90;
cvar_t scr_centertime = { "scr_centertime", "2" };
cvar_t scr_showpause = { "showpause", "1" };
cvar_t scr_printspeed = { "scr_printspeed", "8" };
cvar_t scr_graphheight = { "graphheight", "64.0", 1 };
cvar_t scr_downloading = { "scr_downloading", "-1.0" };
cvar_t scr_connectmsg = { "scr_connectmsg", "0" };
cvar_t scr_connectmsg1 = { "scr_connectmsg1", "0" };
cvar_t scr_connectmsg2 = { "scr_connectmsg2", "0" };
cvar_t gl_vsync = { "gl_vsync", "1" };
qboolean scr_initialized;
qpic_t *scr_ram;
qpic_t *scr_net;
qpic_t *scr_paused;
int scr_fullupdate;
int clearconsole;
int clearnotify;
viddef_t vid;
vrect_t *pconupdate;
vrect_t scr_vrect;
int sb_lines;
qboolean scr_drawloading;
qboolean scr_skipupdate;
qboolean scr_skiponeupdate = false;
extern float g_LastScreenUpdateTime;
extern int g_bIsCZeroRitual;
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

void SCR_EraseCenterString( void )
{
	int y;

	if ( scr_erase_center++ > vid.numpages )
	{
		scr_erase_lines = 0;
		return;
	}
	if ( scr_center_lines <= 4 )
		y = vid.height * 0.35;
	else
		y = 48;
	scr_copytop = 1;
	Draw_TileClear( 0, y, vid.width, 8 * scr_erase_lines );
}

void SCR_DrawCenterString( void )
{
	char *start;
	int l, j, x, y, remaining;
	int nFontHeight;

	if ( cl.intermission )
	{
		remaining = scr_printspeed.value * (cl.time - scr_centertime_start);
	}
	else
		remaining = 9999;

	nFontHeight = VGUI2_MessageFontInfo( NULL, VGUI2_GetConsoleFont() );
	if ( nFontHeight <= 12 )
		nFontHeight = 12;

	scr_erase_center = 0;
	start = scr_centerstring;
	if ( scr_center_lines <= 4 )
		y = vid.height * 0.35;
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
		x = (vid.width - Draw_StringLen( line, VGUI2_GetConsoleFont() )) / 2;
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

static void SCR_CalcRefdef( void )
{
	vrect_t vrect;
	float size;

	scr_fullupdate = 0;
	vid.recalc_refdef = 0;
	if ( scr_viewsize.value < 30 )
		Cvar_Set( "viewsize", "30" );
	if ( scr_viewsize.value > 120 )
		Cvar_Set( "viewsize", "120" );
	if ( scr_fov_value < 10 )
		scr_fov_value = 10;
	if ( scr_fov_value > 150 )
		scr_fov_value = 150;

	if ( cl.intermission )
		size = 120;
	else
		size = scr_viewsize.value;
	if ( size >= 120 )
		sb_lines = 0;
	else if ( size >= 110 )
		sb_lines = 24;
	else
		sb_lines = 48;

	vrect.x = 0;
	vrect.y = 0;
	vrect.width = vid.width;
	vrect.height = vid.height;
	R_SetVrect( &vrect, &scr_vrect, sb_lines );
	if ( scr_con_current > vid.height )
		scr_con_current = vid.height;
	R_ViewChanged( &vrect, sb_lines, vid.aspect );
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
	Cvar_RegisterVariable( &gl_vsync );
	Cmd_AddCommand( "screenshot", SCR_ScreenShot_f );
	Cmd_AddCommand( "sizeup", SCR_SizeUp_f );
	Cmd_AddCommand( "sizedown", SCR_SizeDown_f );
	scr_ram = Draw_PicFromWad( "lambda" );
	scr_net = Draw_PicFromWad( "lambda" );
	scr_paused = Draw_PicFromWad( "paused" );
	scr_initialized = true;
}

void SCR_DrawPause( void )
{
	qpic_t *pic;

	if ( !scr_showpause.value || !cl.paused )
		return;
	if ( g_bIsCZeroRitual )
	{
		if ( gGlobalVariables.mapname && pr_strings && !Q_stricmp( pr_strings + gGlobalVariables.mapname, "cz_worldmap" ) )
			return;
	}
	if ( VGuiWrap2_IsGameUIVisible() )
		return;
	pic = Draw_PicFromWad( "paused" );
	Draw_TransPic( (vid.width - pic->width) / 2, (vid.height - 48 - pic->height) / 2, pic );
}

void SCR_DrawLoading( void )
{
	qpic_t *pic;

	if ( !scr_drawloading )
		return;
	pic = Draw_PicFromWad( "lambda" );
	Draw_TransPic( (vid.width - pic->width) / 2, (vid.height - 48 - pic->height) / 2, pic );
}

void SCR_SetUpToDrawConsole( void )
{
	Con_CheckResize();
}

void SCR_DrawConsole( void )
{
	Con_DrawNotify();
}

typedef struct
{
	char manufacturer, version, encoding, bits_per_pixel;
	unsigned short xmin, ymin, xmax, ymax;
	unsigned short hres, vres;
	byte palette[48];
	char reserved, color_planes;
	unsigned short bytes_per_line, palette_type;
	char filler[58];
	byte data;
} pcx_t;

void WritePCXfile( char *filename, byte *data, int width, int height, int rowbytes, word *palette )
{
	int i, j, length;
	pcx_t *pcx;
	byte *pack;

	pcx = Hunk_TempAlloc( width * height * 2 + 1000 );
	if ( !pcx )
	{
		Con_Printf( "SCR_ScreenShot_f: not enough memory\n" );
		return;
	}

	pcx->manufacturer = 0x0a;
	pcx->version = 5;
	pcx->encoding = 1;
	pcx->bits_per_pixel = 8;
	pcx->xmin = 0;
	pcx->ymin = 0;
	pcx->xmax = LittleShort( width - 1 );
	pcx->ymax = LittleShort( height - 1 );
	pcx->hres = LittleShort( width );
	pcx->vres = LittleShort( height );
	Q_memset( pcx->palette, 0, sizeof( pcx->palette ) );
	// The original writer leaves pcx->reserved as supplied by the hunk.
	pcx->color_planes = 1;
	pcx->bytes_per_line = LittleShort( width );
	pcx->palette_type = LittleShort( 2 );
	Q_memset( pcx->filler, 0, sizeof( pcx->filler ) );

	pack = &pcx->data;
	for ( i = 0; i < height; i++ )
	{
		for ( j = 0; j < width; j++ )
		{
			if ( (*data & 0xc0) != 0xc0 )
				*pack++ = *data++;
			else
			{
				*pack++ = 0xc1;
				*pack++ = *data++;
			}
		}
		data += rowbytes - width;
	}
	*pack++ = 0x0c;
	for ( i = 0; i < 256; i++ )
	{
		*pack++ = palette[4*i+2];
		*pack++ = palette[4*i+1];
		*pack++ = palette[4*i];
	}
	length = pack - (byte *)pcx;
	COM_WriteFile( filename, pcx, length );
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
	byte *hp;
	char tganame[80];
	int imageSize, i;
	unsigned int cb;
	FileHandle_t fp;
	TargaHeader targa_header;
	int width, height;

	width = vid.width;
	height = vid.height;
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

	hp = vid.buffer + vid.rowbytes * vid.height;
	for ( i = 0; i < vid.height; i++ )
	{
		unsigned int u;
		color24 t[2048];
		int i;

		hp -= vid.rowbytes;
		for ( i = 0; i < vid.width; i++ )
		{
			unsigned short nc = *(unsigned short *)hp;
			hp += 2;
			t[i].b = (nc & 0xf800) >> 8;
			t[i].g = (nc & 0x07e0) >> 3;
			t[i].r = (nc & 0x001f) << 3;
		}
		cb = i * 3;
		if ( FS_Write( t, cb, 1, fp ) != cb )
			Sys_Error( "Couldn't write bitmap data snapshot.\n" );
		hp -= vid.rowbytes;
	}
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

void SCR_UpdateScreen( void )
{
	static float oldscr_viewsize;
	static float oldlcd_x;
	static qboolean recursionGuard;
	double fCurrentTime;

	if ( recursionGuard )
		return;
	recursionGuard = true;

	V_UpdatePalette();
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

	if ( oldscr_viewsize != scr_viewsize.value )
	{
		oldscr_viewsize = scr_viewsize.value;
		vid.recalc_refdef = 1;
	}
	if ( oldfov != scr_fov_value )
	{
		oldfov = scr_fov_value;
		vid.recalc_refdef = 1;
	}
	if ( oldlcd_x != lcd_x.value )
	{
		oldlcd_x = lcd_x.value;
		vid.recalc_refdef = 1;
	}
	if ( oldscreensize != scr_viewsize.value )
	{
		oldscreensize = scr_viewsize.value;
		vid.recalc_refdef = 1;
	}
	if ( vid.recalc_refdef )
		SCR_CalcRefdef();
	if ( scr_fullupdate++ < vid.numpages )
	{
		scr_copyeverything = 1;
		Draw_TileClear( 0, 0, vid.width, vid.height );
	}

	pconupdate = NULL;
	SCR_SetUpToDrawConsole();
	SCR_EraseCenterString();

	if ( scr_drawloading )
	{
	}
	else if ( cl.intermission == 1 && key_dest == key_game )
	{
	}
	else if ( cl.intermission == 2 && key_dest == key_game )
	{
		SCR_CheckDrawCenterString();
	}
	else if ( cl.intermission == 3 && key_dest == key_game )
	{
		SCR_CheckDrawCenterString();
	}
	else if ( cls.state != ca_active )
		SCR_DrawConsole();

	SCR_NetGraph();
	VGui_Paint();
	SCR_DrawFPS();
	if ( !VGuiWrap2_IsGameUIVisible() )
	{
		SCR_DrawPause();
		if ( scr_con_current < vid.height && cls.state == ca_active )
			Sbar_Draw();
		SCR_CheckDrawCenterString();
	}

	SCR_ConnectMsg();
	if ( pconupdate )
		D_UpdateRects( pconupdate );
	VID_FlipScreen();
	g_LastScreenUpdateTime = fCurrentTime;
	recursionGuard = false;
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
	extern char gDownloadFile[256];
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
