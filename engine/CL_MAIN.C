#include "engine_common.h"
#ifdef SW_ENGINE
#include "client.h"
#include "model.h"
#include "mem.h"
#include "delta.h"
#include "engine_files.h"
#include "zone.h"
#include "host.h"
#include "server.h"
#else
#include "server_internal.h"
#endif
#include "cmd.h"
#include "cvar.h"
#include "cl_servercache.h"
#include "cl_entity.h"
#include "r_local.h"
#include "r_shared.h"
#include "cl_extrap.h"
#include "pmove.h"
#include "render.h"
#include "conprint.h"
#include "hashpak.h"
#include "vgui_intwrap2.h"
#include "info.h"
#include "client_api.h"
#include "sys.h"
#include "sound.h"
#include "decal.h"
#include "screen.h"
#ifndef SW_ENGINE
#include "voice.h"
#include "qgl.h"
#endif
#include "tmessage.h"
#include "cl_main.h"
#include "net_api_proto.h"
#include "cl_parse.h"
#include "cl_parsefn.h"
#include "cl_spectator.h"
#include "cl_pred.h"
#ifndef SW_ENGINE
#include "cl_draw.h"
#endif
#include "cl_tent.h"
#include "vid.h"
#include "crc.h"
#include "con_nprint.h"
#include "sv_game.h"

const char *Steam_GetCommunityName( void );
int DispatchDirectUserMsg( const char *pszName, int iSize, void *pBuf );
void TextMessageShutdown( void );
void FS_RemoveFile( const char *pRelativePath, const char *pathID );
void Sequence_Init( void );
extern cvar_t host_framerate;
#ifdef SW_ENGINE
extern cvar_t cl_himodels;
#endif
extern cvar_t cl_gamegauge;
void CL_Record_f( void );
void CL_PlayDemo_f( void );
void CL_ViewDemo_f( void );
void CL_TimeDemo_f( void );
void CL_GameGauge_f( void );
void CL_ListDemo_f( void );
void CL_AppendDemo_f( void );
void CL_RemoveDemo_f( void );
void CL_SwapDemo_f( void );
void CL_SetDemoInfo_f( void );
void CL_WavePlayLen_f( void );
void CL_HTTPCancel_f( void );
qboolean Voice_GetLoopback( void );
void MSG_WriteUsercmd( sizebuf_t *buf, usercmd_t *to, usercmd_t *from );
extern cvar_t host_limitlocal;
void HPAK_RemoveLump( char *pakname, struct resource_s *pResource );
qboolean HPAK_ResourceForHash( char *pakname, unsigned char *hash, struct resource_s *pResourceEntry );
qboolean HPAK_GetDataPointer( char *pakname, struct resource_s *pResource, unsigned char **pbuffer, int *bufsize );
void COM_Munge( unsigned char *data, int len, int seq );
void VID_TakeSnapshot( const char *pFilename );
void VID_WriteBuffer( const char *pFilename );
extern int r_dlightactive;
extern int r_dlightchanged;
FileHandle_t FS_OpenPathID( const char *pFileName, const char *pOptions, const char *pathID );
void Sys_GetCDKey( char *pszCDKey, int *nLength, int *bDedicated );
int Steam_GSInitiateGameConnection( void *pData, int cbMaxData, uint64 steamID, uint32 unIPServer, uint16 usPortServer, qboolean bSecure );
void SCR_EndLoadingPlaque( void );
void FS_LogLevelLoadFinished( const char *name );
void VGuiWrap2_LoadingFinished( const char *resourceType, const char *resourceName );
void Sequence_OnLevelLoad( const char *mapName );
void StartLoadingProgressBar( const char *loadingType, int numProgressPoints );
qboolean CL_ReadDemoMessage( void );
extern char gDownloadFile[256];
void SetSecondaryProgressBar( float progress );
void SetSecondaryProgressBarText( const char *statusText );
extern cvar_t scr_downloading;
void HPAK_FlushHostQueue( void );
void Host_ClearMemory( qboolean bQuiet );
void Steam_GSTerminateGameConnection( void );
void NET_CheckCleanupFakeIPConnection( netsrc_t socketnumber, netadr_t *remote_address );
void VGuiWrap2_NotifyOfServerDisconnect( void );
void StopLoadingProgressBar( void );
extern cvar_t sv_allow_autoaim;
extern cvar_t sv_allow_shaders;
extern cvar_t sys_timescale;
extern CareerStateType g_careerState;
void SetCareerAudioState( int paused );
void S_StopAllSounds( qboolean clear );
void CL_Stop_f( void );
void FS_LogLevelLoadStarted( const char *name );
qboolean NET_LeaveGroup( netsrc_t sock, netadr_t addr );
void Netchan_UpdateProgress( netchan_t *chan );
void Q_strncpy_s( char *dest, const char *src, int count );
void Host_ShutdownServer( qboolean crash );
void COM_ExplainDisconnection( qboolean bPrint, char *fmt, ... );
void S_BeginPrecaching( void );
sfx_t *S_PrecacheSound( char *name );
void S_EndPrecaching( void );
void Draw_DecalSetName( int decal, char *name );
char *Mem_Strdup( const char *strSource );
void HPAK_AddLump( qboolean bUseQueue, char *pakname, struct resource_s *pResource, void *pData, FileHandle_t fpSource );
void COM_HexConvert( const char *pszInput, int nInputLength, unsigned char *pOutput );
void SetLoadingProgressBarStatusText( const char *statusText );
void MSG_SkipString( void );
#define clc_stringcmd 3

unsigned short Q_ntohs( unsigned short us_in );
void VGuiWrap2_NotifyOfServerConnect( const char *game, int IP, int port );
void NET_FlushSocket( netsrc_t sock );
qboolean NET_JoinGroup( netsrc_t sock, netadr_t addr );
void NET_ClearLagData( qboolean bClient, qboolean bServer );
extern int msg_buckets[64];
extern int total_data[64];
extern qboolean gfExtendedError;
qboolean Host_IsServerActive( void );
qboolean Host_IsSinglePlayerGame( void );
extern cvar_t rcon_password;
extern qboolean noip;
void ContinueLoadingProgressBar( const char *loadingType, int progressPoint, float progressFraction );
void CL_StopPlayback( void );
int Net_StringToAdr( char *s, struct netadr_s *a );

typedef struct
{
	const char *name;
	float time;
} startup_timing_t;

playermove_t g_clmove;
int g_bRedirectedToProxy = 0;
cvar_t cl_weaponlistfix = { "cl_weaponlistfix", "0" };
cvar_t cl_fixtimerate = { "cl_fixtimerate", "7.5" };
cvar_t cl_showmessages = { "cl_showmessages", "0" };
cvar_t cl_connect_test = { "cl_connect_test", "0" };
cvar_t cl_needinstanced = { "cl_needinstanced", "0" };
cvar_t cl_showfps = { "cl_showfps", "0", FCVAR_ARCHIVE };
cvar_t cl_cmdbackup = { "cl_cmdbackup", "2", FCVAR_ARCHIVE };
cvar_t cl_showevents = { "cl_showevents", "0" };
cvar_t cl_clockreset = { "cl_clockreset", "0.1" };
cvar_t cl_himodels = { "cl_himodels", "0", FCVAR_ARCHIVE };
cvar_t cl_gaitestimation = { "cl_gaitestimation", "1" };
cvar_t cl_timeout = { "cl_timeout", "60", FCVAR_ARCHIVE };
cvar_t cl_shownet = { "cl_shownet", "0" };
cvar_t cl_showsizes = { "cl_showsizes", "0", FCVAR_SPONLY };
cvar_t cl_solid_players = { "cl_solid_players", "1" };
cvar_t cl_nodelta = { "cl_nodelta", "0" };
cvar_t cl_idealpitchscale = { "cl_idealpitchscale", "0.8", FCVAR_ARCHIVE };
cvar_t rcon_address = { "rcon_address", "", FCVAR_PRIVILEGED };
cvar_t rcon_port = { "rcon_port", "0", FCVAR_PRIVILEGED };
cvar_t cl_resend = { "cl_resend", "6.0" };
cvar_t cl_slisttimeout = { "cl_slist", "10.0" };
cvar_t cl_allow_download = { "cl_allowdownload", "1", FCVAR_ARCHIVE };
cvar_t cl_allow_upload = { "cl_allowupload", "1", FCVAR_ARCHIVE };
cvar_t cl_cmdrate = { "cl_cmdrate", "60", FCVAR_ARCHIVE };
cvar_t cl_download_ingame = { "cl_download_ingame", "1", FCVAR_ARCHIVE };
cvar_t cl_logofile = { "cl_logofile", "lambda", FCVAR_ARCHIVE };
cvar_t cl_logocolor = { "cl_logocolor", "orange", FCVAR_ARCHIVE };
cvar_t password = { "password", "", FCVAR_USERINFO };
cvar_t cl_name = { "name", "unnamed", FCVAR_ARCHIVE | FCVAR_USERINFO | FCVAR_PRINTABLEONLY | FCVAR_NOEXTRAWHITEPACE };
cvar_t team = { "team", "", FCVAR_ARCHIVE | FCVAR_USERINFO };
cvar_t skin = { "skin", "", FCVAR_ARCHIVE | FCVAR_USERINFO };
cvar_t cl_model = { "model", "", FCVAR_ARCHIVE | FCVAR_USERINFO };
cvar_t topcolor = { "topcolor", "0", FCVAR_ARCHIVE | FCVAR_USERINFO };
cvar_t bottomcolor = { "bottomcolor", "0", FCVAR_ARCHIVE | FCVAR_USERINFO };
cvar_t rate = { "rate", "30000", FCVAR_ARCHIVE | FCVAR_USERINFO | FCVAR_FILTERSTUFFTEXT };
cvar_t cl_updaterate = { "cl_updaterate", "60", FCVAR_ARCHIVE | FCVAR_USERINFO };
cvar_t cl_lw = { "cl_lw", "1", FCVAR_ARCHIVE | FCVAR_USERINFO };
cvar_t cl_lc = { "cl_lc", "1", FCVAR_ARCHIVE | FCVAR_USERINFO };
cvar_t cl_dlmax = { "cl_dlmax", "512", FCVAR_ARCHIVE | FCVAR_USERINFO };
cvar_t fs_lazy_precache = { "fs_lazy_precache", "0" };
cvar_t fs_precache_timings = { "fs_precache_timings", "0" };
cvar_t fs_perf_warnings = { "fs_perf_warnings", "0" };
cvar_t fs_startup_timings = { "fs_startup_timings", "0" };
cvar_t cl_mousegrab = { "cl_mousegrab", "1", FCVAR_ARCHIVE };
cvar_t m_rawinput = { "m_rawinput", "1", FCVAR_ARCHIVE };
cvar_t cl_skipvid = { "cl_skipvid", "0" };
cvar_t cl_filterstuffcmd = { "cl_filterstuffcmd", "0", FCVAR_ARCHIVE | FCVAR_PRIVILEGED };
cvar_t cl_fixmodelinterpolationartifacts = { "cl_fixmodelinterpolationartifacts", "1" };
startup_timing_t g_StartupTimings[32];
static int g_iCurrentTiming;
client_static_t cls;
client_state_t cl;
server_cache_t cached_servers[MAX_CACHED_SERVERS];
efrag_t cl_efrags[640];
cl_entity_t *cl_entities = NULL;
cl_entity_t cl_static_entities[32];
lightstyle_t cl_lightstyle[64];
dlight_t cl_dlights[32];
dlight_t cl_elights[64];
int cl_numvisedicts;
cl_entity_t *cl_visedicts[512];
int cl_playerindex;
int cl_snapshotnum;
qboolean cl_inmovie;
float g_LastScreenUpdateTime = 0.0f;
static char g_lastrconcommand[1024];
static netadr_t g_rconaddress;
static netadr_t g_GameServerAddress;
static float g_flInterpolationAmount = 0.1f;
static double frametime_remainder;

void AddStartupTiming( const char *name )
{
	g_iCurrentTiming++;
	g_StartupTimings[g_iCurrentTiming].name = name;
	g_StartupTimings[g_iCurrentTiming].time = Sys_FloatTime();
}

void SetupStartupTimings( void )
{
	g_iCurrentTiming = 0;
	g_StartupTimings[0].name = "Startup";
	g_StartupTimings[0].time = Sys_FloatTime();
}

void PrintStartupTimings( void )
{
	int i;

	Con_Printf( "Startup timings (%.2f total)\n", g_StartupTimings[g_iCurrentTiming].time - g_StartupTimings[0].time );
	Con_Printf( "    0.00    Startup\n" );
	for ( i = 1; i <= g_iCurrentTiming; ++i )
		Con_Printf( "    %.2f    %s\n", g_StartupTimings[i].time - g_StartupTimings[i-1].time, g_StartupTimings[i].name );
}

void CL_CheckClientState( void )
{
	if ( (cls.state == ca_connected || cls.state == ca_uninitialized) && cls.signon == 2 )
	{
		cls.state = ca_active;
		if ( fs_startup_timings.value )
			PrintStartupTimings();
		unsigned char *IPPtr = cls.netchan.remote_address.ip;
		short port = cls.netchan.remote_address.port;
		if ( !port )
		{
			IPPtr = net_local_adr.ip;
			port = net_local_adr.port;
		}
		VGuiWrap2_NotifyOfServerConnect( com_gamedir, *(int *)IPPtr, Q_ntohs( port ) );
	}
}

void CL_UpdateSoundFade( void )
{
	int nTotal;
	float fGap;
	float f;

	cls.soundfade.nClientSoundFadePercent = 0;

	nTotal = cls.soundfade.soundFadeOutTime + cls.soundfade.soundFadeInTime + cls.soundfade.soundFadeHoldTime;
	if ( realtime >= cls.soundfade.soundFadeStartTime + nTotal )
		return;

	fGap = realtime - cls.soundfade.soundFadeStartTime;
	if ( cls.soundfade.soundFadeOutTime && fGap < cls.soundfade.soundFadeOutTime )
	{
		f = fGap / cls.soundfade.soundFadeOutTime;
		cls.soundfade.nClientSoundFadePercent = cls.soundfade.nStartPercent * f;
	}
	else if ( fGap < cls.soundfade.soundFadeOutTime + cls.soundfade.soundFadeHoldTime )
		cls.soundfade.nClientSoundFadePercent = cls.soundfade.nStartPercent;
	else
	{
		// The original uses the fade-out time for both slopes.
		fGap -= cls.soundfade.soundFadeOutTime + cls.soundfade.soundFadeHoldTime;
		f = fGap / cls.soundfade.soundFadeOutTime;
		f = 1.0f - f;
		cls.soundfade.nClientSoundFadePercent = cls.soundfade.nStartPercent * f;
	}
}

void CL_PingServers_f( void )
{
	int i;

	netadr_t adr;
	Con_Printf( "Searching for local servers...\n" );
	cls.slist_time = realtime;
	NET_Config( true );
	Q_memset( &adr, 0, sizeof( adr ) );
	for ( i = 0; i < 10; i++ )
	{
		adr.port = BigShort( Q_atoi( "27015" ) + i );
		if ( !noip )
		{
			adr.type = NA_BROADCAST;
			Netchan_OutOfBandPrint( NS_CLIENT, adr, "%c%s", 'T', "Source Engine Query" );
		}
	}
}

void CL_Slist_f( void )
{
	num_servers = 0;
	Q_memset( cached_servers, 0, sizeof( cached_servers ) );
	CL_PingServers_f();
}

void CL_PrintCachedServer( int slot )
{
	server_cache_t *p;
	const char *pszDedicated, *pszOS, *pszVisibility, *pszSecure;
	if ( slot < 0 || slot >= MAX_CACHED_SERVERS )
		return;
	p = &cached_servers[slot];
	if ( !p->inuse )
		return;
	Con_Printf( "%d ", slot + 1 );
	Con_Printf( "Name: %s\n", p->name );
	Con_Printf( "Address: %s\n", NET_AdrToString( p->adr ) );
	Con_Printf( "Map: %s\n", p->map );
	Con_Printf( "Description: %s\n", p->desc );
	Con_Printf( "Players: %d/%d   Bots: %d\n", p->players, p->maxplayers, p->bots );
	pszDedicated = p->type == 'd' ? "Dedicated" : (p->type == 'p' ? "Proxy" : (p->type == 'l' ? "Listen" : "Unknown"));
	pszOS = p->os == 'w' ? "Windows" : (p->os == 'l' ? "Linux" : "macOS");
	pszVisibility = p->is_private ? "Private" : "Public";
	pszSecure = p->is_vac ? "Secure" : "Insecure";
	Con_Printf( "%s - %s - %s - %s\n", pszDedicated, pszOS, pszVisibility, pszSecure );
	if ( p->has_spectator_address )
		Con_Printf( "Spectator Address: %s\n", NET_AdrToString( p->spec_adr ) );
}

void CL_AddToServerCache( server_cache_t *server )
{
	int i;

	if ( num_servers >= MAX_CACHED_SERVERS )
		return;
	float fCurrentTime = realtime;
	if ( cl_slisttimeout.value > 0 && fCurrentTime - cls.slist_time >= cl_slisttimeout.value )
		return;
	for ( i = 0; i < num_servers; i++ )
	{
		if ( NET_CompareAdr( cached_servers[i].adr, server->adr ) )
			return;
	}
	memcpy( &cached_servers[num_servers], server, sizeof( server_cache_t ) );
	cached_servers[num_servers].inuse = 1;
	num_servers++;
	Con_Printf( "------------------\n" );
	CL_PrintCachedServer( num_servers - 1 );
}

void CL_ListCachedServers_f( void )
{
	int i;
	server_cache_t *p;

	if ( !num_servers )
	{
		Con_Printf( "No local servers in list.\nTry 'slist' to search again.\n" );
		return;
	}
	for ( i = 0; i < num_servers; ++i )
	{
		p = &cached_servers[i];
		if ( !p->inuse )
			continue;
		Con_Printf( "------------------\n" );
		CL_PrintCachedServer( i );
	}
}

void CL_ParseServerList( void )
{
	int i;
	char szAddress[128] = "";
	unsigned char cIP[4];
	unsigned short iIPPort;
	int nNumAddresses, count = 1;
	MSG_ReadByte();
	nNumAddresses = (net_message.cursize - 6) / 6;
	while ( nNumAddresses-- > 0 )
	{
		Q_memset( szAddress, 0, sizeof( szAddress ) );
		for ( i = 0; i < 4; i++ )
			cIP[i] = MSG_ReadByte();
		snprintf( szAddress, sizeof( szAddress ), "%i.%i.%i.%i", cIP[0], cIP[1], cIP[2], cIP[3] );
		iIPPort = BigShort( MSG_ReadShort() );
		if ( count <= 100 )
			Con_Printf( "%4i:  %s:%i\n", count, szAddress, iIPPort );
		count++;
	}
	Con_Printf( "%i total servers\n", count );
}

void CL_ParseBatchModList( void )
{
	char *pszModName, szName[256], *pszServers, *pszPlayers;
	int nPlayers, nServers, nCount = 0;
	MSG_ReadByte();
	szName[0] = 0;
	while ( 1 )
	{
		pszModName = MSG_ReadString();
		if ( !pszModName || !pszModName[0] || !Q_stricmp( pszModName, "end-of-list" ) || !Q_stricmp( pszModName, "more-in-list" ) )
			break;
		nCount++;
		Q_strncpy( szName, pszModName, sizeof( szName ) - 1 );
		szName[sizeof( szName ) - 1] = 0;
		pszServers = MSG_ReadString();
		nServers = Q_atoi( pszServers );
		pszPlayers = MSG_ReadString();
		nPlayers = Q_atoi( pszPlayers );
		if ( pszServers && pszPlayers )
			Con_Printf( "%3i %5i %s\n", nServers, nPlayers, szName );
	}
	Con_Printf( "%i servers\n", nCount );
	if ( pszModName && *pszModName && !Q_stricmp( pszModName, "more-in-list" ) )
	{
		char szRequest[128];
		snprintf( szRequest, sizeof( szRequest ), "%c\r\n%s\r\n", 'x', szName );
		Con_DPrintf( "Requesting next batch ( >%s ) of mods from %s\n", szName, NET_AdrToString( net_from ) );
		NET_SendPacket( NS_CLIENT, Q_strlen( szRequest ) + 1, szRequest, net_from );
	}
	else
		Con_Printf( "Done.\n" );
}

void CL_ParseBatchUserList( void )
{
	char szAddress[128] = "";
	unsigned char cIP[4];
	int i;
	unsigned short iIPPort;
	int nNumAddresses;
	static int count = 1;
	int unique, hash;

	MSG_ReadByte();
	hash = MSG_ReadLong();
	unique = MSG_ReadLong();
	nNumAddresses = (net_message.cursize - msg_readcount) / 6;
	while ( nNumAddresses-- > 0 )
	{
		Q_memset( szAddress, 0, sizeof( szAddress ) );
		for ( i = 0; i < 4; ++i )
			cIP[i] = MSG_ReadByte();
		snprintf( szAddress, sizeof( szAddress ), "%i.%i.%i.%i", cIP[0], cIP[1], cIP[2], cIP[3] );
		iIPPort = BigShort( MSG_ReadShort() );
		Con_Printf( "%4i:  %s:%i\n", count, szAddress, iIPPort );
		count++;
	}
	if ( unique && hash )
	{
		unsigned char c[20];
		int i;

		Q_strcpy( (char *)c, "users" );
		i = Q_strlen( "users" ) + 1;
		*(int *)&c[i] = hash;
		i += sizeof( int );
		*(int *)&c[i] = unique;
		i += sizeof( int );
		Con_DPrintf( "Requesting next batch ( %i ) user list from %s\n", unique, NET_AdrToString( net_from ) );
		NET_SendPacket( NS_CLIENT, i, c, net_from );
	}
	else
	{
		Con_Printf( "%i users\n", count );
		count = 0;
		Con_Printf( "Done.\n" );
	}
}

int CL_GetFragmentSize( void *state )
{
	int *state_value = state;
	int retval = 128;
	if ( *state_value == ca_active )
	{
		if ( cl_dlmax.value >= 16 )
			retval = (cl_dlmax.value > 1024) ? 1024 : (int)cl_dlmax.value;
		else
			retval = 256;
	}
	return retval;
}

void CL_ConnectClient( void )
{
	ContinueLoadingProgressBar( "ClientConnect", PROGRESS_CLIENT_CONNECTCLIENT, 0 );
	if ( cls.state == ca_connected )
	{
		if ( !cls.demoplayback )
			Con_DPrintf( "Duplicate connect ack. received.  Ignored.\n" );
		return;
	}

	cls.userid = 0;
	cls.trueaddress[0] = 0;
	if ( Cmd_Argc() > 2 )
	{
		cls.userid = Q_atoi( Cmd_Argv( 1 ) );
		Q_strncpy( cls.trueaddress, Cmd_Argv( 2 ), sizeof( cls.trueaddress ) - 1 );
		cls.trueaddress[sizeof( cls.trueaddress ) - 1] = 0;
		if ( Cmd_Argc() > 4 )
			cls.build_num = Q_atoi( Cmd_Argv( 4 ) );
	}

	Netchan_Setup( NS_CLIENT, &cls.netchan, net_from, -1, &cls, (qboolean (*)(void *))CL_GetFragmentSize );
	NET_ClearLagData( true, false );
	if ( fs_startup_timings.value )
		AddStartupTiming( "connection accepted by server" );
	if ( !Q_stricmp( "loopback", NET_AdrToString( net_from ) ) )
		Con_DPrintf( "Connection accepted.\n" );
	else
		Con_Printf( "Connection accepted by %s\n", NET_AdrToString( net_from ) );
	cls.state = ca_connected;
	MSG_WriteByte( &cls.netchan.message, clc_stringcmd );
	MSG_WriteString( &cls.netchan.message, "new" );
	cls.demonum = -1;
	cls.signon = 0;
	cls.connect_time = realtime;
	cl.validsequence = 0;
	cl.delta_sequence = -1;
	cls.lastoutgoingcommand = -1;
	cls.nextcmdtime = realtime;
}
int CL_ClientDllQuery( const char *s )
{
	int len, maxsize, valid;
	byte data[2048];
	if ( !Host_IsServerActive() || Host_IsSinglePlayerGame() )
		return 0;

	Q_memset( data, 0, sizeof( data ) );
	len = maxsize = sizeof( data ) - 4;
	valid = ClientDLL_ConnectionlessPacket( &net_from, s, (char *)(data + 4), &len );
	if ( len && len <= maxsize )
	{
		*(int *)data = -1;
		NET_SendPacket( NS_CLIENT, len + 4, data, net_from );
	}
	return valid;
}

void CL_SendRcon( netadr_t *to, unsigned int challenge )
{
	char message[1152];
	if ( !g_lastrconcommand[0] )
	{
		Con_Printf( "Rcon:  Empty rcon string\n" );
		return;
	}
	if ( !NET_CompareAdr( *to, g_rconaddress ) )
	{
		Con_Printf( "Rcon:  Challenge from spoofed/invalid IP address\n" );
		return;
	}
	snprintf( message, sizeof( message ), "rcon %u \"%s\" %s", challenge, rcon_password.string, g_lastrconcommand );
	Netchan_OutOfBandPrint( NS_CLIENT, *to, "%s", message );
}

void CL_ServiceChallenge( void )
{
	char *value;
	unsigned int val;

	if ( Cmd_Argc() != 3 )
		return;
	char *type = Cmd_Argv( 1 );
	if ( type && *type && !Q_stricmp( type, "rcon" ) )
	{
		value = Cmd_Argv( 2 );
		val = Q_atoi( value );
		CL_SendRcon( &net_from, val );
	}
}

void CL_CreateResponse( netadr_t *to, const char *varname, const char *value )
{
	char response[1024];
	if ( value )
		snprintf( response, sizeof( response ), "%c%c%c%c\"%s\"=\"%s\"\n", 255, 255, 255, 255, varname, value );
	else
		snprintf( response, sizeof( response ), "%c%c%c%c\"%s\"\n", 255, 255, 255, 255, varname );
	NET_SendPacket( NS_CLIENT, Q_strlen( response ) + 1, response, *to );
}

void CL_ServiceGet( void )
{
	cvar_t *cv;

	if ( net_from.type != NA_IP || *(unsigned int *)net_from.ip != 0x0100007f || Cmd_Argc() != 2 )
		return;
	char *var = Cmd_Argv( 1 );
	if ( !var || !*var )
		return;
	if ( !Q_stricmp( "clientaddress", var ) )
		CL_CreateResponse( &net_from, var, va( "%s", cls.trueaddress ) );
	else if ( !Q_stricmp( "serveraddress", var ) )
		CL_CreateResponse( &net_from, var, va( "%s", NET_AdrToString( cls.netchan.remote_address ) ) );
	else if ( !Q_stricmp( "userid", var ) )
		CL_CreateResponse( &net_from, var, va( "%i", cls.userid ) );
	else
	{
		cv = Cvar_FindVar( var );
		if ( cv )
			CL_CreateResponse( &net_from, var, va( "%s", cv->string ) );
		else
			CL_CreateResponse( &net_from, var, "unknown variable" );
	}
}

void CL_Listen( char *address )
{
	if ( !address )
		return;
	Net_StringToAdr( address, &cls.connect_stream );
	cls.connect_stream.type = NA_IP;
	if ( cls.connect_stream.ip[0] < 224 || cls.connect_stream.ip[0] > 239 )
	{
		Con_Printf( "%s is not a class D IP.\n", address );
		return;
	}
	if ( cls.demoplayback )
		CL_StopPlayback();
	CL_Disconnect();
	Q_memset( msg_buckets, 0, sizeof( msg_buckets ) );
	Q_memset( total_data, 0, sizeof( total_data ) );
	cls.connect_retry = 0;
	gfExtendedError = false;
	NET_Config( true );
	Netchan_Setup( NS_MULTICAST, &cls.netchan, cls.connect_stream, -1, &cls, (qboolean (*)(void *))CL_GetFragmentSize );
	NET_FlushSocket( NS_MULTICAST );
	cls.passive = true;
	if ( !cls.connect_stream.port )
		cls.connect_stream.port = BigShort( Q_atoi( "27025" ) );
	NET_JoinGroup( cls.netchan.sock, cls.connect_stream );
	Con_Printf( "Joining multicast group %s ...\n", NET_AdrToString( cls.connect_stream ) );
	NET_ClearLagData( true, false );
	cls.state = ca_connecting;
	cls.connect_time = realtime;
	cls.demonum = -1;
	cls.signon = 0;
	cl.validsequence = 0;
	cl.delta_sequence = -1;
	cls.lastoutgoingcommand = -1;
	cls.nextcmdtime = realtime;
}

void CL_Listen_f( void )
{
	if ( Cmd_Argc() <= 1 )
	{
		Con_Printf( "usage: listen <IP>\n" );
		return;
	}
	char *server = Cmd_Args();
	if ( server )
	{
		cls.challenge = 0;
		CL_Listen( server );
	}
}

void CL_Commentator_f( void )
{
	int i;
	char *val;

	if ( Cmd_Argc() <= 1 )
	{
		val = (char *)Info_ValueForKey( cls.userinfo, "*hltv" );
		if ( Q_strlen( val ) )
		{
			i = Q_atoi( val );
			if ( i == 3 )
				Con_Printf( "HLTV commentator mode enabled.\n" );
			else
				Con_Printf( "HLTV commentator mode disabled.\n" );
		}
		else
			Con_Printf( "HLTV commentator mode disabled.\n" );
		return;
	}

	i = Q_atoi( Cmd_Args() );
	switch ( i )
	{
	case 0:
		Info_SetValueForStarKey( cls.userinfo, "*hltv", va( "%i", 0 ), sizeof( cls.userinfo ) );
		break;
	case 1:
		Info_SetValueForStarKey( cls.userinfo, "*hltv", va( "%i", 3 ), sizeof( cls.userinfo ) );
		break;
	}
}

qboolean IsFromConnectedServer( netadr_t adr )
{
	return NET_CompareAdr( adr, g_GameServerAddress ) || NET_CompareAdr( adr, g_rconaddress );
}

void CL_ConnectionlessPacket( void )
{
	char *s, *cmd, *args;
	unsigned char c = 0;

	MSG_BeginReading();
	MSG_ReadLong();
	s = MSG_ReadStringLine();
	args = s;
	Cmd_TokenizeString( s );
	cmd = Cmd_Argv( 0 );
	if ( cmd )
		c = cmd[0];

	if ( !Q_stricmp( cmd, "challenge" ) )
	{
		if ( IsFromConnectedServer( net_from ) )
			CL_ServiceChallenge();
		return;
	}

	if ( c == 'B' )
	{
		if ( IsFromConnectedServer( net_from ) )
			CL_ConnectClient();
		return;
	}
	if ( c == 'G' )
	{
		if ( cls.state != ca_connecting || Cmd_Argc() != 4 )
			return;
		cls.challenge = Q_atoi( Cmd_Argv( 1 ) );
		cls.authprotocol = Q_atoi( Cmd_Argv( 2 ) );
		if ( cls.authprotocol == 255 )
			cls.authprotocol = PROTOCOL_HASHEDCDKEY;
		if ( cls.authprotocol == PROTOCOL_HASHEDCDKEY )
		{
			CL_Listen( Cmd_Argv( 3 ) );
		}
		else
		{
			Con_Printf( "Invalid multicast authentication type (%i).\n", cls.authprotocol );
			CL_Disconnect_f();
		}
		return;
	}
	if ( c == 'A' )
	{
		if ( !IsFromConnectedServer( net_from ) || cls.state != ca_connecting )
			return;
		if ( Cmd_Argc() != 3 && Cmd_Argc() != 5 )
			return;
		cls.challenge = Q_atoi( Cmd_Argv( 1 ) );
		cls.authprotocol = Q_atoi( Cmd_Argv( 2 ) );
		if ( cls.authprotocol == 255 )
			cls.authprotocol = PROTOCOL_HASHEDCDKEY;
		switch ( cls.authprotocol )
		{
		case PROTOCOL_STEAM:
		{
			if ( Cmd_Argc() != 5 )
				return;
			char *pchGSSteamID = Cmd_Argv( 3 );
			if ( !pchGSSteamID )
			{
				Con_Printf( "STEAM keysize is bogus (1)\n" );
				CL_Disconnect_f();
				return;
			}
			char *pchBSecure = Cmd_Argv( 4 );
			if ( !pchBSecure )
			{
				Con_Printf( "STEAM keysize is bogus (2)\n" );
				CL_Disconnect_f();
				return;
			}
			cls.isVAC2Secure = Q_atoi( pchBSecure );
			cls.GameServerSteamID = atoll( pchGSSteamID );
			CL_SendConnectPacket();
			return;
		}
		default:
			CL_SendConnectPacket();
			return;
		}
	}
	if ( c == S2A_PRINT )
	{
		if ( IsFromConnectedServer( net_from ) )
		{
			MSG_BeginReading();
			MSG_ReadLong();
			MSG_ReadByte();
			Con_Printf( "%s\n", MSG_ReadString() );
		}
		return;
	}
	if ( c == '8' )
	{
		if ( IsFromConnectedServer( net_from ) && cls.state == ca_connecting )
		{
			s = args + 1;
			if ( !Q_strncasecmp( s, "BADPASSWORD", Q_strlen( "BADPASSWORD" ) ) )
				s += Q_strlen( "BADPASSWORD" );
			Con_Printf( "%s", s );
			COM_ExplainDisconnection( false, "#GameUI_ServerConnectionFailedBadPassword" );
			Con_Printf( "Invalid server password.\n" );
			CL_Disconnect();
		}
		return;
	}
	if ( c == 'L' )
	{
		if ( IsFromConnectedServer( net_from ) && cls.state == ca_connecting )
		{
			char szCommand[260];
			s = args + 1;
			if ( !strchr( s, '\n' ) && !strchr( s, ';' ) )
			{
				snprintf( szCommand, sizeof( szCommand ), "connect %s\n", s );
				Cbuf_AddText( szCommand );
				Con_Printf( "Redirecting connection to %s.\n", s );
				g_bRedirectedToProxy = 1;
			}
			else
			{
				COM_ExplainDisconnection( true, "Invalid command separator in redirect server name, disconnecting.\n" );
				CL_Disconnect();
			}
		}
		return;
	}
	if ( c == '9' )
	{
		if ( IsFromConnectedServer( net_from ) && (COM_CheckParm( "-steam" ) || cls.state == ca_connecting) )
		{
			COM_ExplainDisconnection( true, args + 1 );
			CL_Disconnect();
		}
		return;
	}
	if ( c == 'I' )
	{
		server_cache_t server;
		int infoByte;

		memset( &server, 0, sizeof( server ) );
		server.adr = net_from;
		Q_strncpy_s( server.name, args + 2, sizeof( server.name ) );
		Q_strncpy_s( server.map, MSG_ReadString(), sizeof( server.map ) );
		MSG_SkipString();
		Q_strncpy_s( server.desc, MSG_ReadString(), sizeof( server.desc ) );
		MSG_ReadShort();
		server.players = MSG_ReadByte();
		server.maxplayers = MSG_ReadByte();
		server.bots = MSG_ReadByte();
		server.type = MSG_ReadByte();
		server.os = MSG_ReadByte();
		server.is_private = MSG_ReadByte() != 0;
		server.is_vac = MSG_ReadByte() != 0;
		MSG_SkipString();

		infoByte = MSG_ReadByte();
		if ( !msg_badread )
		{
			if ( infoByte & 0x80 )
				server.adr.port = Q_ntohs( MSG_ReadShort() );
			if ( infoByte & 0x10 )
			{
				MSG_ReadLong();
				MSG_ReadLong();
			}
			if ( infoByte & 0x40 )
			{
				server.spec_adr = net_from;
				server.spec_adr.port = Q_ntohs( MSG_ReadShort() );
				Q_strncpy_s( server.spec_name, MSG_ReadString(), sizeof( server.spec_name ) );
				server.has_spectator_address = 1;
			}
			if ( infoByte & 0x20 )
				MSG_SkipString();
			if ( infoByte & 1 )
			{
				MSG_ReadLong();
				MSG_ReadLong();
			}
		}
		CL_AddToServerCache( &server );
		return;
	}

	if ( !CL_ClientDllQuery( s ) )
		Con_Printf( "Unknown command:\n%c\n", c );
}

qboolean CL_PrecacheResources( void )
{
	resource_t *pResource, *next;

	SetLoadingProgressBarStatusText( "#GameUI_PrecachingResources" );
	ContinueLoadingProgressBar( "ClientConnect", PROGRESS_CLIENT_PRECACHE_RESOURCES, 0 );
	if ( fs_startup_timings.value )
		AddStartupTiming( "begin CL_PrecacheResources()" );

	for ( pResource = cl.resourcesonhand.pNext; pResource && pResource != &cl.resourcesonhand; pResource = next )
	{
		next = pResource->pNext;
		if ( pResource->ucFlags & RES_PRECACHED )
			continue;
		switch ( pResource->type )
		{
		case t_sound:
			if ( pResource->ucFlags & RES_WASMISSING )
			{
				cl.sound_precache[pResource->nIndex] = NULL;
				break;
			}
			S_BeginPrecaching();
			cl.sound_precache[pResource->nIndex] = S_PrecacheSound( pResource->szFileName );
			S_EndPrecaching();
			if ( !cl.sound_precache[pResource->nIndex] && (pResource->ucFlags & RES_FATALIFMISSING) )
			{
				COM_ExplainDisconnection( true, "Cannot continue without sound %s, disconnecting.", pResource->szFileName );
				CL_Disconnect();
				return false;
			}
			break;
		case t_skin:
		case t_generic:
			break;
		case t_model:
			if ( pResource->nIndex >= cl.model_precache_count )
			{
				cl.model_precache_count = pResource->nIndex + 1;
				if ( cl.model_precache_count > MAX_MODELS )
					cl.model_precache_count = MAX_MODELS;
			}
			if ( pResource->szFileName[0] == '*' )
				break;
			if ( fs_lazy_precache.value )
			{
				if ( !Q_strnicmp( pResource->szFileName, "maps", 4 ) )
					cl.model_precache[pResource->nIndex] = Mod_ForName( pResource->szFileName, false, true );
				else
					cl.model_precache[pResource->nIndex] = Mod_FindName( true, pResource->szFileName );
			}
			else
				cl.model_precache[pResource->nIndex] = Mod_ForName( pResource->szFileName, false, true );
			if ( !cl.model_precache[pResource->nIndex] && pResource->ucFlags )
			{
				Con_Printf( "Model %s not found and not available from server\n", pResource->szFileName );
				if ( pResource->ucFlags & RES_FATALIFMISSING )
				{
					COM_ExplainDisconnection( true, "Cannot continue without model %s, disconnecting.", pResource->szFileName );
					CL_Disconnect();
					return false;
				}
			}
			if ( !Q_stricmp( pResource->szFileName, "models/player.mdl" ) )
				cl_playerindex = pResource->nIndex;
			break;
		case t_decal:
			if ( !(pResource->ucFlags & RES_CUSTOM) )
				Draw_DecalSetName( pResource->nIndex, pResource->szFileName );
			break;
		case t_eventscript:
			cl.event_precache[pResource->nIndex].filename = Mem_Strdup( pResource->szFileName );
			cl.event_precache[pResource->nIndex].pszScript = (const char *)COM_LoadFile( pResource->szFileName, 5, NULL );
			if ( !cl.event_precache[pResource->nIndex].pszScript )
			{
				Con_Printf( "Script %s not found and not available from server\n", pResource->szFileName );
				if ( pResource->ucFlags & RES_FATALIFMISSING )
				{
					COM_ExplainDisconnection( true, "Cannot continue without script %s, disconnecting.", pResource->szFileName );
					CL_Disconnect();
					return false;
				}
			}
			break;
		default:
			Con_DPrintf( "Unknown resource type\n" );
			break;
		}
		pResource->ucFlags |= RES_PRECACHED;
	}
	if ( fs_startup_timings.value )
		AddStartupTiming( "end  CL_PrecacheResources()" );
	return true;
}

void CL_MoveToOnHandList( resource_t *pResource )
{
	if ( !pResource )
	{
		Con_DPrintf( "Null resource passed to CL_MoveToOnHandList\n" );
		return;
	}
	CL_RemoveFromResourceList( pResource );
	CL_AddToResourceList( pResource, &cl.resourcesonhand );
}

const char *CL_CleanFileName( const char *filename )
{
	char *pfilename = "customization";
	if ( filename && *filename == '!' )
		return pfilename;
	return filename;
}

void CL_RegisterCustomization( resource_t *resource )
{
	customization_t *pList;
	qboolean bFound = false;

	pList = cl.players[resource->playernum].customdata.pNext;
	while ( pList )
	{
		if ( !Q_memcmp( pList->resource.rgucMD5_hash, resource->rgucMD5_hash, 16 ) )
		{
			bFound = true;
			break;
		}
		pList = pList->pNext;
	}
	if ( !bFound )
	{
		if ( !COM_CreateCustomization( &cl.players[resource->playernum].customdata, resource, resource->playernum,
			FCUST_FROMHPAK, NULL, NULL ) )
			Con_Printf( "Unable to create custom decal for player %i\n", resource->playernum );
	}
	else
		Con_DPrintf( "Duplicate resource received and ignored.\n" );
}

void CL_ProcessFile( qboolean successfully_received, const char *filename )
{
	resource_t *p, *n;
	char *pfilename = (char *)filename;
	unsigned char rgucMD5_hash[16];
	char szModuleC[20] = "!ModuleC.dll";

	if ( successfully_received && filename && *filename != '!' )
		Con_Printf( "Processing %s\n", filename );
	if ( !successfully_received )
		Con_Printf( "Error: server failed to transmit file '%s'\n", CL_CleanFileName( filename ) );

	if ( !Q_strnicmp( filename, "sound/", Q_strlen( "sound/" ) ) )
		pfilename += Q_strlen( "sound/" );

	for ( p = cl.resourcesneeded.pNext; p != &cl.resourcesneeded; p = n )
	{
		n = p->pNext;
		if ( !Q_strnicmp( filename, "!MD5", 4 ) )
		{
			COM_HexConvert( pfilename + 4, 32, rgucMD5_hash );
			if ( Q_memcmp( p->rgucMD5_hash, rgucMD5_hash, 16 ) )
				continue;
		}
		else if ( p->type == t_generic )
		{
			if ( Q_stricmp( p->szFileName, filename ) )
				continue;
		}
		else if ( Q_stricmp( p->szFileName, pfilename ) )
			continue;

		if ( successfully_received )
			p->ucFlags &= ~RES_WASMISSING;
		if ( *filename == '!' && cls.netchan.tempbuffer )
		{
			if ( p->nDownloadSize != cls.netchan.tempbuffersize )
				Con_Printf( "CL_ProcessFile:  Downloaded %i bytes for purported %i byte file, ignoring download\n",
					cls.netchan.tempbuffersize, p->nDownloadSize );
			else if ( p->ucFlags & RES_CUSTOM )
			{
				HPAK_AddLump( true, "custom.hpk", p, cls.netchan.tempbuffer, NULL );
				CL_RegisterCustomization( p );
			}
		}

		if ( cls.netchan.tempbuffer )
			Mem_Free( cls.netchan.tempbuffer );
		cls.netchan.tempbuffer = NULL;
		cls.netchan.tempbuffersize = 0;
		CL_MoveToOnHandList( p );
		break;
	}
	if ( cls.state == ca_disconnected )
		return;
	if ( cl.resourcesneeded.pNext == &cl.resourcesneeded )
	{
		unsigned char data[20480];
		sizebuf_t msg;
		Q_memset( &msg, 0, sizeof( msg ) );
		msg.buffername = "Resource Registration";
		msg.data = data;
		msg.cursize = 0;
		msg.maxsize = sizeof( data );
		if ( CL_PrecacheResources() )
			CL_RegisterResources( &msg );
		if ( msg.cursize > 0 )
		{
			Netchan_CreateFragments( false, &cls.netchan, &msg );
			Netchan_FragSend( &cls.netchan );
		}
	}
	if ( cls.netchan.tempbuffer )
	{
		Con_Printf( "CL_ProcessFile: Received a decal %s, but didn't find it in resources needed list!\n", pfilename );
		Mem_Free( cls.netchan.tempbuffer );
	}
	cls.netchan.tempbuffer = NULL;
	cls.netchan.tempbuffersize = 0;
}

int CL_GetMessage( void )
{
	if ( cls.demoplayback )
		return CL_ReadDemoMessage();
	if ( cls.passive )
		return NET_GetPacket( NS_MULTICAST );
	return NET_GetPacket( NS_CLIENT );
}

void CL_ReadPackets( void )
{
	int msg_count = 0;
	if ( cls.state == ca_dedicated )
		return;

	cl.oldtime = cl.time;
	cl.time += host_frametime;
	while ( CL_GetMessage() )
	{
		msg_count++;
		if ( msg_count > 250 && !cls.demoplayback )
			continue;
		if ( *(int *)net_message.data == -1 )
		{
			CL_ConnectionlessPacket();
			continue;
		}
		if ( !cls.passive && !cls.demoplayback && !NET_CompareAdr( net_from, cls.netchan.remote_address ) )
			continue;
		if ( cls.passive && cls.state == ca_connecting )
			cls.state = ca_connected;
		if ( cls.state == ca_disconnected || cls.state == ca_connecting )
			continue;
		if ( !cls.demoplayback )
		{
			if ( net_message.cursize < 8 )
			{
				Con_Printf( "CL_ReadPackets:  undersized packet %i bytes from %s\n", net_message.cursize, NET_AdrToString( net_from ) );
				continue;
			}
			if ( !Netchan_Process( &cls.netchan ) )
				continue;
		}
		else
			MSG_BeginReading();
		CL_ParseServerMessage( true );
	}
	if ( msg_count > 250 && !cls.demoplayback )
		Con_DPrintf( "Ignored %i messages\n", msg_count - 250 );
	CL_SetSolidEntities();

	if ( cls.state > ca_disconnected && Netchan_IncomingReady( &cls.netchan ) )
	{
		if ( Netchan_CopyNormalFragments( &cls.netchan ) )
		{
			MSG_BeginReading();
			CL_ParseServerMessage( false );
		}
		if ( Netchan_CopyFileFragments( &cls.netchan ) )
		{
			if ( gDownloadFile[0] )
			{
				if ( gDownloadFile[0] == '!' )
					SetSecondaryProgressBarText( "#GameUI_SecurityModule" );
				else
				{
					char buf[128];
					snprintf( buf, sizeof( buf ), "File '%s'", gDownloadFile );
					SetSecondaryProgressBarText( buf );
				}
				SetSecondaryProgressBar( 100.0 );
			}
			CL_ProcessFile( true, cls.netchan.incomingfilename );
		}
	}

	if ( cls.state > ca_connecting && !cls.demoplayback && realtime - cls.netchan.last_received > cl_timeout.value )
	{
		COM_ExplainDisconnection( true, "#GameUI_ServerConnectionTimeout" );
		CL_Disconnect();
		return;
	}
	if ( cl_shownet.value )
		Con_Printf( "\n" );

	Netchan_UpdateProgress( &cls.netchan );
	if ( scr_downloading.value > 0 && gDownloadFile[0] )
	{
		char buf[128];
		if ( gDownloadFile[0] == '!' )
			snprintf( buf, sizeof( buf ), "#GameUI_DownloadingSecurityModule" );
		else
			snprintf( buf, sizeof( buf ), "Downloading file '%s'", gDownloadFile );
		SetSecondaryProgressBar( scr_downloading.value / 100.0 );
		SetSecondaryProgressBarText( buf );
		SetLoadingProgressBarStatusText( "#GameUI_VerifyingAndDownloading" );
	}
	Net_APICheckTimeouts();
}

resource_t *CL_AddResource( resourcetype_t type, char *name, int size, qboolean bFatalIfMissing, int index )
{
	resource_t *r = &cl.resourcelist[cl.num_resources];
	if ( cl.num_resources >= 1280 )
		Sys_Error( "Too many resources on client." );
	cl.num_resources++;
	r->type = type;
	Q_strncpy( r->szFileName, name, sizeof( r->szFileName ) - 1 );
	r->szFileName[sizeof( r->szFileName ) - 1] = 0;
	r->nDownloadSize = size;
	r->ucFlags |= bFatalIfMissing ? RES_FATALIFMISSING : 0;
	r->nIndex = index;
	return r;
}

void CL_CreateResourceList( void )
{
	resource_t *pNewResource;

	FileHandle_t fp;
	int nSize;
	char szFileName[260];
	unsigned char rgucMD5_hash[16];

	if ( cls.state == ca_dedicated )
		return;
	HPAK_FlushHostQueue();
	cl.num_resources = 0;
	snprintf( szFileName, sizeof( szFileName ), "tempdecal.wad" );
	Q_memset( rgucMD5_hash, 0, sizeof( rgucMD5_hash ) );
	fp = FS_OpenPathID( szFileName, "rb", "GAMECONFIG" );
	if ( fp )
	{
		nSize = FS_Size( fp );
		MD5_Hash_File( rgucMD5_hash, szFileName, false, false, NULL );
		if ( nSize )
		{
			pNewResource = CL_AddResource( t_decal, szFileName, nSize, false, 0 );
			pNewResource->ucFlags |= RES_CUSTOM;
			Q_memcpy( pNewResource->rgucMD5_hash, rgucMD5_hash, sizeof( rgucMD5_hash ) );
			HPAK_AddLump( false, "custom.hpk", pNewResource, NULL, fp );
		}
		FS_Close( fp );
	}
}

void CL_ClearCaches( void )
{
	int i;

	for ( i = 1; i < MAX_EVENTS; ++i )
	{
		if ( !cl.event_precache[i].pszScript )
			break;
		Mem_Free( (void *)cl.event_precache[i].pszScript );
		Mem_Free( (void *)cl.event_precache[i].filename );
		Q_memset( &cl.event_precache[i], 0, sizeof( cl.event_precache[i] ) );
	}
}

void CL_ClearClientState( void )
{
	packet_entities_t *pClientPack;
	int i;
	for ( i = 0; i < CL_UPDATE_BACKUP; i++ )
	{
		pClientPack = &cl.frames[i].packet_entities;
		if ( pClientPack->entities )
			Mem_Free( pClientPack->entities );
		pClientPack->entities = NULL;
		pClientPack->num_entities = 0;
	}

	CL_ClearResourceLists();
	for ( i = 0; i < MAX_CLIENTS; i++ )
		COM_ClearCustomizationList( &cl.players[i].customdata, false );
	CL_ClearCaches();
	Q_memset( &cl, 0, sizeof( cl ) );
	cl.resourcesneeded.pNext = cl.resourcesneeded.pPrev = &cl.resourcesneeded;
	cl.resourcesonhand.pNext = cl.resourcesonhand.pPrev = &cl.resourcesonhand;
	CL_CreateResourceList();
}

void CL_ClearState( qboolean bQuiet )
{
	int i;
	if ( !Host_IsServerActive() )
		Host_ClearMemory( bQuiet );
	CL_ClearClientState();
	SZ_Clear( &cls.netchan.message );
	Q_memset( cl_efrags, 0, sizeof( cl_efrags ) );
	Q_memset( cl_dlights, 0, sizeof( cl_dlights ) );
	Q_memset( cl_elights, 0, sizeof( cl_elights ) );
	Q_memset( cl_lightstyle, 0, sizeof( cl_lightstyle ) );
	CL_TempEntInit();

	cl.free_efrags = cl_efrags;
	for ( i = 0; i < 639; i++ )
		cl.free_efrags[i].entnext = &cl.free_efrags[i+1];
	cl.free_efrags[i].entnext = NULL;
}

void SPR_Shutdown_NoModelFree();

void CL_Disconnect( void )
{
	byte final[20];
	// Recorded in DWARF. No use survives in this build.
	unsigned int unIP;

	cls.connect_time = -99999;
	cls.connect_retry = 0;
	g_careerState = CAREER_NONE;
	SetCareerAudioState( 0 );
	SPR_Shutdown_NoModelFree();
	S_StopAllSounds( true );

	if ( cls.demoplayback )
		CL_StopPlayback();
	else if ( cls.state == ca_active || cls.state == ca_connected ||
		  cls.state == ca_uninitialized || cls.state == ca_connecting )
	{
		if ( cls.demorecording )
			CL_Stop_f();
		FS_LogLevelLoadStarted( "ExitGame" );
		if ( !cls.passive )
		{
			if ( cls.netchan.remote_address.type != NA_UNUSED )
			{
				final[0] = clc_stringcmd;
				Q_strcpy( (char *)final + 1, "dropclient\n" );
				Netchan_Transmit( &cls.netchan, 13, final );
				Netchan_Transmit( &cls.netchan, 13, final );
				Netchan_Transmit( &cls.netchan, 13, final );
			}
		}
		else
		{
			NET_LeaveGroup( cls.netchan.sock, cls.connect_stream );
			NET_LeaveGroup( cls.netchan.sock, cls.game_stream );
		}

		cls.state = ca_disconnected;
		Steam_GSTerminateGameConnection();
		Q_memset( &g_GameServerAddress, 0, sizeof( g_GameServerAddress ) );
		if ( Host_IsServerActive() )
			Host_ShutdownServer( false );
		CloseSecurityModule();
	}

	cls.timedemo = false;
	cls.demoplayback = false;
	cls.signon = 0;
	CL_ClearState( true );
	NET_CheckCleanupFakeIPConnection( cls.netchan.sock, &cls.netchan.remote_address );
	Netchan_Clear( &cls.netchan );
	CL_DeallocateDynamicData();

	scr_downloading.value = -1;
	sys_timescale.value = 1;
	g_LastScreenUpdateTime = 0;
	if ( !Host_IsServerActive() )
	{
		Cvar_DirectSet( &sv_allow_autoaim, "0" );
		Cvar_DirectSet( &sv_allow_shaders, "0" );
	}
	VGuiWrap2_NotifyOfServerDisconnect();
	StopLoadingProgressBar();
}

void CL_Disconnect_f( void )
{
	CL_Disconnect();
	if ( Host_IsServerActive() )
		Host_ShutdownServer( false );
}

void CL_ShutDownClientStatic( void )
{
	int i;
	packet_entities_t *pClientPack;

	for ( i = 0; i < CL_UPDATE_BACKUP; ++i )
	{
		pClientPack = &cl.frames[i].packet_entities;
		if ( pClientPack->entities )
			Mem_Free( pClientPack->entities );
		pClientPack->entities = NULL;
	}
	Q_memset( cl.frames, 0, sizeof( frame_t ) * CL_UPDATE_BACKUP );
}

void CL_Retry_f( void )
{
	char szCommand[260];
	if ( !cls.servername[0] )
	{
		Con_Printf( "Can't retry, no previous connection\n" );
		return;
	}
	if ( strchr( cls.servername, '\n' ) || strchr( cls.servername, ';' ) )
	{
		Con_Printf( "Invalid command separator in server name, refusing retry\n" );
		return;
	}
	if ( cls.passive )
		snprintf( szCommand, sizeof( szCommand ), "listen %s\n", cls.servername );
	else
		snprintf( szCommand, sizeof( szCommand ), "connect %s\n", cls.servername );
	Cbuf_AddText( szCommand );
	Con_Printf( "Commencing connection retry to %s\n", cls.servername );
}

char *CL_GetCDKeyHash( void )
{
	char szKeyBuffer[256];
	static char szHashedKeyBuffer[256];
	int nKeyLength = 64;
	int bDedicated = 0;
	MD5Context_t ctx;
	unsigned char digest[16];

	Sys_GetCDKey( szKeyBuffer, &nKeyLength, &bDedicated );
	if ( bDedicated )
	{
		Con_Printf( "Key has no meaning on dedicated server...\n" );
		return "";
	}
	if ( nKeyLength <= 0 || nKeyLength >= sizeof( szKeyBuffer ) )
	{
		Con_Printf( "Bogus key length on CD Key...\n" );
		return "";
	}
	szKeyBuffer[nKeyLength] = 0;
	Q_memset( &ctx, 0, sizeof( ctx ) );
	Q_memset( digest, 0, sizeof( digest ) );
	MD5Init( &ctx );
	MD5Update( &ctx, (unsigned char *)szKeyBuffer, nKeyLength );
	MD5Final( digest, &ctx );
	Q_memset( szHashedKeyBuffer, 0, sizeof( szHashedKeyBuffer ) );
	Q_strncpy( szHashedKeyBuffer, MD5_Print( digest ), sizeof( szHashedKeyBuffer ) - 1 );
	szHashedKeyBuffer[sizeof( szHashedKeyBuffer ) - 1] = 0;
	return szHashedKeyBuffer;
}

void CL_ConnectTest( void )
{
	// The timing locals survive in DWARF, but this entry point returns immediately.
	double disconnect_time;
	double connect_time;
}

void CL_SendConnectPacket( void )
{
	netadr_t adr;
	char data[2048];
	char szServerName[260];
	int len;
	unsigned char buffer[1024];
	int nCertificateSize;
	char protinfo[1024];
	qboolean steam = false;
	char rgchSteam3LoginCookie[1024];
	int cbLogonBlob = 0;

	Q_memset( protinfo, 0, sizeof( protinfo ) );
	ContinueLoadingProgressBar( "ClientConnect", PROGRESS_CLIENT_SENDCONNECTPACKET, 0 );
	if ( fs_startup_timings.value )
		SetupStartupTimings();

	Q_strncpy( szServerName, cls.servername, sizeof( szServerName ) );
	szServerName[sizeof( szServerName ) - 1] = 0;
	if ( !Q_stricmp( cls.servername, "local" ) )
		snprintf( szServerName, sizeof( szServerName ), "%s", "localhost" );
	if ( !NET_StringToAdr( szServerName, &adr ) )
	{
		Con_Printf( "Unable to resolve %s\n", szServerName );
		cls.connect_time = -99999;
		cls.connect_retry = 0;
		cls.state = ca_disconnected;
		Q_memset( &g_GameServerAddress, 0, sizeof( g_GameServerAddress ) );
		return;
	}
	if ( !adr.port )
		adr.port = BigShort( Q_atoi( "27015" ) );

	switch ( cls.authprotocol )
	{
	default:
		cls.authprotocol = PROTOCOL_HASHEDCDKEY;
	case PROTOCOL_HASHEDCDKEY:
		nCertificateSize = Q_strlen( CL_GetCDKeyHash() );
		Q_strncpy( (char *)buffer, CL_GetCDKeyHash(), sizeof( buffer ) - 1 );
		buffer[sizeof( buffer ) - 1] = 0;
		break;
	case PROTOCOL_STEAM:
		steam = true;
		break;
	}

	Info_SetValueForKey( protinfo, "prot", va( "%i", cls.authprotocol ), sizeof( protinfo ) );
	if ( steam )
	{
		Info_SetValueForKey( protinfo, "unique", va( "%i", -1 ), sizeof( protinfo ) );
		Info_SetValueForKey( protinfo, "raw", "steam", sizeof( protinfo ) );
	}
	else
	{
		Info_SetValueForKey( protinfo, "raw", (char *)buffer, sizeof( protinfo ) );
	}

	if ( cls.authprotocol != PROTOCOL_HASHEDCDKEY )
		Info_SetValueForKey( protinfo, "cdkey", CL_GetCDKeyHash(), sizeof( protinfo ) );

	Q_memset( rgchSteam3LoginCookie, 0, sizeof( rgchSteam3LoginCookie ) );
	if ( steam )
	{
		unsigned int unIP = NET_NetAdr_GetIPNetworkByteOrder( &adr );
		unsigned short unPort = adr.port;
		if ( adr.type == NA_LOOPBACK )
		{
			extern int htonl();
			unIP = htonl( 0x7f000001 );
		}
		cbLogonBlob = Steam_GSInitiateGameConnection( rgchSteam3LoginCookie, sizeof( rgchSteam3LoginCookie ),
			cls.GameServerSteamID, unIP, unPort, cls.isVAC2Secure );
	}
	cls.connect_time = realtime;
	snprintf( data, sizeof( data ), "%c%c%c%cconnect %i %i \"%s\" \"%s\"\n",
		255, 255, 255, 255, PROTOCOL_VERSION, cls.challenge, protinfo, cls.userinfo );
	len = Q_strlen( data );
	if ( steam )
	{
		if ( len + cbLogonBlob > sizeof( data ) )
		{
			Con_Printf( "CL_SendConnectPacket:  Potential buffer overrun (%i/%i>%i) copying steamkeybuffer into connection packet\n",
				len, cbLogonBlob, sizeof( data ) );
			CL_Disconnect_f();
			return;
		}
		memcpy( data + len, rgchSteam3LoginCookie, cbLogonBlob );
		len += cbLogonBlob;
	}
	g_GameServerAddress = adr;
	NET_SendPacket( NS_CLIENT, len, data, adr );
}

void CL_CheckForResend( void )
{
	netadr_t adr;
	char data[2048];
	char szServerName[260];

	if ( cls.state == ca_disconnected && Host_IsServerActive() )
	{
		cls.state = ca_connecting;
		gfExtendedError = false;
		Q_strncpy( cls.servername, "localhost", sizeof( cls.servername ) - 1 );
		cls.servername[sizeof( cls.servername ) - 1] = 0;
		cls.authprotocol = PROTOCOL_STEAM;
		CL_SendConnectPacket();
		return;
	}
	if ( cls.state != ca_connecting )
		return;

	if ( cls.passive && realtime - cls.connect_time > 30.0 )
	{
		if ( cls.challenge )
		{
			Con_Printf( "Multicast failed. Falling back to unicast...\n" );
			cls.passive = false;
			NET_LeaveGroup( cls.netchan.sock, cls.connect_stream );
			CL_SendConnectPacket();
		}
		else
		{
			COM_ExplainDisconnection( true, "Joining multicast group failed after %.0f seconds.", 30.0 );
			cls.connect_time = -99999;
			cls.connect_retry = 0;
			cls.state = ca_disconnected;
			Q_memset( &g_GameServerAddress, 0, sizeof( g_GameServerAddress ) );
			cls.passive = false;
			NET_LeaveGroup( cls.netchan.sock, cls.connect_stream );
		}
		return;
	}
	if ( cls.passive )
		return;

	if ( cl_resend.value < 1.5 )
		Cvar_SetValue( "cl_resend", 1.5 );
	else if ( cl_resend.value > 20 )
		Cvar_SetValue( "cl_resend", 20 );
	if ( realtime - cls.connect_time < cl_resend.value )
		return;

	Q_strncpy( szServerName, cls.servername, sizeof( szServerName ) );
	szServerName[sizeof( szServerName ) - 1] = 0;
	if ( !Q_stricmp( cls.servername, "local" ) )
		snprintf( szServerName, sizeof( szServerName ), "%s", "localhost" );
	if ( !NET_StringToAdr( szServerName, &adr ) )
	{
		Con_Printf( "Bad server address\n" );
		cls.state = ca_disconnected;
		Q_memset( &g_GameServerAddress, 0, sizeof( g_GameServerAddress ) );
		return;
	}
	if ( !adr.port )
		adr.port = BigShort( Q_atoi( "27015" ) );

	if ( cls.connect_retry >= 4 )
	{
		COM_ExplainDisconnection( true, "#GameUI_CouldNotContactGameServer" );
		cls.connect_time = -99999;
		cls.connect_retry = 0;
		cls.state = ca_disconnected;
		Q_memset( &g_GameServerAddress, 0, sizeof( g_GameServerAddress ) );
		CL_Disconnect();
		return;
	}
	cls.connect_time = realtime;
	if ( Q_stricmp( szServerName, "localhost" ) )
	{
		if ( !cls.connect_retry )
			Con_Printf( "Connecting to %s...\n", szServerName );
		else
		{
			switch ( cls.connect_retry )
			{
			default:
			case 1:
				SetLoadingProgressBarStatusText( "#GameUI_RetryingConnectionToServer" );
				break;
			case 2:
				SetLoadingProgressBarStatusText( "#GameUI_RetryingConnectionToServer2" );
				break;
			case 3:
				SetLoadingProgressBarStatusText( "#GameUI_RetryingConnectionToServer3" );
				break;
			}
			Con_Printf( "Retrying %s...\n", szServerName );
		}
	}
	cls.connect_retry++;
	snprintf( data, sizeof( data ), "%c%c%c%cgetchallenge steam\n", 255, 255, 255, 255 );
	g_GameServerAddress = adr;
	NET_SendPacket( NS_CLIENT, Q_strlen( data ), data, adr );
}

void SetCStrikeFlags( void );

void CL_Connect_f( void )
{
	char *server;
	char name[260];
	int num;

	if ( Cmd_Argc() < 2 )
	{
		Con_Printf( "usage: connect <server>\n" );
		return;
	}
	SetCStrikeFlags();
	if ( ( g_bIsCStrike || g_bIsCZero ) && cmd_source != src_command )
	{
		Con_Printf( "Connect only works from the console.\n" );
		return;
	}
	server = Cmd_Args();
	if ( !server )
		return;
	Q_strncpy( name, server, sizeof( name ) );
	name[sizeof( name ) - 1] = 0;
	if ( cls.demoplayback )
		CL_StopPlayback();

	{
		CareerStateType careerState = g_careerState;
		CL_Disconnect();
		if ( careerState == CAREER_LOADING )
			g_careerState = careerState;
	}
	StartLoadingProgressBar( "Connecting", PROGRESS_CLIENT_COMPLETE );
	SetLoadingProgressBarStatusText( "#GameUI_EstablishingConnection" );
	num = Q_atoi( name );
	if ( !Q_strstr( name, "." ) && num > 0 && num <= num_servers )
	{
		Q_strncpy( name, NET_AdrToString( cached_servers[num - 1].adr ), sizeof( name ) );
		name[sizeof( name ) - 1] = 0;
	}
	Q_memset( msg_buckets, 0, sizeof( msg_buckets ) );
	Q_memset( total_data, 0, sizeof( total_data ) );
	Q_strncpy( cls.servername, name, sizeof( cls.servername ) - 1 );
	cls.servername[sizeof( cls.servername ) - 1] = 0;
	cls.state = ca_connecting;
	cls.connect_time = -99999;
	cls.connect_retry = 0;
	cls.passive = false;
	cls.spectator = false;
	cls.isVAC2Secure = false;
	cls.GameServerSteamID = 0;
	cls.build_num = 0;
	Q_memset( &g_GameServerAddress, 0, sizeof( g_GameServerAddress ) );
	cls.challenge = 0;
	gfExtendedError = false;
	g_LastScreenUpdateTime = 0;
	if ( Q_strnicmp( cls.servername, "local", 5 ) )
		NET_Config( true );
}

void Cache_Report( void );

void CL_SignonReply( void )
{
	char mapname[256];
	int l;

	Con_DPrintf( "CL_SignonReply: %i\n", cls.signon );
	switch ( cls.signon )
	{
	case 1:
		Cache_Report();
		MSG_WriteByte( &cls.netchan.message, 3 );
		MSG_WriteString( &cls.netchan.message, "sendents" );
		break;
	case 2:
		SCR_EndLoadingPlaque();
		sscanf( cl.levelname, "maps/%s.bsp", mapname );
		l = strlen( mapname );
		if ( l > 4 && !strcmp( mapname + l - 4, ".bsp" ) )
			mapname[l - 4] = 0;
		FS_LogLevelLoadFinished( mapname );
		VGuiWrap2_LoadingFinished( "level", mapname );
		if ( g_bRedirectedToProxy && !cls.spectator )
		{
			Con_Printf( "Redirected to invalid server\n" );
			CL_Disconnect_f();
		}
		g_bRedirectedToProxy = 0;
		if ( cls.demoplayback )
			Sequence_OnLevelLoad( mapname );
		break;
	}
}

void CL_PrintEntities_f( void )
{
	int i;

	cl_entity_t *ent = cl_entities;

	for ( i = 0; i < cl.num_entities; i++, ent++ )
	{
		Con_Printf( "%3i:", i );
		if ( ent->model )
		{
			// The original passes the floating-point frame to this integer format.
			Con_Printf( "%s:%2i  (%5.1f,%5.1f,%5.1f) [%5.1f %5.1f %5.1f]\n", ent->model->name,
				ent->curstate.frame, ent->origin[0], ent->origin[1], ent->origin[2],
				ent->angles[0], ent->angles[1], ent->angles[2] );
		}
	}
}

void CL_TakeSnapshot_f( void )
{
	int i, found = 0;
	char base[64], filename[64];
	FileHandle_t fp;

	if ( cl.num_entities && cl_entities[0].model )
		COM_FileBase( cl_entities[0].model->name, base );
	else
		Q_strcpy( base, "Snapshot" );

	for ( i = 0; i < 1000; i++ )
	{
		snprintf( filename, sizeof( filename ), "%s%04d.bmp", base, i );
		fp = FS_OpenPathID( filename, "r", "GAMECONFIG" );
		if ( !fp )
		{
			found = 1;
			break;
		}
		FS_Close( fp );
	}
	if ( !found )
	{
		Con_Printf( "Unable to take a screenshot.\n" );
		return;
	}
	VID_TakeSnapshot( filename );
}

void CL_StartMovie_f( void )
{
	char *pFilename;

	if ( cmd_source != src_command )
		return;
	if ( Cmd_Argc() != 3 )
	{
		Con_Printf( "startmovie <filename> <fps>\n" );
		return;
	}
	if ( !cls.demoplayback )
	{
		Con_Printf( "startmovie only allowed during demo playback.\n" );
		return;
	}
	pFilename = Cmd_Argv( 1 );
	if ( pFilename[0] == '/' || Q_strstr( pFilename, ":" ) || Q_strstr( pFilename, ".." ) || Q_strstr( pFilename, "\\" ) )
	{
		Con_Printf( "Couldn't open %s (contains illegal characters).\n", pFilename );
		return;
	}
	host_framerate.value = 1.0 / Q_atof( Cmd_Argv( 2 ) );
	cl_inmovie = true;
	VID_WriteBuffer( Cmd_Argv( 1 ) );
	Con_Printf( "Started recording movie...\n" );
}

void CL_EndMovie_f( void )
{
	if ( !cl_inmovie )
	{
		Con_Printf( "No movie started.\n" );
		return;
	}
	cl_inmovie = false;
	host_framerate.value = 0;
	Con_Printf( "Stopped recording movie...\n" );
}

void CL_Rcon_f( void )
{
	netadr_t to;
	unsigned short port;

	if ( !rcon_password.string )
	{
		Con_Printf( "You must set 'rcon_password' before\nissuing an rcon command.\n" );
		return;
	}
	if ( !Cmd_Args() )
	{
		Con_Printf( "Rcon:  Empty rcon string\n" );
		return;
	}
	if ( cls.state >= ca_connected )
	{
		if ( Q_strlen( rcon_address.string ) )
		{
			if ( !NET_StringToAdr( rcon_address.string, &to ) )
			{
				Con_Printf( "Unable to resolve rcon address %s\n", rcon_address.string );
				return;
			}
		}
		else
			to = cls.netchan.remote_address;
	}
	else
	{
		NET_Config( true );
		if ( !Q_strlen( rcon_address.string ) )
		{
			Con_Printf( "You must either be connected,\nor set the 'rcon_address' cvar\nto issue rcon commands\n" );
			return;
		}
		if ( !NET_StringToAdr( rcon_address.string, &to ) )
		{
			Con_Printf( "Unable to resolve rcon address %s\n", rcon_address.string );
			return;
		}
	}

	port = (int)rcon_port.value;
	if ( !port )
	{
		if ( cls.state >= ca_connected )
			port = BigShort( cls.netchan.remote_address.port );
		else
			port = Q_atoi( "27015" );
	}
	to.port = BigShort( port );
	Q_strncpy( g_lastrconcommand, Cmd_Args(), sizeof( g_lastrconcommand ) - 1 );
	g_lastrconcommand[sizeof( g_lastrconcommand ) - 1] = 0;
	g_rconaddress = to;
	Netchan_OutOfBandPrint( NS_CLIENT, to, "challenge rcon\n" );
}

void SetPal( int i )
{
}

dlight_t *CL_AllocDlight( int key )
{
	int i;
	dlight_t *dl;

	if ( key )
	{
		for ( i = 0, dl = cl_dlights; i < MAX_DLIGHTS; i++, dl++ )
			if ( dl->key == key )
			{
				Q_memset( dl, 0, sizeof( *dl ) );
				dl->key = key;
				r_dlightchanged |= 1u << i;
				r_dlightactive |= 1u << i;
				return dl;
			}
	}
	for ( i = 0, dl = cl_dlights; i < MAX_DLIGHTS; i++, dl++ )
		if ( dl->die < cl.time )
		{
			Q_memset( dl, 0, sizeof( *dl ) );
			dl->key = key;
			r_dlightchanged |= 1u << i;
			r_dlightactive |= 1u << i;
			return dl;
		}
	Q_memset( cl_dlights, 0, sizeof( *cl_dlights ) );
	cl_dlights[0].key = key;
	r_dlightchanged |= 1;
	r_dlightactive |= 1;
	return cl_dlights;
}

dlight_t *CL_AllocElight( int key )
{
	int i;
	dlight_t *el;

	if ( key )
	{
		for ( i = 0, el = cl_elights; i < MAX_ELIGHTS; i++, el++ )
			if ( el->key == key )
			{
				Q_memset( el, 0, sizeof( *el ) );
				el->key = key;
				return el;
			}
	}
	for ( i = 0, el = cl_elights; i < MAX_ELIGHTS; i++, el++ )
		if ( el->die < cl.time )
		{
			Q_memset( el, 0, sizeof( *el ) );
			el->key = key;
			return el;
		}
	Q_memset( cl_elights, 0, sizeof( *cl_elights ) );
	cl_elights[0].key = key;
	return cl_elights;
}

void CL_DecayLights( void )
{
	int i;
	dlight_t *dl;
	float time;

	if ( cls.signon != 2 )
		return;

	time = cl.time - cl.oldtime;
	dl = cl_dlights;
	r_dlightchanged = 0;
	r_dlightactive = 0;
	for ( i = 0; i < MAX_DLIGHTS; i++, dl++ )
	{
		if ( !dl->radius )
			continue;
		if ( dl->die < cl.time )
		{
			r_dlightchanged |= 1u << i;
			dl->radius = 0;
		}
		else if ( dl->decay )
		{
			r_dlightchanged |= 1u << i;

			dl->radius -= time * dl->decay;
			if ( dl->radius < 0 )
				dl->radius = 0;
		}
		if ( dl->radius )
			r_dlightactive |= 1u << i;
	}
	dl = cl_elights;
	for ( i = 0; i < MAX_ELIGHTS; i++, dl++ )
	{
		if ( !dl->radius )
			continue;
		if ( dl->die < cl.time )
		{
			dl->radius = 0;
			continue;
		}
		dl->radius -= time * dl->decay;
		if ( dl->radius < 0 )
			dl->radius = 0;
	}
}

void CL_ComputePacketLoss( void )
{
	int i, frm;
	frame_t *frame;
	int count = 0, lost = 0;

	if ( realtime < cls.packet_loss_recalc_time )
		return;
	cls.packet_loss_recalc_time = realtime + 1;
	for ( i = cls.netchan.incoming_sequence - CL_UPDATE_BACKUP + 1; i <= cls.netchan.incoming_sequence; ++i )
	{
		frm = i & CL_UPDATE_MASK;
		frame = &cl.frames[frm];
		count++;
		if ( frame->receivedtime == -1 )
			lost++;
	}
	if ( !count )
		cls.packet_loss = 0;
	else
		cls.packet_loss = 100.0 * lost / count;
}

int CL_DriftInterpolationAmount( int goal )
{
	int msec;
	float fgoal = goal / 1000.0f;

	if ( fgoal != g_flInterpolationAmount )
	{
		float maxmove = 0.05f * host_frametime;
		float diff = fgoal - g_flInterpolationAmount;
		if ( diff > 0 )
		{
			diff = min( maxmove, diff );
		}
		else
		{
			diff = -diff > maxmove ? -maxmove : diff;
		}
		g_flInterpolationAmount += diff;
	}
	msec = (int)(g_flInterpolationAmount * 1000.0f);
	msec = max( 0, msec );
	msec = min( msec, 100 );
	return msec;
}

void CL_ComputeClientInterpolationAmount( usercmd_t *cmd )
{
	float minupdaterate = 10, maxupdaterate = 102;
	int minexinterp, maxexinterp;
	int interpolation_msec;
	qboolean forced = false;

	if ( cl_updaterate.value < minupdaterate )
	{
		Cvar_Set( "cl_updaterate", "20" );
		Con_Printf( "cl_updaterate minimum is %f, resetting to default (20)\n", minupdaterate );
	}
	if ( cl_updaterate.value > maxupdaterate )
	{
		Cvar_Set( "cl_updaterate", "102" );
		Con_Printf( "cl_updaterate maximum is %f, resetting to maximum (102)\n", maxupdaterate );
	}
	maxexinterp = cls.spectator ? 200 : 100;
	minexinterp = cl_updaterate.value > 0 ? (int)(1000.0f / cl_updaterate.value) : 50;
	if ( minexinterp < 1 )
		minexinterp = 1;

	interpolation_msec = (int)(1000.0f * ex_interp.value);
	if ( interpolation_msec + 1 < minexinterp )
	{
		interpolation_msec = minexinterp;
		Con_Printf( "ex_interp forced up to %i msec\n", interpolation_msec );
		forced = true;
	}
	else if ( interpolation_msec - 1 > maxexinterp )
	{
		interpolation_msec = maxexinterp;
		Con_Printf( "ex_interp forced down to %i msec\n", interpolation_msec );
		forced = true;
	}
	if ( forced )
	{
		float interpolation_sec = interpolation_msec / 1000.0f;
		Cvar_Set( "ex_interp", va( "%f", interpolation_sec ) );
	}
	if ( interpolation_msec < minexinterp )
		interpolation_msec = minexinterp;
	if ( interpolation_msec > maxexinterp )
		interpolation_msec = maxexinterp;
	cmd->lerp_msec = CL_DriftInterpolationAmount( interpolation_msec );
}

qboolean UserIsConnectedOnLoopback( void )
{
	return cls.netchan.remote_address.type == NA_LOOPBACK;
}

void CL_Move( void )
{
	sizebuf_t buf;
	byte data[2048];
	int i;
	usercmd_t *cmd, *from, *to, cmdbaseline;
	int checksumposition;
	int numbackup = 2;
	int numcmds, newcmds, cmdnumber;
	cmd_t *pcmd;
	int active, packet_loss;
	double dmsec;
	int msec;

	if ( cls.state < ca_connected )
		return;
	if ( cls.state == ca_connected )
	{
		if ( !cls.passive )
			Netchan_Transmit( &cls.netchan, 0, NULL );
		return;
	}

	CL_ComputePacketLoss();
	numbackup = (int)cl_cmdbackup.value;
	numbackup = max( 0, min( 8, numbackup ) );

	buf.buffername = "Client Move";
	buf.maxsize = sizeof( data );
	buf.cursize = 0;
	buf.flags = 0;
	buf.data = data;

	i = cls.netchan.outgoing_sequence & CL_UPDATE_MASK;
	pcmd = &cl.commands[i];
	pcmd->senttime = realtime;
	pcmd->receivedtime = -1;
	pcmd->processedfuncs = false;
	pcmd->heldback = false;
	pcmd->sendsize = 0;
	cmd = &pcmd->cmd;
	Q_memset( cmd, 0, sizeof( *cmd ) );

	active = cls.signon == 2;
	CL_SetSolidEntities();
	CL_PushPMStates();
	CL_SetSolidPlayers( cl.playernum );
	ClientDLL_CreateMove( host_frametime, cmd, active );
	CL_PopPMStates();
	CL_ComputeClientInterpolationAmount( cmd );
	cmd->lightlevel = cl.light_level;

	MSG_WriteByte( &buf, 2 ); // clc_move
	checksumposition = buf.cursize + 1;
	MSG_WriteByte( &buf, 0 );
	MSG_WriteByte( &buf, 0 );
	packet_loss = (int)cls.packet_loss;
	packet_loss = max( 0, packet_loss );
	packet_loss = min( 100, packet_loss );
	if ( Voice_GetLoopback() )
		packet_loss |= 0x80;
	MSG_WriteByte( &buf, packet_loss );

	dmsec = 1000.0 * host_frametime;
	msec = (int)dmsec;
	frametime_remainder += dmsec - msec;
	if ( frametime_remainder > 1.0 )
	{
		msec++;
		frametime_remainder -= 1.0;
	}
	if ( msec > 255.0 )
		msec = 255;
	cmd->msec = msec;
	cl.cmd = *cmd;

	if ( cls.passive || cls.demoplayback )
		return;
	CL_PredictMove( false );

	if ( cl_cmdrate.value < 10 )
		Cvar_Set( "cl_cmdrate", "10" );
	if ( cls.spectator && cls.state == ca_active && cl.delta_sequence == cl.validsequence &&
		!(cls.demorecording && cls.demowaiting) && realtime < cls.nextcmdtime + 1.0 )
		return;

	if ( msec > 0 && ( cl.maxclients == 1 || ( UserIsConnectedOnLoopback() && !host_limitlocal.value ) ||
		( realtime >= cls.nextcmdtime && Netchan_CanPacket( &cls.netchan ) ) ) )
	{
		int outgoing_sequence;

		if ( cl_cmdrate.value > 0 )
			cls.nextcmdtime = realtime + 1.0f / cl_cmdrate.value;
		else
			cls.nextcmdtime = realtime;

		if ( cls.lastoutgoingcommand == -1 )
		{
			outgoing_sequence = cls.netchan.outgoing_sequence;
			cls.lastoutgoingcommand = outgoing_sequence;
		}
		if ( cls.spectator )
			SZ_Clear( &buf );
		else
		{
			MSG_WriteByte( &buf, numbackup );

			newcmds = cls.netchan.outgoing_sequence - cls.lastoutgoingcommand;
			if ( cls.build_num > 5970 )
			{
				if ( newcmds > 62 - numbackup )
					newcmds = 62 - numbackup;
			}
			else
			{
				newcmds = min( 16, newcmds );
			}
			MSG_WriteByte( &buf, newcmds );

			Q_memset( &cmdbaseline, 0, sizeof( cmdbaseline ) );
			from = &cmdbaseline;
			numcmds = newcmds + numbackup;
			for ( i = numcmds - 1; i >= 0; i-- )
			{
				cmdnumber = cls.netchan.outgoing_sequence - i;
				to = &cl.commands[cmdnumber & CL_UPDATE_MASK].cmd;
				MSG_WriteUsercmd( &buf, to, from );
				from = to;
			}

			buf.data[checksumposition - 1] = buf.cursize - checksumposition > 255 ? 255 : buf.cursize - checksumposition - 1;
			buf.data[checksumposition] = COM_BlockSequenceCRCByte( buf.data + checksumposition + 1,
				buf.cursize - checksumposition - 1, cls.netchan.outgoing_sequence );
			COM_Munge( buf.data + checksumposition + 1, buf.cursize - checksumposition > 255 ?
				255 : buf.cursize - checksumposition - 1, cls.netchan.outgoing_sequence );
		}

		if ( cls.state == ca_active && cls.signon == 2 &&
			cls.netchan.outgoing_sequence - cls.netchan.incoming_acknowledged >= CL_UPDATE_MASK &&
			realtime - cls.netchan.last_received > 15.0 )
		{
			con_nprint_t np = { 0, 1.0f, { 1.0f, 0.2f, 0 } };
			Con_NXPrintf( &np, "WARNING:  Connection Problem" );
			cl.validsequence = 0;
		}
		if ( cl.validsequence && !cl_nodelta.value && cls.state == ca_active && !(cls.demorecording && cls.demowaiting) )
		{
			cl.delta_sequence = cl.validsequence;
			MSG_WriteByte( &buf, 4 ); // clc_delta
			MSG_WriteByte( &buf, cl.validsequence & 255 );
		}
		else
			cl.delta_sequence = -1;

		cls.lastoutgoingcommand = cls.netchan.outgoing_sequence;
		cl.commands[cls.netchan.outgoing_sequence & CL_UPDATE_MASK].sendsize = buf.cursize;
		CL_AddVoiceToDatagram( false );
		if ( cls.datagram.cursize <= buf.maxsize - buf.cursize )
		{
			Q_memcpy( buf.data + buf.cursize, cls.datagram.data, cls.datagram.cursize );
			buf.cursize += cls.datagram.cursize;
		}
		cls.datagram.cursize = 0;
		Netchan_Transmit( &cls.netchan, buf.cursize, buf.data );
	}
	else
	{
		cl.commands[cls.netchan.outgoing_sequence & CL_UPDATE_MASK].heldback = true;
		cls.netchan.outgoing_sequence++;
	}
	Netchan_UpdateProgress( &cls.netchan );
}

void CL_BeginUpload_f( void )
{
	char *name;
	unsigned char *buf = NULL;
	int size = 0;
	unsigned char md5[16];
	resource_t custResource;

	name = Cmd_Argv( 1 );
	if ( !name || !*name )
	{
		Con_Printf( "Upload without filename\n" );
		return;
	}
	if ( !cl_allow_upload.value )
	{
		Con_Printf( "Ingoring decal upload ( cl_allow_upload is 0 )\n" );
		return;
	}
	if ( Q_strlen( name ) != 36 || Q_strnicmp( name, "!MD5", 4 ) )
	{
		Con_Printf( "Ingoring upload of non-customization\n" );
		return;
	}
	ContinueLoadingProgressBar( "ClientConnect", PROGRESS_CLIENT_BEGINUPLOAD, 0 );
	Q_memset( &custResource, 0, sizeof( custResource ) );
	COM_HexConvert( name + 4, 32, md5 );
	if ( HPAK_ResourceForHash( "custom.hpk", md5, &custResource ) )
	{
		if ( Q_memcmp( md5, custResource.rgucMD5_hash, sizeof( md5 ) ) )
		{
			Con_DPrintf( "Bogus data retrieved from custom.hpk, attempting to delete entry\n" );
			HPAK_RemoveLump( "custom.hpk", &custResource );
			return;
		}
		if ( HPAK_GetDataPointer( "custom.hpk", &custResource, &buf, &size ) )
		{
			unsigned char md5[16];
			MD5Context_t ctx;
			Q_memset( &ctx, 0, sizeof( ctx ) );
			MD5Init( &ctx );
			MD5Update( &ctx, buf, size );
			MD5Final( md5, &ctx );
			if ( Q_memcmp( custResource.rgucMD5_hash, md5, sizeof( md5 ) ) )
			{
				Con_Printf( "HPAK_AddLump called with bogus lump, md5 mismatch\n" );
				Con_Printf( "Purported:  %s\n", MD5_Print( custResource.rgucMD5_hash ) );
				Con_Printf( "Actual   :  %s\n", MD5_Print( md5 ) );
				Con_Printf( "Removing conflicting lump\n" );
				HPAK_RemoveLump( "custom.hpk", &custResource );
				return;
			}
		}
	}
	if ( !buf || !size )
	{
		Con_Printf( "Ingoring customization upload, couldn't find decal locally\n" );
		return;
	}
	Netchan_CreateFileFragmentsFromBuffer( false, &cls.netchan, name, buf, size );
	Netchan_FragSend( &cls.netchan );
	Mem_Free( buf );
}

void CL_SendResourceListBlock( void )
{
	int nStartIndex, i, arg;
	sizebuf_t msg;
	unsigned char buf[65536];

	ContinueLoadingProgressBar( "ClientConnect", PROGRESS_CLIENT_SENDRESOURCELISTBLOCK, 0 );
	Q_memset( &msg, 0, sizeof( msg ) );
	msg.buffername = "Client to Server Resource Block";
	msg.data = buf;
	msg.cursize = 0;
	msg.maxsize = sizeof( buf );
	if ( cls.state <= ca_disconnected )
	{
		Con_Printf( "custom resource list not valid -- not connected\n" );
		return;
	}
	arg = MSG_ReadLong();
	if ( !cls.demoplayback && arg != cl.servercount )
	{
		Con_Printf( "CL_SendResourceListBlock_f from different level\n" );
		return;
	}
	nStartIndex = MSG_ReadLong();
	if ( nStartIndex < 0 || nStartIndex > cl.num_resources )
	{
		Con_Printf( "custom resource list request out of range\n" );
		return;
	}
	MSG_WriteByte( &msg, 5 ); // clc_resourcelist
	MSG_WriteShort( &msg, cl.num_resources );
	for ( i = nStartIndex; i < cl.num_resources; i++ )
	{
		MSG_WriteString( &msg, cl.resourcelist[i].szFileName );
		MSG_WriteByte( &msg, cl.resourcelist[i].type );
		MSG_WriteShort( &msg, cl.resourcelist[i].nIndex );
		MSG_WriteLong( &msg, cl.resourcelist[i].nDownloadSize );
		MSG_WriteByte( &msg, cl.resourcelist[i].ucFlags );
		if ( cl.resourcelist[i].ucFlags & RES_CUSTOM )
			SZ_Write( &msg, cl.resourcelist[i].rgucMD5_hash, 16 );
	}
	if ( msg.cursize > 0 )
	{
		Netchan_CreateFragments( false, &cls.netchan, &msg );
		Netchan_FragSend( &cls.netchan );
	}
}

void CL_HudMessage( const char *pMessage )
{
	DispatchDirectUserMsg( "HudText", Q_strlen( pMessage ), (void *)pMessage );
}

void CL_FullServerinfo_f( void )
{
	if ( Cmd_Argc() != 2 )
	{
		Con_Printf( "usage: fullserverinfo <complete info string>\n" );
		return;
	}
	Q_strncpy( cl.serverinfo, Cmd_Argv( 1 ), sizeof( cl.serverinfo ) - 1 );
	cl.serverinfo[sizeof( cl.serverinfo ) - 1] = 0;
}

void CL_Shutdown( void )
{
	CL_FlushEventSystem();
	TextMessageShutdown();
	Net_APIShutDown();
	if ( cls.demoheader )
	{
		FS_Close( cls.demoheader );
		cls.demoheader = NULL;
	}
	if ( FS_FileExists( "demoheader.dmf" ) )
		FS_RemoveFile( "demoheader.dmf", NULL );
}

void CL_GameDir_f( void )
{
	if ( Cmd_Argc() != 2 )
	{
		Con_Printf( "gamedir is %s\n", com_gamedir );
		return;
	}
	CL_Disconnect_f();
	Con_Printf( "Setting gamedir to %s\n", Cmd_Argv( 1 ) );
	CL_CheckGameDirectory( Cmd_Argv( 1 ) );
}

void CL_GetPlayerHulls( void )
{
	int i;
	int iResult;

	for ( i = 0; i < 4; i++ )
	{
		iResult = ClientDLL_GetHullBounds( i, player_mins[i], player_maxs[i] );
		if ( !iResult )
			break;
	}
}

void CL_Rate_f( void )
{
	float fNewRate;
	if ( Cmd_Argc() != 2 )
	{
		Con_Printf( "Usage:  cl_rate <num>\nClient to server transmission rate (bytes/sec)\nCurrent:  %.5f\n", cls.netchan.rate );
		return;
	}
	fNewRate = Q_atof( Cmd_Argv( 1 ) );
	if ( !fNewRate )
		fNewRate = 30000;
	if ( fNewRate < 1000 || fNewRate > 100000 )
	{
		// Both limit arguments in the original are integers.
		Con_Printf( "cl_rate:  Maximum %f, Minimum %f\n", 100000, 1000 );
		return;
	}
	cls.netchan.rate = fNewRate;
}

void GetPos( vec3_t *origin, vec3_t *angles )
{
	VectorCopy( r_refdef.vieworg, *origin );
	VectorCopy( r_refdef.viewangles, *angles );
	if ( Cmd_Argc() == 2 && Q_atoi( Cmd_Argv( 1 ) ) == 2 && cls.state == ca_active )
	{
		VectorCopy( cl.frames[cl.parsecountmod].playerstate[cl.playernum].origin, *origin );
		VectorCopy( cl.frames[cl.parsecountmod].playerstate[cl.playernum].angles, *angles );
	}
}

void CL_SpecPos_f( void )
{
	vec3_t origin, angles;
	GetPos( &origin, &angles );
	Con_Printf( "spec_pos %.1f %.1f %.1f %.1f %.1f\n", origin[0], origin[1], origin[2], angles[0], angles[1] );
}

void CL_Init( void )
{
	int iMouseGrab;
	const char *pchSteamCommunityName = Steam_GetCommunityName();
	if ( !pchSteamCommunityName )
		pchSteamCommunityName = "unknown";

	Info_SetValueForKey( cls.userinfo, "name", pchSteamCommunityName, sizeof( cls.userinfo ) );
	Info_SetValueForKey( cls.userinfo, "topcolor", "0", sizeof( cls.userinfo ) );
	Info_SetValueForKey( cls.userinfo, "bottomcolor", "0", sizeof( cls.userinfo ) );
	Info_SetValueForKey( cls.userinfo, "rate", "2500", sizeof( cls.userinfo ) );
	Info_SetValueForKey( cls.userinfo, "cl_updaterate", "20", sizeof( cls.userinfo ) );
	Info_SetValueForKey( cls.userinfo, "cl_lw", "1", sizeof( cls.userinfo ) );
	Info_SetValueForKey( cls.userinfo, "cl_lc", "1", sizeof( cls.userinfo ) );

	Net_APIInit();
	CL_InitTEnts();
	CL_InitExtrap();
	TextMessageInit();
	Sequence_Init();

	Cvar_RegisterVariable( &cl_weaponlistfix );
	Cvar_RegisterVariable( &cl_fixtimerate );
	Cvar_RegisterVariable( &cl_showmessages );
	Cvar_RegisterVariable( &cl_name );
	Cvar_RegisterVariable( &password );
	Cvar_RegisterVariable( &team );
	Cvar_RegisterVariable( &cl_model );
	Cvar_RegisterVariable( &skin );
	Cvar_RegisterVariable( &topcolor );
	Cvar_RegisterVariable( &bottomcolor );
	Cvar_RegisterVariable( &rate );
	Cvar_RegisterVariable( &cl_updaterate );
	Cvar_RegisterVariable( &cl_lw );
	Cvar_RegisterVariable( &cl_lc );
	Cvar_RegisterVariable( &cl_dlmax );
	Cvar_RegisterVariable( &fs_startup_timings );
	Cvar_RegisterVariable( &fs_lazy_precache );
	Cvar_RegisterVariable( &fs_precache_timings );
	Cvar_RegisterVariable( &fs_perf_warnings );
	Cvar_RegisterVariable( &cl_clockreset );
	Cvar_RegisterVariable( &cl_showevents );
	Cvar_RegisterVariable( &cl_himodels );
	Cvar_RegisterVariable( &cl_gaitestimation );
	Cvar_RegisterVariable( &cl_idealpitchscale );
	Cvar_RegisterVariable( &cl_resend );
	Cvar_RegisterVariable( &cl_timeout );
	Cvar_RegisterVariable( &cl_cmdbackup );
	Cvar_RegisterVariable( &cl_shownet );
	Cvar_RegisterVariable( &rcon_address );
	Cvar_RegisterVariable( &rcon_port );
	Cvar_RegisterVariable( &cl_solid_players );
	Cvar_RegisterVariable( &cl_slisttimeout );
	Cvar_RegisterVariable( &cl_download_ingame );
	Cvar_RegisterVariable( &cl_allow_download );
	Cvar_RegisterVariable( &cl_allow_upload );
	Cvar_RegisterVariable( &cl_gamegauge );
	Cvar_RegisterVariable( &cl_cmdrate );
	Cvar_RegisterVariable( &cl_showfps );
	Cvar_RegisterVariable( &cl_needinstanced );
	Cvar_RegisterVariable( &dev_overview );
	Cvar_RegisterVariable( &cl_logofile );
	Cvar_RegisterVariable( &cl_logocolor );
	Cvar_RegisterVariable( &cl_mousegrab );
	Cvar_RegisterVariable( &m_rawinput );
	Cvar_RegisterVariable( &cl_filterstuffcmd );
	Cvar_RegisterVariable( &cl_fixmodelinterpolationartifacts );
	Cvar_RegisterVariable( &cl_skipvid );

	iMouseGrab = COM_CheckParm( "-nomousegrab" );
	if ( iMouseGrab )
		Cvar_Set( "cl_mousegrab", "0" );
	if ( COM_CheckParm( "-novid" ) || COM_CheckParm( "-dev" ) )
		Cvar_Set( "cl_skipvid", "1" );

	ClientDLL_HudInit();

	Cmd_AddCommand( "gamedir", CL_GameDir_f );
	Cmd_AddCommandWithFlags( "connect", CL_Connect_f, CMD_FL_PRIVILEGED );
	Cmd_AddCommand( "fullserverinfo", CL_FullServerinfo_f );
	Cmd_AddCommandWithFlags( "retry", CL_Retry_f, CMD_FL_PRIVILEGED );
	Cmd_AddCommand( "disconnect", CL_Disconnect_f );
	Cmd_AddCommand( "record", CL_Record_f );
	Cmd_AddCommand( "stop", CL_Stop_f );
	Cmd_AddCommand( "playdemo", CL_PlayDemo_f );
	Cmd_AddCommand( "viewdemo", CL_ViewDemo_f );
	Cmd_AddCommand( "timedemo", CL_TimeDemo_f );
	Cmd_AddCommand( "gg", CL_GameGauge_f );
	Cmd_AddCommand( "listdemo", CL_ListDemo_f );
	Cmd_AddCommand( "appenddemo", CL_AppendDemo_f );
	Cmd_AddCommandWithFlags( "removedemo", CL_RemoveDemo_f, CMD_FL_FILTERSTUFFTEXT );
	Cmd_AddCommand( "swapdemo", CL_SwapDemo_f );
	Cmd_AddCommand( "setdemoinfo", CL_SetDemoInfo_f );
	Cmd_AddCommand( "listen", CL_Listen_f );
	Cmd_AddCommand( "commentator", CL_Commentator_f );
	Cmd_AddCommand( "waveplaylen", CL_WavePlayLen_f );
	Cmd_AddCommand( "snapshot", CL_TakeSnapshot_f );
	Cmd_AddCommand( "startmovie", CL_StartMovie_f );
	Cmd_AddCommand( "endmovie", CL_EndMovie_f );
	Cmd_AddCommand( "entities", CL_PrintEntities_f );
	Cmd_AddCommandWithFlags( "rcon", CL_Rcon_f, CMD_FL_PRIVILEGED );
	Cmd_AddCommand( "cl_messages", CL_DumpMessageLoad_f );
	Cmd_AddCommand( "pingservers", CL_PingServers_f );
	Cmd_AddCommand( "slist", CL_Slist_f );
	Cmd_AddCommand( "list", CL_ListCachedServers_f );
	Cmd_AddCommand( "upload", CL_BeginUpload_f );
	CL_InitPrediction();
	Cmd_AddCommand( "httpstop", CL_HTTPCancel_f );
	Cmd_AddCommand( "spec_pos", CL_SpecPos_f );

	cls.datagram.data = cls.datagram_buf;
	cls.datagram.cursize = 0;
	cls.datagram.maxsize = sizeof( cls.datagram_buf );
	cls.datagram.flags = 0;
	cls.datagram.buffername = "cls.datagram";
	cls.isVAC2Secure = false;
	cls.GameServerSteamID = 0;
	cls.build_num = 0;

	Q_memset( &cl, 0, sizeof( cl ) );
	cl.resourcesneeded.pNext = cl.resourcesneeded.pPrev = &cl.resourcesneeded;
	cl.resourcesonhand.pNext = cl.resourcesonhand.pPrev = &cl.resourcesonhand;

	DELTA_RegisterDescription( "clientdata_t" );
	DELTA_RegisterDescription( "entity_state_t" );
	DELTA_RegisterDescription( "entity_state_player_t" );
	DELTA_RegisterDescription( "custom_entity_state_t" );
	DELTA_RegisterDescription( "usercmd_t" );
	DELTA_RegisterDescription( "weapon_data_t" );
	DELTA_RegisterDescription( "event_t" );
}

void CL_SendKeepaliveToServer( void )
{
	sizebuf_t buf;
	byte szData[32];
	int iCount;

	if ( cls.state == ca_disconnected )
		return;
	buf.buffername = "Client Keepalive";
	buf.maxsize = sizeof( szData );
	buf.cursize = 0;
	buf.flags = 0;
	buf.data = szData;
	for ( iCount = 0; iCount < sizeof( szData ); iCount++ )
		MSG_WriteByte( &buf, 1 );
	Netchan_Transmit( &cls.netchan, buf.cursize, buf.data );
}

void CL_KeepConnectionActive( void )
{
	static float flLastKeepaliveTime;
	float flCurrentTime = Sys_FloatTime();
	if ( flLastKeepaliveTime > flCurrentTime )
		flLastKeepaliveTime = flCurrentTime;
	if ( flCurrentTime - flLastKeepaliveTime > 5.0 )
	{
		CL_SendKeepaliveToServer();
		flLastKeepaliveTime = flCurrentTime;
	}
}

model_t *CL_GetModelByIndex( int index )
{
	model_t *mod;

	if ( index >= MAX_MODELS )
		return NULL;
	mod = cl.model_precache[index];
	if ( !mod )
		return NULL;
	if ( mod->needload == NL_NEEDS_LOADED || mod->needload == NL_UNREFERENCED )
	{
		if ( fs_precache_timings.value )
		{
			double start, end;
			start = Sys_FloatTime();
			Mod_LoadModel( mod, false, false );
			end = Sys_FloatTime();
			Con_DPrintf( "fs_precache_timings: loaded model %s in time %.3f sec\n", mod->name, (float)( end - start ) );
		}
		else
			Mod_LoadModel( mod, false, false );
	}
	return cl.model_precache[index];
}

model_t *CL_GetWorldModel( void )
{
	return cl.worldmodel;
}

int CL_GetServerCount( void )
{
	return cl.servercount;
}
