#ifdef SW_ENGINE
#define HL_ENGINE_NO_DRAW
#define HL_ENGINE_CORE_ONLY
#include "vmodes.h"
#include "engine_shared.h"
#include "sv_main.h"
#define HL_ENGINE_SFX_LAYOUT_ONLY
#include "sound.h"
#undef HL_ENGINE_SFX_LAYOUT_ONLY
#include "cmd_internal.h"
#include "cvar_internal.h"
#include "buildnum.h"
#include "wad.h"
#else
#include "engine_api.h"
#include "cmd_internal.h"
#include "cvar_internal.h"
#include "host_cmd.h"
#include "buildnum.h"
#include "d_local.h"
#include "r_local.h"
#include "sound.h"
#include "wad.h"
#include "vgui_intwrap2.h"
#include "sv_game.h"
#include "sv_proto.h"
#include "inst_baseline.h"
#endif
#include "dll_state.h"

#ifdef HW_ENGINE
#include <sys/stat.h>
#include "voice.h"
#include "ivoicetweak.h"
#ifdef SW_ENGINE
#include "pm_defs.h"
#else
#include "pmove.h"
#endif
#include "cl_demo.h"
#include "view.h"
#ifdef SW_ENGINE
#include "cl_pred.h"
#include "event_hook.h"
#include "cd_wrapper.h"

void R_SetStackBase( void );
void S_Init( void );
void S_Update( vec_t *origin, vec_t *forward, vec_t *right, vec_t *up );
extern playermove_t g_clmove;
#else
#include "cl_spectator.h"
#include "screen.h"
#include "vid.h"
#include "qgl.h"
#include "cd_wrapper.h"
#include "event_hook.h"
#endif

extern cvar_t gl_vsync;
extern cvar_t scr_connectmsg;
extern cvar_t rate;
int Key_CountBindings( void );
void Key_WriteBindings( FileHandle_t f );
void Key_Shutdown( void );
void VGui_Startup( void );
void VGui_Shutdown( void );
int DemoPlayer_Init( void );
#endif

#include <ctype.h>
#include <sys/time.h>
#include <setjmp.h>
#include <time.h>

cvar_t sys_ticrate = { "sys_ticrate", "100.0", FCVAR_FILTERSTUFFTEXT };
cvar_t sys_timescale = { "sys_timescale", "1.0" };
cvar_t fps_max = { "fps_max", "100.0", FCVAR_ARCHIVE | FCVAR_FILTERSTUFFTEXT };
cvar_t host_killtime = { "host_killtime", "0" };
cvar_t sv_stats = { "sv_stats", "1" };
cvar_t fps_override = { "fps_override", "0", FCVAR_ARCHIVE };

#ifndef SW_ENGINE
extern int giActive;
void VID_WriteBuffer( const char *pFilename );
#endif
#ifndef HW_ENGINE
void SV_Shutdown( void );
void S_PrintStats( void );
void Host_ClearSaveDirectory( void );
void NotifyDedicatedServerUI( const char *message );
void Steam_Shutdown( void );
void Steam_NotifyClientDisconnect( client_t *cl );
void Steam_ClientRunFrame( void );
void CL_WriteMessageHistory( int starting_count, int cmd );
#endif

qboolean g_bUsingInGameAdvertisements = false;
quakeparms_t host_parms;
qboolean host_initialized = false;
double host_frametime;
double realtime;
double oldrealtime;
int host_framecount;
int host_hunklevel;
int minimum_memory;
client_t *host_client;
jmp_buf host_abortserver;
jmp_buf host_enddemo;
word *host_basepal;
byte *host_colormap;
qboolean gfNoMasterServer = false;
static cvar_t host_name = { "hostname", "Half-Life" };
cvar_t host_framerate = { "host_framerate", "0" };
static cvar_t host_speeds = { "host_speeds", "0" };
static cvar_t host_profile = { "host_profile", "0" };
cvar_t developer = { "developer", "0", FCVAR_FILTERSTUFFTEXT };
cvar_t host_limitlocal = { "host_limitlocal", "0" };
cvar_t skill = { "skill", "1" };
cvar_t deathmatch = { "deathmatch", "0", FCVAR_SERVER };
cvar_t coop = { "coop", "0", FCVAR_SERVER };
cvar_t pausable = { "pausable", "1", FCVAR_SERVER };

#ifndef SW_ENGINE
extern qboolean cl_inmovie;
#endif
#ifdef HW_ENGINE
void GL_Config( void );
#endif

void Host_EndGame( char *message, ... )
{
	int oldn;
	va_list argptr;
	char string[1024];

	va_start( argptr, message );
	vsnprintf( string, sizeof( string ), message, argptr );
	va_end( argptr );

	Con_DPrintf( "Host_EndGame: %s\n", string );
	oldn = cls.demonum;
	if ( sv.active )
		Host_ShutdownServer( false );
	cls.demonum = oldn;

	if ( cls.state == ca_dedicated )
		Sys_Error( "Host_EndGame: %s\n", string );

	if ( cls.demonum != -1 )
	{
		oldn = cls.demonum;
		CL_Disconnect_f();
		cls.demonum = oldn;
		Host_NextDemo();
		longjmp( host_enddemo, 1 );
	}
	CL_Disconnect();
	Cbuf_AddText( "cd stop\n" );
	Cbuf_Execute();
	longjmp( host_abortserver, 1 );
}

void Host_Error( char *error, ... )
{
	va_list argptr;
	char string[1024];
	static qboolean inerror;
	if ( inerror )
		Sys_Error( "Host_Error: recursively entered" );
	inerror = true;
	SCR_EndLoadingPlaque();

	va_start( argptr, error );
	vsnprintf( string, sizeof( string ), error, argptr );
	va_end( argptr );

	if ( !sv.active && developer.value )
		CL_WriteMessageHistory( 0, 0 );
	Con_Printf( "Host_Error: %s\n", string );
	if ( sv.active )
		Host_ShutdownServer( false );
	if ( cls.state == ca_dedicated )
		Sys_Error( "Host_Error: %s\n", string );
	CL_Disconnect();
	cls.demonum = -1;
	inerror = false;
	longjmp( host_abortserver, 1 );
}

void Host_InitLocal( void )
{
	Host_InitCommands();
	Cvar_RegisterVariable( &host_killtime );
	Cvar_RegisterVariable( &sys_ticrate );
	Cvar_RegisterVariable( &fps_max );
	Cvar_RegisterVariable( &fps_override );
	Cvar_RegisterVariable( &host_name );
	Cvar_RegisterVariable( &host_limitlocal );
	sys_timescale.value = 1;
	Cvar_RegisterVariable( &host_framerate );
	Cvar_RegisterVariable( &host_speeds );
	Cvar_RegisterVariable( &host_profile );
	Cvar_RegisterVariable( &mp_logfile );
	Cvar_RegisterVariable( &mp_logecho );
	Cvar_RegisterVariable( &sv_log_onefile );
	Cvar_RegisterVariable( &sv_log_singleplayer );
	Cvar_RegisterVariable( &sv_logsecret );
	Cvar_RegisterVariable( &sv_stats );
	Cvar_RegisterVariable( &developer );
	Cvar_RegisterVariable( &deathmatch );
	Cvar_RegisterVariable( &coop );
	Cvar_RegisterVariable( &pausable );
	Cvar_RegisterVariable( &skill );
	SV_SetMaxclients();
}

void Info_WriteVars( FileHandle_t fp )
{
	cvar_t *pcvar;
	char *s = cls.userinfo;
	char pkey[512];
	static char value[4][512];
	static int valueindex;
	char *o;

	valueindex = ( valueindex + 1 ) % 4;
	if ( *s == '\\' )
		s++;
	while ( 1 )
	{
		o = pkey;
		while ( *s != '\\' )
		{
			if ( !*s )
				return;
			*o++ = *s++;
		}
		*o = 0;
		s++;
		o = value[valueindex];
		while ( *s != '\\' && *s )
		{
			if ( !*s )
				return;
			*o++ = *s++;
		}
		*o = 0;

		pcvar = Cvar_FindVar( pkey );
		if ( !pcvar && pkey[0] != '*' )
			FS_FPrintf( fp, "setinfo \"%s\" \"%s\"\n", pkey, value[valueindex] );
		if ( !*s )
			return;
		s++;
	}
}

void Host_WriteConfiguration( void )
{
	FILE *f;
	kbutton_t *ml, *jl;
	qboolean bSetFileToReadOnly;
#ifdef HW_ENGINE
	if ( !host_initialized || cls.state == ca_dedicated )
		return;

	void SetRateRegistrySetting( const char *pchRate );
	// Inferred guard before saving the rate. Scout folds it into the entry test.
	if ( cls.state != ca_dedicated )
		SetRateRegistrySetting( rate.string );
	if ( Key_CountBindings() <= 1 )
	{
		Con_Printf( "skipping config.cfg output, no keys bound\n" );
		return;
	}

	bSetFileToReadOnly = false;
	f = FS_OpenPathID( "config.cfg", "w", "GAMECONFIG" );
	if ( !f && developer.value && FS_FileExists( "../goldsrc/dev_build_all.bat" ) )
	{
		char nameBuf[4096];
		FS_GetLocalPath( "config.cfg", nameBuf, sizeof( nameBuf ) );
		chmod( nameBuf, S_IRUSR | S_IWUSR );
		f = FS_OpenPathID( "config.cfg", "w", "GAMECONFIG" );
		bSetFileToReadOnly = true;
	}
	if ( !f )
	{
		Con_Printf( "Couldn't write config.cfg.\n" );
		return;
	}

	FS_FPrintf( f, "// This file is overwritten whenever you change your user settings in the game.\n" );
	FS_FPrintf( f, "// Add custom configurations to the file \"userconfig.cfg\".\n\n" );
	FS_FPrintf( f, "unbindall\n" );
	Key_WriteBindings( f );
	Cvar_WriteVariables( f );
	Info_WriteVars( f );
	FS_FPrintf( f, "+mlook\n" );
	FS_FPrintf( f, "+jlook\n" );
	FS_FPrintf( f, "exec controller.cfg\n" );
	FS_FPrintf( f, "exec userconfig.cfg\n" );
	FS_Close( f );

	if ( bSetFileToReadOnly )
	{
		char nameBuf[4096];
		FS_GetLocalPath( "config.cfg", nameBuf, sizeof( nameBuf ) );
		chmod( nameBuf, S_IRUSR );
	}
#endif
}

void Host_WriteCustomConfig( void )
{
	FILE *f;
	kbutton_t *ml, *jl;
	char configname[261];
	char *pchExtension;

	if ( Cmd_Argc() == 1 || !Cmd_Args() || !*Cmd_Args() )
	{
		Con_Printf( "writecfg: writecfg <filename>\n" );
		return;
	}
	snprintf( configname, sizeof( configname ) - 4, "%s", Cmd_Args() );
	if ( !configname[0] || configname[0] == '/' || Q_strstr( configname, ".." ) ||
		 Q_strstr( configname, "\\" ) || Q_strstr( configname, ":" ) || Q_strstr( configname, "./" ) )
	{
		Con_Printf( "skipping writecfg output, invalid filename %s given (invalid characters in filename)\n", configname );
		return;
	}
#ifdef HW_ENGINE
	if ( !host_initialized || cls.state == ca_dedicated )
		return;
	if ( Key_CountBindings() <= 1 )
	{
		Con_Printf( "skipping config.cfg output, no keys bound\n" );
		return;
	}
	COM_DefaultExtension( configname, ".cfg" );
	pchExtension = COM_LastFileExtension( configname );
	if ( Q_stricmp( pchExtension, "cfg" ) )
	{
		Con_Printf( "skipping writecfg output, invalid filename %s given (wrong file extension, must be .cfg)\n", configname );
		return;
	}
	if ( !Q_stricmp( configname, "config.cfg" ) ||
		 !Q_stricmp( configname, "autoexec.cfg" ) ||
		 !Q_stricmp( configname, "listenserver.cfg" ) ||
		 !Q_stricmp( configname, "server.cfg" ) ||
		 !Q_stricmp( configname, "userconfig.cfg" ) ||
		 !Q_stricmp( configname, "language.cfg" ) ||
		 !Q_stricmp( configname, "violence.cfg" ) ||
		 !Q_stricmp( configname, "banned.cfg" ) ||
		 !Q_stricmp( configname, "listip.cfg" ) ||
		 !Q_stricmp( configname, "skill.cfg" ) ||
		 !Q_stricmp( configname, "game.cfg" ) ||
		 !Q_stricmp( configname, "joystick.cfg" ) ||
		 Q_striprefix( configname, "hw/" ) )
	{
		Con_Printf( "skipping writecfg output, invalid filename %s given\n", configname );
		return;
	}
	f = FS_OpenPathID( configname, "w", "GAMECONFIG" );
	if ( !f )
	{
		Con_Printf( "Couldn't write %s.\n", configname );
		return;
	}
	FS_FPrintf( f, "unbindall\n" );
	Key_WriteBindings( f );
	Cvar_WriteVariables( f );
	Info_WriteVars( f );
	ml = ClientDLL_FindKey( "in_mlook" );
	jl = ClientDLL_FindKey( "in_jlook" );
	if ( ml && ( ml->state & 1 ) )
		FS_FPrintf( f, "+mlook\n" );
	if ( jl && ( jl->state & 1 ) )
		FS_FPrintf( f, "+jlook\n" );
	FS_Close( f );
	Con_Printf( "%s successfully created!\n", configname );
#endif
}

void SV_ClientPrintf( char *fmt, ... )
{
	va_list argptr;
	char string[1024];
	if ( host_client->fakeclient )
		return;
	va_start( argptr, fmt );
	vsnprintf( string, sizeof( string ), fmt, argptr );
	va_end( argptr );
	MSG_WriteByte( &host_client->netchan.message, svc_print );
	MSG_WriteString( &host_client->netchan.message, string );
}

void SV_BroadcastPrintf( char *fmt, ... )
{
	va_list argptr;
	char string[1024];
	int i;

	va_start( argptr, fmt );
	vsnprintf( string, sizeof( string ), fmt, argptr );
	va_end( argptr );
	for ( i = 0; i < svs.maxclients; i++ )
	{
		if ( ( !svs.clients[i].active && !svs.clients[i].spawned ) || svs.clients[i].fakeclient )
			continue;
		MSG_WriteByte( &svs.clients[i].netchan.message, svc_print );
		MSG_WriteString( &svs.clients[i].netchan.message, string );
	}
	Con_DPrintf( "%s", string );
}

void Host_ClientCommands( char *fmt, ... )
{
	va_list argptr;
	char string[1024];
	if ( host_client->fakeclient )
		return;
	va_start( argptr, fmt );
	vsnprintf( string, sizeof( string ), fmt, argptr );
	va_end( argptr );
	string[sizeof( string ) - 1] = 0;
	MSG_WriteByte( &host_client->netchan.message, svc_stufftext );
	MSG_WriteString( &host_client->netchan.message, string );
}

void SV_DropClient( client_t *cl, qboolean crash, char *fmt, ... )
{
	int i = 0;
	byte final[512];
	float connection_time;
	va_list argptr;
	char string[1024];

	va_start( argptr, fmt );
	vsnprintf( string, sizeof( string ), fmt, argptr );
	va_end( argptr );

	if ( !crash )
	{
		if ( !cl->fakeclient )
		{
			MSG_WriteByte( &cl->netchan.message, svc_disconnect );
			MSG_WriteString( &cl->netchan.message, string );
			final[0] = svc_disconnect;
			strncpy( (char *)final + 1, string, strlen( string ) + 1 < sizeof( final ) ? strlen( string ) + 1 : sizeof( final ) - 1 );
			final[sizeof( final ) - 1] = 0;
			i = ( strlen( string ) + 1 < sizeof( final ) ? strlen( string ) + 1 : sizeof( final ) - 1 ) + 1;
		}
		if ( cl->edict && cl->spawned )
			gEntityInterface.pfnClientDisconnect( cl->edict );

		Sys_Printf( "Dropped %s from server\nReason:  %s\n", cl->name, string );
		if ( !cl->fakeclient )
			Netchan_Transmit( &cl->netchan, i, final );
	}

	connection_time = realtime - cl->netchan.connect_time;
	if ( connection_time > 60 )
	{
		svs.stats.num_sessions++;
		svs.stats.cumulative_sessiontime += connection_time;
	}
	NET_CheckCleanupFakeIPConnection( cl->netchan.sock, &cl->netchan.remote_address );
	Netchan_Clear( &cl->netchan );
	Steam_NotifyClientDisconnect( cl );

	cl->active = false;
	cl->fakeclient = false;
	cl->spawned = false;
	cl->proxy = false;
	cl->connection_started = realtime;
	cl->connected = false;
	cl->hasusrmsgs = false;
	cl->fully_connected = false;
	cl->name[0] = 0;
	COM_ClearCustomizationList( &cl->customdata, false );
	cl->edict = NULL;
	Q_memset( cl->userinfo, 0, sizeof( cl->userinfo ) );
	Q_memset( cl->physinfo, 0, sizeof( cl->physinfo ) );
	SV_FullClientUpdate( cl, &sv.reliable_datagram );
	NotifyDedicatedServerUI( "UpdatePlayers" );
}

void Host_ClearClients( qboolean bFramesOnly )
{
	int i, j;
	client_frame_t *frame;

	for ( i = 0, host_client = svs.clients; i < svs.maxclients; i++, host_client++ )
	{
		if ( host_client->frames )
		{
			for ( j = 0; j < SV_UPDATE_BACKUP; j++ )
			{
				frame = &host_client->frames[j];
				SV_ClearPacketEntities( frame );
				frame->senttime = 0;
				frame->ping_time = -1;
			}
		}
		if ( host_client->netchan.remote_address.type != NA_UNUSED )
		{
			netadr_t save = host_client->netchan.remote_address;
			Q_memset( &host_client->netchan, 0, sizeof( host_client->netchan ) );
			Netchan_Setup( NS_SERVER, &host_client->netchan, save, host_client - svs.clients,
				&host_client, (qboolean (*)( void * ))SV_GetFragmentSize );
		}
		COM_ClearCustomizationList( &host_client->customdata, false );
	}

	if ( !bFramesOnly )
	{
		for ( i = 0, host_client = svs.clients; i < svs.maxclientslimit; i++, host_client++ )
			SV_ClearFrames( &host_client->frames );
		Q_memset( svs.clients, 0, sizeof( client_t ) * svs.maxclientslimit );
		SV_AllocClientFrames();
	}
}

void Host_ShutdownServer( qboolean crash )
{
	int i;
	if ( !sv.active )
		return;

	SV_ServerShutdown();
	sv.active = false;
	NET_ClearLagData( true, true );

	for ( i = 0, host_client = svs.clients; i < svs.maxclients; i++, host_client++ )
	{
		if ( host_client->active || host_client->connected )
			SV_DropClient( host_client, crash, "Server shutting down" );
	}
	CL_Disconnect();
	SV_ClearEntities();
	SV_ClearCaches();
	FreeAllEntPrivateData();
	Q_memset( &sv, 0, sizeof( sv ) );
	CL_ClearClientState();
	SV_ClearClientStates();
	Host_ClearClients( false );

	for ( i = 0, host_client = svs.clients; i < svs.maxclientslimit; i++, host_client++ )
		SV_ClearFrames( &host_client->frames );
	Q_memset( svs.clients, 0, sizeof( client_t ) * svs.maxclientslimit );

	HPAK_FlushHostQueue();
	Steam_Shutdown();
	Log_Printf( "Server shutdown\n" );
	Log_Close();
	Steam_UpdateRichPresence();
}

void SV_ClearClientStates( void )
{
	int i;
	client_t *cl;
	for ( i = 0, cl = svs.clients; i < svs.maxclients; i++, cl++ )
	{
		COM_ClearCustomizationList( &cl->customdata, false );
		SV_ClearResourceLists( cl );
	}
}

void Host_CheckDyanmicStructures( void )
{
	int i;
	client_t *cl;

	if ( !svs.clients )
		return;

	for ( i = 0, cl = svs.clients; i < svs.maxclientslimit && cl; i++, cl++ )
	{
		if ( cl->frames )
			SV_ClearFrames( &cl->frames );
	}
}

void Host_ClearMemory( qboolean bQuiet )
{
	CM_FreePAS();
	SV_ClearEntities();
	if ( !bQuiet )
		Con_DPrintf( "Clearing memory\n" );
	D_FlushCaches();
	Mod_ClearAll();
	if ( host_hunklevel )
	{
		Host_CheckDyanmicStructures();
		Hunk_FreeToLowMark( host_hunklevel );
	}
	cls.signon = 0;
	SV_ClearCaches();
	Q_memset( &sv, 0, sizeof( sv ) );
	CL_ClearClientState();
	SV_ClearClientStates();
}

qboolean Host_FilterTime( float time )
{
	float fps;

	if ( host_framerate.value > 0 )
	{
		if ( Host_IsSinglePlayerGame() || cls.demoplayback )
		{
			host_frametime = host_framerate.value * sys_timescale.value;
			realtime += host_frametime;
			return true;
		}
	}

	realtime += time * sys_timescale.value;
	if ( !g_bIsDedicatedServer )
	{
		fps = fps_max.value;

#ifdef HW_ENGINE
		if ( !sv.active && cls.state != ca_active && cls.state != ca_disconnected )
#else
		// The repeated dedicated-server check is inferred and folds away in Scout.
		if ( !sv.active &&
			 cls.state != ca_active && cls.state != ca_disconnected &&
			 !g_bIsDedicatedServer )
#endif
			fps = 31;

		if ( fps < 0.5 )
			fps = 0.5;
#ifndef HW_ENGINE
		else
#endif
		if ( !fps_override.value )
		{
			if ( fps > 100 )
				fps = 100;
		}
		if ( cl.maxclients > 1 )
		{
			if ( fps < 20 )
				fps = 20;
		}

#ifdef HW_ENGINE
		if ( gl_vsync.value && !fps_override.value )
			fps = 100;
#endif

		if ( !cls.timedemo && realtime - oldrealtime < sys_timescale.value / ( fps + 0.5 ) )
			return false;
	}
	else
	{
		static int command_line_ticrate = -1;
		if ( command_line_ticrate == -1 )
			command_line_ticrate = COM_CheckParm( "-sys_ticrate" );
		if ( command_line_ticrate > 0 )
			fps = atof( com_argv[command_line_ticrate + 1] );
		else
			fps = sys_ticrate.value;
		if ( fps > 0 && realtime - oldrealtime < 1.0 / ( fps + 1.0 ) )
			return false;
	}

	host_frametime = realtime - oldrealtime;
	oldrealtime = realtime;
	if ( host_frametime > 0.25 )
		host_frametime = 0.25;
	return true;
}

qboolean Master_IsLanGame( void )
{
	return sv_lan.value != 0;
}

void Master_Heartbeat_f( void )
{
}

static double rolling_fps;

void Host_ComputeFPS( double frametime )
{
	rolling_fps = 0.6 * rolling_fps + 0.4 * frametime;
}

void Host_GetHostInfo( float *fps, int *nActive, int *unused, int *nMaxPlayers, char *pszMap )
{
	int clients = 0;
	if ( rolling_fps <= 0 )
	{
		rolling_fps = 0;
		*fps = 0;
	}
	else
		*fps = 1.0 / (float)rolling_fps;
	SV_CountPlayers( &clients );
	*nActive = clients;
	if ( unused )
		*unused = 0;
	if ( pszMap )
	{
		if ( sv.name && sv.name[0] )
			Q_strcpy( pszMap, sv.name );
		else
			*pszMap = 0;
	}
	*nMaxPlayers = svs.maxclients;
}

void Host_Speeds( double *time )
{
	float pass1, pass2, pass3, pass4, pass5;
	double frameTime, fps;

	pass1 = ( time[1] - time[0] ) * 1000;
	pass2 = ( time[2] - time[1] ) * 1000;
	pass3 = ( time[3] - time[2] ) * 1000;
	pass4 = ( time[4] - time[3] ) * 1000;
	pass5 = ( time[5] - time[4] ) * 1000;
	frameTime = ( pass1 + pass2 + pass3 + pass4 + pass5 ) / 1000.0;
	if ( frameTime < 0.0001 )
		fps = 999;
	else
		fps = 1.0 / frameTime;

	if ( host_speeds.value )
	{
		int ent_count = 0;
		int i;

		for ( i = 0; i < sv.num_edicts; i++ )
		{
			if ( sv.edicts[i].free )
				continue;
			ent_count++;
		}
		Con_Printf( "%3i fps -- host(%3.0f) sv(%3.0f) cl(%3.0f) gfx(%3.0f) snd(%3.0f) ents(%d)\n",
			(int)fps, pass1, pass2, pass3, pass4, pass5, ent_count );
	}
#ifdef HW_ENGINE
	if ( cl_gamegauge.value )
		CL_GGSpeeds( time[3] );
#endif
}

#ifndef HW_ENGINE
extern qboolean gfBackground;
#endif

void Host_UpdateScreen( void )
{
	if ( gfBackground )
		return;
	SCR_UpdateScreen();
	if ( cl_inmovie && !scr_con_current )
		VID_WriteBuffer( NULL );
}

#ifdef HW_ENGINE
void CL_AddVoiceToDatagram( qboolean bFinal )
{
	char uchVoiceData[2048];
	int nDataLength;
	sizebuf_t *pBuf;

	if ( cls.state != ca_active || !Voice_IsRecording() )
		return;

	nDataLength = Voice_GetCompressedData( uchVoiceData, sizeof( uchVoiceData ), bFinal );
	pBuf = &cls.datagram;
	if ( nDataLength && nDataLength + 3 + pBuf->cursize < pBuf->maxsize )
	{
		MSG_WriteByte( pBuf, 8 ); // clc_voicedata
		MSG_WriteShort( pBuf, (short)nDataLength );
		MSG_WriteBuf( pBuf, nDataLength, uchVoiceData );
	}
}

void CL_VoiceIdle( void )
{
	Voice_Idle( host_frametime );
}
#endif

void Host_UpdateSounds( void )
{
	if ( !gfBackground )
	{
#ifdef HW_ENGINE
		if ( cls.signon == 2 )
		{
			vec3_t vSoundForward, vSoundRight, vSoundUp;
			AngleVectors( r_playerViewportAngles, vSoundForward, vSoundRight, vSoundUp );
			S_Update( r_soundOrigin, vSoundForward, vSoundRight, vSoundUp );
		}
		else
			S_Update( vec3_origin, vec3_origin, vec3_origin, vec3_origin );
#endif
		S_PrintStats();
	}
}

void Host_CheckConnectionFailure( void )
{
	static int frames = 5;

	if ( cls.state == ca_disconnected
#ifdef HW_ENGINE
		&& !scr_connectmsg.string[0]
#endif
	)
	{
		if ( ( giSubState & 4 ) || !console.value )
		{
			if ( frames-- > 0 )
				return;
			giActive = DLL_PAUSED;
		}
	}
	frames = 5;
}

void _Host_Frame( float time )
{
	static double host_times[6];

	if ( setjmp( host_enddemo ) )
		return;
	if ( !Host_FilterTime( time ) )
		return;

	SystemWrapper_RunFrame( host_frametime );
	if ( g_modfuncs.m_pfnFrameBegin )
		g_modfuncs.m_pfnFrameBegin();
	Host_ComputeFPS( host_frametime );
	R_SetStackBase();
	CL_CheckClientState();
	Cbuf_Execute();
	ClientDLL_UpdateClientData();

	if ( sv.active )
		CL_Move();

	host_times[1] = Sys_FloatTime();
	SV_Frame();
	host_times[2] = Sys_FloatTime();
	SV_CheckForRcon();

	if ( !sv.active )
		CL_Move();

	ClientDLL_Frame( host_frametime );
	CL_SetLastUpdate();
	CL_ReadPackets();
	CL_RedoPrediction();
	CL_VoiceIdle();
	CL_EmitEntities();
	CL_CheckForResend();
	while ( CL_RequestMissingResources() )
		;
	CL_UpdateSoundFade();
	Host_CheckConnectionFailure();
	CL_HTTPUpdate();
	Steam_ClientRunFrame();
	ClientDLL_CAM_Think();
	CL_MoveSpectatorCamera();

	host_times[3] = Sys_FloatTime();
	Host_UpdateScreen();
	host_times[4] = Sys_FloatTime();
	CL_DecayLights();
	Host_UpdateSounds();
	host_times[0] = host_times[5];
	host_times[5] = Sys_FloatTime();

	Host_Speeds( host_times );
	host_framecount++;
	CL_AdjustClock();
	if ( sv_stats.value == 1 )
		Host_UpdateStats();
	if ( host_killtime.value && sv.time > host_killtime.value )
		Host_Quit_f();
}

extern int g_iQuitCommandIssued;

int Host_Frame( float time, int iState, int *stateInfo )
{
	double time1, time2;

	if ( setjmp( host_abortserver ) )
		return giActive;

	if ( giActive != DLL_CLOSE || !g_iQuitCommandIssued )
		giActive = iState;
	*stateInfo = 0;

	if ( host_profile.value )
		time1 = Sys_FloatTime();

	_Host_Frame( time );
	if ( host_profile.value )
		time2 = Sys_FloatTime();

	if ( giStateInfo )
	{
		*stateInfo = giStateInfo;
		giStateInfo = 0;
		Cbuf_Execute();
	}

	if ( host_profile.value )
	{
		static double timetotal;
		static int timecount;
		int i, c, m;

		timetotal += time2 - time1;
		timecount++;
		if ( timecount < 1000 )
			return giActive;
		m = timetotal * 1000 / timecount;
		timecount = 0;
		timetotal = 0;
		c = 0;
		for ( i = 0; i < svs.maxclients; i++ )
		{
			if ( svs.clients[i].active )
				c++;
		}
		Con_Printf( "host_profile: %2i clients %2i msec\n", c, m );
	}
	return giActive;
}

extern bool bLowViolenceBuild;

void CheckGore( void )
{
	char szSubKey[128];
	int nBufferLen;

	char szBuffer[128];
	qboolean bGore = false;

	Q_memset( szBuffer, 0, sizeof( szBuffer ) );
	bGore = !bLowViolenceBuild;
	if ( !bGore )
	{
		Cvar_SetValue( "violence_hblood", 0 );
		Cvar_SetValue( "violence_hgibs", 0 );
		Cvar_SetValue( "violence_ablood", 0 );
		Cvar_SetValue( "violence_agibs", 0 );
	}
	else
	{
		Cvar_SetValue( "violence_hblood", 1 );
		Cvar_SetValue( "violence_hgibs", 1 );
		Cvar_SetValue( "violence_ablood", 1 );
		Cvar_SetValue( "violence_agibs", 1 );
	}
}

qboolean Host_IsSinglePlayerGame( void )
{
	return Host_GetMaxClients() == 1;
}

int Host_GetMaxClients( void )
{
	if ( !sv.active )
		return cl.maxclients;
	return svs.maxclients;
}

qboolean Host_IsServerActive( void )
{
	return sv.active;
}

void Host_Version( void )
{
	char szFileName[260], *buffer;
	char *pbuf, *pstart;
	int gotKeys = 0;
	int bufsize;
	FileHandle_t fp;

	Q_strcpy( gpszVersionString, "1.0.1.4" );
	Q_strcpy( gpszProductString, "valve" );
	sprintf( szFileName, "steam.inf" );
	fp = FS_Open( szFileName, "r" );
	if ( fp )
	{
		bufsize = FS_Size( fp );
		buffer = Mem_Malloc( bufsize + 1 );
		FS_Read( buffer, bufsize, 1, fp );
		FS_Close( fp );
		buffer[bufsize] = 0;
		pstart = pbuf = buffer;
		while ( ( pbuf = COM_Parse( pbuf ) ) && Q_strlen( com_token ) > 0 && gotKeys < 2 )
		{
			if ( !Q_strnicmp( com_token, "PatchVersion=", Q_strlen( "PatchVersion=" ) ) )
			{
				Q_strncpy( gpszVersionString, com_token + Q_strlen( "PatchVersion=" ), sizeof( gpszVersionString ) - 1 );
				gpszVersionString[sizeof( gpszVersionString ) - 1] = 0;
				if ( COM_CheckParm( "-steam" ) )
				{
					char szSteamVersionId[32];
					FS_GetInterfaceVersion( szSteamVersionId, sizeof( szSteamVersionId ) - 1 );
					snprintf( gpszVersionString, sizeof( gpszVersionString ), "%s/%s",
						com_token + Q_strlen( "PatchVersion=" ), szSteamVersionId );
					gpszVersionString[sizeof( gpszVersionString ) - 1] = 0;
				}
				gotKeys++;
			}
			else if ( !Q_strnicmp( com_token, "ProductName=", Q_strlen( "ProductName=" ) ) )
			{
				Q_strncpy( gpszProductString, com_token + Q_strlen( "ProductName=" ), sizeof( gpszProductString ) - 1 );
				gpszProductString[sizeof( gpszProductString ) - 1] = 0;
				gotKeys++;
			}
		}
		if ( pstart )
			Mem_Free( pstart );
	}

	if ( cls.state != ca_dedicated )
	{
		Con_DPrintf( "Protocol version %i\nExe version %s (%s)\n", PROTOCOL_VERSION, gpszVersionString, gpszProductString );
		Con_DPrintf( "Exe build: " ENGINE_BUILD_TIME " " ENGINE_BUILD_DATE " (%i)\n", build_number() );
	}
	else
	{
		Con_Printf( "Protocol version %i\nExe version %s (%s)\n", PROTOCOL_VERSION, gpszVersionString, gpszProductString );
		Con_Printf( "Exe build: " ENGINE_BUILD_TIME " " ENGINE_BUILD_DATE " (%i)\n", build_number() );
	}
}

const char *g_InGameAdsAllowed[3] = { "cstrike", "czero", "cstrike_beta" };

#ifdef HW_ENGINE
void PM_Init( playermove_t *ppm );
#else
extern cvar_t suitvolume;
#endif

int Host_Init( quakeparms_t *parms )
{
	char versionString[256];

	srand( time( NULL ) );
	host_parms = *parms;
	com_argc = parms->argc;
	com_argv = parms->argv;
	realtime = 0;
	Memory_Init( parms->membase, parms->memsize );
	Voice_RegisterCvars();
	Cvar_RegisterVariable( &console );
	if ( COM_CheckParm( "-console" ) || COM_CheckParm( "-toconsole" ) || COM_CheckParm( "-dev" ) )
		Cvar_DirectSet( &console, "1.0" );
	Host_InitLocal();
	if ( COM_CheckParm( "-dev" ) )
		Cvar_SetValue( "developer", 1 );

	Cbuf_Init();
	Cmd_Init();
	Cvar_Init();
	Cvar_CmdInit();
	V_Init();
	Chase_Init();
	COM_Init( parms->basedir );
	Host_ClearSaveDirectory();
	HPAK_Init();
	W_LoadWadFile( "gfx.wad" );
	W_LoadWadFile( "fonts.wad" );
	Key_Init();
	Con_Init();
	Decal_Init();
	Mod_Init();
	NET_Init();
	Netchan_Init();
	DELTA_Init();
	SV_Init();
	SystemWrapper_Init();
	Host_Version();

	snprintf( versionString, sizeof( versionString ), "%s,%i,%i", gpszVersionString, PROTOCOL_VERSION, build_number() );
	Cvar_Set( "sv_version", versionString );
	Con_DPrintf( "%4.1f Mb heap\n", parms->memsize / ( 1024.0 * 1024.0 ) );
	R_InitTextures();
	HPAK_CheckIntegrity( "custom" );
	Q_memset( &g_module, 0, sizeof( g_module ) );

	if ( cls.state != ca_dedicated )
	{
		int i;
		char *disk_basepal = (char *)COM_LoadHunkFile( "gfx/palette.lmp" );
		if ( !disk_basepal )
			Sys_Error( "Host_Init: Couldn't load gfx/palette.lmp" );
		host_basepal = Hunk_AllocName( 256 * 4 * sizeof( word ), "palette.lmp" );
		for ( i = 0; i < 256; i++ )
		{
			host_basepal[4 * i] = disk_basepal[3 * i + 2];
			host_basepal[4 * i + 1] = disk_basepal[3 * i + 1];
			host_basepal[4 * i + 2] = disk_basepal[3 * i];
			host_basepal[4 * i + 3] = 0;
		}

#ifdef HW_ENGINE
#ifndef SW_ENGINE
		void GL_Init( void );
		GL_Init();
#endif
		PM_Init( &g_clmove );
#endif
		CL_InitEventSystem();
		ClientDLL_Init();
#ifdef HW_ENGINE
		VGui_Startup();
#endif
		if ( !VID_Init( host_basepal ) )
		{
#ifdef HW_ENGINE
			VGui_Shutdown();
#endif
			return 0;
		}
		Draw_Init();
		SCR_Init();
		R_Init();
#ifdef HW_ENGINE
		S_Init();
		CDAudio_Init();
		Voice_Init( "voice_speex", 1 );
		DemoPlayer_Init();
#endif
		CL_Init();
	}
	else
		Cvar_RegisterVariable( &suitvolume );

	Cbuf_InsertText( "exec controller.cfg\n" );
	Cbuf_InsertText( "exec valve.rc\n" );
#if defined(HW_ENGINE) && !defined(SW_ENGINE)
	if ( cls.state != ca_dedicated )
		GL_Config();
#endif
	Hunk_AllocName( 0, "-HOST_HUNKLEVEL-" );
	host_hunklevel = Hunk_LowMark();
	giActive = DLL_ACTIVE;
	scr_skipupdate = false;
	CheckGore();
	host_initialized = true;

#ifdef HW_ENGINE
	void Steam_ProcessInsecureLaunchParameters();
#else
	void Steam_ProcessInsecureLaunchParameters( void );
#endif
	Steam_ProcessInsecureLaunchParameters();
	return 1;
}

void Host_Shutdown( void )
{
	static qboolean isdown;
	int i;
	client_t *pclient;

	if ( isdown )
	{
		printf( "recursive shutdown\n" );
		return;
	}
	isdown = true;
	if ( host_initialized )
		Host_WriteConfiguration();
	SV_ServerShutdown();
#ifdef HW_ENGINE
	Voice_Deinit();
#endif
	host_initialized = false;
#ifdef HW_ENGINE
	CDAudio_Shutdown();
	VGui_Shutdown();
	if ( cls.state != ca_dedicated )
		ClientDLL_Shutdown();
#endif
	Cmd_RemoveGameCmds();
	Cmd_Shutdown();
	Cvar_Shutdown();
	HPAK_FlushHostQueue();
	SV_DeallocateDynamicData();

	for ( i = 0, pclient = svs.clients; i < svs.maxclientslimit; i++, pclient++ )
	{
		SV_ClearFrames( &pclient->frames );
	}

	SV_Shutdown();
	SystemWrapper_ShutDown();
	NET_Shutdown();
	S_Shutdown();
	Con_Shutdown();
	ReleaseEntityDlls();
	CL_ShutDownClientStatic();
	CM_FreePAS();
	if ( wadpath )
	{
		Mem_Free( wadpath );
		wadpath = NULL;
	}
	if ( cls.state != ca_dedicated )
		Draw_Shutdown();
	Draw_DecalShutdown();
	W_Shutdown();
	Log_Printf( "Server shutdown\n" );
	Log_Close();
	COM_Shutdown();
	CL_Shutdown();
	DELTA_Shutdown();
#ifdef HW_ENGINE
	Key_Shutdown();
#endif
	realtime = 0;
	sv.time = 0;
	cl.time = 0;
}
