#include "engine_common.h"
#include "model.h"
#include "cmd.h"
#include "client.h"
#include "cvar.h"
#include "sound.h"
#include "client_api.h"
#ifdef SW_ENGINE
#include "d_iface.h"
#include "r_trans.h"
#endif
#include "conprint.h"
#include "mem.h"
#include "cl_demo.h"
#include "DemoPlayerWrapper.h"
#include "shake.h"
#include "tmessage.h"
#include <limits.h>
#include <unistd.h>

extern char *rgpszrawsentence[2048];
extern char gpszVersionString[32];
extern int host_framecount;
extern float scr_con_current;

void COM_AddExtension( char *path, char *extension, int size );
qboolean ValidStuffText( const char *cmd );
void CL_QueueEvent( int flags, int index, float delay, event_args_t *pargs );
int CL_GetFragmentSize( void *state );
void CL_HudMessage( const char *pMessage );
void Host_EndGame( char *message, ... );

unsigned int COM_GetApproxWavePlayLength( const char *filepath );
int DispatchDirectUserMsg( const char *pszName, int iSize, void *pBuf );
void ClientDLL_DemoUpdateClientData( client_data_t *cdat );
void COM_NormalizeAngles( vec_t *angles );
struct sfx_s *CL_LookupSound( const char *pName );
void hudWeaponAnim( int iAnim, int body );

#define DEMO_PROTOCOL 5
#define DEMO_SHOWTITLE 1
#define DEMO_CDTRACK 4
#define DEMO_FADEIN_SLOW 8
#define DEMO_FADEIN_FAST 16
#define DEMO_FADEOUT_SLOW 32
#define DEMO_FADEOUT_FAST 64
#define DEMO_FRAMES 32

enum
{
	dem_startup,
	dem_packet,
	dem_start,
	dem_consolecmd,
	dem_clientdata,
	dem_nextsection,
	dem_event,
	dem_weaponanim,
	dem_sound,
	dem_buffer
};

#pragma pack( push, 1 )
typedef struct sequence_info_s
{
	int incoming_sequence;
	int incoming_acknowledged;
	int incoming_reliable_acknowledged;
	int incoming_reliable_sequence;
	int outgoing_sequence;
	int reliable_sequence;
	int last_reliable_sequence;
	int length;
} sequence_info_t;

typedef struct demo_command_s
{
	byte cmd;
	float time;
	int frame;
} demo_command_t;

typedef struct hud_command_s
{
	byte cmd;
	float time;
	int frame;
	char szNameBuf[64];
} hud_command_t;

typedef struct cl_demo_data_s
{
	byte cmd;
	float time;
	int frame;
	vec3_t origin;
	vec3_t viewangles;
	int iWeaponBits;
	float fov;
} cl_demo_data_t;

typedef struct demo_anim_s
{
	byte cmd;
	float time;
	int frame;
	int anim;
	int body;
} demo_anim_t;

typedef struct demo_event_s
{
	byte cmd;
	float time;
	int frame;
	int flags;
	int idx;
	float delay;
} demo_event_t;

typedef struct demo_sound1_s
{
	byte cmd;
	float time;
	int frame;
	int channel;
	int length;
} demo_sound1_s;

typedef struct demo_sound2_s
{
	float volume;
	float attenuation;
	int flags;
	int pitch;
} demo_sound2_s;

#pragma pack( pop )

static float g_demotimescale = 1.0f;
cvar_t cl_gamegauge = { "cl_gg", "0" };
ScreenFade sf_demo;
char gDemoMessageBuffer[512];
client_textmessage_t tm_demomessage = {
	0, 255, 255, 255, 255, 255, 255, 255, 255,
	-1, -1, 0, 0, 0, 0,
	"__DEMOMESSAGE__", gDemoMessageBuffer
};
demoentry_t *pCurrentEntry = NULL;
int nCurEntryIndex;
demodirectory_t demodir = { 0 };
qboolean bInFadeout = false;
demoheader_t demoheader;
static demo_info_t dem_frames[32];
demo_info_t g_rp;
demo_api_t demoapi = {
	CL_DemoAPIRecording,
	CL_DemoAPIPlayback,
	CL_DemoAPITimedemo,
	CL_WriteClientDLLMessage
};

float CL_DemoOutTime( void )
{
	return realtime;
}

float CL_DemoInTime( void )
{
	return (float)(realtime * g_demotimescale);
}

void CL_FixPointers( demo_info_t *info )
{
	info->rp.cmd = &info->cmd;
	info->rp.movevars = &info->movevars;
}

void CL_DemoCopyFileChunk( FILE *dst, FILE *src, int nSize )
{
	int copysize;
	char copybuf[1024];

	while ( nSize > (int)sizeof( copybuf ) )
	{
		copysize = sizeof( copybuf );
		FS_Read( copybuf, copysize, 1, src );
		FS_Write( copybuf, copysize, 1, dst );
		nSize -= copysize;
	}
	FS_Read( copybuf, nSize, 1, src );
	FS_Write( copybuf, nSize, 1, dst );
	FS_Flush( src );
	FS_Flush( dst );
}

void CL_SetDemoViewInfo( ref_params_t *rp, vec_t *view, int viewmodel )
{
	g_rp.rp = *rp;
	CL_FixPointers( &g_rp );
	g_rp.cmd = *rp->cmd;
	g_rp.movevars = *rp->movevars;
	VectorCopy( view, g_rp.view );
	g_rp.viewmodel = viewmodel;
}

void CL_GetDemoViewInfo_OLD( ref_params_t *rp, vec_t *view, int *viewmodel )
{
	float targettime;
	int i = 0;
	float frac;
	vec3_t delta;
	float d;
	float ang1, ang2;
	demo_info_t *from = NULL, *to;
	usercmd_t *oldcmd;
	movevars_t *oldmv;
	int oldviewport[4];

	for ( i = 0; i < 4; ++i )
		oldviewport[i] = rp->viewport[i];
	oldmv = rp->movevars;
	oldcmd = rp->cmd;

	*rp = dem_frames[0].rp;

	for ( i = 0; i < 4; ++i )
		rp->viewport[i] = oldviewport[i];
	rp->cmd = oldcmd;
	rp->movevars = oldmv;

	if ( cls.timedemo )
	{
		VectorCopy( dem_frames[0].view, view );
		*viewmodel = dem_frames[0].viewmodel;
		return;
	}

	targettime = CL_DemoInTime() - cls.demostarttime - 0.02;
	to = &dem_frames[0];
	for ( i = 1; i < DEMO_FRAMES - 1; i++ )
	{
		from = &dem_frames[i];
		CL_FixPointers( from );
		if ( !from->timestamp )
			goto done;
		if ( targettime > from->timestamp )
			break;
		to = from;
	}

	if ( to->timestamp == from->timestamp )
		goto done;
	frac = (targettime - from->timestamp) / (to->timestamp - from->timestamp);
	if ( frac > 1 )
		frac = 1;
	if ( frac < 0 )
		frac = 0;
	VectorSubtract( to->rp.vieworg, from->rp.vieworg, delta );
	VectorMA( from->rp.vieworg, frac, delta, rp->vieworg );
	for ( i = 0; i < 3; ++i )
	{
		ang1 = from->rp.viewangles[i];
		ang2 = to->rp.viewangles[i];
		d = ang2 - ang1;
		if ( d > 180 )
			d -= 360;
		else if ( d < -180 )
			d += 360;
		rp->viewangles[i] = ang1 + frac * d;
	}
	COM_NormalizeAngles( rp->viewangles );
	VectorSubtract( to->rp.simvel, from->rp.simvel, delta );
	VectorMA( from->rp.simvel, frac, delta, rp->simvel );
	VectorSubtract( to->rp.simorg, from->rp.simorg, delta );
	VectorMA( from->rp.simorg, frac, delta, rp->simorg );
	for ( i = 0; i < 3; ++i )
		rp->viewheight[i] = from->rp.viewheight[i] + frac * (to->rp.viewheight[i] - from->rp.viewheight[i]);
	VectorSubtract( to->view, from->view, delta );
	VectorMA( from->view, frac, delta, view );
	*viewmodel = to->viewmodel;

done:
	;
}

void CL_GetDemoViewInfo( ref_params_t *rp, float *view, int *viewmodel )
{
	if ( !DemoPlayer_IsActive() )
	{
		CL_GetDemoViewInfo_OLD( rp, view, viewmodel );
		return;
	}
	DemoPlayer_GetDemoViewInfo( rp, view, viewmodel );
}

void CL_AppendDemo_f( void )
{
	char name[260];
	int track = -1;
	int c;
	byte cmd;
	float f;
	FileHandle_t fp;
	int copysize;
	char szTempName[260], szMapName[260];
	int frame, swlen;
	if ( cmd_source != src_command )
		return;
	if ( cls.demorecording || cls.demoplayback )
	{
		Con_Printf( "Appenddemo only available when not running or recording a demo.\n" );
		return;
	}
	if ( cls.state != ca_active )
	{
		Con_Printf( "You must be in an active map spawned on a machine that allows creation of files in %s\n", com_gamedir );
		return;
	}
	c = Cmd_Argc();
	if ( c < 2 || c > 3 )
	{
		Con_Printf( "appenddemo <demoname> <cd track>\n" );
		return;
	}
	if ( Q_strstr( Cmd_Argv( 1 ), ".." ) )
	{
		Con_Printf( "Relative pathnames are not allowed.\n" );
		return;
	}
	if ( c == 3 )
	{
		track = Q_atoi( Cmd_Argv( 2 ) );
		Con_Printf( "Forcing CD track to %i\n", track );
	}
	snprintf( name, 256, "%s", Cmd_Argv( 1 ) );
	COM_DefaultExtension( name, ".dem" );
	if ( !COM_HasFileExtension( name, "dem" ) )
	{
		Con_Printf( "Error: couldn't open %s, demo files must have .dem extension.\n", name );
		return;
	}
	Con_Printf( "Appending to demo %s.\n", name );
	Q_strncpy( cls.demofilename, name, 255 );
	cls.demofilename[255] = 0;
	fp = FS_OpenPathID( name, "rb", "GAMECONFIG" );
	if ( !fp )
	{
		Con_Printf( "Error:  couldn't open demo file %s for appending.\n", name );
		return;
	}
	COM_StripExtension( name, szTempName );
	COM_AddExtension( szTempName, ".dm2", sizeof( szTempName ) );
	if ( !COM_HasFileExtension( szTempName, "dm2" ) )
	{
		Con_Printf( "Error: could not open temporary file %s.\n", szTempName );
		FS_Close( fp );
		return;
	}
	cls.demofile = FS_OpenPathID( szTempName, "w+b", "GAMECONFIG" );
	if ( !cls.demofile )
	{
		Con_Printf( "ERROR: couldn't open %s.\n", name );
		FS_Close( fp );
		return;
	}
	FS_Seek( fp, 0, FILESYSTEM_SEEK_TAIL );
	copysize = FS_Tell( fp );
	FS_Seek( fp, 0, FILESYSTEM_SEEK_HEAD );
	FS_Seek( cls.demofile, 0, FILESYSTEM_SEEK_HEAD );
	CL_DemoCopyFileChunk( cls.demofile, fp, copysize );
	FS_Close( fp );
	FS_Seek( cls.demofile, 0, FILESYSTEM_SEEK_HEAD );
	FS_Read( &demoheader, sizeof( demoheader ), 1, cls.demofile );
	if ( Q_strncmp( demoheader.szFileStamp, "HLDEMO", 6 ) )
	{
		Con_Printf( "%s is not a demo file\n", name );
		unlink( szTempName );
		FS_Close( cls.demofile );
		cls.demofile = NULL;
		return;
	}
	COM_FileBase( cl.worldmodel->name, szMapName );
	if ( Q_strcmp( demoheader.szMapName, szMapName ) )
	{
		Con_Printf( "%s was recorded on a different map, cannot append.\n", name );
		unlink( szTempName );
		FS_Close( cls.demofile );
		cls.demofile = NULL;
		return;
	}
	if ( demoheader.nNetProtocolVersion != PROTOCOL_VERSION || demoheader.nDemoProtocol != DEMO_PROTOCOL )
	{
		Con_Printf( "ERROR: demo protocol outdated\nDemo file protocols %iN:%iD\nServer protocol is at %iN:%iD\n",
			demoheader.nNetProtocolVersion, demoheader.nDemoProtocol, PROTOCOL_VERSION, DEMO_PROTOCOL );
		unlink( szTempName );
		FS_Close( cls.demofile );
		cls.demofile = NULL;
		return;
	}
	FS_Seek( cls.demofile, demoheader.nDirectoryOffset, FILESYSTEM_SEEK_HEAD );
	FS_Read( &demodir.nEntries, sizeof( int ), 1, cls.demofile );
	if ( demodir.nEntries < 1 || demodir.nEntries > 1024 )
	{
		Con_Printf( "ERROR: demo had bogus # of directory entries:  %i\n", demodir.nEntries );
		FS_Close( cls.demofile );
		cls.demofile = NULL;
		return;
	}
	demodir.p_rgEntries = Mem_Malloc( (demodir.nEntries + 1) * sizeof( demoentry_t ) );
	FS_Read( demodir.p_rgEntries, demodir.nEntries * sizeof( demoentry_t ), 1, cls.demofile );
	nCurEntryIndex = demodir.nEntries;
	pCurrentEntry = &demodir.p_rgEntries[demodir.nEntries++];
	Q_memset( pCurrentEntry, 0, sizeof( *pCurrentEntry ) );
	FS_Seek( cls.demofile, demoheader.nDirectoryOffset, FILESYSTEM_SEEK_HEAD );
	pCurrentEntry->nEntryType = 1;
	snprintf( pCurrentEntry->szDescription, sizeof( pCurrentEntry->szDescription ), "Playback '%i'", demodir.nEntries - 1 );
	pCurrentEntry->nFlags = 0;
	pCurrentEntry->nCDTrack = track;
	pCurrentEntry->fTrackTime = 0;
	pCurrentEntry->nOffset = FS_Tell( cls.demofile );
	cls.demostarttime = CL_DemoOutTime();
	cls.demoframecount = 0;
	cls.demostartframe = host_framecount;
	cmd = dem_start;
	FS_Write( &cmd, sizeof( cmd ), 1, cls.demofile );
	f = LittleFloat( CL_DemoOutTime() - cls.demostarttime );
	FS_Write( &f, sizeof( f ), 1, cls.demofile );
	frame = host_framecount - cls.demostartframe;
	swlen = LittleLong( frame );
	FS_Write( &swlen, sizeof( swlen ), 1, cls.demofile );
	cls.demowaiting = true;
	cls.demorecording = true;
	cls.td_lastframe = -1;
	cls.td_startframe = host_framecount;
	cls.demoappending = true;
}

void CL_SwapDemo_f( void )
{
	char name[260];
	int c;
	FileHandle_t fp;
	char szTempName[260], szOriginalName[260];
	int nSegment1, nSegment2;
	demoentry_t *oldentry, *newentry;
	demoentry_t temp;
	int n, i;

	if ( cmd_source != src_command )
		return;
	if ( cls.demorecording || cls.demoplayback )
	{
		Con_Printf( "Swapdemo only available when not running or recording a demo.\n" );
		return;
	}
	c = Cmd_Argc();
	if ( c != 4 )
	{
		Con_Printf( "Swapdemo <demoname> <seg#> <seg#>\nSwaps segments, segment 1 cannot be moved\n" );
		return;
	}
	if ( Q_strstr( Cmd_Argv( 1 ), ".." ) )
	{
		Con_Printf( "Relative pathnames are not allowed.\n" );
		return;
	}
	nSegment1 = Q_atoi( Cmd_Argv( 2 ) );
	if ( nSegment1 <= 1 )
	{
		Con_Printf( "Cannot swap the STARTUP segment.\n" );
		return;
	}
	nSegment2 = Q_atoi( Cmd_Argv( 3 ) );
	// Inferred repeated first-segment guard. Scout discards this check.
	if ( nSegment1 <= 1 )
	{
		Con_Printf( "Cannot swap the STARTUP segment.\n" );
		return;
	}
	nSegment1--;
	nSegment2--;

	snprintf( name, 256, "%s", Cmd_Argv( 1 ) );
	COM_DefaultExtension( name, ".dem" );
	if ( !COM_HasFileExtension( name, "dem" ) )
	{
		Con_Printf( "Error: couldn't open %s, demo files must have .dem extension.\n", name );
		return;
	}
	Con_Printf( "Swapping segment %i for %i from demo %s.\n", nSegment1 + 1, nSegment2 + 1, name );
	Q_strncpy( szOriginalName, name, 255 );
	szOriginalName[255] = 0;
	fp = FS_Open( szOriginalName, "rb" );
	if ( !fp )
	{
		Con_Printf( "Error: couldn't open demo file %s for swapping.\n", name );
		return;
	}
	COM_StripExtension( name, szTempName );
	COM_AddExtension( szTempName, ".dm2", sizeof( szTempName ) );

	if ( !COM_HasFileExtension( szTempName, "dm2" ) )
	{
		Con_Printf( "Error: couldn't open temporary file %s.\n", szTempName );
		FS_Close( fp );
		return;
	}
	cls.demofile = FS_OpenPathID( szTempName, "w+b", "GAMECONFIG" );
	if ( !cls.demofile )
	{
		Con_Printf( "Error: couldn't open %s.\n", name );
		FS_Close( fp );
		return;
	}
	FS_Seek( fp, 0, FILESYSTEM_SEEK_TAIL );
	n = FS_Tell( fp );
	FS_Seek( fp, 0, FILESYSTEM_SEEK_HEAD );
	FS_Seek( cls.demofile, 0, FILESYSTEM_SEEK_HEAD );
	CL_DemoCopyFileChunk( cls.demofile, fp, n );
	FS_Seek( fp, 0, FILESYSTEM_SEEK_HEAD );
	FS_Seek( cls.demofile, 0, FILESYSTEM_SEEK_HEAD );
	FS_Read( &demoheader, sizeof( demoheader ), 1, fp );
	if ( Q_strncmp( demoheader.szFileStamp, "HLDEMO", 6 ) )
	{
		Con_Printf( "%s is not a demo file\n", name );
		FS_Close( cls.demofile );
		FS_Close( fp );
		unlink( szTempName );
		cls.demofile = NULL;
		return;
	}
	if ( demoheader.nNetProtocolVersion != PROTOCOL_VERSION || demoheader.nDemoProtocol != DEMO_PROTOCOL )
	{
		Con_Printf( "ERROR: demo protocol outdated\nDemo file protocols %iN:%iD\nServer protocol is at %iN:%iD\n",
			demoheader.nNetProtocolVersion, demoheader.nDemoProtocol, PROTOCOL_VERSION, DEMO_PROTOCOL );
		FS_Close( cls.demofile );
		FS_Close( fp );
		unlink( szTempName );
		cls.demofile = NULL;
		return;
	}
	FS_Seek( fp, demoheader.nDirectoryOffset, FILESYSTEM_SEEK_HEAD );
	FS_Read( &demodir.nEntries, sizeof( int ), 1, fp );
	if ( demodir.nEntries < 1 || demodir.nEntries > 1024 )
	{
		Con_Printf( "ERROR: demo had bogus # of directory entries:  %i\n", demodir.nEntries );
		FS_Close( cls.demofile );
		FS_Close( fp );
		unlink( szTempName );
		cls.demofile = NULL;
		return;
	}
	if ( nSegment1 >= demodir.nEntries || nSegment2 >= demodir.nEntries )
	{
		Con_Printf( "ERROR: demo only has %d entries\n", demodir.nEntries );
		FS_Close( cls.demofile );
		FS_Close( fp );
		unlink( szTempName );
		cls.demofile = NULL;
		return;
	}
	demodir.p_rgEntries = Mem_Malloc( demodir.nEntries * sizeof( demoentry_t ) );
	FS_Read( demodir.p_rgEntries, demodir.nEntries * sizeof( demoentry_t ), 1, fp );
	oldentry = &demodir.p_rgEntries[nSegment1];
	temp = *oldentry;
	newentry = &demodir.p_rgEntries[nSegment2];
	*oldentry = *newentry;
	*newentry = temp;
	FS_Seek( cls.demofile, demoheader.nDirectoryOffset, FILESYSTEM_SEEK_HEAD );
	FS_Write( &demodir.nEntries, sizeof( int ), 1, cls.demofile );
	for ( i = 0; i < demodir.nEntries; i++ )
		FS_Write( &demodir.p_rgEntries[i], sizeof( demoentry_t ), 1, cls.demofile );
	FS_Close( cls.demofile );
	cls.demofile = NULL;
	FS_Close( fp );
	Con_Printf( "Replacing old demo with edited version.\n" );
	unlink( szOriginalName );
	rename( szTempName, szOriginalName );
	Mem_Free( demodir.p_rgEntries );
	demodir.p_rgEntries = NULL;
	demodir.nEntries = 0;
}

void CL_SetDemoInfo_f( void )
{
	char name[260];
	int c;
	FileHandle_t fp;
	char szTempName[260], szOriginalName[260];
	int nSegment;
	demoentry_t *newentry;
	int n, i;
	qboolean bDone;
	int nCurArg;
	char *pFlag, *pValue, *pDirection;

	if ( cmd_source != src_command )
		return;
	if ( cls.demorecording || cls.demoplayback )
	{
		Con_Printf( "Setdemoinfo only available when not running or recording a demo.\n" );
		return;
	}
	c = Cmd_Argc();
	if ( c < 3 )
	{
		Con_Printf( "Setdemoinfo <demoname> <seg#> <info ...>\n" );
		Con_Printf( "   title \"text\"\n" );
		Con_Printf( "   play tracknum\n" );
		Con_Printf( "   fade <in | out> <fast | slow>\n\n" );
		Con_Printf( "Use -option to disable, e.g., -title\n" );
		return;
	}
	if ( Q_strstr( Cmd_Argv( 1 ), ".." ) )
	{
		Con_Printf( "Relative pathnames are not allowed.\n" );
		return;
	}
	nSegment = Q_atoi( Cmd_Argv( 2 ) );
	if ( nSegment <= 1 )
	{
		Con_Printf( "Cannot Setdemoinfo the STARTUP segment.\n" );
		return;
	}

	nSegment--;

	snprintf( name, 256, "%s", Cmd_Argv( 1 ) );
	COM_DefaultExtension( name, ".dem" );
	if ( !COM_HasFileExtension( name, "dem" ) )
	{
		Con_Printf( "Error: couldn't open file %s, demo files must have .dem extension.\n", name );
		return;
	}
	Con_Printf( "Setting info for segment %i in demo %s.\n", nSegment + 1, name );
	Q_strncpy( szOriginalName, name, 255 );
	szOriginalName[255] = 0;
	fp = FS_Open( szOriginalName, "rb" );
	if ( !fp )
	{
		Con_Printf( "Error: couldn't open demo file %s for Setdemoinfo.\n", name );
		return;
	}
	COM_StripExtension( name, szTempName );
	COM_AddExtension( szTempName, ".dm2", sizeof( szTempName ) );

	if ( !COM_HasFileExtension( szTempName, "dm2" ) )
	{
		Con_Printf( "Error: couldn't open temporary file %s.\n", szTempName );
		FS_Close( fp );
		// The original continues after closing the input here.
	}
	cls.demofile = FS_OpenPathID( szTempName, "w+b", "GAMECONFIG" );
	if ( !cls.demofile )
	{
		Con_Printf( "Error: couldn't open %s.\n", name );
		FS_Close( fp );
		return;
	}
	FS_Seek( fp, 0, FILESYSTEM_SEEK_TAIL );
	n = FS_Tell( fp );
	FS_Seek( fp, 0, FILESYSTEM_SEEK_HEAD );
	FS_Seek( cls.demofile, 0, FILESYSTEM_SEEK_HEAD );
	CL_DemoCopyFileChunk( cls.demofile, fp, n );
	FS_Seek( fp, 0, FILESYSTEM_SEEK_HEAD );
	FS_Seek( cls.demofile, 0, FILESYSTEM_SEEK_HEAD );
	FS_Read( &demoheader, sizeof( demoheader ), 1, fp );
	if ( Q_strncmp( demoheader.szFileStamp, "HLDEMO", 6 ) )
	{
		Con_Printf( "%s is not a demo file\n", name );
		FS_Close( cls.demofile );
		FS_Close( fp );
		unlink( szTempName );
		cls.demofile = NULL;
		return;
	}
	if ( demoheader.nNetProtocolVersion != PROTOCOL_VERSION || demoheader.nDemoProtocol != DEMO_PROTOCOL )
	{
		Con_Printf( "ERROR: demo protocol outdated\nDemo file protocols %iN:%iD\nServer protocol is at %iN:%iD\n",
			demoheader.nNetProtocolVersion, demoheader.nDemoProtocol, PROTOCOL_VERSION, DEMO_PROTOCOL );
		FS_Close( cls.demofile );
		FS_Close( fp );
		unlink( szTempName );
		cls.demofile = NULL;
		return;
	}
	FS_Seek( fp, demoheader.nDirectoryOffset, FILESYSTEM_SEEK_HEAD );
	FS_Read( &demodir.nEntries, sizeof( int ), 1, fp );
	if ( demodir.nEntries < 1 || demodir.nEntries > 1024 )
	{
		Con_Printf( "ERROR: demo had bogus # of directory entries:  %i\n", demodir.nEntries );
		FS_Close( cls.demofile );
		FS_Close( fp );
		unlink( szTempName );
		cls.demofile = NULL;
		return;
	}
	demodir.p_rgEntries = Mem_Malloc( demodir.nEntries * sizeof( demoentry_t ) );
	FS_Read( demodir.p_rgEntries, demodir.nEntries * sizeof( demoentry_t ), 1, fp );
	newentry = &demodir.p_rgEntries[nSegment];
	nCurArg = 3;
	bDone = false;
	while ( !bDone )
	{
		pFlag = Cmd_Argv( nCurArg );
		if ( !pFlag || !*pFlag )
			break;
		nCurArg++;

		if ( !Q_stricmp( pFlag, "-TITLE" ) )
			newentry->nFlags &= ~DEMO_SHOWTITLE;
		else if ( !Q_stricmp( pFlag, "-PLAY" ) )
			newentry->nFlags &= ~DEMO_CDTRACK;
		else if ( !Q_stricmp( pFlag, "-FADE" ) )
			newentry->nFlags &= ~(DEMO_FADEIN_FAST | DEMO_FADEIN_SLOW | DEMO_FADEOUT_FAST | DEMO_FADEOUT_SLOW);
		else if ( !Q_stricmp( pFlag, "TITLE" ) )
		{
			pValue = Cmd_Argv( nCurArg );
			nCurArg++;
			if ( pValue && *pValue )
			{
				Q_strncpy( newentry->szDescription, pValue, 63 );
				newentry->szDescription[63] = 0;
				newentry->nFlags |= DEMO_SHOWTITLE;
			}
			else
			{
				Con_Printf( "Title flag requires a double-quoted value.\n" );
			}
		}
		else if ( !Q_stricmp( pFlag, "PLAY" ) )
		{
			pValue = Cmd_Argv( nCurArg );
			nCurArg++;
			if ( pValue && *pValue )
			{
				newentry->nCDTrack = Q_atoi( pValue );
				newentry->nFlags |= DEMO_CDTRACK;
			}
			else
			{
				Con_Printf( "Play flag requires a cd track #.\n" );
			}
		}
		else if ( !Q_stricmp( pFlag, "FADE" ) )
		{
			pDirection = Cmd_Argv( nCurArg );
			nCurArg++;
			if ( pDirection && *pDirection )
			{
				if ( !Q_stricmp( pDirection, "IN" ) )
				{
					pValue = Cmd_Argv( nCurArg );
					nCurArg++;
					if ( !pValue || !*pValue )
						Con_Printf( "Fade flag requires a speed (fast or slow).\n" );
					else if ( !Q_stricmp( pValue, "FAST" ) )
						newentry->nFlags |= DEMO_FADEIN_FAST;
					else if ( !Q_stricmp( pValue, "SLOW" ) )
						newentry->nFlags |= DEMO_FADEIN_SLOW;
					else
						Con_Printf( "Fade flag requires a speed (fast or slow).\n" );
				}
				else if ( !Q_stricmp( pDirection, "OUT" ) )
				{
					pValue = Cmd_Argv( nCurArg );
					nCurArg++;
					if ( !pValue || !*pValue )
						Con_Printf( "Fade flag requires a speed (fast or slow).\n" );
					else if ( !Q_stricmp( pValue, "FAST" ) )
						newentry->nFlags |= DEMO_FADEOUT_FAST;
					else if ( !Q_stricmp( pValue, "SLOW" ) )
						newentry->nFlags |= DEMO_FADEOUT_SLOW;
					else
						Con_Printf( "Fade flag requires a speed (fast or slow).\n" );
				}
				else
					Con_Printf( "Fade flag requires a direction (in or out).\n" );
			}
			else
				Con_Printf( "Fade flag requires a direction and speed (in fast, e.g.)\n" );
		}
		else
		{
			Con_Printf( "Setdemoinfo, unrecognized flag:  %s\n", pFlag );
			bDone = true;
		}
	}
	FS_Seek( cls.demofile, demoheader.nDirectoryOffset, FILESYSTEM_SEEK_HEAD );
	FS_Write( &demodir.nEntries, sizeof( int ), 1, cls.demofile );
	for ( i = 0; i < demodir.nEntries; i++ )
		FS_Write( &demodir.p_rgEntries[i], sizeof( demoentry_t ), 1, cls.demofile );
	FS_Close( cls.demofile );
	cls.demofile = NULL;
	FS_Close( fp );
	Con_Printf( "Replacing old demo with edited version.\n" );
	unlink( szOriginalName );
	rename( szTempName, szOriginalName );
	Mem_Free( demodir.p_rgEntries );
	demodir.p_rgEntries = NULL;
	demodir.nEntries = 0;
}

void CL_RemoveDemo_f( void )
{
	char name[260];
	int c;
	FileHandle_t fp;
	char szTempName[260], szOriginalName[260];
	int nSegmentToRemove;
	demodirectory_t newdir;
	demoentry_t *oldentry, *newentry;
	int n, i;

	if ( cmd_source != src_command )
		return;
	if ( cls.demorecording || cls.demoplayback )
	{
		Con_Printf( "Removedemo only available when not running or recording a demo.\n" );
		return;
	}
	c = Cmd_Argc();
	if ( c != 3 )
	{
		Con_Printf( "removedemo <demoname> <segment to remove>\nSegment 1 cannot be removed\n" );
		return;
	}
	if ( Q_strstr( Cmd_Argv( 1 ), ".." ) )
	{
		Con_Printf( "Relative pathnames are not allowed.\n" );
		return;
	}
	nSegmentToRemove = Q_atoi( Cmd_Argv( 2 ) );
	if ( nSegmentToRemove <= 1 )
	{
		Con_Printf( "Cannot remove the STARTUP segment.\n" );
		return;
	}

	snprintf( name, 256, "%s", Cmd_Argv( 1 ) );
	COM_DefaultExtension( name, ".dem" );
	if ( !COM_HasFileExtension( name, "dem" ) )
	{
		Con_Printf( "Error: couldn't open demo file %s, demo files must have .dem extension.\n", name );
		return;
	}
	Con_Printf( "Removing segment %i from demo %s.\n", nSegmentToRemove, name );
	Q_strncpy( szOriginalName, name, 255 );
	szOriginalName[255] = 0;
	fp = FS_Open( szOriginalName, "rb" );
	if ( !fp )
	{
		Con_Printf( "Error: couldn't open demo file %s for segment removal.\n", name );
		return;
	}
	COM_StripExtension( name, szTempName );
	COM_AddExtension( szTempName, ".dm2", sizeof( szTempName ) );
	// This command checks the original filename here.
	if ( !COM_HasFileExtension( name, "dm2" ) )
	{
		Con_Printf( "Error: couldn't open temporary file %s.\n", name );
		FS_Close( fp );
		return;
	}
	cls.demofile = FS_OpenPathID( szTempName, "w+b", "GAMECONFIG" );
	if ( !cls.demofile )
	{
		Con_Printf( "Error: couldn't open %s.\n", name );
		FS_Close( fp );
		return;
	}
	FS_Seek( fp, 0, FILESYSTEM_SEEK_HEAD );
	FS_Seek( cls.demofile, 0, FILESYSTEM_SEEK_HEAD );
	FS_Read( &demoheader, sizeof( demoheader ), 1, fp );
	FS_Write( &demoheader, sizeof( demoheader ), 1, cls.demofile );
	if ( Q_strncmp( demoheader.szFileStamp, "HLDEMO", 6 ) )
	{
		Con_Printf( "%s is not a demo file\n", name );
		goto failed;
	}
	if ( demoheader.nNetProtocolVersion != PROTOCOL_VERSION || demoheader.nDemoProtocol != DEMO_PROTOCOL )
	{
		Con_Printf( "ERROR: demo protocol outdated\nDemo file protocols %iN:%iD\nServer protocol is at %iN:%iD\n",
			demoheader.nNetProtocolVersion, demoheader.nDemoProtocol, PROTOCOL_VERSION, DEMO_PROTOCOL );
		goto failed;
	}
	FS_Seek( fp, demoheader.nDirectoryOffset, FILESYSTEM_SEEK_HEAD );
	FS_Read( &demodir.nEntries, sizeof( int ), 1, fp );
	if ( demodir.nEntries < 1 || demodir.nEntries > 1024 )
	{
		Con_Printf( "ERROR: demo had bogus # of directory entries:  %i\n", demodir.nEntries );
		goto failed;
	}
	if ( demodir.nEntries == 1 )
	{
		Con_Printf( "ERROR: Can't remove last directory entry.\n" );
		goto failed;
	}
	demodir.p_rgEntries = Mem_Malloc( demodir.nEntries * sizeof( demoentry_t ) );
	FS_Read( demodir.p_rgEntries, demodir.nEntries * sizeof( demoentry_t ), 1, fp );
	newdir.nEntries = demodir.nEntries - 1;
	newdir.p_rgEntries = Mem_Malloc( newdir.nEntries * sizeof( demoentry_t ) );
	n = 0;
	for ( i = 0; i < demodir.nEntries; i++ )
	{
		if ( i == nSegmentToRemove - 1 )
			continue;
		oldentry = &demodir.p_rgEntries[i];
		newentry = &newdir.p_rgEntries[n++];
		*newentry = *oldentry;
		newentry->nOffset = FS_Tell( cls.demofile );
		FS_Seek( fp, oldentry->nOffset, FILESYSTEM_SEEK_HEAD );
		CL_DemoCopyFileChunk( cls.demofile, fp, newentry->nFileLength );
	}
	demoheader.nDirectoryOffset = FS_Tell( cls.demofile );
	FS_Write( &newdir.nEntries, sizeof( int ), 1, cls.demofile );
	for ( i = 0; i < newdir.nEntries; ++i )
		FS_Write( &newdir.p_rgEntries[i], sizeof( demoentry_t ), 1, cls.demofile );
	FS_Seek( cls.demofile, 0, FILESYSTEM_SEEK_HEAD );
	FS_Write( &demoheader, sizeof( demoheader ), 1, cls.demofile );
	FS_Close( cls.demofile );
	cls.demofile = NULL;
	FS_Close( fp );
	Con_Printf( "Replacing old demo with edited version.\n" );
	unlink( szOriginalName );
	rename( szTempName, szOriginalName );
	Mem_Free( newdir.p_rgEntries );
	Mem_Free( demodir.p_rgEntries );
	demodir.p_rgEntries = NULL;
	demodir.nEntries = 0;
	return;

	failed:
	FS_Close( cls.demofile );
	FS_Close( fp );
	cls.demofile = NULL;
}

void CL_ListDemo_f( void )
{
	int nCurrent;
	demoheader_t header;
	demodirectory_t directory;
	demoentry_t *entry;
	char name[260];
	char type[32];

	if ( cmd_source != src_command )
		return;
	if ( cls.demorecording || cls.demoplayback )
	{
		Con_Printf( "Listdemo only available when not running or recording.\n" );
		return;
	}
	snprintf( name, 256, "%s", Cmd_Argv( 1 ) );
	COM_DefaultExtension( name, ".dem" );
	Con_Printf( "Demo contents for %s.\n", name );
	cls.demofile = FS_Open( name, "rb" );
	if ( !cls.demofile )
	{
		Con_Printf( "ERROR: couldn't open.\n" );
		return;
	}
	FS_Read( &header, sizeof( header ), 1, cls.demofile );
	if ( Q_strncmp( header.szFileStamp, "HLDEMO", 6 ) )
	{
		Con_Printf( "%s is not a demo file\n", name );
		FS_Close( cls.demofile );
		cls.demofile = NULL;
		return;
	}
	Con_Printf( "Demo file protocols %iN:%iD\nServer protocols at %iN:%iD\n",
		header.nNetProtocolVersion, header.nDemoProtocol, PROTOCOL_VERSION, DEMO_PROTOCOL );
	Con_Printf( "Map name :  %s\n", header.szMapName );
	Con_Printf( "Game .dll:  %s\n", header.szDllDir );
	FS_Seek( cls.demofile, header.nDirectoryOffset, FILESYSTEM_SEEK_HEAD );
	FS_Read( &directory.nEntries, sizeof( int ), 1, cls.demofile );
	if ( directory.nEntries < 1 || directory.nEntries > 1024 )
	{
		Con_Printf( "ERROR: demo had bogus # of directory entries:  %i\n", directory.nEntries );
		FS_Close( cls.demofile );
		cls.demofile = NULL;
		return;
	}
	directory.p_rgEntries = Mem_Malloc( directory.nEntries * sizeof( demoentry_t ) );
	FS_Read( directory.p_rgEntries, directory.nEntries * sizeof( demoentry_t ), 1, cls.demofile );
	Con_Printf( "\n" );
	for ( nCurrent = 0; nCurrent < directory.nEntries; ++nCurrent )
	{
		entry = &directory.p_rgEntries[nCurrent];
		if ( !entry->nEntryType )
			snprintf( type, sizeof( type ), "Start segment" );
		else
			snprintf( type, sizeof( type ), "Normal segment" );
		Con_Printf( "%i:  %s\n  \"%20s\"\nTime:  %.2f s.\nFrames:  %i\nSize:  %.2fK\n",
			nCurrent + 1, type, entry->szDescription, entry->fTrackTime, entry->nFrames, entry->nFileLength / 1024.0 );
		if ( entry->nFlags )
			Con_Printf( "  Flags:\n" );
		if ( entry->nFlags & DEMO_SHOWTITLE )
			Con_Printf( "     Title \"%s\"\n", entry->szDescription );
		if ( entry->nFlags & DEMO_CDTRACK )
			Con_Printf( "     Play %i\n", entry->nCDTrack );
		if ( entry->nFlags & DEMO_FADEIN_SLOW )
			Con_Printf( "     Fade in slow\n" );
		if ( entry->nFlags & DEMO_FADEIN_FAST )
			Con_Printf( "     Fade in fast\n" );
		if ( entry->nFlags & DEMO_FADEOUT_SLOW )
			Con_Printf( "     Fade out slow\n" );
		if ( entry->nFlags & DEMO_FADEOUT_FAST )
			Con_Printf( "     Fade out fast\n" );
		Con_Printf( "\n" );
	}
	FS_Close( cls.demofile );
	cls.demofile = NULL;
	Mem_Free( directory.p_rgEntries );
}

void CL_DemoSectionStart( void )
{
	char szCommand[128];
	if ( !pCurrentEntry )
		return;
	if ( pCurrentEntry->nFlags & DEMO_CDTRACK )
	{
		snprintf( szCommand, sizeof( szCommand ), "cd stop\ncd play %i\n", pCurrentEntry->nCDTrack );
		Cbuf_AddText( szCommand );
	}
	if ( pCurrentEntry->nFlags & DEMO_FADEIN_FAST )
	{
		sf_demo.duration = 2048;
		sf_demo.holdTime = 0;
		sf_demo.r = 0;
		sf_demo.g = 0;
		sf_demo.b = 0;
		sf_demo.a = 255;
		sf_demo.fadeFlags = FFADE_IN;
		V_ScreenFade( NULL, 0, &sf_demo );
	}
	if ( pCurrentEntry->nFlags & DEMO_FADEIN_SLOW )
	{
		sf_demo.duration = 8192;
		sf_demo.holdTime = 0;
		sf_demo.r = 0;
		sf_demo.g = 0;
		sf_demo.b = 0;
		sf_demo.a = 255;
		sf_demo.fadeFlags = FFADE_IN;
		V_ScreenFade( NULL, 0, &sf_demo );
	}
}

qboolean CL_SwitchToNextDemoSection( void )
{
	float ft;
	if ( nCurEntryIndex > 0 && pCurrentEntry && (pCurrentEntry->nFlags & DEMO_CDTRACK) )
		Cbuf_AddText( "cd stop\n" );

	if ( ++nCurEntryIndex >= demodir.nEntries )
	{
		Host_EndGame( "End of demo.\n" );
		return false;
	}
	pCurrentEntry = &demodir.p_rgEntries[nCurEntryIndex];
	cls.forcetrack = pCurrentEntry->nCDTrack;
	FS_Seek( cls.demofile, pCurrentEntry->nOffset, FILESYSTEM_SEEK_HEAD );
	ft = CL_DemoInTime();
	cls.demostarttime = ft;
	cls.demostartframe = host_framecount;
	cls.demoframecount = 0;
	return true;
}

void CL_DemoWriteSequenceInfo( FileHandle_t fp, int length )
{
	sequence_info_t si;
	si.incoming_sequence = cls.netchan.incoming_sequence;
	si.incoming_acknowledged = cls.netchan.incoming_acknowledged;
	si.incoming_reliable_acknowledged = cls.netchan.incoming_reliable_acknowledged;
	si.incoming_reliable_sequence = cls.netchan.incoming_reliable_sequence;
	si.outgoing_sequence = cls.netchan.outgoing_sequence;
	si.reliable_sequence = cls.netchan.reliable_sequence;
	si.last_reliable_sequence = cls.netchan.last_reliable_sequence;
	si.length = LittleLong( length );
	FS_Write( &si, sizeof( si ), 1, fp );
}

void CL_ReadNetchanState_OLD( void )
{
	FS_Read( &cls.netchan.incoming_sequence, sizeof( int ), 1, cls.demofile );
	FS_Read( &cls.netchan.incoming_acknowledged, sizeof( int ), 1, cls.demofile );
	FS_Read( &cls.netchan.incoming_reliable_acknowledged, sizeof( int ), 1, cls.demofile );
	FS_Read( &cls.netchan.incoming_reliable_sequence, sizeof( int ), 1, cls.demofile );
	FS_Read( &cls.netchan.outgoing_sequence, sizeof( int ), 1, cls.demofile );
	FS_Read( &cls.netchan.reliable_sequence, sizeof( int ), 1, cls.demofile );
	FS_Read( &cls.netchan.last_reliable_sequence, sizeof( int ), 1, cls.demofile );
}

void CL_ReadNetchanState( void )
{
	if ( !DemoPlayer_IsActive() )
	{
		CL_ReadNetchanState_OLD();
		return;
	}
	DemoPlayer_ReadNetchanState( &cls.netchan.incoming_sequence,
		&cls.netchan.incoming_acknowledged,
		&cls.netchan.incoming_reliable_acknowledged,
		&cls.netchan.incoming_reliable_sequence,
		&cls.netchan.outgoing_sequence,
		&cls.netchan.reliable_sequence,
		&cls.netchan.last_reliable_sequence );
}

void CL_DemoWriteCmdInfo( FileHandle_t fp )
{
	FS_Write( &g_rp, sizeof( g_rp ), 1, fp );
}

void CL_DemoFrameInfo( demo_info_t *rp, float time )
{
	int i;
	for ( i = DEMO_FRAMES - 1; i > 0; --i )
		Q_memcpy( &dem_frames[i], &dem_frames[i - 1], sizeof( demo_info_t ) );
	dem_frames[0] = *rp;
	CL_FixPointers( &dem_frames[0] );
	dem_frames[0].timestamp = time;
}

void CL_DemoReadCmdInfo( float time )
{
	demo_info_t rp;
	FS_Read( &rp, sizeof( rp ), 1, cls.demofile );
	g_rp.cmd = rp.cmd;
	g_rp.movevars = rp.movevars;
	VectorCopy( rp.view, g_rp.view );
	g_rp.viewmodel = rp.viewmodel;
	CL_DemoFrameInfo( &rp, time );
}

void CL_RecordHUDCommand( char *cmdname )
{
	hud_command_t demcmd;
	demcmd.cmd = dem_consolecmd;
	demcmd.time = LittleFloat( CL_DemoOutTime() - cls.demostarttime );
	demcmd.frame = LittleLong( host_framecount - cls.demostartframe );
	Q_memset( demcmd.szNameBuf, 0, sizeof( demcmd.szNameBuf ) );
	Q_strncpy( demcmd.szNameBuf, cmdname, sizeof( demcmd.szNameBuf ) - 1 );
	demcmd.szNameBuf[sizeof( demcmd.szNameBuf ) - 1] = 0;
	FS_Write( &demcmd, sizeof( demcmd ), 1, cls.demofile );
}

void CL_WriteDLLUpdate( client_data_t *cdata )
{
	cl_demo_data_t demcmd;
	if ( !cls.demofile )
		return;
	demcmd.cmd = dem_clientdata;
	demcmd.time = LittleFloat( CL_DemoOutTime() - cls.demostarttime );
	demcmd.frame = LittleLong( host_framecount - cls.demostartframe );
	VectorCopy( cdata->origin, demcmd.origin );
	VectorCopy( cdata->viewangles, demcmd.viewangles );
	demcmd.iWeaponBits = cdata->iWeaponBits;
	demcmd.fov = cdata->fov;
	FS_Write( &demcmd, sizeof( demcmd ), 1, cls.demofile );
}

void CL_DemoAnim( int anim, int body )
{
	demo_anim_t demcmd;
	if ( !cls.demofile )
		return;
	demcmd.cmd = dem_weaponanim;
	demcmd.time = LittleFloat( CL_DemoOutTime() - cls.demostarttime );
	demcmd.frame = LittleLong( host_framecount - cls.demostartframe );
	demcmd.anim = LittleLong( anim );
	demcmd.body = LittleLong( body );
	FS_Write( &demcmd, sizeof( demcmd ), 1, cls.demofile );
}

void CL_DemoQueueSound( int channel, const char *sample, float volume, float attenuation, int flags, int pitch )
{
	demo_sound1_s demcmd1;
	demo_sound2_s demcmd2;
	if ( !cls.demofile )
		return;
	demcmd1.cmd = dem_sound;
	demcmd1.time = LittleFloat( CL_DemoOutTime() - cls.demostarttime );
	demcmd1.frame = LittleLong( host_framecount - cls.demostartframe );
	demcmd1.channel = LittleLong( channel );
	demcmd1.length = LittleLong( Q_strlen( sample ) );
	FS_Write( &demcmd1, sizeof( demcmd1 ), 1, cls.demofile );
	FS_Write( sample, Q_strlen( sample ), 1, cls.demofile );
	demcmd2.volume = LittleFloat( volume );
	demcmd2.attenuation = LittleFloat( attenuation );
	demcmd2.flags = LittleLong( flags );
	demcmd2.pitch = LittleLong( pitch );
	FS_Write( &demcmd2, sizeof( demcmd2 ), 1, cls.demofile );
}

void CL_DemoPlaySound( int channel, char *sample, float attenuation, float volume, int flags, int pitch )
{
	sfx_t *sfx;
	sfx_t sfxsentence;
	if ( flags & 16 )
	{
		snprintf( sfxsentence.name, sizeof( sfxsentence.name ), "!%s", rgpszrawsentence[Q_atoi( sample + 1 )] );
		sfx = &sfxsentence;
	}
	else
	{
		sfx = CL_LookupSound( sample );
		if ( !sfx )
			return;
	}
	if ( channel == 6 )
		S_StartStaticSound( cl.playernum + 1, channel, sfx, cl.simorg, volume, attenuation, flags, pitch );
	else
		S_StartDynamicSound( cl.playernum + 1, channel, sfx, cl.simorg, volume, attenuation, flags, pitch );
}

void CL_DemoParseSound( void )
{
	int channel;
	char sample[256];
	float volume, attenuation;
	int flags, pitch;
	float f;
	int i;
	FS_Read( &i, sizeof( i ), 1, cls.demofile );
	channel = LittleLong( i );
	FS_Read( &i, sizeof( i ), 1, cls.demofile );
	i = LittleLong( i );
	i = min( i, sizeof( sample ) - 1 );
	FS_Read( sample, i, 1, cls.demofile );
	sample[i] = 0;
	FS_Read( &f, sizeof( f ), 1, cls.demofile );
	volume = LittleFloat( f );
	FS_Read( &f, sizeof( f ), 1, cls.demofile );
	attenuation = LittleFloat( f );
	FS_Read( &i, sizeof( i ), 1, cls.demofile );
	flags = LittleLong( i );
	FS_Read( &i, sizeof( i ), 1, cls.demofile );
	pitch = LittleLong( i );
	// Demo playback passes the recorded volume as attenuation and vice versa.
	CL_DemoPlaySound( channel, sample, volume, attenuation, flags, pitch );
}

void CL_DemoEvent( int flags, int idx, float delay, event_args_t *pargs )
{
	demo_event_t demcmd;
	if ( !cls.demofile )
		return;
	demcmd.cmd = dem_event;
	demcmd.time = LittleFloat( CL_DemoOutTime() - cls.demostarttime );
	demcmd.frame = LittleLong( host_framecount - cls.demostartframe );
	demcmd.flags = LittleLong( flags );
	demcmd.idx = LittleLong( idx );
	demcmd.delay = LittleFloat( delay );
	FS_Write( &demcmd, sizeof( demcmd ), 1, cls.demofile );
	FS_Write( pargs, sizeof( *pargs ), 1, cls.demofile );
}

void CL_DemoParseEvent( void )
{
	int flags, idx;
	float delay;
	event_args_t eargs;
	float f;
	int i;
	FS_Read( &i, sizeof( i ), 1, cls.demofile );
	flags = i = LittleLong( i );
	FS_Read( &i, sizeof( i ), 1, cls.demofile );
	idx = i = LittleLong( i );
	FS_Read( &f, sizeof( f ), 1, cls.demofile );
	delay = f = LittleFloat( f );
	FS_Read( &eargs, sizeof( eargs ), 1, cls.demofile );
	CL_QueueEvent( flags, idx, delay, &eargs );
}

void CL_DemoParseAnim( void )
{
	int anim, body;
	int i;
	FS_Read( &i, sizeof( i ), 1, cls.demofile );
	anim = i = LittleLong( i );
	FS_Read( &i, sizeof( i ), 1, cls.demofile );
	body = i = LittleLong( i );
	hudWeaponAnim( anim, body );
}

void CL_BeginDemoStartup( void )
{
	if ( cls.demoheader )
		FS_Close( cls.demoheader );
	cls.demoheader = FS_OpenPathID( "demoheader.dmf", "w+b", "GAMECONFIG" );
	if ( !cls.demoheader )
		Con_DPrintf( "ERROR: couldn't open temporary header file.\n" );
	else
		Con_DPrintf( "Spooling demo header.\n" );
}

void CL_WriteDemoStartup( int start, sizebuf_t *msg )
{
	int len;
	demo_command_t demcmd;
	if ( !cls.demoheader )
		return;
	len = msg->cursize - start;
	if ( len <= 0 )
		return;
	demcmd.cmd = dem_startup;
	demcmd.time = LittleFloat( CL_DemoOutTime() - cls.demostarttime );
	demcmd.frame = LittleLong( host_framecount - cls.demostartframe );
	FS_Write( &demcmd, sizeof( demcmd ), 1, cls.demoheader );
	CL_DemoWriteCmdInfo( cls.demoheader );
	CL_DemoWriteSequenceInfo( cls.demoheader, len );
	FS_Write( msg->data + start, len, 1, cls.demoheader );
}

void CL_StopPlayback( void )
{
	if ( !cls.demoplayback )
		return;
	if ( DemoPlayer_IsActive() )
		DemoPlayer_Stop();
	else
		FS_Close( cls.demofile );
	cls.demoplayback = false;
	cls.demofile = NULL;
	cls.state = ca_disconnected;
	cls.demoframecount = 0;
	if ( demodir.p_rgEntries )
		Mem_Free( demodir.p_rgEntries );
	demodir.p_rgEntries = NULL;
	demodir.nEntries = 0;
	if ( cl_gamegauge.value )
		CL_FinishGameGauge();
	if ( cls.timedemo )
		CL_FinishTimeDemo();
	Cbuf_AddText( "cd stop\n" );
}

void CL_WriteDemoMessage( int start, sizebuf_t *msg )
{
	int len;
	demo_command_t demcmd;
	if ( !cls.demorecording || !cls.demofile )
		return;
	len = msg->cursize - start;
	if ( len < 0 )
		return;
	cls.demoframecount++;
	demcmd.cmd = dem_packet;
	demcmd.time = LittleFloat( CL_DemoOutTime() - cls.demostarttime );
	demcmd.frame = LittleLong( host_framecount - cls.demostartframe );
	FS_Write( &demcmd, sizeof( demcmd ), 1, cls.demofile );
	CL_DemoWriteCmdInfo( cls.demofile );
	CL_DemoWriteSequenceInfo( cls.demofile, len );
	FS_Write( msg->data + start, len, 1, cls.demofile );
}

void CL_Stop_f( void )
{
	byte c;
	float f, ft;
	int frame, swlen, curpos, i;
	char szNewName[260], szOldName[260];
	if ( cmd_source != src_command )
		return;
	if ( !cls.demorecording )
	{
		Con_Printf( "Not recording a demo.\n" );
		return;
	}
	c = dem_nextsection;
	FS_Write( &c, sizeof( c ), 1, cls.demofile );
	ft = CL_DemoOutTime();
	f = LittleFloat( ft - cls.demostarttime );
	FS_Write( &f, sizeof( f ), 1, cls.demofile );
	frame = host_framecount - cls.demostartframe;
	swlen = LittleLong( frame );
	FS_Write( &swlen, sizeof( swlen ), 1, cls.demofile );
	curpos = FS_Tell( cls.demofile );
	pCurrentEntry->nFileLength = curpos - pCurrentEntry->nOffset;
	pCurrentEntry->fTrackTime = ft - cls.demostarttime;
	pCurrentEntry->nFrames = cls.demoframecount;
	FS_Write( &demodir.nEntries, sizeof( int ), 1, cls.demofile );
	for ( i = 0; i < demodir.nEntries; ++i )
		FS_Write( &demodir.p_rgEntries[i], sizeof( demoentry_t ), 1, cls.demofile );
	if ( demodir.p_rgEntries )
		Mem_Free( demodir.p_rgEntries );
	demodir.p_rgEntries = NULL;
	demodir.nEntries = 0;
	demoheader.nDirectoryOffset = curpos;
	FS_Seek( cls.demofile, 0, FILESYSTEM_SEEK_HEAD );
	FS_Write( &demoheader, sizeof( demoheader ), 1, cls.demofile );
	FS_Close( cls.demofile );
	cls.demofile = NULL;
	cls.demorecording = false;
	cls.td_lastframe = host_framecount;
	if ( cls.demoappending )
	{
		Con_Printf( "Replacing old demo with appended version.\n" );
		Q_strncpy( szNewName, cls.demofilename, sizeof( szNewName ) - 1 );
		szNewName[sizeof( szNewName ) - 1] = 0;
		unlink( cls.demofilename );
		COM_StripExtension( cls.demofilename, szOldName );
		COM_DefaultExtension( szOldName, ".dm2" );
		rename( szOldName, szNewName );
	}
	Con_Printf( "Completed demo\n" );
	Con_DPrintf( "Recording time %.2f\nHost frames %i\n", ft - cls.demostarttime, cls.td_lastframe - cls.td_startframe );
}

void CL_Record_f( void )
{
	int c;
	char name[260], szMapName[260], szDll[260];
	int track = -1;
	int32 copysize, savepos, curpos;
	byte cmd;
	float f;
	int frame, swlen;
	if ( Cmd_Argc() < 2 )
	{
		Con_Printf( "record <demoname> <cd>\n" );
		return;
	}
	if ( cls.demorecording )
	{
		Con_Printf( "Already recording.\n" );
		return;
	}
	if ( cls.demoplayback )
	{
		Con_Printf( "Can't record during demo playback.\n" );
		return;
	}
	if ( !cls.demoheader || cls.state != ca_active )
	{
		Con_Printf( "You must be in an active map spawned on a machine that allows creation of files in %s\n", com_gamedir );
		return;
	}
	c = Cmd_Argc();
	if ( c < 2 || c > 3 )
	{
		Con_Printf( "record <demoname> <cd track>\n" );
		return;
	}
	if ( Q_strstr( Cmd_Argv( 1 ), ".." ) )
	{
		Con_Printf( "Relative pathnames are not allowed.\n" );
		return;
	}
	if ( c == 3 )
	{
		track = Q_atoi( Cmd_Argv( 2 ) );
		Con_Printf( "Forcing CD track to %i\n", track );
	}
	snprintf( name, 256, "%s", Cmd_Argv( 1 ) );
	COM_AddExtension( name, ".dem", sizeof( name ) );
	if ( !COM_HasFileExtension( name, "dem" ) )
	{
		Con_Printf( "Error: couldn't open demo file %s\n", name );
		return;
	}
	Con_Printf( "recording to %s.\n", name );
	cls.demofile = FS_OpenPathID( name, "wb", "GAMECONFIG" );
	if ( !cls.demofile )
	{
		Con_Printf( "Error: couldn't open demo file %s, demo files must have .dem extension.\n", name );
		return;
	}
	Q_memset( &demoheader, 0, sizeof( demoheader ) );
	Q_strncpy( demoheader.szFileStamp, "HLDEMO", 6 );
	COM_FileBase( cl.worldmodel->name, szMapName );
	Q_strncpy( demoheader.szMapName, szMapName, 259 );
	demoheader.szMapName[259] = 0;
	Q_strncpy( szDll, com_gamedir, 259 );
	szDll[259] = 0;
	COM_FileBase( szDll, demoheader.szDllDir );
	demoheader.mapCRC = cl.serverCRC;
	demoheader.nDemoProtocol = DEMO_PROTOCOL;
	demoheader.nNetProtocolVersion = PROTOCOL_VERSION;
	demoheader.nDirectoryOffset = 0;
	FS_Write( &demoheader, sizeof( demoheader ), 1, cls.demofile );
	Q_memset( &demodir, 0, sizeof( demodir ) );
	demodir.nEntries = 2;
	demodir.p_rgEntries = Mem_Malloc( demodir.nEntries * sizeof( demoentry_t ) );
	Q_memset( demodir.p_rgEntries, 0, demodir.nEntries * sizeof( demoentry_t ) );
	pCurrentEntry = &demodir.p_rgEntries[0];
	Q_strcpy( pCurrentEntry->szDescription, "LOADING" );
	pCurrentEntry->nEntryType = 0;
	pCurrentEntry->nCDTrack = track;
	pCurrentEntry->nFlags = 0;
	pCurrentEntry->fTrackTime = 0;
	pCurrentEntry->nOffset = FS_Tell( cls.demofile );
	cls.demowaiting = true;
	cls.demorecording = true;
	savepos = FS_Tell( cls.demofile );
	cmd = dem_nextsection;
	FS_Write( &cmd, sizeof( cmd ), 1, cls.demoheader );
	f = LittleFloat( CL_DemoOutTime() - cls.demostarttime );
	FS_Write( &f, sizeof( f ), 1, cls.demoheader );
	frame = host_framecount - cls.demostartframe;
	swlen = LittleLong( frame );
	FS_Write( &swlen, sizeof( swlen ), 1, cls.demoheader );
	FS_Flush( cls.demoheader );
	copysize = FS_Tell( cls.demoheader );
	FS_Seek( cls.demoheader, 0, FILESYSTEM_SEEK_HEAD );
	CL_DemoCopyFileChunk( cls.demofile, cls.demoheader, copysize );
	FS_Seek( cls.demoheader, copysize, FILESYSTEM_SEEK_HEAD );

	cls.demoframecount = 0;
	cls.demostartframe = host_framecount;
	cls.demostarttime = CL_DemoOutTime();
	curpos = FS_Tell( cls.demofile );
	pCurrentEntry->nFileLength = curpos - pCurrentEntry->nOffset;
	pCurrentEntry = &demodir.p_rgEntries[1];
	pCurrentEntry->nFlags = 0;
	pCurrentEntry->nCDTrack = track;
	pCurrentEntry->nEntryType = 1;
	snprintf( pCurrentEntry->szDescription, sizeof( pCurrentEntry->szDescription ), "Playback" );
	pCurrentEntry->fTrackTime = 0;
	pCurrentEntry->nOffset = FS_Tell( cls.demofile );
	cmd = dem_start;
	FS_Write( &cmd, sizeof( cmd ), 1, cls.demofile );
	f = LittleFloat( CL_DemoOutTime() - cls.demostarttime );
	FS_Write( &f, sizeof( f ), 1, cls.demofile );
	frame = host_framecount - cls.demostartframe;
	swlen = LittleLong( frame );
	FS_Write( &swlen, sizeof( swlen ), 1, cls.demofile );
	cls.td_lastframe = -1;
	cls.demoappending = false;
	cls.td_startframe = host_framecount;
}

void CL_PlayDemo_f( void )
{
	char name[256];
	if ( cmd_source != src_command )
		return;
	if ( Cmd_Argc() != 2 && Cmd_Argc() != 3 )
	{
		Con_Printf( "playdemo <demoname> <replayspeed>: plays a demo\n" );
		Con_Printf( "replayspeed == 1.0 default\n" );
		return;
	}
	g_demotimescale = 1;
	if ( Cmd_Argc() == 3 )
	{
		g_demotimescale = Q_atof( Cmd_Argv( 2 ) );
		if ( g_demotimescale <= 0.001 )
			g_demotimescale = 1;
		Con_Printf( "Playdemo:  Time scale %f\n", g_demotimescale );
	}
	CL_Disconnect();
	DemoPlayer_SetActive( 0 );
	Q_strncpy( name, Cmd_Argv( 1 ), sizeof( name ) - 5 );
	COM_DefaultExtension( name, ".dem" );
	Con_Printf( "Playing demo from %s.\n", name );
	cls.demofile = FS_Open( name, "rb" );
	if ( !cls.demofile )
	{
		Con_Printf( "ERROR: couldn't open.\n" );
		cls.demonum = -1;
		return;
	}
	FS_Read( &demoheader, sizeof( demoheader ), 1, cls.demofile );
	if ( Q_strncmp( demoheader.szFileStamp, "HLDEMO", 6 ) )
	{
		Con_Printf( "%s is not a demo file\n", name );
		FS_Close( cls.demofile );
		cls.demofile = NULL;
		cls.demonum = -1;
		return;
	}
	if ( demoheader.nNetProtocolVersion != PROTOCOL_VERSION || demoheader.nDemoProtocol != DEMO_PROTOCOL )
		Con_Printf( "WARNING! demo protocol outdated.\nDemo file protocols %i:%i, Engine protocol is at %i:%i\n",
			demoheader.nNetProtocolVersion, demoheader.nDemoProtocol, PROTOCOL_VERSION, DEMO_PROTOCOL );
	FS_Seek( cls.demofile, demoheader.nDirectoryOffset, FILESYSTEM_SEEK_HEAD );
	FS_Read( &demodir.nEntries, sizeof( int ), 1, cls.demofile );
	if ( demodir.nEntries < 1 || demodir.nEntries > 1024 )
	{
		COM_ExplainDisconnection( true, "Error: Corrupt demo file." );
		FS_Close( cls.demofile );
		cls.demofile = NULL;
		cls.demonum = -1;
		CL_Disconnect();
		return;
	}
	demodir.p_rgEntries = Mem_Malloc( demodir.nEntries * sizeof( demoentry_t ) );
	FS_Read( demodir.p_rgEntries, demodir.nEntries * sizeof( demoentry_t ), 1, cls.demofile );
	nCurEntryIndex = 0;
	pCurrentEntry = &demodir.p_rgEntries[0];
	FS_Seek( cls.demofile, pCurrentEntry->nOffset, FILESYSTEM_SEEK_HEAD );
	cls.forcetrack = pCurrentEntry->nCDTrack;
	cls.demoplayback = true;
	cls.state = ca_connected;
	cls.passive = false;
	cls.spectator = false;
	cls.demostarttime = CL_DemoInTime();
	cls.demostartframe = host_framecount;
	Netchan_Setup( NS_CLIENT, &cls.netchan, net_from, -1, &cls, (qboolean (*)(void *))CL_GetFragmentSize );
	NET_ClearLagData( true, false );
	cls.demoframecount = 0;
	cls.lastoutgoingcommand = -1;
	cls.nextcmdtime = realtime;
	DispatchDirectUserMsg( "InitHUD", 0, NULL );
}

void CL_ViewDemo_f( void )
{
	char name[260];
	if ( cmd_source != src_command )
		return;
	DemoPlayer_SetActive( 1 );
	if ( !DemoPlayer_IsActive() )
	{
		Con_Printf( "viewdemo not available.\n" );
		return;
	}
	DemoPlayer_ShowGUI();
	if ( Cmd_Argc() != 2 )
	{
		Con_Printf( "viewdemo <demoname>: shows a demo\n" );
		return;
	}
	CL_Disconnect();
	Q_strncpy( name, Cmd_Argv( 1 ), sizeof( name ) - 5 );
	COM_DefaultExtension( name, ".dem" );
	Con_Printf( "Playing demo from %s.\n", name );
	if ( !DemoPlayer_LoadGame( name ) )
	{
		Con_Printf( "Viewdemo: couldn't load demo %s.\n", name );
		cls.demonum = -1;
		return;
	}
	cls.demoplayback = true;
	cls.state = ca_connected;
	cls.passive = false;
	cls.spectator = false;
	Netchan_Setup( NS_CLIENT, &cls.netchan, net_from, -1, &cls, (qboolean (*)(void *))CL_GetFragmentSize );
	NET_ClearLagData( true, false );
	cls.nextcmdtime = realtime;
	cls.lastoutgoingcommand = -1;
	DispatchDirectUserMsg( "InitHUD", 0, NULL );
}

void CL_FinishTimeDemo( void )
{
	int frames;
	float time;
	cls.timedemo = false;
	frames = host_framecount - cls.td_startframe - 1;
	time = realtime - cls.td_starttime;
	if ( !time )
		time = 1;
	Con_Printf( "%i frames %5.3f seconds %5.3f fps\n", frames, time, frames / time );
}

void CL_TimeDemo_f( void )
{
	if ( cmd_source != src_command )
		return;
	if ( Cmd_Argc() != 2 )
	{
		Con_Printf( "timedemo <demoname>: gets demo speeds\n" );
		return;
	}
	CL_PlayDemo_f();
	cls.timedemo = true;
	cls.td_lastframe = -1;
	cls.td_starttime = realtime;
	cls.td_startframe = host_framecount;
}

void CL_WavePlayLen_f( void )
{
	if ( cmd_source != src_command )
		return;
	if ( Cmd_Argc() != 2 )
	{
		Con_Printf( "waveplaylen <wave file name>: returns approximate number of milliseconds a wave file will take to play.\n" );
		return;
	}
	{
		unsigned int length = COM_GetApproxWavePlayLength( Cmd_Argv( 1 ) );
		if ( !length )
			Con_Printf( "Unable to read %s, file may be missing or incorrectly formatted.\n", Cmd_Argv( 1 ) );
		else
			Con_Printf( "Play time is approximately %dms\n", length );
	}
}

int g_iMaxFPS;
int g_iMinFPS;
int g_iFrames;
float g_flTime;
int g_rgFPS[300];
int g_iSecond;

void CL_GameGauge_f( void )
{
	if ( cmd_source != src_command )
		return;
	if ( Cmd_Argc() != 2 )
	{
		Con_Printf( "gg <demoname> : Game Gauge 99\n" );
		return;
	}
	CL_PlayDemo_f();
	Cvar_Set( "cl_gg", "1" );
	g_iMaxFPS = 0;
	g_iMinFPS = INT_MAX;
	g_iFrames = host_framecount;
	g_iSecond = 0;
	g_flTime = 0;

	cls.timedemo = true;
	cls.td_starttime = realtime;
	cls.td_startframe = host_framecount;
	cls.td_lastframe = -1;
}

void CL_FinishGameGauge( void )
{
	FILE *f;
	int frames, i;
	float time;
	Cvar_Set( "cl_gg", "0" );
	frames = host_framecount - cls.td_startframe - 1;
	time = realtime - cls.td_starttime;
	if ( !time )
		time = 1;
	Con_Printf( "%5.2f Half-Life v%s\n", frames / time, gpszVersionString );
	Con_Printf( "%d Min\n", g_iMinFPS );
	Con_Printf( "%d Max\n", g_iMaxFPS );
	for ( i = 0; i < g_iSecond; i++ )
		Con_Printf( "%d Second %d\n", g_rgFPS[i], i + 1 );
	f = FS_OpenPathID( "fps.txt", "w", "GAMECONFIG" );
	FS_FPrintf( f, "%5.2f Half-Life v%s\n", frames / time, gpszVersionString );
	FS_FPrintf( f, "%d Min\n", g_iMinFPS );
	FS_FPrintf( f, "%d Max\n", g_iMaxFPS );
	for ( i = 0; i < g_iSecond; i++ )
		FS_FPrintf( f, "%d Second %d\n", g_rgFPS[i], i + 1 );
	FS_Close( f );
	if ( !COM_CheckParm( "-noquit" ) )
		Cbuf_AddText( "quit\n" );
}

void CL_GGSpeeds( float flCurTime )
{
	if ( !g_flTime )
	{
		g_flTime = flCurTime;
		return;
	}

	if ( flCurTime - g_flTime >= 1.0 )
	{
		if ( !scr_con_current )
		{
			int frames = host_framecount - g_iFrames;

			if ( frames > g_iMaxFPS )
				g_iMaxFPS = frames;
			if ( frames < g_iMinFPS )
				g_iMinFPS = frames;
			if ( g_iSecond < 300 )
				g_rgFPS[g_iSecond++] = frames;
		}
		else
		{
			cls.td_starttime = realtime;
			cls.td_startframe = host_framecount;
		}

		g_iFrames = host_framecount;
		g_flTime = flCurTime;
	}
}

void CL_WriteClientDLLMessage( int size, unsigned char *buf )
{
	int swlen;
	float f;
	byte cmd;
	int frame;
	if ( !cls.demorecording || !cls.demofile || size < 0 )
		return;
	cmd = dem_buffer;
	FS_Write( &cmd, 1, 1, cls.demofile );
	f = LittleFloat( CL_DemoOutTime() - cls.demostarttime );
	FS_Write( &f, sizeof( f ), 1, cls.demofile );
	frame = host_framecount - cls.demostartframe;
	swlen = LittleLong( frame );
	FS_Write( &swlen, sizeof( swlen ), 1, cls.demofile );
	swlen = LittleLong( size );
	FS_Write( &swlen, sizeof( swlen ), 1, cls.demofile );
	FS_Write( buf, size, 1, cls.demofile );
}

void CL_ReadClientDLLData( void )
{
	unsigned char data[32768];
	int i;
	Q_memset( data, 0, sizeof( data ) );
	FS_Read( &i, sizeof( i ), 1, cls.demofile );
	i = LittleLong( i );
	i = min( i, sizeof( data ) );
	FS_Read( data, i, 1, cls.demofile );
	ClientDLL_ReadDemoBuffer( i, data );
}

int CL_DemoAPIRecording( void )
{
	return cls.demorecording != false;
}

int CL_DemoAPIPlayback( void )
{
	return cls.demoplayback != false;
}

int CL_DemoAPITimedemo( void )
{
	return cls.timedemo != false;
}

qboolean CL_ReadDemoMessage_OLD( void )
{
	int msglen = 0;
	byte msgbuf[65536];
	int r;
	float f, ft;
	byte cmd;
	int32 curpos;
	float fElapsedTime;
	int frame;
	qboolean bSkipMessage = false;
	int nElapsedFrames;
	static int tdlastdemoframe;

	if ( !cls.demofile )
	{
		cls.demoplayback = false;
		CL_Disconnect_f();
		Con_Printf( "Tried to read a demo message with no demo file\n" );
		return false;
	}

	for ( ;; )
	{
		curpos = FS_Tell( cls.demofile );
		net_message.cursize = 0;
		FS_Read( &cmd, sizeof( cmd ), 1, cls.demofile );
		FS_Read( &f, sizeof( f ), 1, cls.demofile );
		f = LittleFloat( f );
		FS_Read( &frame, sizeof( frame ), 1, cls.demofile );
		frame = LittleLong( frame );
		ft = CL_DemoInTime();
		fElapsedTime = ft - cls.demostarttime;
		nElapsedFrames = host_framecount - cls.demostartframe;

		if ( !cls.timedemo )
			bSkipMessage = f >= fElapsedTime;
		else
			bSkipMessage = false;

		if ( cmd != dem_startup && cmd != dem_nextsection && bSkipMessage )
		{
			FS_Seek( cls.demofile, curpos, FILESYSTEM_SEEK_HEAD );
			return false;
		}
		if ( cmd == dem_start )
		{
			cls.demostarttime = ft;
			cls.demostartframe = host_framecount;
		}
		else if ( cmd == dem_nextsection )
		{
			if ( !CL_SwitchToNextDemoSection() )
				break;
		}
		else if ( cmd == dem_consolecmd )
		{
			char szCmdName[64];
			FS_Read( szCmdName, sizeof( szCmdName ), 1, cls.demofile );
			if ( ValidStuffText( szCmdName ) )
			{
				Cbuf_AddFilteredText( szCmdName );
				Cbuf_AddFilteredText( "\n" );
			}
		}
		else if ( cmd == dem_clientdata )
		{
			extern float scr_fov_value;
			client_data_t cdat;
			FS_Read( &cdat, sizeof( cdat ), 1, cls.demofile );
			ClientDLL_DemoUpdateClientData( &cdat );
			scr_fov_value = cdat.fov;
		}
		else if ( cmd == dem_event )
		{
			CL_DemoParseEvent();
		}
		else if ( cmd == dem_weaponanim )
		{
			CL_DemoParseAnim();
		}
		else if ( cmd == dem_sound )
		{
			CL_DemoParseSound();
		}
		else if ( cmd == dem_buffer )
		{
			CL_ReadClientDLLData();
		}
		else
		{
			break;
		}
	}

	if ( cls.timedemo && tdlastdemoframe == host_framecount )
	{
		FS_Seek( cls.demofile, FS_Tell( cls.demofile ) - sizeof( demo_command_t ), FILESYSTEM_SEEK_HEAD );
		return false;
	}
	tdlastdemoframe = host_framecount;
	if ( host_framecount == cls.td_startframe + 1 )
		cls.td_starttime = realtime;

	if ( nCurEntryIndex && !cls.demoframecount )
		CL_DemoSectionStart();
	if ( nCurEntryIndex && cls.demoframecount == 1 )
	{
		bInFadeout = false;
		if ( pCurrentEntry->nFlags & DEMO_SHOWTITLE )
		{
			SetDemoMessage( pCurrentEntry->szDescription, 0.01, 1, 2 );
			CL_HudMessage( "__DEMOMESSAGE__" );
		}
		if ( !cls.timedemo )
			cls.demostarttime = CL_DemoInTime();
	}
	cls.demoframecount++;
	if ( nCurEntryIndex && !bInFadeout )
	{
		if ( (pCurrentEntry->nFlags & DEMO_FADEOUT_FAST) && fElapsedTime + 0.5 >= pCurrentEntry->fTrackTime + 0.02 )
		{
			bInFadeout = true;
			sf_demo.duration = 2048;
			sf_demo.holdTime = 409;
			sf_demo.r = 0;
			sf_demo.g = 0;
			sf_demo.b = 0;
			sf_demo.a = 255;
			sf_demo.fadeFlags = FFADE_OUT;
			V_ScreenFade( NULL, 0, &sf_demo );
		}
		if ( (pCurrentEntry->nFlags & DEMO_FADEOUT_SLOW) && !bInFadeout && fElapsedTime + 2.0 >= pCurrentEntry->fTrackTime + 0.02 )
		{
			bInFadeout = true;
			sf_demo.duration = 8192;
			sf_demo.holdTime = 409;
			sf_demo.r = 0;
			sf_demo.g = 0;
			sf_demo.b = 0;
			sf_demo.a = 255;
			sf_demo.fadeFlags = FFADE_OUT;
			V_ScreenFade( NULL, 0, &sf_demo );
		}
	}
	CL_DemoReadCmdInfo( fElapsedTime );
	CL_ReadNetchanState();
	r = FS_Read( &msglen, sizeof( msglen ), 1, cls.demofile );
	if ( r != sizeof( msglen ) )
	{
		Host_EndGame( "Bad demo length.\n" );
		return false;
	}
	msglen = LittleLong( msglen );
	if ( msglen < 0 )
	{
		Host_EndGame( "Demo message length < 0.\n" );
		return false;
	}
	if ( msglen > (int)sizeof( msgbuf ) )
	{
		Host_EndGame( "Demo message > MAX_POSSIBLE_MSG" );
		return false;
	}
	if ( msglen > 0 )
	{
		r = FS_Read( msgbuf, msglen, 1, cls.demofile );
		if ( r != msglen )
		{
			Host_EndGame( "Error reading demo message data.\n" );
			return false;
		}
	}
	Q_memcpy( net_message.data, msgbuf, msglen );
	net_message.cursize = msglen;
	return true;
}

qboolean CL_ReadDemoMessage( void )
{
	if ( !DemoPlayer_IsActive() )
		return CL_ReadDemoMessage_OLD();
	net_message.cursize = DemoPlayer_ReadDemoMessage( net_message.data, net_message.maxsize );
	if ( !net_message.cursize )
		return false;
	DemoPlayer_ReadNetchanState( &cls.netchan.incoming_sequence, &cls.netchan.incoming_acknowledged,
		&cls.netchan.incoming_reliable_acknowledged, &cls.netchan.incoming_reliable_sequence,
		&cls.netchan.outgoing_sequence, &cls.netchan.reliable_sequence, &cls.netchan.last_reliable_sequence );
	return true;
}
