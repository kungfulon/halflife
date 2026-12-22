#ifdef HW_ENGINE
#include "engine_common.h"
#include "server_internal.h"
#include "client_api.h"
#include "keys.h"
#include "render.h"
#include "screen.h"
#include "usermsg.h"
#include "info.h"
#include "voice.h"
#define HL_ENGINE_SFX_LAYOUT_ONLY
#include "sound.h"
#undef HL_ENGINE_SFX_LAYOUT_ONLY
#else
#include "engine_shared.h"
#endif
#include "cmd_internal.h"
#include "cvar_internal.h"
#include "host_cmd.h"
#include "buildnum.h"
#include "pmove.h"
#include "r_studioint.h"
#include "vgui_intwrap2.h"
#include "dll_state.h"
#ifdef HW_ENGINE
#ifdef SW_ENGINE
#include "d_iface.h"
#include "r_trans.h"
#else
#include "ivideomode.h"
#endif
#include "winquake.h"

void S_StopAllSounds( qboolean clear );
char *Host_SaveGameDirectory( void );
extern keydest_t key_dest;
void Master_SetMaster_f( void );
void Host_Kick_f( void );
void Host_WriteCustomConfig( void );
void Master_Heartbeat_f( void );
int RegUserMsg( const char *pszName, int iSize );
extern UserMsg *sv_gpNewUserMsgs;
extern UserMsg *sv_gpUserMsgs;
void CL_HudMessage( const char *pMessage );
int DecalListCreate( DECALLIST *pList );
void CD_Command_f( void );
void MP3_Command_f( void );
void CareerAudio_Command_f( void );
void Host_SetHDModels_f( void );
void Host_SetAddonsFolder_f( void );
#endif

#include <ctype.h>
#include <dlfcn.h>
#include <limits.h>
#include <setjmp.h>
#include <sys/sysinfo.h>
#include <time.h>
#include <unistd.h>

void NotifyDedicatedServerUI( const char *message );
#ifndef HW_ENGINE
extern cvar_t sv_cheats;
extern cvar_t sv_newunit;
extern cvar_t sv_skyname;
#endif
void SetCareerAudioState( int state );

typedef void (*SV_SAVEGAMECOMMENT_FUNC)( char *, int );

SV_SAVEGAMECOMMENT_FUNC g_pSaveGameCommentFunc = Host_SavegameComment;
int current_skill;
int gHostSpawnCount = 0;
qboolean noclip_anglehack = false;
CareerStateType g_careerState = CAREER_NONE;
qboolean g_bMajorMapChange = false;
cvar_t voice_recordtofile = { "voice_recordtofile", "0" };
cvar_t voice_inputfromfile = { "voice_inputfromfile", "0" };

TYPEDESCRIPTION gGameHeaderDescription[3] =
{
	DEFINE_FIELD( GAME_HEADER, mapCount, FIELD_INTEGER ),
	DEFINE_ARRAY( GAME_HEADER, mapName, FIELD_CHARACTER, 32 ),
	DEFINE_ARRAY( GAME_HEADER, comment, FIELD_CHARACTER, 80 ),
};

TYPEDESCRIPTION gSaveHeaderDescription[13] =
{
	DEFINE_FIELD( SAVE_HEADER, skillLevel, FIELD_INTEGER ),
	DEFINE_FIELD( SAVE_HEADER, entityCount, FIELD_INTEGER ),
	DEFINE_FIELD( SAVE_HEADER, connectionCount, FIELD_INTEGER ),
	DEFINE_FIELD( SAVE_HEADER, lightStyleCount, FIELD_INTEGER ),
	DEFINE_FIELD( SAVE_HEADER, time, FIELD_TIME ),
	DEFINE_ARRAY( SAVE_HEADER, mapName, FIELD_CHARACTER, 32 ),
	DEFINE_ARRAY( SAVE_HEADER, skyName, FIELD_CHARACTER, 32 ),
	DEFINE_FIELD( SAVE_HEADER, skyColor_r, FIELD_INTEGER ),
	DEFINE_FIELD( SAVE_HEADER, skyColor_g, FIELD_INTEGER ),
	DEFINE_FIELD( SAVE_HEADER, skyColor_b, FIELD_INTEGER ),
	DEFINE_FIELD( SAVE_HEADER, skyVec_x, FIELD_FLOAT ),
	DEFINE_FIELD( SAVE_HEADER, skyVec_y, FIELD_FLOAT ),
	DEFINE_FIELD( SAVE_HEADER, skyVec_z, FIELD_FLOAT ),
};

TYPEDESCRIPTION gAdjacencyDescription[4] =
{
	DEFINE_ARRAY( LEVELLIST, mapName, FIELD_CHARACTER, 32 ),
	DEFINE_ARRAY( LEVELLIST, landmarkName, FIELD_CHARACTER, 32 ),
	DEFINE_FIELD( LEVELLIST, pentLandmark, FIELD_EDICT ),
	DEFINE_FIELD( LEVELLIST, vecLandmarkOrigin, FIELD_VECTOR ),
};

TYPEDESCRIPTION gEntityTableDescription[5] =
{
	DEFINE_FIELD( ENTITYTABLE, id, FIELD_INTEGER ),
	DEFINE_FIELD( ENTITYTABLE, location, FIELD_INTEGER ),
	DEFINE_FIELD( ENTITYTABLE, size, FIELD_INTEGER ),
	DEFINE_FIELD( ENTITYTABLE, flags, FIELD_INTEGER ),
	DEFINE_FIELD( ENTITYTABLE, classname, FIELD_STRING ),
};

TYPEDESCRIPTION gLightstyleDescription[2] =
{
	DEFINE_FIELD( SAVELIGHTSTYLE, index, FIELD_INTEGER ),
	DEFINE_ARRAY( SAVELIGHTSTYLE, style, FIELD_CHARACTER, 64 ),
};
cvar_t gHostMap = { "HostMap", "C1A0" };

extern cvar_t pausable;
extern cvar_t sys_timescale;

static double cpuPercent;
static int32 startTime;

void SV_GetPlayerHulls( void )
{
	int i, iResult;
	for ( i = 0; i < 4; i++ )
	{
		iResult = gEntityInterface.pfnGetHullBounds( i, player_mins[i], player_maxs[i] );
		if ( !iResult )
			break;
	}
}

void Host_InitializeGameDLL( void )
{
	char szInsecure[10] = { '-', 'i', 'n', 's', 'e', 'c', 'u', 'r', 'e', 0 };

	Cbuf_Execute();
	NET_Config( svs.maxclients > 1 );
	if ( svs.dll_initialized )
	{
		Con_DPrintf( "Sys_InitializeGameDLL called twice, skipping second call\n" );
		return;
	}

	svs.dll_initialized = true;
	LoadEntityDLLs( host_parms.basedir );
	gEntityInterface.pfnGameInit();
	gEntityInterface.pfnPM_Init( &g_svmove );
	gEntityInterface.pfnRegisterEncoders();
	SV_InitEncoders();
	SV_GetPlayerHulls();
	SV_CheckBlendingInterface();
	SV_CheckSaveGameCommentInterface();
	Cbuf_Execute();
}

void Host_Motd_f( void )
{
	char *pchExtension;
	int length;
	FileHandle_t pFile;
	if ( motdfile.string[0] == '/' || Q_strstr( motdfile.string, ":" ) ||
		Q_strstr( motdfile.string, ".." ) || Q_strstr( motdfile.string, "\\" ) )
	{
		Con_Printf( "Unable to open %s (contains illegal characters)\n", motdfile.string );
		return;
	}

	pchExtension = COM_LastFileExtension( motdfile.string );
	if ( Q_stricmp( pchExtension, "txt" ) )
	{
		Con_Printf( "Invalid motdfile name %s (wrong file extension, must be .txt)\n", motdfile.string );
		return;
	}

	pFile = FS_Open( motdfile.string, "rb" );
	if ( !pFile )
	{
		Con_Printf( "Unable to open %s\n", motdfile.string );
		return;
	}
	length = FS_Size( pFile );
	if ( length )
	{
		char *pFileList = malloc( length + 1 );
		if ( pFileList )
		{
			char *next, *now;
			FS_Read( pFileList, length, 1, pFile );
			pFileList[length] = 0;
			Con_Printf( "motd:" );
			now = pFileList;
			while ( ( next = strchr( now, '\n' ) ) != NULL )
			{
				*next++ = 0;
				Con_Printf( "%s\n", now );
				now = next;
			}
			if ( now )
				Con_Printf( "%s\n", now );
			free( pFileList );
		}
	}
	FS_Close( pFile );
}

void Host_Motd_Write_f( void )
{
	char *pchExtension;

	if ( !sv.active )
		return;

	if ( cmd_source != src_command )
	{
		return;
	}

	// The repeated active-server check is inferred and folds away in Scout.
	if ( cls.state != ca_dedicated || !sv.active )
		return;

	if ( Cmd_Argc() <= 1 )
	{
		Con_Printf( "No message provided\n" );
		return;
	}

	pchExtension = COM_LastFileExtension( motdfile.string );
	if ( IsSafeFileToDownload( motdfile.string ) && !Q_stricmp( pchExtension, "txt" ) )
	{
		char newFile[2048];
		unsigned int i;
		FileHandle_t pFile = FS_Open( motdfile.string, "wb+" );
		if ( !pFile )
		{
			Con_Printf( "Unable to open %s\n", motdfile.string );
			return;
		}

		Q_strncpy( newFile, Cmd_Args(), sizeof( newFile ) );
		for ( i = 0; i < strlen( newFile ); i++ )
		{
			if ( newFile[i] == '\\' && newFile[i+1] == 'n' )
			{
				newFile[i] = '\n';
				strcpy( &newFile[i+1], &newFile[i+2] );
			}
		}
		FS_Write( newFile, strlen( newFile ), 1, pFile );
		FS_Close( pFile );
		Con_Printf( "Done.\n" );
	}
	else
		Con_Printf( "Invalid motdfile name (%s)\n", motdfile.string );
}

long Host_GetStartTime()
{
	return startTime;
}

void Host_UpdateStats( void )
{
	static float last;

	if ( !startTime )
		startTime = Sys_FloatTime();

	if ( Sys_FloatTime() > last + 1.0 )
	{
		static int32 lastrunticks, lastcputicks;
		static float lastAvg;

		struct sysinfo infos;
		int32 dummy;
		int length;
		char statFile[4096];
		int32 now, ctime, stime, start_time;
		FILE *pFile;
		int32 runticks, cputicks;

		now = time( NULL );
		snprintf( statFile, sizeof( statFile ), "/proc/%i/stat", getpid() );
		pFile = fopen( statFile, "r" );
		if ( !pFile )
			goto end;

		sysinfo( &infos );
		// The server reads fields 14, 15 and 21 as 32-bit tick counts.
		length = fscanf( pFile,
			"%d %s %c %d %d %d %d %d %lu %lu \t\t\t"
			"%lu %lu %lu %ld %ld %ld %ld %ld %ld %lu \t\t\t"
			"%lu %ld %lu %lu %lu %lu %lu %lu %lu %lu \t\t\t"
			"%lu %lu %lu %lu %lu %lu",
			&dummy, statFile, (char *)&dummy, &dummy, &dummy, &dummy, &dummy, &dummy,
			(unsigned long *)&dummy, (unsigned long *)&dummy,
			(unsigned long *)&dummy, (unsigned long *)&dummy, (unsigned long *)&dummy,
			(long *)&ctime, (long *)&stime, (long *)&dummy, (long *)&dummy,
			(long *)&dummy, (long *)&dummy, (unsigned long *)&dummy,
			(unsigned long *)&start_time, (long *)&dummy,
			(unsigned long *)&dummy, (unsigned long *)&dummy, (unsigned long *)&dummy, (unsigned long *)&dummy,
			(unsigned long *)&dummy, (unsigned long *)&dummy, (unsigned long *)&dummy, (unsigned long *)&dummy,
			(unsigned long *)&dummy, (unsigned long *)&dummy, (unsigned long *)&dummy, (unsigned long *)&dummy,
			(unsigned long *)&dummy, (unsigned long *)&dummy );
		(void)length;
		fclose( pFile );

		runticks = infos.uptime * 100 - start_time;
		cputicks = stime + ctime;
		if ( !lastcputicks )
			lastcputicks = cputicks;
		if ( !lastrunticks )
			lastrunticks = runticks;
		else
			cpuPercent = (double)( cputicks - lastcputicks ) / ( runticks - lastrunticks );

		if ( Sys_FloatTime() > lastAvg + 5.0 )
		{
			lastcputicks = cputicks;
			lastrunticks = runticks;
			lastAvg = Sys_FloatTime();
		}

		if ( cpuPercent > 0.999 )
			cpuPercent = 0.999;
		if ( cpuPercent < 0.0 )
			cpuPercent = 0.0;

end:
		last = Sys_FloatTime();
	}
}

extern int g_userid;

void GetStatsString( char *buf, int bufSize )
{
	float avgIn = 0, avgOut = 0;
	int i, players = 0;
	for ( i = 0, host_client = svs.clients; i < svs.maxclients; i++, host_client++ )
	{
		if ( !host_client->active && !host_client->connected && !host_client->spawned )
			continue;
		if ( host_client->fakeclient )
			continue;
		players++;
		avgIn += host_client->netchan.flow[1].avgkbytespersec;
		avgOut += host_client->netchan.flow[0].avgkbytespersec;
	}

	snprintf( buf, bufSize - 1, "%5.2f %5.2f %5.2f %7i %5i %7.2f %7i",
		100.0 * cpuPercent, avgIn, avgOut, (int)( Sys_FloatTime() - startTime ) / 60,
		g_userid - 1, 1.0 / host_frametime, players );
	buf[bufSize - 1] = 0;
}

void Host_Stats_f( void )
{
	char stats[512];
	GetStatsString( stats, sizeof( stats ) );
	Con_Printf( "CPU   In    Out   Uptime  Users   FPS    Players\n%s\n", stats );
}

void Steam_ActivateInputSet( bool bInMenu );
void Steam_UpdateRichPresence( void );
void Steam_SetRichPresenceInfo( const char *pszNiceMapName );
void Steam_SetRichPresenceOverride( const char *pszString );
void Steam_SetRichPresenceGameMode( const char *pszString );
void Steam_ShowOnScreenKeyboard( int fieldX, int fieldY );

void Host_InputSet_Menu_f()
{
	Steam_ActivateInputSet( true );
}

void Host_InputSet_Game_f()
{
	Steam_ActivateInputSet( false );
}

void Host_SetRichPresenceOverride_f()
{
	if ( Cmd_Argc() < 1 )
	{
		Steam_SetRichPresenceOverride( NULL );
		return;
	}

	const char *pszString = Cmd_Argv( 1 );
	Steam_SetRichPresenceOverride( pszString );
}

void Host_SetRichPresenceNiceMap_f()
{
	if ( Cmd_Argc() < 1 )
	{
		Steam_SetRichPresenceInfo( NULL );
		return;
	}

	const char *pszNiceMapName = Cmd_Argv( 1 );
	Steam_SetRichPresenceInfo( pszNiceMapName );
}

void Host_SetRichPresenceGameMode_f()
{
	if ( Cmd_Argc() < 1 )
	{
		Steam_SetRichPresenceGameMode( NULL );
		return;
	}

	const char *pszGameMode = Cmd_Argv( 1 );
	Steam_SetRichPresenceGameMode( pszGameMode );
}

void Host_SetRichPresenceUpdate_f()
{
	Steam_UpdateRichPresence();
}

void Host_ShowOSK_f()
{
	int fieldX = 0, fieldY = 0;
	if ( Cmd_Argc() > 1 )
	{
		fieldX = atoi( Cmd_Argv( 1 ) );
		fieldY = atoi( Cmd_Argv( 2 ) );
	}
	Steam_ShowOnScreenKeyboard( fieldX, fieldY );
}

int g_iQuitCommandIssued = 0;

void Host_Quit_f( void )
{
	if ( Cmd_Argc() == 1 )
	{
		giActive = DLL_CLOSE;
		g_iQuitCommandIssued = 1;
		if ( cls.state != ca_dedicated )
			CL_Disconnect();
		Host_ShutdownServer( false );
		NET_Config( false );
		Sys_Quit();
	}
	else
	{
		giActive = DLL_PAUSED;
		giStateInfo = DLL_QUIT;
	}
}

char *g_pPostRestartCmdLineArgs = NULL;

void Host_Quit_Restart_f( void )
{
	giActive = 5;
	giStateInfo = DLL_QUIT;
	if ( !sv.active && cls.state == ca_active && cls.trueaddress[0] && g_pPostRestartCmdLineArgs )
	{
		strcat( g_pPostRestartCmdLineArgs, " +connect " );
		strcat( g_pPostRestartCmdLineArgs, cls.servername );
	}

	if ( sv.active && svs.maxclients == 1 && cls.state == ca_active && g_pPostRestartCmdLineArgs )
	{
		Cbuf_AddText( "save quick\n" );
		Cbuf_Execute();
		strcat( g_pPostRestartCmdLineArgs, " +load quick" );
	}

	if ( Host_IsServerActive() )
		Host_ShutdownServer( false );
	else if ( cls.state != ca_dedicated )
		CL_Disconnect();
	NET_Config( false );

	void Cache_Force_Flush( void );
	Cache_Force_Flush();
}

void Host_Status_Printf( qboolean conprint, qboolean log, char *fmt, ... )
{
	char string[4096];
	va_list argptr;
	va_start( argptr, fmt );
	vsnprintf( string, sizeof( string ), fmt, argptr );
	va_end( argptr );
	if ( conprint )
		Con_Printf( "%s", string );
	else
		SV_ClientPrintf( "%s", string );
	if ( log )
	{
		char szfile[260];
		snprintf( szfile, sizeof( szfile ), "%s", "status.log" );
		COM_Log( szfile, "%s", string );
	}
}

qboolean Steam_GSBSecure( void );
qboolean Steam_GSBSecurePreference( void );
qboolean Steam_GSBLoggedOn( void );
int GetGameAppID( void );

const char *Steam_GetGSUniverse( void );

void Host_Status_f( void )
{
	client_t *client;
	int seconds, minutes;
	int hltv_slots = 0, hltv_specs = 0, hltv_delay = 0;
	char *val;
	int hours, j, nClients;
	qboolean log = false, conprint;
	qboolean bIsSecure, bWantsToBeSecure, bConnectedToSteam3;
	const char *pchConnectionString = "", *pchSteamUniverse = "";

	if ( cmd_source == src_command )
	{
		if ( !sv.active )
		{
			Cmd_ForwardToServer();
			return;
		}
		conprint = true;
	}
	else
		conprint = false;

	if ( Cmd_Argc() == 2 && !Q_strcasecmp( Cmd_Argv( 1 ), "log" ) )
	{
		char szfile[260];
		snprintf( szfile, sizeof( szfile ), "%s", "status.log" );
		unlink( szfile );
		log = true;
	}

	Host_Status_Printf( conprint, log, "hostname:  %s\n", Cvar_VariableString( "hostname" ) );
	bIsSecure = Steam_GSBSecure();
	bWantsToBeSecure = Steam_GSBSecurePreference();
	bConnectedToSteam3 = Steam_GSBLoggedOn();
	if ( !bIsSecure && bWantsToBeSecure )
	{
		if ( bConnectedToSteam3 )
			pchConnectionString = "(secure mode enabled, connected to Steam3)";
		else
			pchConnectionString = "(secure mode enabled, disconnected from Steam3)";
	}
	if ( sv.active )
		pchSteamUniverse = Steam_GetGSUniverse();
	Host_Status_Printf( conprint, log, "version :  %i/%s %d %s %s%s (%d)\n",
		PROTOCOL_VERSION, gpszVersionString, build_number(), bIsSecure ? "secure" : "insecure",
		pchConnectionString, pchSteamUniverse, GetGameAppID() );
	if ( !noip )
		Host_Status_Printf( conprint, log, "tcp/ip  :  %s\n", NET_AdrToString( net_local_adr ) );
	Host_Status_Printf( conprint, log, "map     :  %s at: %d x, %d y, %d z\n",
		sv.name, (int)r_origin[0], (int)r_origin[1], (int)r_origin[2] );
	SV_CountPlayers( &nClients );
	Host_Status_Printf( conprint, log, "players :  %i active (%i max)\n\n", nClients, svs.maxclients );
	Host_Status_Printf( conprint, log, "#      name userid uniqueid frag time ping loss adr\n" );

	for ( j = 0, client = svs.clients; j < svs.maxclients; j++, client++ )
	{
		if ( !client->active )
			continue;
		seconds = realtime - client->netchan.connect_time;
		minutes = seconds / 60;
		hours = 0;
		if ( minutes )
		{
			seconds -= minutes * 60;
			hours = minutes / 60;
			if ( hours )
				minutes -= hours * 60;
		}

		Host_Status_Printf( conprint, log, "#%2i %8s %i %s", j + 1, va( "\"%s\"", client->name ),
			client->userid, client->fakeclient ? "BOT" : SV_GetClientIDString( client ) );
		if ( client->proxy )
		{
			val = (char *)Info_ValueForKey( client->userinfo, "hspecs" );
			if ( Q_strlen( val ) )
				hltv_specs = Q_atoi( val );
			val = (char *)Info_ValueForKey( client->userinfo, "hslots" );
			if ( Q_strlen( val ) )
				hltv_slots = Q_atoi( val );
			val = (char *)Info_ValueForKey( client->userinfo, "hdelay" );
			if ( Q_strlen( val ) )
				hltv_delay = Q_atoi( val );
			Host_Status_Printf( conprint, log, " hltv:%u/%u delay:%u", hltv_specs, hltv_slots, hltv_delay );
		}
		else
			Host_Status_Printf( conprint, log, " %3i", (int)client->edict->v.frags );

		if ( hours )
			Host_Status_Printf( conprint, log, " %2i:%02i:%02i", hours, minutes, seconds );
		else
			Host_Status_Printf( conprint, log, " %02i:%02i", minutes, seconds );

		if ( !client->proxy )
			Host_Status_Printf( conprint, log, " %4i  %3i", SV_CalcPing( client ), (int)client->packet_loss );
		if ( ( conprint || client->proxy ) && client->netchan.remote_address.type == NA_IP )
			Host_Status_Printf( conprint, log, " %s\n", NET_AdrToString( client->netchan.remote_address ) );
		else
			Host_Status_Printf( conprint, log, "\n" );
	}
	Host_Status_Printf( conprint, log, "%i users\n", nClients );
}

void Host_Status_Formatted_f( void )
{
	client_t *client;
	int seconds, minutes, hours, j, nClients;
	qboolean log = false, conprint;
	qboolean bIsSecure;
	char sz[32];

	if ( cmd_source == src_command )
	{
		if ( !sv.active )
		{
			Cmd_ForwardToServer();
			return;
		}
		conprint = true;
	}
	else
		conprint = false;

	if ( Cmd_Argc() == 2 && !Q_strcasecmp( Cmd_Argv( 1 ), "log" ) )
	{
		char szfile[260];
		snprintf( szfile, sizeof( szfile ), "%s", "status.log" );
		unlink( szfile );
		log = true;
	}

	bIsSecure = Steam_GSBSecure();
	Host_Status_Printf( conprint, log, "hostname:  %s\n", Cvar_VariableString( "hostname" ) );
	Host_Status_Printf( conprint, log, "version :  %i/%s %d %s\n",
		PROTOCOL_VERSION, gpszVersionString, build_number(), bIsSecure ? "secure" : "insecure" );
	if ( !noip )
		Host_Status_Printf( conprint, log, "tcp/ip  :  %s\n", NET_AdrToString( net_local_adr ) );
	Host_Status_Printf( conprint, log, "map     :  %s at: %d x, %d y, %d z\n",
		sv.name, (int)r_origin[0], (int)r_origin[1], (int)r_origin[2] );
	SV_CountPlayers( &nClients );
	Host_Status_Printf( conprint, log, "players :  %i active (%i max)\n\n", nClients, svs.maxclients );
#define STATUS_FORMAT "%-2.2s\t%-9.9s\t%-7.7s\t%-20.20s\t%-4.4s\t%-8.8s\t%-4.4s\t%-4.4s\t%-21.21s\n"
	Host_Status_Printf( conprint, log, STATUS_FORMAT,
		"# ", "name    ", "userid   ", "uniqueid ", "frag", "time    ", "ping", "loss", "adr" );

	for ( j = 0, client = svs.clients; j < svs.maxclients; j++, client++ )
	{
		if ( !client->active )
			continue;
		seconds = realtime - client->netchan.connect_time;
		minutes = seconds / 60;
		hours = 0;
		if ( minutes )
		{
			seconds -= minutes * 60;
			hours = minutes / 60;
			if ( hours )
				minutes -= hours * 60;
		}

		if ( hours )
			snprintf( sz, sizeof( sz ), "%-2i:%02i:%02i", hours, minutes, seconds );
		else
			snprintf( sz, sizeof( sz ), "%02i:%02i", minutes, seconds );

		Host_Status_Printf( conprint, log, STATUS_FORMAT,
			va( "%-2i", j + 1 ), va( "\"%s\"", client->name ), va( "%-7i", client->userid ),
			SV_GetClientIDString( client ), va( "%-4i", (int)client->edict->v.frags ),
			sz, va( "%-4i", SV_CalcPing( client ) ), va( "%-4i", (int)client->packet_loss ),
			conprint ? NET_AdrToString( client->netchan.remote_address ) : "" );
	}
	Host_Status_Printf( conprint, log, "%i users\n", nClients );
#undef STATUS_FORMAT
}

void Host_God_f( void )
{
	if ( cmd_source == src_command )
	{
		Cmd_ForwardToServer();
		return;
	}
	if ( gGlobalVariables.deathmatch || !sv_cheats.value )
		return;
	sv_player->v.flags ^= FL_GODMODE;
	if ( !( sv_player->v.flags & FL_GODMODE ) )
		SV_ClientPrintf( "godmode OFF\n" );
	else
		SV_ClientPrintf( "godmode ON\n" );
}

void Host_Notarget_f( void )
{
	if ( cmd_source == src_command )
	{
		Cmd_ForwardToServer();
		return;
	}
	if ( gGlobalVariables.deathmatch )
		return;
	sv_player->v.flags ^= FL_NOTARGET;
	if ( !( sv_player->v.flags & FL_NOTARGET ) )
		SV_ClientPrintf( "notarget OFF\n" );
	else
		SV_ClientPrintf( "notarget ON\n" );
}

int FindPassableSpace( edict_t *pEdict, vec_t *direction, float step )
{
	int i;
	for ( i = 0; i < 100; i++ )
	{
		VectorMA( pEdict->v.origin, step, direction, pEdict->v.origin );
		if ( !SV_TestEntityPosition( pEdict ) )
		{
			VectorCopy( pEdict->v.origin, pEdict->v.oldorigin );
			return 1;
		}
	}
	return 0;
}

void Host_Noclip_f( void )
{
	if ( cmd_source == src_command )
	{
		Cmd_ForwardToServer();
		return;
	}
	if ( gGlobalVariables.deathmatch || !sv_cheats.value )
		return;
	if ( sv_player->v.movetype != MOVETYPE_NOCLIP )
	{
		noclip_anglehack = true;
		sv_player->v.movetype = MOVETYPE_NOCLIP;
		SV_ClientPrintf( "noclip ON\n" );
	}
	else
	{
		noclip_anglehack = false;
		sv_player->v.movetype = MOVETYPE_WALK;
		VectorCopy( sv_player->v.origin, sv_player->v.oldorigin );
		SV_ClientPrintf( "noclip OFF\n" );
		if ( SV_TestEntityPosition( sv_player ) )
		{
			vec3_t forward, right, up;

			AngleVectors( sv_player->v.v_angle, forward, right, up );
			if ( !FindPassableSpace( sv_player, forward, 1 ) &&
				!FindPassableSpace( sv_player, right, 1 ) &&
				!FindPassableSpace( sv_player, right, -1 ) &&
				!FindPassableSpace( sv_player, up, 1 ) &&
				!FindPassableSpace( sv_player, up, -1 ) &&
				!FindPassableSpace( sv_player, forward, -1 ) )
				Con_DPrintf( "Can't find the world\n" );
			VectorCopy( sv_player->v.oldorigin, sv_player->v.origin );
		}
	}
}

void Host_Fly_f( void )
{
	if ( cmd_source == src_command )
	{
		Cmd_ForwardToServer();
		return;
	}
	if ( gGlobalVariables.deathmatch )
		return;
	if ( sv_player->v.movetype != MOVETYPE_FLY )
	{
		sv_player->v.movetype = MOVETYPE_FLY;
		SV_ClientPrintf( "flymode ON\n" );
	}
	else
	{
		sv_player->v.movetype = MOVETYPE_WALK;
		SV_ClientPrintf( "flymode OFF\n" );
	}
}

void Host_Ping_f( void )
{
	int i;
	client_t *client;
	if ( cmd_source == src_command )
	{
		Cmd_ForwardToServer();
		return;
	}
	SV_ClientPrintf( "Client ping times:\n" );
	for ( i = 0, client = svs.clients; i < svs.maxclients; i++, client++ )
	{
		if ( !client->active )
			continue;
		SV_ClientPrintf( "%4i %s\n", SV_CalcPing( client ), client->name );
	}
}

void Host_Map( qboolean bIsDemo, char *mapstring, char *mapName, qboolean loadGame )
{
	Host_ShutdownServer( false );
	key_dest = key_game;
	SCR_BeginLoadingPlaque( false );
	if ( !loadGame )
	{
		Host_ClearGameState();
		SV_InactivateClients();
		svs.serverflags = 0;
	}

	Q_strncpy( cls.mapstring, mapstring, sizeof( cls.mapstring ) - 1 );
	cls.mapstring[sizeof( cls.mapstring ) - 1] = 0;
	if ( !SV_SpawnServer( bIsDemo, mapName, NULL ) )
		return;
	ContinueLoadingProgressBar( "Server", PROGRESS_SERVER_LOADENTITIES, 0.0 );
	if ( loadGame )
	{
		if ( !LoadGamestate( mapName, 1 ) )
			SV_LoadEntities();
		sv.paused = true;
		sv.loadgame = true;
		SV_ActivateServer( 0 );
	}
	else
	{
		SV_LoadEntities();
		SV_ActivateServer( 1 );
		if ( !sv.active )
			return;
		if ( cls.state != ca_dedicated )
		{
			int i;
			Q_strcpy( cls.spawnparms, "" );
			for ( i = 2; i < Cmd_Argc(); i++ )
			{
				strncat( cls.spawnparms, Cmd_Argv( i ), sizeof( cls.spawnparms ) - strlen( cls.spawnparms ) - 1 );
				strncat( cls.spawnparms, " ", sizeof( cls.spawnparms ) - strlen( cls.spawnparms ) - 1 );
			}
		}
	}

	if ( sv_gpNewUserMsgs )
	{
		if ( !sv_gpUserMsgs )
			sv_gpUserMsgs = sv_gpNewUserMsgs;
		else
		{
			UserMsg *pMsg = sv_gpUserMsgs;
			while ( pMsg->next )
				pMsg = pMsg->next;
			pMsg->next = sv_gpNewUserMsgs;
		}
		sv_gpNewUserMsgs = NULL;
	}
	if ( cls.state != ca_dedicated )
		Cmd_ExecuteString( "connect local", src_command );
	Steam_UpdateRichPresence();
}

void Host_Map_f( void )
{
	int i;
	char mapstring[64], name[64];
	CareerStateType careerState;
	if ( cmd_source != src_command )
	{
		g_careerState = CAREER_NONE;
		return;
	}

	careerState = g_careerState;
	if ( Cmd_Argc() > 1 && Q_strlen( Cmd_Args() ) > (int)sizeof( mapstring ) - 10 )
	{
		Con_Printf( "map change failed: command string is too long.\n" );
		g_careerState = CAREER_NONE;
		return;
	}
	if ( Cmd_Argc() < 2 )
	{
		Con_Printf( "map <levelname> : changes server to specified map\n" );
		g_careerState = CAREER_NONE;
		return;
	}

	CL_Disconnect();
	if ( careerState == CAREER_LOADING )
		g_careerState = CAREER_LOADING;
	if ( COM_CheckParm( "-steam" ) && PF_IsDedicatedServer() )
		g_bMajorMapChange = true;
	FS_LogLevelLoadStarted( "Map_Common" );

	mapstring[0] = 0;
	for ( i = 0; i < Cmd_Argc(); i++ )
	{
		strncat( mapstring, Cmd_Argv( i ), sizeof( mapstring ) - strlen( mapstring ) - 2 );
		strncat( mapstring, " ", sizeof( mapstring ) - strlen( mapstring ) - 2 );
	}
	Q_strcat( mapstring, "\n" );
	Q_strncpy( name, Cmd_Argv( 1 ), sizeof( name ) - 1 );
	name[sizeof( name ) - 1] = 0;

	if ( !svs.dll_initialized )
		Host_InitializeGameDLL();
	i = Q_strlen( name );
	if ( i > 4 && !Q_strcasecmp( name + i - 4, ".bsp" ) )
		name[i - 4] = 0;

	FS_LogLevelLoadStarted( name );
#ifdef HW_ENGINE
	VGuiWrap2_LoadingStarted( "level", name );
#endif
	SCR_UpdateScreen();
	SCR_UpdateScreen();
	if ( !PF_IsMapValid_I( name ) )
	{
		Con_Printf( "map change failed: '%s' not found on server.\n", name );
		if ( COM_CheckParm( "-steam" ) && PF_IsDedicatedServer() )
		{
			g_bMajorMapChange = false;
			Sys_Printf( "\n" );
		}
		return;
	}

	StartLoadingProgressBar( "Server", PROGRESS_SERVER_COMPLETE + PROGRESS_CLIENT_COMPLETE );
	SetLoadingProgressBarStatusText( "#GameUI_StartingServer" );
	ContinueLoadingProgressBar( "Server", PROGRESS_SERVER_CHECKAUTHENTICATIONTYPE, 0.0 );
	Cvar_Set( "HostMap", name );
	Host_Map( false, mapstring, name, false );

	if ( COM_CheckParm( "-steam" ) && PF_IsDedicatedServer() )
	{
		g_bMajorMapChange = false;
		Sys_Printf( "\n" );
	}
	ContinueLoadingProgressBar( "Server", PROGRESS_SERVER_MAPLOADCOMPLETE, 0.0 );
	NotifyDedicatedServerUI( "UpdateMap" );
	if ( g_careerState == CAREER_LOADING )
	{
		g_careerState = CAREER_PLAYING;
		SetCareerAudioState( 1 );
	}
	else
		SetCareerAudioState( 0 );
}

void Host_Career_f( void )
{
	if ( cmd_source != src_command )
		return;
	g_careerState = CAREER_LOADING;
	Host_Map_f();
}

void Host_Maps_f( void )
{
	char *pszSubString;
	if ( Cmd_Argc() != 2 )
	{
		Con_Printf( "Usage:  maps <substring>\nmaps * for full listing\n" );
		return;
	}
	pszSubString = Cmd_Argv( 1 );
	if ( !pszSubString || !*pszSubString )
		return;
	if ( *pszSubString == '*' )
		pszSubString = NULL;
	COM_ListMaps( pszSubString );
}

void Host_Changelevel_f( void )
{
	char level[64], _startspot[64], *startspot = NULL;
	if ( Cmd_Argc() < 2 )
	{
		Con_Printf( "changelevel <levelname> : continue game on a new level\n" );
		return;
	}
	if ( !sv.active || cls.demoplayback )
	{
		Con_Printf( "Only the server may changelevel\n" );
		return;
	}
	if ( !PF_IsMapValid_I( Cmd_Argv( 1 ) ) )
	{
		Con_Printf( "changelevel failed: '%s' not found on server.\n", Cmd_Argv( 1 ) );
		return;
	}

	Q_strncpy( level, Cmd_Argv( 1 ), sizeof( level ) - 1 );
	level[sizeof( level ) - 1] = 0;
	if ( Cmd_Argc() != 2 )
	{
		startspot = _startspot;
		Q_strncpy( _startspot, Cmd_Argv( 2 ), sizeof( _startspot ) - 1 );
		_startspot[sizeof( _startspot ) - 1] = 0;
	}

	SCR_BeginLoadingPlaque( true );
	S_StopAllSounds( true );
	SV_InactivateClients();
	SV_ServerShutdown();
	SV_SpawnServer( false, level, startspot );
	SV_LoadEntities();
	SV_ActivateServer( 1 );
}

const char *Host_FindRecentSave( char *pNameBuf, int nNameBufSize )
{
	const char *findfn;
	char basefilename[260];
	int found = 0;
	int32 newest, ft;
	char szPath[260];
	snprintf( pNameBuf, nNameBufSize, "%s*.sav", Host_SaveGameDirectory() );
	snprintf( szPath, sizeof( szPath ), "%s", Host_SaveGameDirectory() );

	for ( findfn = Sys_FindFirst( pNameBuf, basefilename ); findfn; findfn = Sys_FindNext( basefilename ) )
	{
		if ( !Q_strlen( findfn ) || !Q_strcasecmp( findfn, "HLSave.sav" ) )
			continue;

		snprintf( szPath, sizeof( szPath ), "%s%s", Host_SaveGameDirectory(), findfn );
		ft = FS_GetFileTime( szPath );
		if ( ft > 0 && ( !found || newest < ft ) )
		{
			Q_strcpy( pNameBuf, (char *)findfn );
			found = 1;
			newest = ft;
		}
	}
	Sys_FindClose();
	if ( found )
		return pNameBuf;
	return NULL;
}

void Host_Restart_f( void )
{
	char name[260];
	if ( cls.demoplayback || !sv.active || cmd_source != src_command )
		return;
	if ( cls.state != ca_dedicated )
		cls.state = ca_disconnected;

	Host_ClearGameState();
	SV_InactivateClients();
	Q_strncpy( name, sv.name, sizeof( name ) - 1 );
	name[sizeof( name ) - 1] = 0;
	SV_ServerShutdown();
	SV_SpawnServer( false, name, NULL );
	SV_LoadEntities();
	SV_ActivateServer( 1 );
}

void Host_Reload_f( void )
{
	const char *pSaveName;
	char name[260];

	if ( cls.demoplayback || !sv.active )
		return;
#ifdef HW_ENGINE
	if ( cmd_source != src_command )
		return;
#else
	if ( cmd_source == src_command )
#endif
	{
		Host_ClearGameState();
		SV_InactivateClients();
		SV_ServerShutdown();
#ifdef HW_ENGINE
		pSaveName = Host_FindRecentSave( name, sizeof( name ) );
		if ( !pSaveName || !Host_Load( pSaveName ) )
#endif
		{
			SV_SpawnServer( false, gHostMap.string, NULL );
			SV_LoadEntities();
			SV_ActivateServer( 1 );
		}
	}
}

void Host_Reconnect_f( void )
{
	char cmdString[128];

	if ( cls.state <= ca_connecting )
		return;
	if ( cls.passive )
	{
		char buf[128];
		Q_strncpy_s( buf, NET_AdrToString( cls.connect_stream ), sizeof( buf ) );
		buf[strcspn( buf, ";\n" )] = 0;
		snprintf( cmdString, sizeof( cmdString ), "listen %s\n", buf );
		Cbuf_AddText( cmdString );
		return;
	}
	SCR_BeginLoadingPlaque( true );
	cls.signon = 0;
	cls.state = ca_connected;
	sys_timescale.value = 1.0;
	Netchan_Clear( &cls.netchan );
	SZ_Clear( &cls.netchan.message );
	MSG_WriteChar( &cls.netchan.message, 3 );
	MSG_WriteString( &cls.netchan.message, "new" );
}

char *Host_SaveGameDirectory( void )
{
	static char szDirectory[260];
	Q_memset( szDirectory, 0, sizeof( szDirectory ) );
	snprintf( szDirectory, sizeof( szDirectory ), "SAVE/" );
	return szDirectory;
}

typedef struct
{
	char *pBSPName;
	char *pTitleName;
} TITLECOMMENT;

TITLECOMMENT gTitleComments[] =
{
	{ "T0A0", "#T0A0TITLE" },
	{ "C0A0", "#C0A0TITLE" },
	{ "C1A0", "#C0A1TITLE" },
	{ "C1A1", "#C1A1TITLE" },
	{ "C1A2", "#C1A2TITLE" },
	{ "C1A3", "#C1A3TITLE" },
	{ "C1A4", "#C1A4TITLE" },
	{ "C2A1", "#C2A1TITLE" },
	{ "C2A2", "#C2A2TITLE" },
	{ "C2A3", "#C2A3TITLE" },
	{ "C2A4D", "#C2A4TITLE2" },
	{ "C2A4E", "#C2A4TITLE2" },
	{ "C2A4F", "#C2A4TITLE2" },
	{ "C2A4G", "#C2A4TITLE2" },
	{ "C2A4", "#C2A4TITLE1" },
	{ "C2A5", "#C2A5TITLE" },
	{ "C3A1", "#C3A1TITLE" },
	{ "C3A2", "#C3A2TITLE" },
	{ "C4A1A", "#C4A1ATITLE" },
	{ "C4A1B", "#C4A1ATITLE" },
	{ "C4A1C", "#C4A1ATITLE" },
	{ "C4A1D", "#C4A1ATITLE" },
	{ "C4A1E", "#C4A1ATITLE" },
	{ "C4A1", "#C4A1TITLE" },
	{ "C4A2", "#C4A2TITLE" },
	{ "C4A3", "#C4A3TITLE" },
	{ "C5A1", "#C5TITLE" },
	{ "OFBOOT", "#OF_BOOT0TITLE" },
	{ "OF0A", "#OF1A1TITLE" },
	{ "OF1A1", "#OF1A3TITLE" },
	{ "OF1A2", "#OF1A3TITLE" },
	{ "OF1A3", "#OF1A3TITLE" },
	{ "OF1A4", "#OF1A3TITLE" },
	{ "OF1A", "#OF1A5TITLE" },
	{ "OF2A1", "#OF2A1TITLE" },
	{ "OF2A2", "#OF2A1TITLE" },
	{ "OF2A3", "#OF2A1TITLE" },
	{ "OF2A", "#OF2A4TITLE" },
	{ "OF3A1", "#OF3A1TITLE" },
	{ "OF3A2", "#OF3A1TITLE" },
	{ "OF3A", "#OF3A3TITLE" },
	{ "OF4A1", "#OF4A1TITLE" },
	{ "OF4A2", "#OF4A1TITLE" },
	{ "OF4A3", "#OF4A1TITLE" },
	{ "OF4A", "#OF4A4TITLE" },
	{ "OF5A", "#OF5A1TITLE" },
	{ "OF6A1", "#OF6A1TITLE" },
	{ "OF6A2", "#OF6A1TITLE" },
	{ "OF6A3", "#OF6A1TITLE" },
	{ "OF6A4b", "#OF6A4TITLE" },
	{ "OF6A4", "#OF6A1TITLE" },
	{ "OF6A5", "#OF6A4TITLE" },
	{ "OF6A", "#OF6A4TITLE" },
	{ "OF7A", "#OF7A0TITLE" },
	{ "ba_tram", "#BA_TRAMTITLE" },
	{ "ba_security", "#BA_SECURITYTITLE" },
	{ "ba_main", "#BA_SECURITYTITLE" },
	{ "ba_elevator", "#BA_SECURITYTITLE" },
	{ "ba_canal", "#BA_CANALSTITLE" },
	{ "ba_yard", "#BA_YARDTITLE" },
	{ "ba_xen", "#BA_XENTITLE" },
	{ "ba_hazard", "#BA_HAZARD" },
	{ "ba_power", "#BA_POWERTITLE" },
	{ "ba_teleport1", "#BA_YARDTITLE" },
	{ "ba_teleport", "#BA_TELEPORTTITLE" },
	{ "ba_outro", "#BA_OUTRO" },
	{ "contamination", "#contamination" },
	{ "crossfire", "#crossfire" },
	{ "datacore", "#datacore" },
	{ "disposal", "#disposal" },
	{ "doublecross", "#doublecross" },
	{ "frenzy", "#frenzy" },
	{ "gasworks", "#gasworks" },
	{ "lambda_bunker", "#lambda_bunker" },
	{ "pool_party", "#pool_party" },
	{ "rapidcore", "#rapidcore" },
	{ "rocket_frenzy", "#rocket_frenzy" },
	{ "rustmill", "#rustmill" },
	{ "snark_pit", "#snark_pit" },
	{ "stalkyard", "#stalkyard" },
	{ "subtransit", "#subtransit" },
	{ "undertow", "#undertow" },
	{ "xen_dm", "#xen_dm" },
	{ "bounce", "#bounce" },
};

void Host_SavegameComment( char *pszBuffer, int iSizeBuffer )
{
	const char *pszName = NULL;
	const char *pszMapName = pr_strings + gGlobalVariables.mapname;
	int i;

	for ( i = 0; i < ARRAYSIZE( gTitleComments ) && !pszName; i++ )
	{
		if ( !Q_strnicmp( pszMapName, gTitleComments[i].pBSPName, Q_strlen( gTitleComments[i].pBSPName ) ) )
			pszName = gTitleComments[i].pTitleName;
	}
	if ( !pszName )
	{
		pszName = pszMapName;
		if ( ( !pszName || !pszName[0] ) && cl.levelname && Q_strlen( cl.levelname ) )
			pszName = cl.levelname;
	}
	strncpy( pszBuffer, pszName, iSizeBuffer - 1 );
	pszBuffer[iSizeBuffer - 1] = 0;
}

const char *CL_MapLocalizationString( const char *pszBSPName )
{
	int i;
	for ( i = 0; i < sizeof( gTitleComments ) / sizeof( gTitleComments[0] ); i++ )
	{
		if ( !Q_strnicmp( pszBSPName, gTitleComments[i].pBSPName, Q_strlen( gTitleComments[i].pBSPName ) ) )
			return gTitleComments[i].pTitleName;
	}
	return pszBSPName;
}

void Host_SaveAgeList( const char *pName, int count )
{
	char newName[260], oldName[260];
	snprintf( newName, sizeof( newName ), "%s%s%02d.sav", Host_SaveGameDirectory(), pName, count );
	COM_FixSlashes( newName );
	FS_RemoveFile( newName, "GAMECONFIG" );
	while ( count > 0 )
	{
		if ( count == 1 )
			snprintf( oldName, sizeof( oldName ), "%s%s.sav", Host_SaveGameDirectory(), pName );
		else
			snprintf( oldName, sizeof( oldName ), "%s%s%02d.sav", Host_SaveGameDirectory(), pName, count - 1 );

		COM_FixSlashes( oldName );
		snprintf( newName, sizeof( newName ), "%s%s%02d.sav", Host_SaveGameDirectory(), pName, count );
		COM_FixSlashes( newName );
		FS_Rename( oldName, newName );
		count--;
	}
}

int Host_ValidSave( void )
{
	if ( cmd_source != src_command )
		return 0;
	if ( !sv.active )
	{
		Con_Printf( "Not playing a local game.\n" );
		return 0;
	}
	if ( svs.maxclients != 1 )
	{
		Con_Printf( "Can't save multiplayer games.\n" );
		return 0;
	}
	if ( cls.state != ca_active || cls.signon != 2 )
	{
		Con_Printf( "Can't save during transition.\n" );
		return 0;
	}
	if ( cl.intermission )
	{
		Con_Printf( "Can't save in intermission.\n" );
		return 0;
	}
	if ( svs.clients->active && svs.clients->edict->v.health <= 0 )
	{
		Con_Printf( "Can't savegame with a dead player\n" );
		return 0;
	}
	return 1;
}

SAVERESTOREDATA *SaveInit( int size )
{
	SAVERESTOREDATA *pSaveData;
	int i;
	edict_t *pEdict;

	if ( size <= 0 )
		size = 0x80000;
	pSaveData = Mem_Calloc( sizeof( SAVERESTOREDATA ) + sv.num_edicts * sizeof( ENTITYTABLE ) + size, 1 );
	pSaveData->pTable = (ENTITYTABLE *)( pSaveData + 1 );
	pSaveData->tokenSize = 0;
	pSaveData->tokenCount = 4095;
	pSaveData->pTokens = Mem_Calloc( pSaveData->tokenCount, sizeof( char * ) );

	for ( i = 0; i < sv.num_edicts; i++ )
	{
		pEdict = &sv.edicts[i];
		pSaveData->pTable[i].id = i;
		pSaveData->pTable[i].pent = pEdict;
		pSaveData->pTable[i].flags = 0;
		pSaveData->pTable[i].location = 0;
		pSaveData->pTable[i].size = 0;
		pSaveData->pTable[i].classname = 0;
	}

	pSaveData->tableCount = sv.num_edicts;
	pSaveData->connectionCount = 0;
	pSaveData->pBaseData = (char *)&pSaveData->pTable[sv.num_edicts];
	pSaveData->pCurrentData = pSaveData->pBaseData;
	pSaveData->size = 0;
	pSaveData->bufferSize = size;
	pSaveData->time = gGlobalVariables.time;
	VectorCopy( vec3_origin, pSaveData->vecLandmarkOffset );
	pSaveData->fUseLandmark = 0;
	gGlobalVariables.pSaveData = pSaveData;
	return pSaveData;
}

void SaveExit( SAVERESTOREDATA *save )
{
	if ( !save )
	{
		gGlobalVariables.pSaveData = NULL;
		return;
	}
	if ( save->pTokens )
	{
		Mem_Free( save->pTokens );
		save->pTokens = NULL;
		save->tokenCount = 0;
	}

	Mem_Free( save );
	gGlobalVariables.pSaveData = NULL;
}

#define SAVEGAME_HEADER 0x5641534a // JSAV
#define SAVEGAME_VERSION 113

BOOL SaveGameSlot( const char *pSaveName, const char *pSaveComment )
{
	char hlPath[256], name[256];
	char *pTokenData;
	int tag, i;
	FILE *pFile;
	SAVERESTOREDATA *pSaveData;
	GAME_HEADER gameHeader;

	FS_CreateDirHierarchy( Host_SaveGameDirectory(), "GAMECONFIG" );
	pSaveData = SaveGamestate();
	if ( !pSaveData )
		return false;
	SaveExit( pSaveData );

	pSaveData = SaveInit( 0 );
	snprintf( hlPath, sizeof( hlPath ), "%s*.HL?", Host_SaveGameDirectory() );
	COM_FixSlashes( hlPath );
	gameHeader.mapCount = DirectoryCount( hlPath );
	Q_strncpy( gameHeader.mapName, sv.name, sizeof( gameHeader.mapName ) - 1 );
	gameHeader.mapName[sizeof( gameHeader.mapName ) - 1] = 0;
	Q_strncpy( gameHeader.comment, pSaveComment, sizeof( gameHeader.comment ) - 1 );
	gameHeader.comment[sizeof( gameHeader.comment ) - 1] = 0;

	gEntityInterface.pfnSaveWriteFields( pSaveData, "GameHeader", &gameHeader, gGameHeaderDescription, ARRAYSIZE( gGameHeaderDescription ) );
	gEntityInterface.pfnSaveGlobalState( pSaveData );

	pTokenData = pSaveData->pCurrentData;
	if ( pSaveData->pTokens )
	{
		for ( i = 0; i < pSaveData->tokenCount; i++ )
		{
			if ( pSaveData->pTokens[i] )
			{
				char *pszToken = pSaveData->pTokens[i];
				pSaveData->size += Q_strlen( pszToken ) + 1;
				if ( pSaveData->size > pSaveData->bufferSize )
				{
					Con_Printf( "Token Table Save/Restore overflow!" );
					pSaveData->size = pSaveData->bufferSize;
					break;
				}
				while ( ( *pSaveData->pCurrentData++ = *pszToken++ ) != 0 )
					;
			}
			else
			{
				pSaveData->size++;
				if ( pSaveData->size > pSaveData->bufferSize )
				{
					Con_Printf( "Token Table Save/Restore overflow!" );
					pSaveData->size = pSaveData->bufferSize;
					break;
				}
				*pSaveData->pCurrentData++ = 0;
			}
		}
	}
	pSaveData->tokenSize = pSaveData->pCurrentData - pTokenData;
	if ( pSaveData->size < pSaveData->bufferSize )
		pSaveData->size -= pSaveData->tokenSize;

	snprintf( name, sizeof( name ) - 4, "%s%s", Host_SaveGameDirectory(), pSaveName );
	COM_DefaultExtension( name, ".sav" );
	COM_FixSlashes( name );
	Con_DPrintf( "Saving game to %s...\n", name );
	if ( Q_stricmp( pSaveName, "quick" ) || Q_stricmp( pSaveName, "autosave" ) )
		Host_SaveAgeList( pSaveName, 1 );

	pFile = FS_OpenPathID( name, "wb", "GAMECONFIG" );
	tag = SAVEGAME_HEADER;
	FS_Write( &tag, sizeof( tag ), 1, pFile );
	tag = SAVEGAME_VERSION;
	FS_Write( &tag, sizeof( tag ), 1, pFile );
	FS_Write( &pSaveData->size, sizeof( int ), 1, pFile );
	FS_Write( &pSaveData->tokenCount, sizeof( int ), 1, pFile );
	FS_Write( &pSaveData->tokenSize, sizeof( int ), 1, pFile );
	FS_Write( pTokenData, pSaveData->tokenSize, 1, pFile );
	FS_Write( pSaveData->pBaseData, pSaveData->size, 1, pFile );
	DirectoryCopy( hlPath, pFile );
	FS_Close( pFile );
	SaveExit( pSaveData );
	return true;
}

void Host_Savegame_f( void )
{
#ifdef HW_ENGINE
	char szComment[80], szTemp[80];
	char *pFilename, *pchLoadExtension;

	if ( !Host_ValidSave() )
		return;
	if ( Cmd_Argc() != 2 )
	{
		Con_Printf( "save <savename> : save a game\n" );
		return;
	}
	pFilename = Cmd_Argv( 1 );
	if ( pFilename[0] == '/' || Q_strstr( pFilename, ":" ) || Q_strstr( pFilename, ".." ) || Q_strstr( pFilename, "\\" ) )
	{
		Con_Printf( "Couldn't open %s (contains illegal characters).\n", pFilename );
		return;
	}
	COM_DefaultExtension( pFilename, ".sav" );
	pchLoadExtension = COM_LastFileExtension( pFilename );
	if ( !pchLoadExtension || Q_stricmp( pchLoadExtension, "sav" ) )
	{
		Con_Printf( "Couldn't open %s (wrong file extension, must be .sav)\n", pFilename );
		return;
	}

	g_pSaveGameCommentFunc( szTemp, sizeof( szTemp ) );
	snprintf( szComment, sizeof( szComment ) - 1, "%-64.64s %02d:%02d",
		szTemp, (int)( sv.time / 60.0 ), (int)fmod( sv.time, 60.0 ) );
	szComment[sizeof( szComment ) - 1] = 0;
	SaveGameSlot( pFilename, szComment );
	CL_HudMessage( "GAMESAVED" );
#endif
}

void Host_AutoSave_f( void )
{
	char szComment[80], szTemp[80];
	if ( !Host_ValidSave() )
		return;
	g_pSaveGameCommentFunc( szTemp, sizeof( szTemp ) );
	snprintf( szComment, sizeof( szComment ) - 1, "%-64.64s %02d:%02d",
		szTemp, (int)( sv.time / 60.0 ), (int)fmod( sv.time, 60.0 ) );
	szComment[sizeof( szComment ) - 1] = 0;
	SaveGameSlot( "autosave", szComment );
}

BOOL SaveGame( const char *pszSlot, const char *pszComment )
{
	qboolean qret, q = scr_skipupdate;
	scr_skipupdate = true;
	qret = SaveGameSlot( pszSlot, pszComment );
	scr_skipupdate = q;
	return qret;
}

int SaveReadHeader( FileHandle_t pFile, GAME_HEADER *pHeader, int readGlobalState )
{
	int i, tag, size, len, tokenCount, tokenSize;
	char *pszTokenList;
	SAVERESTOREDATA *pSaveData;

	FS_Read( &tag, sizeof( tag ), 1, pFile );
	if ( tag != SAVEGAME_HEADER )
		{
		FS_Close( pFile );
		return 0;
	}
	FS_Read( &tag, sizeof( tag ), 1, pFile );
	if ( tag != SAVEGAME_VERSION )
		{
		FS_Close( pFile );
		return 0;
	}
	FS_Read( &size, sizeof( size ), 1, pFile );
	FS_Read( &tokenCount, sizeof( tokenCount ), 1, pFile );
	FS_Read( &tokenSize, sizeof( tokenSize ), 1, pFile );
	if ( size < 0 || tokenCount < 0 || tokenSize < 0 )
		{
		FS_Close( pFile );
		return 0;
	}
	if ( tokenSize > INT_MAX - size )
		{
		FS_Close( pFile );
		return 0;
	}
	len = size + tokenSize;
	if ( INT_MAX - len < sizeof( SAVERESTOREDATA ) )
		{
		FS_Close( pFile );
		return 0;
	}

	pSaveData = Mem_Calloc( len + sizeof( SAVERESTOREDATA ), 1 );
	if ( !pSaveData )
		{
		FS_Close( pFile );
		return 0;
	}
	pSaveData->tableCount = 0;
	pSaveData->pTable = NULL;
	pSaveData->connectionCount = 0;
	pszTokenList = (char *)( pSaveData + 1 );
	if ( tokenSize > 0 )
	{
		pSaveData->tokenSize = tokenSize;
		pSaveData->tokenCount = tokenCount;
		FS_Read( pszTokenList, tokenSize, 1, pFile );

		if ( !pSaveData->pTokens )
			pSaveData->pTokens = Mem_Calloc( tokenCount, sizeof( char * ) );
		for ( i = 0; i < tokenCount; i++ )
		{
			pSaveData->pTokens[i] = *pszTokenList ? pszTokenList : NULL;
			while ( *pszTokenList++ )
				;
		}
	}

	pSaveData->size = 0;
	pSaveData->bufferSize = size;
	pSaveData->fUseLandmark = 0;
	pSaveData->time = 0;

	pSaveData->pBaseData = pSaveData->pCurrentData = pszTokenList;
	FS_Read( pSaveData->pBaseData, size, 1, pFile );
	gEntityInterface.pfnSaveReadFields( pSaveData, "GameHeader", pHeader, gGameHeaderDescription, ARRAYSIZE( gGameHeaderDescription ) );
	if ( readGlobalState )
		gEntityInterface.pfnRestoreGlobalState( pSaveData );
	SaveExit( pSaveData );
	return 1;
}

void SaveReadComment( FileHandle_t f, char *name )
{
	GAME_HEADER gameHeader;
	if ( SaveReadHeader( f, &gameHeader, 0 ) )
		Q_strcpy( name, gameHeader.comment );
}

void Host_Loadgame_f( void )
{
	if ( cmd_source != src_command )
		return;
	if ( Cmd_Argc() != 2 )
	{
		Con_Printf( "load <savename> : load a game\n" );
		return;
	}
	if ( !Host_Load( Cmd_Argv( 1 ) ) )
		Con_Printf( "Error loading saved game\n" );
}

int LoadGame( const char *pName )
{
	int iRet;
	qboolean q = scr_skipupdate;
	scr_skipupdate = true;
	iRet = Host_Load( pName );
	scr_skipupdate = q;
	return iRet;
}

int Host_Load( const char *pName )
{
	FILE *pFile;
	GAME_HEADER gameHeader;
	char name[256];
	int c;
	char *pTempNumber, *pchLoadExtension;
	char szNumber[5];
	int nSlot;
	if ( !pName || !*pName )
		return 0;
	if ( Q_strstr( pName, ".." ) )
	{
		Con_Printf( "Relative pathnames are not allowed.\n" );
		return 0;
	}

	if ( pName[0] == '_' )
	{
		pTempNumber = (char *)pName + 1;
		for ( c = 0; *pTempNumber && isdigit( *pTempNumber ) && c < sizeof( szNumber ); c++ )
			szNumber[c] = *pTempNumber++;
		szNumber[c] = 0;
		nSlot = Q_atoi( szNumber );
		if ( nSlot < 1 || nSlot > 12 )
			return 0;
		snprintf( name, sizeof( name ) - 4, "%sHalf-Life-%i", Host_SaveGameDirectory(), nSlot );
	}
	else
		snprintf( name, sizeof( name ) - 4, "%s%s", Host_SaveGameDirectory(), pName );
	name[sizeof( name ) - 5] = 0;

	if ( !svs.dll_initialized )
		Host_InitializeGameDLL();
	COM_DefaultExtension( name, ".sav" );
	pchLoadExtension = COM_LastFileExtension( name );
	if ( !pchLoadExtension || Q_stricmp( pchLoadExtension, "sav" ) )
		return 0;
	COM_FixSlashes( name );
	name[sizeof( name ) - 1] = 0;
	Con_Printf( "Loading game from %s...\n", name );
	pFile = FS_OpenPathID( name, "rb", "GAMECONFIG" );
	if ( !pFile )
		return 0;
	Host_ClearGameState();
	if ( !SaveReadHeader( pFile, &gameHeader, 1 ) )
	{
		giStateInfo = 1;
		Cbuf_AddText( "\ndisconnect\n" );
		return 0;
	}

	cls.demonum = -1;
	SV_InactivateClients();
	SCR_BeginLoadingPlaque( false );
	DirectoryExtract( pFile, gameHeader.mapCount );
	FS_Close( pFile );
	Cvar_SetValue( "deathmatch", 0 );
	Cvar_SetValue( "coop", 0 );
	if ( !Q_stricmp( com_gamedir, "valve" ) || !Q_stricmp( com_gamedir, "bshift" ) || !Q_stricmp( com_gamedir, "gearbox" ) )
	{
		svs.maxclients = 1;
		Cvar_SetValue( "maxplayers", 1 );
	}
	snprintf( name, sizeof( name ), "map %s\n", gameHeader.mapName );
	CL_Disconnect();
	Host_Map( false, name, gameHeader.mapName, true );
	return 1;
}

#define SAVELEVEL_HEADER 0x564c4156 // VALV

SAVERESTOREDATA *SaveGamestate( void )
{
	char name[256];
	char *pTableData, *pTokenData;
	FILE *pFile;
	int i, dataSize, tableSize;
	edict_t *pent;
	SAVE_HEADER header;
	SAVERESTOREDATA *pSaveData;
	SAVELIGHTSTYLE light;

	if ( !gEntityInterface.pfnParmsChangeLevel )
		return NULL;
	FS_CreateDirHierarchy( Host_SaveGameDirectory(), "GAMECONFIG" );
	pSaveData = SaveInit( 0 );

	snprintf( name, sizeof( name ), "%s%s.HL1", Host_SaveGameDirectory(), sv.name );
	COM_FixSlashes( name );
	gEntityInterface.pfnParmsChangeLevel();

	header.version = build_number();
	header.skillLevel = skill.value;
	header.entityCount = pSaveData->tableCount;
	header.connectionCount = pSaveData->connectionCount;
	header.time = sv.time;

	Q_strncpy( header.skyName, sv_skyname.string, sizeof( header.skyName ) - 1 );
	header.skyName[sizeof( header.skyName ) - 1] = 0;
#ifdef HW_ENGINE
	header.skyColor_r = sv_skycolor_r.value;
	header.skyColor_g = sv_skycolor_g.value;
	header.skyColor_b = sv_skycolor_b.value;
	header.skyVec_x = sv_skyvec_x.value;
	header.skyVec_y = sv_skyvec_y.value;
	header.skyVec_z = sv_skyvec_z.value;
#else
	header.skyColor_r = header.skyColor_g = header.skyColor_b = 0;
	header.skyVec_x = header.skyVec_y = header.skyVec_z = 0;
#endif
	pSaveData->time = 0;

	Q_strncpy( header.mapName, sv.name, sizeof( header.mapName ) - 1 );
	header.mapName[sizeof( header.mapName ) - 1] = 0;
	header.lightStyleCount = 0;
	for ( i = 0; i < (int)ARRAYSIZE( sv.lightstyles ); i++ )
	{
		if ( sv.lightstyles[i] )
			header.lightStyleCount++;
	}

	gEntityInterface.pfnSaveWriteFields( pSaveData, "Save Header", &header, gSaveHeaderDescription, ARRAYSIZE( gSaveHeaderDescription ) );
	pSaveData->time = header.time;
	for ( i = 0; i < pSaveData->connectionCount; i++ )
		gEntityInterface.pfnSaveWriteFields( pSaveData, "ADJACENCY", pSaveData->levelList + i, gAdjacencyDescription, ARRAYSIZE( gAdjacencyDescription ) );

	for ( i = 0; i < (int)ARRAYSIZE( sv.lightstyles ); i++ )
	{
		if ( sv.lightstyles[i] )
		{
			light.index = i;
			Q_strncpy( light.style, sv.lightstyles[i], sizeof( light.style ) - 1 );
			light.style[sizeof( light.style ) - 1] = 0;
			gEntityInterface.pfnSaveWriteFields( pSaveData, "LIGHTSTYLE", &light, gLightstyleDescription, ARRAYSIZE( gLightstyleDescription ) );
		}
	}

	for ( i = 0; i < sv.num_edicts; i++ )
	{
		pent = &sv.edicts[i];
		pSaveData->currentIndex = i;
		pSaveData->pTable[i].location = pSaveData->size;
		pSaveData->pTable[i].size = 0;
		if ( pent->free )
			continue;
		gEntityInterface.pfnSave( pent, pSaveData );
		if ( i > 0 && i <= svs.maxclients )
			pSaveData->pTable[i].flags |= FENTTABLE_PLAYER;
	}

	dataSize = pSaveData->size;
	pTableData = pSaveData->pCurrentData;
	for ( i = 0; i < sv.num_edicts; i++ )
		gEntityInterface.pfnSaveWriteFields( pSaveData, "ETABLE", &pSaveData->pTable[i], gEntityTableDescription, ARRAYSIZE( gEntityTableDescription ) );
	tableSize = pSaveData->size - dataSize;

	pTokenData = pSaveData->pCurrentData;
	if ( pSaveData->pTokens )
	{
		for ( i = 0; i < pSaveData->tokenCount; i++ )
		{
			if ( pSaveData->pTokens[i] )
			{
				char *pszToken = pSaveData->pTokens[i];
				while ( ( *pSaveData->pCurrentData++ = *pszToken++ ) != 0 )
					;
			}
			else
				*pSaveData->pCurrentData++ = 0;
		}
	}
	pSaveData->tokenSize = pSaveData->pCurrentData - pTokenData;

	COM_CreatePath( name );
	pFile = FS_OpenPathID( name, "wb", "GAMECONFIG" );
	if ( !pFile )
	{
		Con_Printf( "Unable to open save game file %s.", name );
		return NULL;
	}
	i = SAVELEVEL_HEADER;
	FS_Write( &i, sizeof( i ), 1, pFile );
	i = SAVEGAME_VERSION;
	FS_Write( &i, sizeof( i ), 1, pFile );
	FS_Write( &pSaveData->size, sizeof( int ), 1, pFile );
	FS_Write( &pSaveData->tableCount, sizeof( int ), 1, pFile );
	FS_Write( &pSaveData->tokenCount, sizeof( int ), 1, pFile );
	FS_Write( &pSaveData->tokenSize, sizeof( int ), 1, pFile );
	FS_Write( pTokenData, pSaveData->tokenSize, 1, pFile );
	FS_Write( pTableData, tableSize, 1, pFile );
	FS_Write( pSaveData->pBaseData, dataSize, 1, pFile );
	FS_Close( pFile );
	EntityPatchWrite( pSaveData, sv.name );

	snprintf( name, sizeof( name ), "%s%s.HL2", Host_SaveGameDirectory(), sv.name );
	COM_FixSlashes( name );
	CL_Save( name );
	return pSaveData;
}

void CL_Save( const char *name )
{
#ifdef HW_ENGINE
	DECALLIST decalList[4096];
	int i, decalCount, temp;
	FILE *pFile;

	decalCount = DecalListCreate( decalList );
	pFile = FS_OpenPathID( name, "wb", "GAMECONFIG" );
	if ( !pFile )
		return;

	temp = SAVELEVEL_HEADER;
	FS_Write( &temp, sizeof( temp ), 1, pFile );
	temp = SAVEGAME_VERSION;
	FS_Write( &temp, sizeof( temp ), 1, pFile );
	FS_Write( &decalCount, sizeof( decalCount ), 1, pFile );
	for ( i = 0; i < decalCount; i++ )
	{
		FS_Write( decalList[i].name, 16, 1, pFile );
		FS_Write( &decalList[i].entityIndex, sizeof( short ), 1, pFile );
		FS_Write( &decalList[i].depth, sizeof( byte ), 1, pFile );
		FS_Write( &decalList[i].flags, sizeof( byte ), 1, pFile );
		FS_Write( decalList[i].position, sizeof( vec3_t ), 1, pFile );
	}
	FS_Close( pFile );
#endif
}

void EntityInit( edict_t *pEdict, int className )
{
	ENTITYINIT pEntityInit;
	if ( !className )
		Sys_Error( "Bad class!!\n" );

	ReleaseEntityDLLFields( pEdict );
	InitEntityDLLFields( pEdict );
	pEdict->v.classname = className;
	pEntityInit = GetEntityInit( pr_strings + className );
	if ( pEntityInit )
		pEntityInit( &pEdict->v );
}

SAVERESTOREDATA *LoadSaveData( const char *level )
{
	char name[260];
	char *pszTokenList;
	FILE *pFile;
	int i, size, len, tokenCount, tokenSize, tableCount;
	SAVERESTOREDATA *pSaveData;

	snprintf( name, sizeof( name ), "%s%s.HL1", Host_SaveGameDirectory(), level );
	COM_FixSlashes( name );
	Con_Printf( "Loading game from %s...\n", name );
	pFile = FS_OpenPathID( name, "rb", "GAMECONFIG" );
	if ( !pFile )
	{
		Con_Printf( "ERROR: couldn't open.\n" );
		return NULL;
	}
	FS_Read( &i, sizeof( i ), 1, pFile );
	if ( i != SAVELEVEL_HEADER )
	{
		FS_Close( pFile );
		return NULL;
	}
	FS_Read( &i, sizeof( i ), 1, pFile );
	if ( i > SAVEGAME_VERSION )
	{
		FS_Close( pFile );
		return NULL;
	}

	FS_Read( &size, sizeof( size ), 1, pFile );
	FS_Read( &tableCount, sizeof( tableCount ), 1, pFile );
	FS_Read( &tokenCount, sizeof( tokenCount ), 1, pFile );
	FS_Read( &tokenSize, sizeof( tokenSize ), 1, pFile );

	if ( size < 0 || tokenCount < 0 || tokenSize < 0 )
	{
		FS_Close( pFile );
		return NULL;
	}
	if ( tokenSize > INT_MAX - size )
	{
		FS_Close( pFile );
		return NULL;
	}
	len = size + tokenSize;
	if ( INT_MAX - len < tableCount * sizeof( ENTITYTABLE ) )
	{
		FS_Close( pFile );
		return NULL;
	}
	len += tableCount * sizeof( ENTITYTABLE );
	if ( INT_MAX - len < sizeof( SAVERESTOREDATA ) )
	{
		FS_Close( pFile );
		return NULL;
	}
	pSaveData = Mem_Calloc( len + sizeof( SAVERESTOREDATA ), 1 );
	if ( !pSaveData )
	{
		FS_Close( pFile );
		return NULL;
	}

	pSaveData->tableCount = tableCount;
	pSaveData->tokenCount = tokenCount;
	pSaveData->tokenSize = tokenSize;
	Q_strncpy( pSaveData->szCurrentMapName, level, sizeof( pSaveData->szCurrentMapName ) - 1 );
	pSaveData->szCurrentMapName[sizeof( pSaveData->szCurrentMapName ) - 1] = 0;
	pszTokenList = (char *)( pSaveData + 1 );
	if ( tokenSize > 0 )
	{
		FS_Read( pszTokenList, pSaveData->tokenSize, 1, pFile );

		if ( !pSaveData->pTokens )
			pSaveData->pTokens = Mem_Calloc( tokenCount, sizeof( char * ) );
		for ( i = 0; i < tokenCount; i++ )
		{
			pSaveData->pTokens[i] = *pszTokenList ? pszTokenList : NULL;
			while ( *pszTokenList++ )
				;
		}
	}

	pSaveData->pTable = (ENTITYTABLE *)pszTokenList;
	pSaveData->connectionCount = 0;
	pSaveData->pBaseData = (char *)&pSaveData->pTable[pSaveData->tableCount];
	pSaveData->pCurrentData = pSaveData->pBaseData;
	pSaveData->size = 0;
	pSaveData->bufferSize = size;
	pSaveData->fUseLandmark = 1;
	pSaveData->time = 0;
	VectorClear( pSaveData->vecLandmarkOffset );
	gGlobalVariables.pSaveData = pSaveData;
	FS_Read( pSaveData->pBaseData, size, 1, pFile );
	FS_Close( pFile );
	return pSaveData;
}

void ParseSaveTables( SAVERESTOREDATA *pSaveData, SAVE_HEADER *pHeader, int updateGlobals )
{
	int i;
	SAVELIGHTSTYLE light;
	for ( i = 0; i < pSaveData->tableCount; i++ )
	{
		gEntityInterface.pfnSaveReadFields( pSaveData, "ETABLE", &pSaveData->pTable[i], gEntityTableDescription, ARRAYSIZE( gEntityTableDescription ) );
		pSaveData->pTable[i].pent = NULL;
	}
	pSaveData->pBaseData = pSaveData->pCurrentData;
	pSaveData->size = 0;
	gEntityInterface.pfnSaveReadFields( pSaveData, "Save Header", pHeader, gSaveHeaderDescription, ARRAYSIZE( gSaveHeaderDescription ) );
	pSaveData->connectionCount = pHeader->connectionCount;
	pSaveData->time = pHeader->time;
	pSaveData->fUseLandmark = 1;
	VectorClear( pSaveData->vecLandmarkOffset );

	for ( i = 0; i < pSaveData->connectionCount; i++ )
		gEntityInterface.pfnSaveReadFields( pSaveData, "ADJACENCY", &pSaveData->levelList[i], gAdjacencyDescription, ARRAYSIZE( gAdjacencyDescription ) );

	if ( updateGlobals )
	{
		for ( i = 0; i < (int)ARRAYSIZE( sv.lightstyles ); i++ )
			sv.lightstyles[i] = NULL;
	}
	for ( i = 0; i < pHeader->lightStyleCount; i++ )
	{
		gEntityInterface.pfnSaveReadFields( pSaveData, "LIGHTSTYLE", &light, gLightstyleDescription, ARRAYSIZE( gLightstyleDescription ) );
		if ( updateGlobals )
		{
			sv.lightstyles[light.index] = Hunk_Alloc( Q_strlen( light.style ) + 1 );
			// The i386 engine uses the pointer size here, so only three characters survive.
			Q_strncpy( sv.lightstyles[light.index], light.style, sizeof( sv.lightstyles[light.index] ) - 1 );
			sv.lightstyles[light.index][sizeof( sv.lightstyles[light.index] ) - 1] = 0;
		}
	}
}

void EntityPatchWrite( SAVERESTOREDATA *pSaveData, const char *level )
{
	char name[260];
	FILE *pFile;
	int i, size;

	snprintf( name, sizeof( name ), "%s%s.HL3", Host_SaveGameDirectory(), level );
	COM_FixSlashes( name );
	pFile = FS_OpenPathID( name, "wb", "GAMECONFIG" );
	if ( !pFile )
		return;

	size = 0;
	for ( i = 0; i < pSaveData->tableCount; i++ )
	{
		if ( pSaveData->pTable[i].flags & FENTTABLE_REMOVED )
			size++;
	}
	FS_Write( &size, sizeof( size ), 1, pFile );
	for ( i = 0; i < pSaveData->tableCount; i++ )
	{
		if ( pSaveData->pTable[i].flags & FENTTABLE_REMOVED )
			FS_Write( &i, sizeof( i ), 1, pFile );
	}
	FS_Close( pFile );
}

void EntityPatchRead( SAVERESTOREDATA *pSaveData, const char *level )
{
	char name[260];
	FILE *pFile;
	int i, size, entityId;
	snprintf( name, sizeof( name ), "%s%s.HL3", Host_SaveGameDirectory(), level );
	COM_FixSlashes( name );
	pFile = FS_OpenPathID( name, "rb", "GAMECONFIG" );
	if ( !pFile )
		return;
	FS_Read( &size, sizeof( size ), 1, pFile );
	for ( i = 0; i < size; i++ )
	{
		FS_Read( &entityId, sizeof( entityId ), 1, pFile );
		pSaveData->pTable[entityId].flags = FENTTABLE_REMOVED;
	}
	FS_Close( pFile );
}

int LoadGamestate( char *level, int createPlayers )
{
	int i;
	SAVE_HEADER header;
	SAVERESTOREDATA *pSaveData;
	edict_t *pent;

	pSaveData = LoadSaveData( level );
	if ( !pSaveData )
		return 0;
	ParseSaveTables( pSaveData, &header, 1 );
	EntityPatchRead( pSaveData, level );
	Cvar_SetValue( "skill", header.skillLevel );
	Q_strncpy( sv.name, header.mapName, sizeof( sv.name ) - 1 );
	sv.name[sizeof( sv.name ) - 1] = 0;

	Cvar_Set( "sv_skyname", header.skyName );
	Cvar_SetValue( "sv_skycolor_r", header.skyColor_r );
	Cvar_SetValue( "sv_skycolor_g", header.skyColor_g );
	Cvar_SetValue( "sv_skycolor_b", header.skyColor_b );
	Cvar_SetValue( "sv_skyvec_x", header.skyVec_x );
	Cvar_SetValue( "sv_skyvec_y", header.skyVec_y );
	Cvar_SetValue( "sv_skyvec_z", header.skyVec_z );

	for ( i = 0; i < pSaveData->tableCount; i++ )
	{
		if ( pSaveData->pTable[i].classname && pSaveData->pTable[i].size &&
			!( pSaveData->pTable[i].flags & FENTTABLE_REMOVED ) )
		{
			if ( !pSaveData->pTable[i].id )
			{
				pent = sv.edicts;
				EntityInit( pent, pSaveData->pTable[i].classname );
			}
			else if ( pSaveData->pTable[i].id <= svs.maxclients )
			{
				if ( !( pSaveData->pTable[i].flags & FENTTABLE_PLAYER ) )
					Sys_Error( "ENTITY IS NOT A PLAYER: %d\n", i );
				pent = svs.clients[pSaveData->pTable[i].id - 1].edict;
				if ( createPlayers && pent )
					EntityInit( pent, pSaveData->pTable[i].classname );
				else
					pent = NULL;
			}
			else
				pent = CreateNamedEntity( pSaveData->pTable[i].classname );
			pSaveData->pTable[i].pent = pent;
		}
		else
			pSaveData->pTable[i].pent = NULL;
	}

	for ( i = 0; i < pSaveData->tableCount; i++ )
	{
		pent = pSaveData->pTable[i].pent;
		pSaveData->currentIndex = i;
		pSaveData->size = pSaveData->pTable[i].location;
		pSaveData->pCurrentData = pSaveData->pBaseData + pSaveData->size;
		if ( pent )
		{
			if ( gEntityInterface.pfnRestore( pent, pSaveData, 0 ) < 0 )
			{
				pSaveData->pTable[i].pent = NULL;
				ED_Free( pent );
			}
			else
				SV_LinkEdict( pent, false );
		}
	}
	SaveExit( pSaveData );
	sv.time = header.time;
	return 1;
}

int EntryInTable( SAVERESTOREDATA *pSaveData, const char *pMapName, int index )
{
	int i;
	for ( i = index + 1; i < pSaveData->connectionCount; i++ )
	{
		if ( !Q_strcmp( pSaveData->levelList[i].mapName, pMapName ) )
			return i;
	}
	return -1;
}

void LandmarkOrigin( SAVERESTOREDATA *pSaveData, vec_t *output, const char *pLandmarkName )
{
	int i;
	for ( i = 0; i < pSaveData->connectionCount; i++ )
	{
		if ( !Q_strcmp( pSaveData->levelList[i].landmarkName, pLandmarkName ) )
		{
			VectorCopy( pSaveData->levelList[i].vecLandmarkOrigin, output );
			return;
		}
	}
	VectorClear( output );
}

int EntityInSolid( edict_t *pent )
{
	vec3_t point;
	if ( pent->v.movetype == MOVETYPE_FOLLOW && pent->v.aiment && ( pent->v.aiment->v.flags & FL_CLIENT ) )
		return 0;
	point[0] = ( pent->v.absmin[0] + pent->v.absmax[0] ) * 0.5;
	point[1] = ( pent->v.absmin[1] + pent->v.absmax[1] ) * 0.5;
	point[2] = ( pent->v.absmin[2] + pent->v.absmax[2] ) * 0.5;
	g_groupmask = pent->v.groupinfo;
	return SV_PointContents( point ) == CONTENTS_SOLID;
}

int CreateEntityList( SAVERESTOREDATA *pSaveData, int levelMask )
{
	int i, movedCount = 0, active;
	edict_t *pent;

	for ( i = 0; i < pSaveData->tableCount; i++ )
	{
		pent = NULL;
		if ( pSaveData->pTable[i].classname && pSaveData->pTable[i].size && pSaveData->pTable[i].id > 0 )
		{
			if ( pSaveData->pTable[i].flags & levelMask )
				active = 1;
			else
				active = 0;

			if ( pSaveData->pTable[i].id <= svs.maxclients )
			{
				pent = svs.clients[pSaveData->pTable[i].id - 1].edict;
				if ( active )
				{
					if ( !( pSaveData->pTable[i].flags & FENTTABLE_PLAYER ) )
						Sys_Error( "ENTITY IS NOT A PLAYER: %d\n", i );
					if ( svs.clients[pSaveData->pTable[i].id - 1].active && pent )
						EntityInit( pent, pSaveData->pTable[i].classname );
					else
						pent = NULL;
				}
			}
			else if ( active )
				pent = CreateNamedEntity( pSaveData->pTable[i].classname );
		}
		pSaveData->pTable[i].pent = pent;
	}

	for ( i = 0; i < pSaveData->tableCount; i++ )
	{
		pent = pSaveData->pTable[i].pent;
		pSaveData->currentIndex = i;
		pSaveData->size = pSaveData->pTable[i].location;
		pSaveData->pCurrentData = pSaveData->pBaseData + pSaveData->size;
		if ( pent && ( pSaveData->pTable[i].flags & levelMask ) )
		{
			if ( pSaveData->pTable[i].flags & FENTTABLE_GLOBAL )
			{
				Con_DPrintf( "Merging changes for global: %s\n", pr_strings + pSaveData->pTable[i].classname );
				gEntityInterface.pfnRestore( pent, pSaveData, 1 );
				ED_Free( pent );
			}
			else
			{
				Con_DPrintf( "Transferring %s (%d)\n", pr_strings + pSaveData->pTable[i].classname, NUM_FOR_EDICT( pent ) );
				if ( gEntityInterface.pfnRestore( pent, pSaveData, 0 ) < 0 )
					ED_Free( pent );
				else
				{
					SV_LinkEdict( pent, false );
					if ( !( pSaveData->pTable[i].flags & FENTTABLE_PLAYER ) && EntityInSolid( pent ) )
					{
						Con_DPrintf( "Suppressing %s\n", pr_strings + pSaveData->pTable[i].classname );
						ED_Free( pent );
					}
					else
					{
						pSaveData->pTable[i].flags = FENTTABLE_REMOVED;
						movedCount++;
					}
				}
			}
		}
	}
	return movedCount;
}

void LoadAdjacentEntities( const char *pOldLevel, const char *pLandmarkName )
{
	SAVERESTOREDATA currentLevelData;
	SAVERESTOREDATA *pSaveData;
	SAVE_HEADER header;
	vec3_t landmarkOrigin;
	int i, test, flags, index, movedCount = 0;

	Q_memset( &currentLevelData, 0, sizeof( currentLevelData ) );
	gGlobalVariables.pSaveData = &currentLevelData;
	gEntityInterface.pfnParmsChangeLevel();
	for ( i = 0; i < currentLevelData.connectionCount; i++ )
	{
		for ( test = 0; test < i; test++ )
		{
			if ( !Q_strcmp( currentLevelData.levelList[i].mapName, currentLevelData.levelList[test].mapName ) )
				break;
		}
		if ( test < i )
			continue;

		pSaveData = LoadSaveData( currentLevelData.levelList[i].mapName );
		if ( !pSaveData )
			continue;

		ParseSaveTables( pSaveData, &header, 0 );
		EntityPatchRead( pSaveData, currentLevelData.levelList[i].mapName );
		pSaveData->time = sv.time;
		pSaveData->fUseLandmark = 1;
		LandmarkOrigin( &currentLevelData, landmarkOrigin, pLandmarkName );
		LandmarkOrigin( pSaveData, pSaveData->vecLandmarkOffset, pLandmarkName );
		VectorSubtract( landmarkOrigin, pSaveData->vecLandmarkOffset, pSaveData->vecLandmarkOffset );

		flags = 0;
		if ( !Q_strcmp( currentLevelData.levelList[i].mapName, pOldLevel ) )
			flags |= FENTTABLE_PLAYER;
		index = -1;
		while ( ( index = EntryInTable( pSaveData, sv.name, index ) ) >= 0 )
			flags |= 1 << index;
		if ( flags )
			movedCount = CreateEntityList( pSaveData, flags );
		if ( movedCount )
			EntityPatchWrite( pSaveData, currentLevelData.levelList[i].mapName );
		SaveExit( pSaveData );
	}
	gGlobalVariables.pSaveData = NULL;
}

int FileSize( FileHandle_t pFile )
{
	if ( !pFile )
		return 0;
	return FS_Size( pFile );
}

void FileCopy( FileHandle_t pOutput, FileHandle_t pInput, int fileSize )
{
	char buf[1024];
	int size;
	while ( fileSize > 0 )
	{
		size = fileSize > (int)sizeof( buf ) ? sizeof( buf ) : fileSize;
		FS_Read( buf, size, 1, pInput );
		FS_Write( buf, size, 1, pOutput );
		fileSize -= size;
	}
}

void DirectoryCopy( const char *pPath, FileHandle_t pFile )
{
	const char *findfn;
	char basefindfn[260];
	int fileSize;
	FILE *pCopy;
	char szName[260];

	for ( findfn = Sys_FindFirst( pPath, basefindfn ); findfn; findfn = Sys_FindNext( basefindfn ) )
	{
		snprintf( szName, sizeof( szName ), "%s%s", Host_SaveGameDirectory(), findfn );
		COM_FixSlashes( szName );
		pCopy = FS_OpenPathID( szName, "rb", "GAMECONFIG" );
		fileSize = FileSize( pCopy );
		FS_Write( findfn, sizeof( basefindfn ), 1, pFile );
		FS_Write( &fileSize, sizeof( fileSize ), 1, pFile );
		FileCopy( pFile, pCopy, fileSize );
		FS_Close( pCopy );
	}
	Sys_FindClose();
}

void DirectoryExtract( FileHandle_t pFile, int fileCount )
{
	int i, fileSize;
	FILE *pCopy;
	char szName[260], fileName[260];
	for ( i = 0; i < fileCount; i++ )
	{
		FS_Read( fileName, sizeof( fileName ), 1, pFile );
		fileName[sizeof( fileName ) - 1] = 0;
		FS_Read( &fileSize, sizeof( fileSize ), 1, pFile );
		char *pchFileExtension = COM_LastFileExtension( fileName );
		if ( !pchFileExtension || Q_strstr( fileName, "\\" ) || Q_strstr( fileName, ":" ) ||
			Q_strstr( fileName, ".." ) || Q_strstr( fileName, "~" ) || fileName[0] == '/' ||
			pchFileExtension[0] != 'H' || pchFileExtension[1] != 'L' )
		{
			FS_Seek( pFile, fileSize, FILESYSTEM_SEEK_CURRENT );
			continue;
		}
		snprintf( szName, sizeof( szName ), "%s%s", Host_SaveGameDirectory(), fileName );
		COM_FixSlashes( szName );
		pCopy = FS_OpenPathID( szName, "wb", "GAMECONFIG" );
		FileCopy( pCopy, pFile, fileSize );
		FS_Close( pCopy );
	}
}

int DirectoryCount( const char *pPath )
{
	int count = 0;
	const char *findfn;
	for ( findfn = Sys_FindFirstPathID( pPath, "GAMECONFIG" ); findfn; findfn = Sys_FindNext( NULL ) )
		count++;
	Sys_FindClose();
	return count;
}

void Host_ClearSaveDirectory( void )
{
	char szName[260];
	const char *pfn = NULL;

	snprintf( szName, sizeof( szName ), "%s", Host_SaveGameDirectory() );
	strncat( szName, "*.HL?", sizeof( szName ) - strlen( szName ) - 1 );
	COM_FixSlashes( szName );
	pfn = Sys_FindFirstPathID( szName, "GAMECONFIG" );
	if ( pfn )
	{
		Sys_FindClose();

		snprintf( szName, sizeof( szName ), "%s", Host_SaveGameDirectory() );
		COM_FixSlashes( szName );
		FS_CreateDirHierarchy( szName, "GAMECONFIG" );
		strncat( szName, "*.HL?", sizeof( szName ) - strlen( szName ) - 1 );
		pfn = Sys_FindFirstPathID( szName, "GAMECONFIG" );

		while ( pfn )
		{
			snprintf( szName, sizeof( szName ), "%s%s", Host_SaveGameDirectory(), pfn );
			FS_RemoveFile( szName, "GAMECONFIG" );
			pfn = Sys_FindNext( NULL );
		}
	}
	Sys_FindClose();
}

void Host_ClearGameState( void )
{
	S_StopAllSounds( true );
	Host_ClearSaveDirectory();
	if ( gEntityInterface.pfnResetGlobalState )
		gEntityInterface.pfnResetGlobalState();
}

void Host_Changelevel2_f( void )
{
	char level[64], oldlevel[64], _startspot[64], *startspot = NULL;
	SAVERESTOREDATA *pSaveData;
	qboolean newUnit = false;
	giActive = DLL_TRANS;
	if ( Cmd_Argc() < 2 )
	{
		Con_Printf( "changelevel2 <levelname> : continue game on a new level in the unit\n" );
		return;
	}
	if ( !sv.active || cls.demoplayback || sv.paused )
	{
		Con_Printf( "Only the server may changelevel\n" );
		return;
	}
	if ( svs.maxclients > 1 )
	{
		Con_Printf( "changelevel2 <levelname> : not for use with multiplayer games\n" );
		return;
	}

	SCR_BeginLoadingPlaque( true );
	S_StopAllSounds( true );
	Q_strncpy( level, Cmd_Argv( 1 ), sizeof( level ) - 1 );
	level[sizeof( level ) - 1] = 0;
	if ( Cmd_Argc() != 2 )
	{
		Q_strncpy( _startspot, Cmd_Argv( 2 ), sizeof( _startspot ) - 1 );
		_startspot[sizeof( _startspot ) - 1] = 0;
		if ( _startspot[0] )
			startspot = _startspot;
	}
	Q_strncpy( oldlevel, sv.name, sizeof( oldlevel ) - 1 );
	oldlevel[sizeof( oldlevel ) - 1] = 0;

	pSaveData = SaveGamestate();
	SV_ServerShutdown();
	FS_LogLevelLoadStarted( level );
	if ( !SV_SpawnServer( false, level, startspot ) )
	{
		Sys_Error( "Host_Changelevel2: Couldn't load map %s\n", level );
		return;
	}
	if ( pSaveData )
		SaveExit( pSaveData );
	if ( !LoadGamestate( level, 0 ) )
	{
		SV_LoadEntities();
		newUnit = true;
	}
	LoadAdjacentEntities( oldlevel, startspot );
	sv.paused = true;
	sv.loadgame = true;
	gGlobalVariables.time = sv.time;
	if ( newUnit && sv_newunit.value )
		Host_ClearSaveDirectory();
	SV_ActivateServer( 0 );
	Steam_UpdateRichPresence();
}

void Host_Version_f( void )
{
	Con_Printf( "Protocol version %i\nExe version %s (%s)\n", PROTOCOL_VERSION, gpszVersionString, gpszProductString );
	Con_Printf( "Exe build: " ENGINE_BUILD_TIME " " ENGINE_BUILD_DATE " (%i)\n", build_number() );
}

void Host_FullInfo_f( void )
{
	char key[512], value[512];
	char *s;
	int i;
	if ( Cmd_Argc() != 2 )
	{
		Con_Printf( "fullinfo <complete info string>\n" );
		return;
	}
	s = Cmd_Argv( 1 );
	if ( *s == '\\' )
		s++;
	while ( *s )
	{
		for ( i = 0; i < sizeof( key ) - 1; i++ )
		{
			if ( !*s || *s == '\\' )
				break;
			key[i] = *s++;
		}
		key[i] = 0;
		if ( !*s )
		{
			Con_Printf( "MISSING VALUE\n" );
			return;
		}

		s++;
		for ( i = 0; i < sizeof( value ) - 1; i++ )
		{
			if ( !*s || *s == '\\' )
				break;
			value[i] = *s++;
		}
		value[i] = 0;
		if ( *s )
			s++;
		if ( cmd_source == src_command )
		{
			Info_SetValueForKey( cls.userinfo, key, value, 256 );
			Cmd_ForwardToServer();
			return;
		}
		Info_SetValueForKey( host_client->userinfo, key, value, 256 );
		host_client->sendinfo = true;
	}
}

void Host_KillVoice_f( void )
{
	Voice_Deinit();
}

void Host_SetInfo_f( void )
{
	if ( Cmd_Argc() == 1 )
	{
		Info_Print( cls.userinfo );
		return;
	}
	if ( Cmd_Argc() != 3 )
	{
		Con_Printf( "usage: setinfo [ <key> <value> ]\n" );
		return;
	}
	if ( cmd_source == src_command )
	{
		Info_SetValueForKey( cls.userinfo, Cmd_Argv( 1 ), Cmd_Argv( 2 ), 256 );
		Cmd_ForwardToServer();
		return;
	}
	Info_SetValueForKey( host_client->userinfo, Cmd_Argv( 1 ), Cmd_Argv( 2 ), 256 );
	host_client->sendinfo = true;
}

void Host_Say( qboolean teamonly )
{
	client_t *client, *save;
	int j;
	char *p;
	char text[128];
	// Both engines record this local as false, including in the two wrappers.
	qboolean fromServer = false;

	if ( cls.state != ca_dedicated )
	{
		if ( cmd_source == src_command )
			Cmd_ForwardToServer();
		return;
	}
	if ( Cmd_Argc() < 2 )
		return;
	p = Cmd_Args();
	if ( !p )
		return;
	save = host_client;
	if ( *p == '"' )
	{
		p++;
		p[Q_strlen( p ) - 1] = 0;
	}

	snprintf( text, sizeof( text ), "%c<%s> ", 1, Cvar_VariableString( "hostname" ) );
	if ( Q_strlen( p ) > 63 )
		p[63] = 0;
	j = sizeof( text ) - 2 - Q_strlen( text );
	if ( Q_strlen( p ) > j )
		p[j] = 0;
	Q_strcat( text, p );
	Q_strcat( text, "\n" );

	for ( j = 0, client = svs.clients; j < svs.maxclients; j++, client++ )
	{
		if ( !client || !client->active || !client->spawned )
			continue;
		if ( client->fakeclient )
			continue;

		host_client = client;
		PF_MessageBegin_I( MSG_ONE, RegUserMsg( "SayText", -1 ), NULL, &sv.edicts[j+1] );
		PF_WriteByte_I( 0 );
		PF_WriteString_I( text );
		PF_MessageEnd_I();
	}
	host_client = save;
	Sys_Printf( "%s", text + 1 );
	Log_Printf( "Server say \"%s\"\n", p );
}

void Host_Say_f( void )
{
	Host_Say( false );
}

void Host_Say_Team_f( void )
{
	Host_Say( true );
}

void Host_Tell_f( void )
{
	client_t *client, *save;
	int j;
	char *p;
	char text[64];
	char *tellmsg;
	if ( cmd_source == src_command )
	{
		Cmd_ForwardToServer();
		return;
	}
	if ( Cmd_Argc() < 3 )
		return;
	p = Cmd_Args();
	if ( !p )
		return;
	snprintf( text, sizeof( text ), "%s TELL: ", host_client->name );
	if ( *p == '"' )
	{
		p++;
		p[Q_strlen( p ) - 1] = 0;
	}

	j = sizeof( text ) - 2 - Q_strlen( text );
	if ( Q_strlen( p ) > j )
		p[j] = 0;
	tellmsg = Q_strstr( p, Cmd_Argv( 1 ) );
	if ( tellmsg )
		Q_strcat( text, tellmsg + Q_strlen( Cmd_Argv( 1 ) ) );
	else
		Q_strcat( text, p );
	Q_strcat( text, "\n" );

	save = host_client;
	for ( j = 0, client = svs.clients; j < svs.maxclients; j++, client++ )
	{
		if ( !client->active || !client->spawned || client->fakeclient )
			continue;
		if ( Q_strcasecmp( client->name, Cmd_Argv( 1 ) ) )
			continue;
		host_client = client;
		PF_MessageBegin_I( MSG_ONE, RegUserMsg( "SayText", -1 ), NULL, &sv.edicts[j+1] );
		PF_WriteByte_I( 0 );
		PF_WriteString_I( text );
		PF_MessageEnd_I();
		break;
	}
	host_client = save;
}

void Host_Kill_f( void )
{
	if ( cmd_source == src_command )
	{
		Cmd_ForwardToServer();
		return;
	}
	if ( sv_player->v.health <= 0 )
	{
		SV_ClientPrintf( "Can't suicide -- already dead!\n" );
		return;
	}
	if ( !host_client->active || !host_client->connected || !host_client->spawned )
	{
		SV_ClientPrintf( "Can't kill yourself -- you're not connected!\n" );
		return;
	}
	gGlobalVariables.time = sv.time;
	gEntityInterface.pfnClientKill( sv_player );
}

void Host_TogglePause_f( void )
{
	if ( cmd_source == src_command )
	{
		Cmd_ForwardToServer();
		return;
	}
	if ( !pausable.value )
		SV_ClientPrintf( "Pause not allowed.\n" );
	else
	{
		sv.paused ^= 1;
		if ( sv.paused )
			SV_BroadcastPrintf( "%s paused the game\n", pr_strings + sv_player->v.netname );
		else
			SV_BroadcastPrintf( "%s unpaused the game\n", pr_strings + sv_player->v.netname );
		MSG_WriteByte( &sv.reliable_datagram, svc_setpause );
		MSG_WriteByte( &sv.reliable_datagram, sv.paused );
	}
	Steam_UpdateRichPresence();
}

void Host_Pause_f( void )
{
	if ( !cl.levelname[0] )
		return;
	if ( cmd_source == src_command )
	{
		Cmd_ForwardToServer();
		return;
	}
	if ( !pausable.value )
		return;
	Steam_UpdateRichPresence();
	sv.paused = true;
	MSG_WriteByte( &sv.reliable_datagram, svc_setpause );
	MSG_WriteByte( &sv.reliable_datagram, sv.paused );
	Steam_UpdateRichPresence();
}

void Host_Unpause_f( void )
{
	if ( !cl.levelname[0] )
		return;
	if ( cmd_source == src_command )
	{
		Cmd_ForwardToServer();
		return;
	}
	if ( !pausable.value )
		return;
	Steam_UpdateRichPresence();
	sv.paused = false;
	MSG_WriteByte( &sv.reliable_datagram, svc_setpause );
	MSG_WriteByte( &sv.reliable_datagram, sv.paused );
	Steam_UpdateRichPresence();
}

#ifdef HW_ENGINE
edict_t *FindViewthing( void )
{
	int i;
	edict_t *e;
	for ( i = 0; i < sv.num_edicts; i++ )
	{
		e = &sv.edicts[i];
		if ( !Q_strcmp( pr_strings + e->v.classname, "viewthing" ) )
			return e;
	}
	Con_Printf( "No viewthing on map\n" );
	return NULL;
}

void Host_Viewmodel_f( void )
{
	edict_t *e;
	model_t *m;

	e = FindViewthing();
	if ( !e )
		return;
	m = Mod_ForName( Cmd_Argv( 1 ), false, false );
	if ( !m )
	{
		Con_Printf( "Can't load %s\n", Cmd_Argv( 1 ) );
		return;
	}
	e->v.frame = 0;
	cl.model_precache[e->v.modelindex] = m;
}

void Host_Viewframe_f( void )
{
	edict_t *e;
	int f;
	model_t *m;

	e = FindViewthing();
	if ( !e )
		return;
	m = CL_GetModelByIndex( e->v.modelindex );
	f = Q_atoi( Cmd_Argv( 1 ) );
	if ( f >= m->numframes )
		f = m->numframes - 1;
	e->v.frame = f;
}

void PrintFrameName( model_t *m, int frame )
{
	aliashdr_t *hdr;
	maliasframedesc_t *pframedesc;

	hdr = Mod_Extradata( m );
	if ( !hdr )
		return;
	pframedesc = &hdr->frames[frame];
	Con_Printf( "frame %i: %s\n", frame, pframedesc->name );
}

void Host_Viewnext_f( void )
{
	edict_t *e;
	model_t *m;

	e = FindViewthing();
	if ( !e )
		return;
	m = CL_GetModelByIndex( e->v.modelindex );
	e->v.frame++;
	if ( e->v.frame >= m->numframes )
		e->v.frame = m->numframes - 1;
	PrintFrameName( m, e->v.frame );
}

void Host_Viewprev_f( void )
{
	edict_t *e;
	model_t *m;

	e = FindViewthing();
	if ( !e )
		return;
	m = CL_GetModelByIndex( e->v.modelindex );
	e->v.frame--;
	if ( e->v.frame < 0 )
		e->v.frame = 0;
	PrintFrameName( m, e->v.frame );
}
#endif

void Host_Interp_f( void )
{
	r_dointerp = !r_dointerp;
	if ( !r_dointerp )
		Con_Printf( "Frame Interpolation OFF\n" );
	else
		Con_Printf( "Frame Interpolation ON\n" );
}

void Host_NextDemo( void )
{
	char str[1024];
	if ( cls.demonum == -1 )
		return;
	SCR_BeginLoadingPlaque( false );
	if ( !cls.demos[cls.demonum][0] || cls.demonum == ARRAYSIZE( cls.demos ) )
	{
		cls.demonum = 0;
		if ( !cls.demos[cls.demonum][0] )
		{
			Con_Printf( "No demos listed with startdemos\n" );
			cls.demonum = -1;
			return;
		}
	}

	snprintf( str, sizeof( str ), "playdemo %s\n", cls.demos[cls.demonum] );
	Cbuf_InsertText( str );
	cls.demonum++;
}

void Host_Startdemos_f( void )
{
	int i, c;
	if ( cls.state == ca_dedicated )
	{
		if ( !sv.active )
			Con_Printf( "Cannot play demos on a dedicated server.\n" );
		return;
	}
	c = Cmd_Argc() - 1;
	if ( c > (int)ARRAYSIZE( cls.demos ) )
	{
		c = ARRAYSIZE( cls.demos );
		Con_Printf( "Max %i demos in demoloop\n", c );
	}
	Con_Printf( "%i demo(s) in loop\n", c );
	for ( i = 1; i <= c; i++ )
	{
		Q_strncpy( cls.demos[i - 1], Cmd_Argv( i ), sizeof( cls.demos[i - 1] ) - 1 );
		cls.demos[i - 1][sizeof( cls.demos[i - 1] ) - 1] = 0;
		cls.demos[i - 1][strcspn( cls.demos[i - 1], ";\n" )] = 0;
	}
	if ( !sv.active && cls.demonum != -1 && !cls.demoplayback )
	{
		cls.demonum = 0;
		Host_NextDemo();
	}
	else
		cls.demonum = -1;
}

void Host_Demos_f( void )
{
	if ( cls.state == ca_dedicated )
		return;
	if ( cls.demonum == -1 )
		cls.demonum = 0;
	CL_Disconnect_f();
	Host_NextDemo();
}

void Host_Stopdemo_f( void )
{
	if ( cls.state == ca_dedicated || !cls.demoplayback )
		return;
	CL_StopPlayback();
	CL_Disconnect();
}

void Host_EndSection( const char *pszSection )
{
	giActive = 2;
	giSubState = 1;
	giStateInfo = 1;

	if ( !pszSection || !*pszSection )
		Con_Printf( " endsection with no arguments\n" );
	else if ( !Q_stricmp( pszSection, "_oem_end_training" ) )
		giStateInfo = 1;
	else if ( !Q_stricmp( pszSection, "_oem_end_logo" ) )
		giStateInfo = 2;
	else if ( !Q_stricmp( pszSection, "_oem_end_demo" ) )
		giStateInfo = 3;
	else
		Con_DPrintf( " endsection with unknown Section keyvalue\n" );

	Cbuf_AddText( "\ndisconnect\n" );
}

void Host_Soundfade_f( void )
{
	int percent, inTime, holdTime, outTime;
	if ( Cmd_Argc() != 3 && Cmd_Argc() != 5 )
	{
		Con_Printf( "soundfade <percent> <hold> [<out> <int>]\n" );
		return;
	}

	percent = Q_atoi( Cmd_Argv( 1 ) );
	percent = percent > 100 ? 100 : percent;
	percent = percent < 0 ? 0 : percent;
	holdTime = Q_atoi( Cmd_Argv( 2 ) );
	if ( holdTime > 255 )
		holdTime = 255;
	inTime = outTime = 0;
	if ( Cmd_Argc() == 5 )
	{
		outTime = Q_atoi( Cmd_Argv( 3 ) );
		if ( outTime > 255 )
			outTime = 255;
		inTime = Q_atoi( Cmd_Argv( 4 ) );
		if ( inTime > 255 )
			inTime = 255;
	}

	cls.soundfade.nStartPercent = percent;
	cls.soundfade.soundFadeStartTime = realtime;
	cls.soundfade.soundFadeOutTime = outTime;
	cls.soundfade.soundFadeHoldTime = holdTime;
	cls.soundfade.soundFadeInTime = inTime;
}

void Host_KillServer_f( void )
{
	if ( cls.state != ca_dedicated )
	{
		CL_Disconnect_f();
		return;
	}
	if ( sv.active )
		Host_ShutdownServer( false );
	if ( cls.state != ca_dedicated )
		NET_Config( false );
}

void Host_VoiceRecordStart_f( void )
{
	if ( cls.state == ca_active )
	{
		const char *pUncompressedFile = NULL, *pDecompressedFile = NULL, *pInputFile = NULL;
		if ( (int)voice_recordtofile.value )
		{
			pUncompressedFile = "voice_micdata.wav";
			pDecompressedFile = "voice_decompressed.wav";
		}
		if ( (int)voice_inputfromfile.value )
			pInputFile = "voice_input.wav";
		Voice_RecordStart( pUncompressedFile, pDecompressedFile, pInputFile );
	}
}

void Host_VoiceRecordStop_f( void )
{
	if ( cls.state == ca_active && Voice_IsRecording() )
	{
		CL_AddVoiceToDatagram( true );
		Voice_RecordStop();
	}
}

#ifdef HW_ENGINE
#ifdef SW_ENGINE
#include "ivideomode.h"
#endif

void Host_SetRenderer_f( void )
{
	int hardware = 1, windowed = 0;

	if ( cls.state == ca_dedicated || ( Cmd_Argc() != 2 && Cmd_Argc() != 3 ) )
		return;
	if ( !stricmp( Cmd_Argv( 1 ), "software" ) )
		hardware = 0;
	else if ( !stricmp( Cmd_Argv( 1 ), "gl" ) )
		hardware = 1;
	else if ( !stricmp( Cmd_Argv( 1 ), "d3d" ) )
		hardware = 2;

	if ( Cmd_Argc() == 3 )
		windowed = !stricmp( Cmd_Argv( 2 ), "windowed" );
	VideoMode_SwitchMode( hardware, windowed );
}

void Host_SetVideoMode_f( void )
{
	int w, h, bpp;
	if ( cls.state == ca_dedicated || ( Cmd_Argc() != 3 && Cmd_Argc() != 4 ) )
		return;
	w = Q_atoi( Cmd_Argv( 1 ) );
	h = Q_atoi( Cmd_Argv( 2 ) );
	bpp = Cmd_Argc() == 4 ? Q_atoi( Cmd_Argv( 3 ) ) : 16;
	VideoMode_SetVideoMode( w, h, bpp );
}

void Host_SetGameDir_f( void )
{
	char *pDir;
	if ( Cmd_Argc() < 1 || !g_pPostRestartCmdLineArgs )
		return;

	pDir = Cmd_Argv( 1 );
	if ( !pDir || pDir[0] == '/' || Q_strstr( pDir, ":" ) || Q_strstr( pDir, ".." ) || Q_strstr( pDir, "\\" ) )
	{
		Con_Printf( "Couldn't set gamedir to %s (contains illegal characters)\n", pDir );
		return;
	}
	strcat( g_pPostRestartCmdLineArgs, " -game " );
	strcat( g_pPostRestartCmdLineArgs, Cmd_Argv( 1 ) );
}
#endif

// Unregistered diagnostic preserved from the original server.
void Host_Crash_f( void )
{
	int *p = NULL;
	*p = 0xdeadbeef;
}

void Host_InitCommands( void )
{
#ifdef HW_ENGINE
	if ( !g_bIsDedicatedServer )
	{
		Cmd_AddCommandWithFlags( "cd", CD_Command_f, CMD_FL_FILTERSTUFFTEXT );
		Cmd_AddCommand( "mp3", MP3_Command_f );
		Cmd_AddCommand( "_careeraudio", CareerAudio_Command_f );
	}
#endif

	Cmd_AddCommand( "shutdownserver", Host_KillServer_f );
	Cmd_AddCommand( "soundfade", Host_Soundfade_f );
	Cmd_AddCommand( "status", Host_Status_f );
	Cmd_AddCommand( "stat", Host_Status_Formatted_f );
	Cmd_AddCommandWithFlags( "quit", Host_Quit_f, CMD_FL_PRIVILEGED );
#ifdef HW_ENGINE
	if ( !g_bIsDedicatedServer )
	{
		Cmd_AddCommandWithFlags( "_restart", Host_Quit_Restart_f, CMD_FL_PRIVILEGED );
		Cmd_AddCommandWithFlags( "_setrenderer", Host_SetRenderer_f, CMD_FL_PRIVILEGED );
		Cmd_AddCommandWithFlags( "_setvideomode", Host_SetVideoMode_f, CMD_FL_PRIVILEGED );
		Cmd_AddCommandWithFlags( "_setgamedir", Host_SetGameDir_f, CMD_FL_PRIVILEGED );
		Cmd_AddCommandWithFlags( "_sethdmodels", Host_SetHDModels_f, CMD_FL_PRIVILEGED );
		Cmd_AddCommandWithFlags( "_setaddons_folder", Host_SetAddonsFolder_f, CMD_FL_PRIVILEGED );
	}
#endif

	Cmd_AddCommand( "exit", Host_Quit_f );
	Cmd_AddCommand( "map", Host_Map_f );
	Cmd_AddCommand( "career", Host_Career_f );
	Cmd_AddCommand( "maps", Host_Maps_f );
	Cmd_AddCommand( "restart", Host_Restart_f );
	Cmd_AddCommand( "reload", Host_Reload_f );
	Cmd_AddCommand( "changelevel", Host_Changelevel_f );
	Cmd_AddCommand( "changelevel2", Host_Changelevel2_f );
	Cmd_AddCommand( "reconnect", Host_Reconnect_f );
	Cmd_AddCommand( "version", Host_Version_f );
	Cmd_AddCommandWithFlags( "say", Host_Say_f, CMD_FL_FILTERSTUFFTEXT );
	Cmd_AddCommand( "say_team", Host_Say_Team_f );
	Cmd_AddCommand( "tell", Host_Tell_f );
	Cmd_AddCommandWithFlags( "kill", Host_Kill_f, CMD_FL_PRIVILEGED );
	Cmd_AddCommand( "pause", Host_TogglePause_f );
	Cmd_AddCommand( "setpause", Host_Pause_f );
	Cmd_AddCommand( "unpause", Host_Unpause_f );
	Cmd_AddCommand( "kick", Host_Kick_f );
	Cmd_AddCommand( "ping", Host_Ping_f );
	Cmd_AddCommandWithFlags( "motd", Host_Motd_f, CMD_FL_PRIVILEGED );
	Cmd_AddCommandWithFlags( "motd_write", Host_Motd_Write_f, CMD_FL_PRIVILEGED );
	Cmd_AddCommand( "stats", Host_Stats_f );
	Cmd_AddCommand( "inputset_menu", Host_InputSet_Menu_f );
	Cmd_AddCommand( "inputset_game", Host_InputSet_Game_f );
	Cmd_AddCommand( "richpresence_override", Host_SetRichPresenceOverride_f );
	Cmd_AddCommand( "richpresence_nicemap", Host_SetRichPresenceNiceMap_f );
	Cmd_AddCommand( "richpresence_update", Host_SetRichPresenceUpdate_f );
	Cmd_AddCommand( "richpresence_gamemode", Host_SetRichPresenceGameMode_f );
	Cmd_AddCommand( "show_osk", Host_ShowOSK_f );
	Cmd_AddCommand( "load", Host_Loadgame_f );
	Cmd_AddCommand( "save", Host_Savegame_f );
	Cmd_AddCommand( "autosave", Host_AutoSave_f );
	Cmd_AddCommandWithFlags( "writecfg", Host_WriteCustomConfig, CMD_FL_PRIVILEGED );
#ifdef HW_ENGINE
	if ( !g_bIsDedicatedServer )
	{
		Cmd_AddCommand( "+voicerecord", Host_VoiceRecordStart_f );
		Cmd_AddCommand( "-voicerecord", Host_VoiceRecordStop_f );
	}
#endif

	Cmd_AddCommand( "startdemos", Host_Startdemos_f );
	Cmd_AddCommand( "demos", Host_Demos_f );
	Cmd_AddCommand( "stopdemo", Host_Stopdemo_f );
	Cmd_AddCommandWithFlags( "setinfo", Host_SetInfo_f, CMD_FL_FILTERSTUFFTEXT );
	Cmd_AddCommand( "fullinfo", Host_FullInfo_f );
	Cmd_AddCommand( "god", Host_God_f );
	Cmd_AddCommand( "notarget", Host_Notarget_f );
	Cmd_AddCommand( "fly", Host_Fly_f );
	Cmd_AddCommand( "noclip", Host_Noclip_f );
#ifdef HW_ENGINE
	if ( !g_bIsDedicatedServer )
	{
		Cmd_AddCommand( "viewmodel", Host_Viewmodel_f );
		Cmd_AddCommand( "viewframe", Host_Viewframe_f );
		Cmd_AddCommand( "viewnext", Host_Viewnext_f );
		Cmd_AddCommand( "viewprev", Host_Viewprev_f );
	}
#endif

	Cmd_AddCommand( "mcache", Mod_Print );
	Cmd_AddCommand( "interp", Host_Interp_f );
	Cmd_AddCommand( "setmaster", Master_SetMaster_f );
	Cmd_AddCommand( "heartbeat", Master_Heartbeat_f );
	Cvar_RegisterVariable( &gHostMap );
	Cvar_RegisterVariable( &voice_recordtofile );
	Cvar_RegisterVariable( &voice_inputfromfile );
}

extern sv_blending_interface_t *g_pSvBlendingAPI;
void R_ResetSvBlending( void );
extern server_studio_api_t server_studio_api;
extern float rotationmatrix[3][4];
extern float bonetransform[128][3][4];

typedef int (*SV_BLENDING_INTERFACE_FUNC)( int, sv_blending_interface_t **, server_studio_api_t *, float (*)[3][4], float (*)[128][3][4] );

void SV_CheckBlendingInterface( void )
{
	int i;
	SV_BLENDING_INTERFACE_FUNC studio_interface;
	R_ResetSvBlending();
	for ( i = 0; i < g_iextdllMac; i++ )
	{
		studio_interface = (SV_BLENDING_INTERFACE_FUNC)dlsym( g_rgextdll[i].lDLLHandle, "Server_GetBlendingInterface" );
		if ( studio_interface )
		{
			if ( studio_interface( SV_BLENDING_INTERFACE_VERSION, &g_pSvBlendingAPI, &server_studio_api, &rotationmatrix, &bonetransform ) )
				return;
			Con_DPrintf( "Couldn't get server .dll studio model blending interface. Version mismatch?\n" );
			R_ResetSvBlending();
		}
	}
}

void SV_CheckSaveGameCommentInterface( void )
{
	int i;
	const char *pszFunction = "SV_SaveGameComment";
	SV_SAVEGAMECOMMENT_FUNC pTemp;
	for ( i = 0; i < g_iextdllMac; i++ )
	{
		pTemp = (SV_SAVEGAMECOMMENT_FUNC)dlsym( g_rgextdll[i].lDLLHandle, pszFunction );
		if ( pTemp )
		{
			g_pSaveGameCommentFunc = pTemp;
			return;
		}
	}
}
