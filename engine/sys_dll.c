#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "server_internal.h"
#include "../common/stricmp.h"
#ifndef HW_ENGINE
#include "client_api.h"
#endif
#include "cmd_internal.h"
#include "host_cmd.h"
#include "pm_defs.h"
#include "pm_movevars.h"
#include "LoadBlob.h"
#include "dll_state.h"
#include "minmax.h"
#include <dlfcn.h>
#include <setjmp.h>
#include <time.h>
#include <unistd.h>

#ifdef HW_ENGINE
#include <SDL2/SDL_messagebox.h>
#include "keys.h"
#include "port.h"
#ifdef SW_ENGINE
#include "draw.h"
#include "vid.h"
#include "r_trans.h"
#else
#include "r_shared.h"
#endif
#include "cl_main.h"
#include "cvar_internal.h"
#include "vgui_intwrap.h"

extern HWND *pmainwindow;
int VideoMode_IsWindowed( void );
void Sys_Printf( char *fmt, ... );
void Sys_InitFloatTime( void );
void ClientDLL_DeactivateMouse( void );
void ClientDLL_ActivateMouse( void );
void ClientDLL_MouseEvent( int mstate );
void ClientDLL_ClearStates( void );
extern cvar_t gl_vsync;

void (*Console_Printf)(char *, ...) = NULL;
#endif

extern jmp_buf host_abortserver;
void SV_FlushRedirect( void );

modinfo_t gmodinfo;
int starttime;
qboolean Win32AtLeastV4;
int giActive;
int giStateInfo = 0;
char gszDisconnectReason[256];
char gszExtendedDisconnectReason[256];
qboolean gfExtendedError = false;
int lowshift;
double pfreq;
// The dedicated build discards the unused timer and input state.
static double curtime;
static double lastcurtime;

qboolean g_bIsDedicatedServer;
qboolean g_bPrintingKeepAliveDots = false;
static qboolean sc_return_on_enter;

extern globalvars_t gGlobalVariables;

void (*VID_FlipScreen)(void);
void (*Launcher_ConsolePrintf)(char *, ...) = NULL;
char *(*Launcher_GetLocalizedString)(unsigned int);
int (*Launcher_MP3subsys_Suspend_Audio)(void);
void (*Launcher_MP3subsys_Resume_Audio)(void);
DWORD gProcessorSpeed;
BOOL gHasMMXTechnology;
volatile int sys_checksum = 0;

void Sys_PageIn( void *ptr, int size )
{
}

static FileFindHandle_t g_hfind = FILESYSTEM_INVALID_FIND_HANDLE;

const char *Sys_FindFirst( const char *path, char *basename )
{
	const char *psz;
	if ( g_hfind != FILESYSTEM_INVALID_FIND_HANDLE )
	{
		Sys_Error( "Sys_FindFirst without close" );
		FS_FindClose( g_hfind );
	}
	psz = FS_FindFirst( path, &g_hfind, NULL );
	if ( basename && psz )
		COM_FileBase( (char *)psz, basename );
	return psz;
}

const char *Sys_FindFirstPathID( const char *path, char *pathid )
{
	const char *psz;
	if ( g_hfind != FILESYSTEM_INVALID_FIND_HANDLE )
	{
		Sys_Error( "Sys_FindFirst without close" );
		FS_FindClose( g_hfind );
	}
	psz = FS_FindFirst( path, &g_hfind, pathid );
	return psz;
}

const char *Sys_FindNext( char *basename )
{
	const char *psz = FS_FindNext( g_hfind );
	if ( basename && psz )
		COM_FileBase( (char *)psz, basename );
	return psz;
}

void Sys_FindClose( void )
{
	if ( g_hfind != FILESYSTEM_INVALID_FIND_HANDLE )
	{
		FS_FindClose( g_hfind );
		g_hfind = FILESYSTEM_INVALID_FIND_HANDLE;
	}
}

// Declared by sys_dll.c in DWARF. The Linux search functions use the filesystem.
static char findbase[260];
static char findname[260];
static char findpath[260];
static char findpattern[260];

int glob_match( char *pattern, char *text );

static int glob_match_after_star( char *pattern, char *text )
{
	char *p = pattern, *t = text;
	char c, c1;

	while ( (c = *p++) == '?' || c == '*' )
		if ( c == '?' && !*t++ )
			return 0;

	if ( !c )
		return 1;
	c1 = c == '\\' ? *p : c;
	for ( ;; )
	{
		if ( (c == '[' || *t == c1) && glob_match( p - 1, t ) )
			return 1;
		if ( !*t++ )
			return 0;
	}
}

int glob_match( char *pattern, char *text )
{
	char *p = pattern, *t = text;
	char c;
	while ( (c = *p++) != 0 )
	{
		switch ( c )
		{
		case '?':
			if ( !*t++ )
				return 0;
			break;
		case '\\':
			if ( *p++ != *t++ )
				return 0;
			break;
		case '*':
			return glob_match_after_star( p, t );
		case '[':
		{
			char c1;
			int invert;
			c1 = *t++;
			if ( !c1 )
				return 0;
			invert = *p == '!' || *p == '^';
			if ( invert )
				p++;
			c = *p++;
			do
			{
				char cstart = c, cend = c;
				if ( c == '\\' )
					cstart = cend = *p++;
				if ( !c )
					return 0;
				c = *p++;
				if ( c == '-' && *p != ']' )
				{
					cend = *p++;
					if ( cend == '\\' )
						cend = *p++;
					if ( !cend )
						return 0;
					c = *p++;
				}
				if ( c1 >= cstart && c1 <= cend )
					goto matched;
			} while ( c != ']' );
			if ( !invert )
				return 0;
			break;
matched:
			while ( c != ']' )
			{
				if ( !c )
					return 0;
				c = *p++;
				if ( !c )
					return 0;
				if ( c == '\\' )
					p++;
			}
			if ( invert )
				return 0;
			break;
		}
		default:
			if ( c != *t++ )
				return 0;
		}
	}
	return !*t;
}

void Sys_MakeCodeWriteable( uint32 startaddr, uint32 length )
{
}

void Sys_SetFPCW( void )
{
}

void Sys_PushFPCW_SetHigh( void )
{
}

void Sys_PopFPCW( void )
{
}

void MaskExceptions( void )
{
}

void Sys_Init( void )
{
#ifdef HW_ENGINE
	Sys_InitFloatTime();
#endif
}

void Sys_Sleep( int msec )
{
	usleep( msec * 1000 );
}

void Sys_DebugOutStraight( const char *pStr )
{
	fprintf( stderr, "%s\n", pStr );
}

void Sys_Error( char *error, ... )
{
	va_list argptr;
	char text[1024];
	static qboolean bReentry;

	va_start( argptr, error );
	vsnprintf( text, sizeof(text), error, argptr );
	va_end( argptr );
	if ( bReentry )
	{
		fprintf( stderr, "%s\n", text );
		longjmp( host_abortserver, 2 );
	}
	bReentry = true;
	if ( svs.dll_initialized && gEntityInterface.pfnSys_Error )
		gEntityInterface.pfnSys_Error( text );
	Log_Printf( "FATAL ERROR (shutting down): %s\n", text );
	if ( g_bIsDedicatedServer )
	{
		if ( Launcher_ConsolePrintf )
			Launcher_ConsolePrintf( "FATAL ERROR (shutting down): %s\n", text );
		else
			printf( "FATAL ERROR (shutting down): %s\n", text );
#ifdef HW_ENGINE
	}
	else
	{
		SDL_Window *window = pmainwindow ? *pmainwindow : NULL;
		Sys_Printf( text );
		SDL_ShowSimpleMessageBox( SDL_MESSAGEBOX_ERROR, "Fatal Error", text, window );
		VideoMode_IsWindowed();
	}
	_exit( -1 );
#else
		_exit( -1 );
	}
	giActive = DLL_PAUSED;
	giStateInfo = DLL_QUIT;
#endif
}

void Sys_Printf( char *fmt, ... );

void Sys_Warning( char *pszWarning, ... )
{
	va_list argptr;
	char text[1024];
	va_start( argptr, pszWarning );
	vsnprintf( text, sizeof(text), pszWarning, argptr );
	va_end( argptr );
	Sys_Printf( text );
}

void Sys_Printf( char *fmt, ... )
{
	va_list argptr;
	char text[1024];
	va_start( argptr, fmt );
	vsnprintf( text, sizeof(text), fmt, argptr );
	va_end( argptr );
	if ( g_bIsDedicatedServer && Launcher_ConsolePrintf )
		Launcher_ConsolePrintf( "%s", text );
	if ( !g_bIsDedicatedServer )
		fprintf( stderr, "%s\n", text );
}

void Sys_Quit( void )
{
	giActive = DLL_CLOSE;
}

double Sys_FloatTime( void )
{
	static struct timespec start_time;
	static bool bInitialized;
	struct timespec now;

	if ( !bInitialized )
	{
		bInitialized = true;
		clock_gettime( CLOCK_MONOTONIC, &start_time );
	}
	clock_gettime( CLOCK_MONOTONIC, &now );
	return (now.tv_sec - start_time.tv_sec) + now.tv_nsec * 1.0e-9;
}

#ifdef HW_ENGINE
void Sys_InitFloatTime( void )
{
	int j;
	Sys_FloatTime();
	j = COM_CheckParm( "-starttime" );
	if ( j )
		curtime = Q_atof( com_argv[j + 1] );
	else
		curtime = 0;
}

void Sys_ShutdownFloatTime( void )
{
	lastcurtime = curtime;
	curtime = 0;
}
#endif

char *argv[50];
int giSubState;

void Dispatch_Substate( int iSubState )
{
	giSubState = iSubState;
}

void GameSetSubState( int iSubState )
{
	if ( iSubState & 2 )
		Dispatch_Substate( 1 );
	else if ( iSubState != 1 )
		Dispatch_Substate( iSubState );
}

void GameSetState( int iState )
{
	giActive = iState;
}

qboolean gfBackground = false;

void GameSetBackground( qboolean bNewSetting )
{
	gfBackground = bNewSetting;
}

#ifdef HW_ENGINE
void Key_SetBinding( int keynum, char *binding );
const char *Steam_GetCommunityName();

void ForceReloadProfile( void )
{
	int iMouseGrab;
	const char *pchSteamCommunityName;
	char *name;

	Cbuf_AddText( "exec config.cfg\n" );
	Cbuf_AddText( "+mlook\n" );
	Cbuf_Execute();

	iMouseGrab = COM_CheckParm( "-nomousegrab" );
	if ( iMouseGrab )
		Cvar_Set( "cl_mousegrab", "0" );

	Key_SetBinding( '~', "toggleconsole" );
	Key_SetBinding( '`', "toggleconsole" );
	Key_SetBinding( 27, "cancelselect" );

	SDL_GL_SetSwapInterval( gl_vsync.value > 0 ? -1 : 0 );

	if ( cls.state != ca_dedicated )
	{
		extern cvar_t rate;
		char szRate[32];
		uint32 dataSize = sizeof( szRate );
		const char *GetRateRegistrySetting( const char *pchDef );
		const char *pchRate = GetRateRegistrySetting( rate.string );
		strncpy( szRate, pchRate, dataSize );
		Cvar_DirectSet( &rate, szRate );
	}

	pchSteamCommunityName = Steam_GetCommunityName();
	if ( !pchSteamCommunityName )
		pchSteamCommunityName = "unknown";
	name = Cvar_VariableString( "name" );
	if ( name && (!Q_stricmp( name, "player" ) || !Q_stricmp( name, "unnamed" )) )
		Cvar_Set( "name", (char *)pchSteamCommunityName );
}

#endif

qboolean Voice_GetClientListening( int iReceiver, int iSender )
{
	iSender--;
	iReceiver--;
	if ( iReceiver < 0 || iReceiver >= svs.maxclients || iSender < 0 || iSender >= svs.maxclients )
		return false;

	// The i386 getter evaluates the word's truth value before masking.
	return (svs.clients[iSender].m_VoiceStreams[iReceiver >> 5] != 0) & (1U << (iReceiver & 31));
}

qboolean Voice_SetClientListening( int iReceiver, int iSender, qboolean bListen )
{
	uint32 *pDest;
	iSender--;
	iReceiver--;
	if ( iReceiver < 0 || iReceiver >= svs.maxclients || iSender < 0 || iSender >= svs.maxclients )
		return false;

	pDest = &svs.clients[iSender].m_VoiceStreams[iReceiver >> 5];
	if ( bListen )
		*pDest |= 1U << (iReceiver & 31);
	else
		*pDest &= ~(1U << (iReceiver & 31));
	return true;
}

// Callbacks exported to the game DLL.
#include "sv_game.h"
#ifndef HW_ENGINE
#include "inst_baseline.h"
#endif

int RegUserMsg( const char *pszName, int iSize );
void AnimationAutomove( const edict_t *pEdict, float flTime );
void GetBonePosition( const edict_t *pEdict, int iBone, float *rgflOrigin, float *rgflAngles );
void GetAttachment( const edict_t *pEdict, int iAttachment, float *rgflOrigin, float *rgflAngles );
void QueryClientCvarValue( const edict_t *player, const char *cvarName );
void QueryClientCvarValue2( const edict_t *player, const char *cvarName, int requestID );

static enginefuncs_t g_engfuncsExportedToDlls =
{
	PF_precache_model_I,
	PF_precache_sound_I,
	PF_setmodel_I,
	PF_modelindex,
	ModelFrames,
	PF_setsize_I,
	PF_changelevel_I,
	PF_setspawnparms_I,
	SaveSpawnParms,
	PF_vectoyaw_I,
	PF_vectoangles_I,
	SV_MoveToOrigin_I,
	PF_changeyaw_I,
	PF_changepitch_I,
	FindEntityByString,
	GetEntityIllum,
	FindEntityInSphere,
	PF_checkclient_I,
	PVSFindEntities,
	PF_makevectors_I,
	AngleVectors,
	PF_Spawn_I,
	PF_Remove_I,
	CreateNamedEntity,
	PF_makestatic_I,
	PF_checkbottom_I,
	PF_droptofloor_I,
	PF_walkmove_I,
	PF_setorigin_I,
	PF_sound_I,
	PF_ambientsound_I,
	PF_traceline_DLL,
	PF_TraceToss_DLL,
	TraceMonsterHull,
	TraceHull,
	TraceModel,
	TraceTexture,
	TraceSphere,
	PF_aim_I,
	PF_localcmd_I,
	PF_localexec_I,
	PF_stuffcmd_I,
	PF_particle_I,
	PF_lightstyle_I,
	PF_DecalIndex,
	PF_pointcontents_I,
	PF_MessageBegin_I,
	PF_MessageEnd_I,
	PF_WriteByte_I,
	PF_WriteChar_I,
	PF_WriteShort_I,
	PF_WriteLong_I,
	PF_WriteAngle_I,
	PF_WriteCoord_I,
	PF_WriteString_I,
	PF_WriteEntity_I,
	CVarRegister,
	CVarGetFloat,
	CVarGetString,
	CVarSetFloat,
	CVarSetString,
	AlertMessage,
	EngineFprintf,
	PvAllocEntPrivateData,
	PvEntPrivateData,
	FreeEntPrivateData,
	SzFromIndex,
	AllocEngineString,
	GetVarsOfEnt,
	PEntityOfEntOffset,
	EntOffsetOfPEntity,
	IndexOfEdict,
	PEntityOfEntIndex,
	FindEntityByVars,
	GetModelPtr,
	RegUserMsg,
	AnimationAutomove,
	GetBonePosition,
	FunctionFromName,
	NameForFunction,
	ClientPrintf,
	ServerPrint,
	(const char *(*)(void))Cmd_Args,
	(const char *(*)(int))Cmd_Argv,
	Cmd_Argc,
	GetAttachment,
	CRC32_Init,
	CRC32_ProcessBuffer,
	CRC32_ProcessByte,
	CRC32_Final,
	RandomLong,
	RandomFloat,
	PF_setview_I,
	PF_Time,
	PF_crosshairangle_I,
	COM_LoadFileForMe,
	COM_FreeFile,
	Host_EndSection,
	COM_CompareFileTime,
	COM_GetGameDir,
	Cvar_RegisterVariable,
	PF_FadeVolume,
	PF_SetClientMaxspeed,
	PF_CreateFakeClient_I,
	PF_RunPlayerMove_I,
	PF_NumberOfEntities_I,
	PF_GetInfoKeyBuffer_I,
	PF_InfoKeyValue_I,
	PF_SetKeyValue_I,
	PF_SetClientKeyValue_I,
	PF_IsMapValid_I,
	PF_StaticDecal,
	PF_precache_generic_I,
	PF_GetPlayerUserId,
	PF_BuildSoundMsg_I,
	PF_IsDedicatedServer,
	CVarGetPointer,
	PF_GetPlayerWONId,
	PF_RemoveKey_I,
	PF_GetPhysicsKeyValue,
	PF_SetPhysicsKeyValue,
	PF_GetPhysicsInfoString,
	EV_Precache,
	EV_Playback,
	SV_FatPVS,
	SV_FatPAS,
	SV_CheckVisibility,
	DELTA_SetField,
	DELTA_UnsetField,
	DELTA_AddEncoder,
	PF_GetCurrentPlayer,
	PF_CanSkipPlayer,
	DELTA_FindFieldIndex,
	DELTA_SetFieldByIndex,
	DELTA_UnsetFieldByIndex,
	PF_SetGroupMask,
	PF_CreateInstancedBaseline,
	PF_Cvar_DirectSet,
	PF_ForceUnmodified,
	PF_GetPlayerStats,
	Cmd_AddGameCommand,
	Voice_GetClientListening,
	Voice_SetClientListening,
	PF_GetPlayerAuthId,
#ifdef HW_ENGINE
	SequenceGet,
	SequencePickSentence,
#else
	NULL,
	NULL,
#endif
	COM_FileSize,
	COM_GetApproxWavePlayLength,
	VGuiWrap2_IsInCareerMatch,
	VGuiWrap2_GetLocalizedStringLength,
	RegisterTutorMessageShown,
	GetTimesTutorMessageShown,
	ProcessTutorMessageDecayBuffer,
	ConstructTutorMessageDecayBuffer,
	ResetTutorMessageDecayData,
	QueryClientCvarValue,
	QueryClientCvarValue2,
	EngCheckParm,
	PEntityOfEntIndexAllEntities
};

static const char g_szExtensionDllSubDir[11] = "valve/dlls";
// Both names are unused in this server. The SDK gives the i386 name
// and the older engine preserves the base DLL name.
static const char g_szHalfLifeDllName[] = "hl_i386.so";
static const char g_szBaseDllName[] = "base.dll";
extensiondll_t g_rgextdll[50];
int g_iextdllMac = 0;
DLL_FUNCTIONS gEntityInterface;
NEW_DLL_FUNCTIONS gNewDLLFunctions;

DISPATCHFUNCTION GetDispatch( char *pname )
{
	int i;
	DISPATCHFUNCTION pDispatch;

	for ( i = 0; i < g_iextdllMac; i++ )
	{
		pDispatch = (DISPATCHFUNCTION)dlsym( g_rgextdll[i].lDLLHandle, pname );
		if ( pDispatch )
			return pDispatch;
	}
	return NULL;
}

const char *FindAddressInTable( extensiondll_t *pDll, uint32 function )
{
	Dl_info addrInfo;
	if ( dladdr( (void *)function, &addrInfo ) )
		return addrInfo.dli_sname;
	return NULL;
}

uint32 FindNameInTable( extensiondll_t *pDll, const char *pName )
{
	int i;
	void *addr = dlsym( pDll->lDLLHandle, pName );
	return (uint32)addr;
}

const char *ConvertNameToLocalPlatform( const char *pchInName )
{
	static char s_szNewName[512];

	if ( pchInName[0] == '_' && pchInName[1] == 'Z' )
		return pchInName;
	if ( strchr( pchInName, '@' ) )
	{
		char szTempName[512];
		char *pchAt, *pchClassName, *pchFunctionName;

		strncpy( szTempName, pchInName, sizeof( szTempName ) );
		szTempName[sizeof( szTempName ) - 1] = 0;
		pchAt = strchr( szTempName, '@' );
		pchClassName = pchAt + 1;
		pchFunctionName = szTempName;
		*pchAt = 0;

		snprintf( s_szNewName, sizeof( s_szNewName ), "_ZN%d%s%d%sEv",
			strlen( pchClassName ), pchClassName, strlen( pchFunctionName ), pchFunctionName );
		if ( FindNameInTable( &g_rgextdll[0], s_szNewName ) )
			return s_szNewName;
		snprintf( s_szNewName, sizeof( s_szNewName ), "_ZN%d%s%d%sEP11CBaseEntity",
			strlen( pchClassName ), pchClassName, strlen( pchFunctionName ), pchFunctionName );
		if ( FindNameInTable( &g_rgextdll[0], s_szNewName ) )
			return s_szNewName;
		snprintf( s_szNewName, sizeof( s_szNewName ), "_ZN%d%s%d%sEP11CBaseEntityS1_8USE_TYPEf",
			strlen( pchClassName ), pchClassName, strlen( pchFunctionName ), pchFunctionName );
		if ( FindNameInTable( &g_rgextdll[0], s_szNewName ) )
			return s_szNewName;
	}

	return "unknown";
}

uint32 FunctionFromName( const char *pName )
{
	int i;
	uint32 function;
	const char *pchFixedName = ConvertNameToLocalPlatform( pName );

	for ( i = 0; i < g_iextdllMac; i++ )
	{
		function = FindNameInTable( &g_rgextdll[i], pchFixedName );
		if ( function )
			return function;
	}
	Con_Printf( "Can't find proc: %s\n", pchFixedName );
	return 0;
}

const char *NameForFunction( uint32 function )
{
	int i;
	const char *pName;

	for ( i = 0; i < g_iextdllMac; i++ )
	{
		pName = FindAddressInTable( &g_rgextdll[i], function );
		if ( pName )
			return pName;
	}
	Con_Printf( "Can't find address: %08lx\n", function );
	return NULL;
}

ENTITYINIT GetEntityInit( char *pClassName )
{
	return (ENTITYINIT)GetDispatch( pClassName );
}

FIELDIOFUNCTION GetIOFunction( char *pName )
{
	return (FIELDIOFUNCTION)GetDispatch( pName );
}

void COM_AddDefaultDir( char *pszDir );

void DLL_SetModKey( modinfo_t *pinfo, char *pkey, char *pvalue )
{
	if ( !Q_stricmp( pkey, "url_info" ) )
	{
		pinfo->bIsMod = true;
		Q_strncpy( pinfo->szInfo, pvalue, sizeof( pinfo->szInfo ) - 1 );
		pinfo->szInfo[sizeof( pinfo->szInfo ) - 1] = 0;
	}
	else if ( !Q_stricmp( pkey, "url_dl" ) )
	{
		pinfo->bIsMod = true;
		Q_strncpy( pinfo->szDL, pvalue, sizeof( pinfo->szDL ) - 1 );
		pinfo->szDL[sizeof( pinfo->szDL ) - 1] = 0;
	}
	else if ( !Q_stricmp( pkey, "version" ) )
	{
		pinfo->bIsMod = true;
		pinfo->version = atoi( pvalue );
	}
	else if ( !Q_stricmp( pkey, "size" ) )
	{
		pinfo->bIsMod = true;
		pinfo->size = atoi( pvalue );
	}
	else if ( !Q_stricmp( pkey, "svonly" ) )
	{
		pinfo->bIsMod = true;
		pinfo->svonly = atoi( pvalue ) != 0;
	}
	else if ( !Q_stricmp( pkey, "cldll" ) )
	{
		pinfo->bIsMod = true;
		pinfo->cldll = atoi( pvalue ) != 0;
	}
	else if ( !Q_stricmp( pkey, "secure" ) )
	{
		pinfo->bIsMod = true;
		pinfo->secure = atoi( pvalue ) != 0;
	}
	else if ( !Q_stricmp( pkey, "hlversion" ) )
	{
		Q_strncpy( pinfo->szHLVersion, pvalue, sizeof( pinfo->szHLVersion ) - 1 );
		pinfo->szHLVersion[sizeof( pinfo->szHLVersion ) - 1] = 0;
	}
	else if ( !Q_stricmp( pkey, "edicts" ) )
	{
		pinfo->num_edicts = atoi( pvalue );
		if ( pinfo->num_edicts < 1200 )
			pinfo->num_edicts = 1200;
	}
	else if ( !Q_stricmp( pkey, "crcclientdll" ) )
	{
		pinfo->bIsMod = true;
		pinfo->clientcrccheck = atoi( pvalue ) != 0;
	}
	else if ( !Q_stricmp( pkey, "type" ) )
	{
		if ( !stricmp( pvalue, "singleplayer_only" ) )
			pinfo->type = SINGLEPLAYER_ONLY;
		else if ( !stricmp( pvalue, "multiplayer_only" ) )
			pinfo->type = MULTIPLAYER_ONLY;
		else
			pinfo->type = BOTH;
	}
	else if ( !Q_stricmp( pkey, "fallback_dir" ) )
	{
		COM_AddDefaultDir( pvalue );
	}
}

void LoadEntityDLLs( char *szBaseDir )
{
	char szDllWildcard[260];
	APIFUNCTION pfnGetAPI;
	APIFUNCTION2 pfnGetAPI2;
	char *pszInputStream;
	char *pStreamPos;
	char szDllListFile[260];
	int nFileSize;
	int nBytesRead;
	FileHandle_t hLibListFile;
	char szGameDir[64];
	char szKey[64];
	char szValue[256];
	NEW_DLL_FUNCTIONS_FN pNewAPI;
	int interface_version;
	char szDllFilename[8192];

	SV_ResetModInfo();

	g_iextdllMac = 0;
	Q_memset( g_rgextdll, 0, sizeof( g_rgextdll ) );

	Q_strncpy( szGameDir, com_gamedir, sizeof( szGameDir ) - 1 );
	if ( Q_stricmp( szGameDir, "valve" ) )
		gmodinfo.bIsMod = true;

	snprintf( szDllListFile, sizeof( szDllListFile ), "%s", "liblist.gam" );
	hLibListFile = FS_Open( szDllListFile, "rb" );
	if ( hLibListFile )
	{
		nFileSize = FS_Size( hLibListFile );
		if ( !nFileSize || nFileSize > 256 * 1024 )
			Sys_Error( "Game listing file size is bogus [%s: size %i]", "liblist.gam", nFileSize );

		pszInputStream = (char *)Mem_Malloc( nFileSize + 1 );
		if ( !pszInputStream )
			Sys_Error( "Could not allocate space for game listing file of %i bytes", nFileSize + 1 );

		nBytesRead = FS_Read( pszInputStream, nFileSize, 1, hLibListFile );
		if ( nFileSize != nBytesRead )
			Sys_Error( "Error reading in game listing file, expected %i bytes, read %i", nFileSize, nBytesRead );

		pszInputStream[nFileSize] = 0;
		pStreamPos = pszInputStream;
		com_ignorecolons = true;

		while ( 1 )
		{
			pStreamPos = COM_Parse( pStreamPos );
			if ( Q_strlen( com_token ) <= 0 )
				break;

			Q_strncpy( szKey, com_token, sizeof( szKey ) - 1 );
			szKey[sizeof( szKey ) - 1] = 0;

			pStreamPos = COM_Parse( pStreamPos );
			Q_strncpy( szValue, com_token, sizeof( szValue ) - 1 );
			szValue[sizeof( szValue ) - 1] = 0;

			if ( Q_stricmp( szKey, "gamedll_linux" ) )
			{
				DLL_SetModKey( &gmodinfo, szKey, szValue );
				continue;
			}

			int index = COM_CheckParm( "-dll" );
			if ( index && index < com_argc - 1 )
			{
				Q_strncpy( szValue, com_argv[index + 1], sizeof( szValue ) - 1 );
				szValue[sizeof( szValue ) - 1] = 0;
			}

			{
				char *pos, *sep;
				if ( szValue[0] == '/' || szValue[0] == '\\' || Q_strstr( szValue, ":" ) )
				{
					Con_DPrintf( "Skipping library with illegal characters in path: %s\n", szValue );
					continue;
				}

				pos = Q_strstr( szValue, ".." );
				if ( pos && Q_strstr( pos + 2, ".." ) )
				{
					Con_DPrintf( "Skipping library with illegal characters in path: %s\n", szValue );
					continue;
				}

				// Strip the old architecture suffix before looking up the Linux library.
				sep = strchr( szValue, '_' );
				if ( sep )
				{
					*sep = 0;
					strcat( szValue, ".so" );
				}

				if ( Q_stricmp( COM_LastFileExtension( szValue ), "so" ) )
				{
					Con_DPrintf( "Skipping non-shared library:  %s\n", szValue );
					continue;
				}

				FS_GetLocalPath( szValue, szDllFilename, sizeof( szDllFilename ) );
				Con_DPrintf( "\nAdding:  %s/%s\n", szGameDir, szValue );
				LoadThisDll( szDllFilename );
			}
		}

		com_ignorecolons = false;
		Mem_Free( pszInputStream );
		FS_Close( hLibListFile );
	}
	else
	{
		const char *findfn;
		snprintf( szDllWildcard, sizeof( szDllWildcard ), "%s/*.so", g_szExtensionDllSubDir );
		for ( findfn = Sys_FindFirst( szDllWildcard, NULL ); findfn; findfn = Sys_FindNext( NULL ) )
		{
			snprintf( szDllFilename, sizeof( szDllFilename ), "%s/%s/%s", szBaseDir, g_szExtensionDllSubDir, findfn );
			LoadThisDll( szDllFilename );
		}
		Sys_FindClose();
	}

	memset( &gNewDLLFunctions, 0, sizeof( gNewDLLFunctions ) );
	pNewAPI = (NEW_DLL_FUNCTIONS_FN)GetDispatch( "GetNewDLLFunctions" );
	if ( pNewAPI )
	{
		interface_version = NEW_DLL_FUNCTIONS_VERSION;
		pNewAPI( &gNewDLLFunctions, &interface_version );
	}

	pfnGetAPI2 = (APIFUNCTION2)GetDispatch( "GetEntityAPI2" );
	if ( pfnGetAPI2 )
	{
		interface_version = INTERFACE_VERSION;
		if ( !pfnGetAPI2( &gEntityInterface, &interface_version ) )
		{
			Con_Printf( "==================\n" );
			Con_Printf( "Game DLL version mismatch\n" );
			Con_Printf( "DLL version is %i, engine version is %i\n", interface_version, INTERFACE_VERSION );

			if ( interface_version > INTERFACE_VERSION )
				Con_Printf( "Engine appears to be outdated, check for updates\n" );
			else
				Con_Printf( "The game DLL for %s appears to be outdated, check for updates\n", szGameDir );

			Con_Printf( "==================\n" );
			Host_Error( "\n" );
			return;
		}
	}
	else
	{
		pfnGetAPI = (APIFUNCTION)GetDispatch( "GetEntityAPI" );
		if ( !pfnGetAPI )
		{
			Host_Error( "Couldn't get DLL API from %s!", szDllFilename );
			return;
		}

		interface_version = INTERFACE_VERSION;
		if ( !pfnGetAPI( &gEntityInterface, interface_version ) )
		{
			Con_Printf( "==================\n" );
			Con_Printf( "Game DLL version mismatch\n" );
			Con_Printf( "The game DLL for %s appears to be outdated, check for updates\n", szGameDir );
			Con_Printf( "==================\n" );
			Host_Error( "\n" );
			return;
		}
	}

	Con_DPrintf( "Dll loaded for %s %s\n", gmodinfo.bIsMod ? "mod" : "game", gEntityInterface.pfnGetGameDescription() );
}

void LoadThisDll( char *szDllFilename )
{
	void *hDLL;
	extensiondll_t *pextdll;
	typedef void (*PFN_GiveFnptrsToDll)( enginefuncs_t *, globalvars_t * );
	PFN_GiveFnptrsToDll pfnGiveFnptrsToDll;

	if ( !( hDLL = dlopen( szDllFilename, RTLD_NOW ) ) )
	{
		Con_Printf( "LoadLibrary failed on %s: %s\n", szDllFilename, dlerror() );
		goto IgnoreThisDLL;
	}

	if ( !( pfnGiveFnptrsToDll = (PFN_GiveFnptrsToDll)dlsym( hDLL, "GiveFnptrsToDll" ) ) )
	{
		Con_Printf( "Couldn't get GiveFnptrsToDll in %s\n", szDllFilename );
		goto IgnoreThisDLL;
	}

	pfnGiveFnptrsToDll( &g_engfuncsExportedToDlls, &gGlobalVariables );

	if ( g_iextdllMac == MAX_EXT_DLLS )
	{
		Con_Printf( "Too many DLLs, ignoring remainder\n" );
		goto IgnoreThisDLL;
	}

	pextdll = g_rgextdll + g_iextdllMac;
	g_iextdllMac++;
	Q_memset( pextdll, 0, sizeof( *pextdll ) );
	pextdll->lDLLHandle = hDLL;
	return;

IgnoreThisDLL:
	if ( hDLL )
		dlclose( hDLL );
}

void ReleaseEntityDlls( void )
{
	extensiondll_t *pextdll, *pextdllMac = &g_rgextdll[g_iextdllMac];

	if ( !svs.dll_initialized )
		return;

	FreeAllEntPrivateData();
	if ( gNewDLLFunctions.pfnGameShutdown )
		gNewDLLFunctions.pfnGameShutdown();

	Cvar_UnlinkExternals();
	for ( pextdll = g_rgextdll; pextdll < pextdllMac; pextdll++ )
	{
		dlclose( pextdll->lDLLHandle );
		pextdll->lDLLHandle = NULL;
		if ( pextdll->functionTable )
			Mem_Free( pextdll->functionTable );
		pextdll->functionTable = NULL;
	}
	svs.dll_initialized = false;
}

void EngineFprintf( void *pfile, char *szFmt, ... )
{
	AlertMessage( at_console, "EngineFprintf:  Obsolete API\n" );
}

void AlertMessage( ALERT_TYPE atype, char *szFmt, ... )
{
	va_list argptr;
	static char szOut[1024];

	if ( atype == at_logged && svs.maxclients > 1 )
	{
		va_start( argptr, szFmt );
		vsnprintf( szOut, sizeof( szOut ), szFmt, argptr );
		va_end( argptr );
		Log_Printf( "%s", szOut );
		return;
	}

	if ( !developer.value )
		return;

	switch ( atype )
	{
	case at_notice:
		Q_strcpy( szOut, "NOTE:  " );
		break;
	case at_console:
		szOut[0] = 0;
		break;
	case at_aiconsole:
		if ( developer.value < 2 )
			return;
		szOut[0] = 0;
		break;
	case at_warning:
		Q_strcpy( szOut, "WARNING:  " );
		break;
	case at_error:
		Q_strcpy( szOut, "ERROR:  " );
		break;
	}

	va_start( argptr, szFmt );
	vsnprintf( szOut + Q_strlen( szOut ), sizeof( szOut ) - Q_strlen( szOut ), szFmt, argptr );
	va_end( argptr );
	Con_Printf( "%s", szOut );
}

#ifdef HW_ENGINE
void IN_DeactivateMouse( void )
{
	ClientDLL_DeactivateMouse();
}

void IN_ActivateMouse( void )
{
	ClientDLL_ActivateMouse();
}

void IN_MouseEvent( int mstate )
{
	ClientDLL_MouseEvent( mstate );
}

void IN_ClearStates( void )
{
	ClientDLL_ClearStates();
}
#endif

void Sys_SplitPath( const char *path, char *drive, char *dir, char *fname, char *ext )
{
	char *p, *last_slash = NULL, *dot = NULL;
	unsigned int len;

	if ( *path && path[1] == ':' )
	{
		if ( drive )
		{
			strncpy( drive, path, 2 );
			drive[2] = 0;
		}
		path += 2;
	}
	else if ( drive )
		*drive = 0;

	for ( p = (char *)path; *p; p++ )
	{
		if ( *p == '/' || *p == '\\' )
			last_slash = p + 1;
		else if ( *p == '.' )
			dot = p;
	}

	if ( last_slash )
	{
		if ( dir )
		{
			len = min( 255u, (unsigned int)( last_slash - path ) );
			strncpy( dir, path, len );
			dir[len] = 0;
		}
		path = last_slash;
	}
	else if ( dir )
		*dir = 0;

	if ( dot && dot >= path )
	{
		if ( fname )
		{
			len = min( 255u, (unsigned int)( dot - path ) );
			strncpy( fname, path, len );
			fname[len] = 0;
		}
		if ( ext )
		{
			len = min( 255u, (unsigned int)( p - dot ) );
			strncpy( ext, dot, len );
			ext[len] = 0;
		}
	}
	else
	{
		if ( fname )
		{
			len = min( 255u, (unsigned int)( p - path ) );
			strncpy( fname, path, len );
			fname[len] = 0;
		}
		if ( ext )
			*ext = 0;
	}
}

#ifndef HW_ENGINE
extern char outputbuf[1400];
extern redirect_t sv_redirected;

qboolean con_debuglog;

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
	Con_DPrintf( "Console initialized.\n" );
	Cmd_AddCommand( "condebug", Con_Debug_f );
}

void Con_DebugLog( char *file, char *fmt, ... )
{
	va_list argptr;
	static char data[8192];
	FILE *fd;
	va_start( argptr, fmt );
	vsnprintf( data, sizeof(data), fmt, argptr );
	va_end( argptr );
	data[sizeof(data)-1] = 0;
	fd = FS_Open( file, "at" );
	FS_FPrintf( fd, "%s", data );
	FS_Close( fd );
}

void Con_Printf( char *fmt, ... )
{
	va_list argptr;
	char msg[8192];

	g_engdstAddrs.Con_DPrintf( &fmt );
	va_start( argptr, fmt );
	vsnprintf( msg, sizeof(msg), fmt, argptr );
	va_end( argptr );
	msg[sizeof(msg)-1] = 0;
	Sys_Printf( "%s", msg );
	if ( sv_redirected != RD_NONE )
	{
		if ( Q_strlen( msg ) + Q_strlen( outputbuf ) > sizeof(outputbuf) - 1 )
			SV_FlushRedirect();
		strncat( outputbuf, msg, sizeof(outputbuf) - 1 );
		return;
	}

	if ( con_debuglog )
		Con_DebugLog( "qconsole.log", "%s", msg );
}

void Con_SafePrintf( char *fmt, ... )
{
	va_list argptr;
	va_start( argptr, fmt );
	vprintf( fmt, argptr );
	va_end( argptr );
	fflush( stdout );
}

void Con_DPrintf( char *fmt, ... )
{
	va_list argptr;
	g_engdstAddrs.Con_DPrintf( &fmt );
	if ( !developer.value )
		return;
	va_start( argptr, fmt );
	vprintf( fmt, argptr );
	va_end( argptr );
	fflush( stdout );
}
#endif // !HW_ENGINE
