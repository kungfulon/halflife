#define HL_ENGINE_CORE_ONLY
#define HL_SOFTWARE_MODEL

#include "engine_common.h"
#include "client.h"
#include "server.h"
#include "con_nprint.h"
#include "keys.h"
#include "client_api.h"
#include "host.h"
#include "vid.h"
#include "basetypes.h"
#include "screen.h"
#include "vgui_intwrap2.h"
#include "cmd_internal.h"
#include "mem.h"
#include "sys.h"
#include "zone.h"
#include "cvar_internal.h"
#include "conprint.h"
#ifdef SW_ENGINE
#include "vgui_intwrap.h"
#else
#include "console.h"
#endif
#include <fcntl.h>
#include <unistd.h>

#define CON_TEXTSIZE 16384
#define MAX_DEBUG_AREAS 32
#define CON_DEBUG_FILE "qconsole.log"

extern keydest_t key_dest;
extern char outputbuf[1400];
extern redirect_t sv_redirected;
void SV_FlushRedirect( void );

cvar_t console = { "console", "0.0", FCVAR_ARCHIVE };
int con_linewidth = 1;
float con_cursorspeed = 4.0f;
qboolean con_forcedup;
int con_totallines;
int con_backscroll;
int con_current;
int con_x;
char *con_text = NULL;
cvar_t con_fastmode = { "con_fastmode", "1" };
cvar_t con_notifytime = { "con_notifytime", "4" };
cvar_t con_color = { "con_color", "255 180 30", FCVAR_ARCHIVE };
cvar_t con_shifttoggleconsole = { "con_shifttoggleconsole", "0" };
cvar_t con_mono = { "con_mono", "0", FCVAR_ARCHIVE };
int con_num_times = 4;
float *con_times = NULL;
int *con_notifypos = NULL;
static char g_szNotifyAreaString[256];
int con_vislines;
int con_visrows = 0;
qboolean con_debuglog;
qboolean con_initialized;
int con_notifylines;

void Con_SetTimes_f( void )
{
	int newtimes;

	if ( Cmd_Argc() != 2 )
	{
		Con_Printf( "contimes <n>\nShow <n> overlay lines [4-64].\n%i current overlay lines.\n", con_num_times );
		return;
	}
	newtimes = Q_atoi( Cmd_Argv( 1 ) );
	if ( newtimes < 4 )
		newtimes = 4;
	if ( newtimes > 64 )
		newtimes = 64;
	if ( con_times )
		Mem_Free( con_times );
	if ( con_notifypos )
		Mem_Free( con_notifypos );

	con_times = Mem_Malloc( newtimes * sizeof( float ) );
	con_notifypos = Mem_Malloc( newtimes * sizeof( int ) );
	if ( !con_times || !con_notifypos )
		Sys_Error( "Couldn't allocate space for %i console overlays.", newtimes );
	con_num_times = newtimes;
	Con_Printf( "%i lines will overlay.\n", con_num_times );
}

void Con_HideConsole_f( void )
{
	VGuiWrap2_HideConsole();
}

void Con_ToggleConsole_f( void )
{
	if ( VGuiWrap2_IsConsoleVisible() )
		VGuiWrap2_HideConsole();
	else
		VGuiWrap2_ShowConsole();
}

void Con_Clear_f( void )
{
	if ( con_text )
		Q_memset( con_text, ' ', CON_TEXTSIZE );
	VGuiWrap2_ClearConsole();
}

void Con_ClearNotify( void )
{
	int i;
	if ( !con_times )
		return;
	for ( i = 0; i < con_num_times; i++ )
		con_times[i] = 0;
	g_szNotifyAreaString[0] = 0;
}

extern char message_type[32];
extern qboolean message_type_is_privileged;

void Con_MessageMode_f( void )
{
	if ( VGuiWrap2_IsInCareerMatch() )
		return;
	key_dest = key_message;
	message_type_is_privileged = Cmd_CurrentCommandIsPrivileged();
	if ( Cmd_Argc() == 2 )
	{
		Q_strncpy( message_type, Cmd_Argv( 1 ), sizeof( message_type ) - 1 );
		message_type[sizeof( message_type ) - 1] = 0;
	}
	else
		Q_strcpy( message_type, "say" );
}

void Con_MessageMode2_f( void )
{
	if ( VGuiWrap2_IsInCareerMatch() )
		return;
	key_dest = key_message;
	message_type_is_privileged = Cmd_CurrentCommandIsPrivileged();
	Q_strcpy( message_type, "say_team" );
}

void Con_CheckResize( void )
{
	int i, j, width, oldwidth, oldtotallines, numlines, numchars;
	char tbuf[CON_TEXTSIZE];

	width = ( vid.width >> 3 ) - 2;
	if ( width == con_linewidth )
		return;
	if ( width < 1 )
	{
		con_linewidth = 38;
		con_totallines = CON_TEXTSIZE / con_linewidth;
		Q_memset( con_text, ' ', CON_TEXTSIZE );
	}
	else
	{
		oldwidth = con_linewidth;
		oldtotallines = con_totallines;
		con_linewidth = width;
		con_totallines = CON_TEXTSIZE / con_linewidth;
		numlines = min( oldtotallines, con_totallines );
		numchars = min( oldwidth, con_linewidth );

		Q_memcpy( tbuf, con_text, CON_TEXTSIZE );
		Q_memset( con_text, ' ', CON_TEXTSIZE );
		for ( i = 0; i < numlines; i++ )
		{
			for ( j = 0; j < numchars; j++ )
			{
				con_text[( con_totallines - 1 - i ) * con_linewidth + j] =
					tbuf[( ( con_current - i + oldtotallines ) % oldtotallines ) * oldwidth + j];
			}
		}
		Con_ClearNotify();
	}
	con_backscroll = 0;
	con_current = con_totallines - 1;
}

void Con_Debug_f( void )
{
	if ( con_debuglog )
	{
		Con_Printf( "condebug disabled\n" );
		con_debuglog = false;
	}
	else
	{
		con_debuglog = true;
		Con_Printf( "condebug enabled\n" );
	}
}

void Con_Init( void )
{
	con_debuglog = COM_CheckParm( "-condebug" );
	if ( con_debuglog )
		FS_RemoveFile( CON_DEBUG_FILE, NULL );

	con_text = Hunk_AllocName( CON_TEXTSIZE, "context" );
	Q_memset( con_text, ' ', CON_TEXTSIZE );
	con_linewidth = -1;
	con_times = Mem_Malloc( con_num_times * sizeof( float ) );
	con_notifypos = Mem_Malloc( con_num_times * sizeof( int ) );
	if ( !con_times || !con_notifypos )
		Sys_Error( "Couldn't allocate space for %i console overlays.", con_num_times );
	Con_CheckResize();
	Con_DPrintf( "Console initialized.\n" );
	Cvar_RegisterVariable( &con_fastmode );
	Cvar_RegisterVariable( &con_notifytime );
	Cvar_RegisterVariable( &con_color );
	Cvar_RegisterVariable( &con_shifttoggleconsole );
	Cvar_RegisterVariable( &con_mono );
	Cmd_AddCommand( "contimes", Con_SetTimes_f );
	Cmd_AddCommand( "toggleconsole", Con_ToggleConsole_f );
	Cmd_AddCommand( "hideconsole", Con_HideConsole_f );
	Cmd_AddCommand( "messagemode", Con_MessageMode_f );
	Cmd_AddCommand( "messagemode2", Con_MessageMode2_f );
	Cmd_AddCommand( "clear", Con_Clear_f );
	Cmd_AddCommand( "condebug", Con_Debug_f );
	con_initialized = true;
}

void Con_Shutdown( void )
{
	if ( con_times )
		Mem_Free( con_times );
	if ( con_notifypos )
		Mem_Free( con_notifypos );
	con_times = NULL;
	con_notifypos = NULL;
	con_initialized = false;
}

void Con_Linefeed( void )
{
	con_x = 0;
	con_current++;
	Q_memset( &con_text[( con_current % con_totallines ) * con_linewidth], ' ', con_linewidth );
}

void Con_DebugLog( char *file, char *fmt, ... )
{
	va_list argptr;
	static char data[8192];
	int fd;

	va_start( argptr, fmt );
	vsnprintf( data, 1024, fmt, argptr );
	va_end( argptr );
	data[sizeof( data ) - 1] = 0;
	fd = open( file, O_APPEND | O_CREAT | O_WRONLY, 0666 );
	write( fd, data, Q_strlen( data ) );
	close( fd );
}

qboolean flIsDebugPrint = false;

void Con_Printf( char *fmt, ... )
{
	va_list argptr;
	char msg[4096];
	static qboolean inupdate;

	va_start( argptr, fmt );
	vsnprintf( msg, sizeof( msg ), fmt, argptr );
	va_end( argptr );
	Sys_Printf( "%s", msg );
	if ( sv_redirected != RD_NONE )
	{
		if ( Q_strlen( msg ) + Q_strlen( outputbuf ) > sizeof( outputbuf ) - 1 )
			SV_FlushRedirect();
		strncat( outputbuf, msg, sizeof( outputbuf ) - 1 );
		return;
	}

	if ( con_debuglog )
		Con_DebugLog( CON_DEBUG_FILE, "%s", msg );
	if ( !host_initialized || !con_initialized || cls.state == ca_dedicated )
		return;
	if ( developer.value )
	{
		strncpy( g_szNotifyAreaString, msg, sizeof( g_szNotifyAreaString ) );
		g_szNotifyAreaString[sizeof( g_szNotifyAreaString ) - 1] = 0;
		con_times[0] = realtime;
	}
	VGuiWrap2_ConPrintf( msg );
}

void Con_DPrintf( char *fmt, ... )
{
	va_list argptr;
	char msg[4096];

	if ( !developer.value || ( scr_con_current && cls.state == ca_active ) )
		return;
	va_start( argptr, fmt );
	vsnprintf( msg, sizeof( msg ), fmt, argptr );
	va_end( argptr );
	Sys_Printf( "%s", msg );
	if ( con_debuglog )
		Con_DebugLog( CON_DEBUG_FILE, "%s", msg );
	VGuiWrap2_ConDPrintf( msg );
}

void Con_SafePrintf( char *fmt, ... )
{
	va_list argptr;
	char msg[1024];
	va_start( argptr, fmt );
	vsnprintf( msg, sizeof( msg ), fmt, argptr );
	va_end( argptr );
	flIsDebugPrint = true;
	Con_Printf( "%s", msg );
	flIsDebugPrint = false;
}

#include "draw.h"
#include "vgui2/text_draw.h"
#include "unicode_strtools_c.h"

#ifdef SW_ENGINE
void Con_DrawDebugAreas( void );
#endif

void Con_DrawNotify( void )
{
	int x, v;
	char *text;
	int i, charpos;
	float time;
	extern char chat_buffer[];
	extern int chat_bufferlen;

	v = 0;
	Con_DrawDebugAreas();
	Draw_ResetTextColor();
	for ( i = con_current - con_num_times + 1; i <= con_current; i++ )
	{
		if ( i < 0 )
			continue;
		time = con_times[i % con_num_times];
		if ( !time )
			continue;
		time = realtime - time;
		if ( time > con_notifytime.value )
			continue;

		text = g_szNotifyAreaString;
		clearnotify = 0;
		scr_copytop = 1;
		charpos = 8;
		for ( x = 0; x < con_linewidth; x++ )
			charpos += Draw_Character( charpos, v, text[x], VGUI2_GetConsoleFont() );
		v += VGUI2_GetFontTall( VGUI2_GetConsoleFont() );
	}

	if ( key_dest == key_message )
	{
		int charpos, showsize = vid.width / 10;
		int xOffset = 8;
		char *pchChatPoint = chat_buffer;
		clearnotify = 0;
		scr_copytop = 1;
		ClientDLL_ChatInputPosition( &xOffset, &v );
		if ( chat_bufferlen > showsize )
			pchChatPoint = Q_UnicodeAdvance( chat_buffer, chat_bufferlen - showsize );

		charpos = Draw_String( xOffset, v, message_type );
		charpos = Draw_String( charpos + 3, v, ":" );
		charpos = Draw_String( charpos + 3, v, pchChatPoint );
		Draw_Character( charpos + 1, v, 10 + ( (int)( realtime * con_cursorspeed ) & 1 ), VGUI2_GetConsoleFont() );
		v += VGUI2_GetFontTall( VGUI2_GetConsoleFont() );
	}
	if ( v > con_notifylines )
		con_notifylines = v;
}

float da_default_color[3] = { 1, 1, 1 };

typedef struct
{
	char szNotify[80];
	float expire;
	float color[3];
} da_notify_t;

static da_notify_t da_notify[32];

void Con_DrawDebugArea( int idx )
{
	int len, x, line_height;

	if ( idx < 0 || idx >= MAX_DEBUG_AREAS )
		return;
	line_height = VGUI2_GetFontTall( VGUI2_GetConsoleFont() );
	len = Draw_StringLen( da_notify[idx].szNotify, VGUI2_GetConsoleFont() );
	x = vid.width - 10 - len;
	if ( 20 + idx * line_height > (int)vid.height - 20 )
		return;
	Draw_SetTextColor( da_notify[idx].color[0], da_notify[idx].color[1], da_notify[idx].color[2] );
	Draw_String( x, 20 + idx * line_height, da_notify[idx].szNotify );
}

void Con_DrawDebugAreas( void )
{
	int i;

	for ( i = 0; i < MAX_DEBUG_AREAS; i++ )
	{
		if ( da_notify[i].expire > realtime )
			Con_DrawDebugArea( i );
	}
}

void Con_NPrintf( int idx, char *fmt, ... )
{
	va_list argptr;
	g_engdstAddrs.Con_NPrintf( &idx, &fmt );
	if ( idx < 0 || idx >= MAX_DEBUG_AREAS )
		return;
	va_start( argptr, fmt );
	vsnprintf( da_notify[idx].szNotify, sizeof( da_notify[idx].szNotify ), fmt, argptr );
	va_end( argptr );
	da_notify[idx].expire = realtime + 4.0;
	VectorCopy( da_default_color, da_notify[idx].color );
}

void Con_NXPrintf( struct con_nprint_s *info, char *fmt, ... )
{
	va_list argptr;
	g_engdstAddrs.Con_NXPrintf( &info, &fmt );
	if ( !info || info->index < 0 || info->index >= MAX_DEBUG_AREAS )
		return;
	va_start( argptr, fmt );
	vsnprintf( da_notify[info->index].szNotify, sizeof( da_notify[info->index].szNotify ), fmt, argptr );
	va_end( argptr );
	da_notify[info->index].szNotify[sizeof( da_notify[info->index].szNotify ) - 1] = 0;
	da_notify[info->index].expire = realtime + info->time_to_live;
	VectorCopy( info->color, da_notify[info->index].color );
}

int Con_IsVisible( void )
{
	g_engdstAddrs.Con_IsVisible();
	return scr_con_current;
}
