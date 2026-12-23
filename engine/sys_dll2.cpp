#define HL_KEY_COMMANDS

#define USE_BREAKPAD_HANDLER
#include "vgui/VGUI.h"
#include "../common/compiler.h"
#include "SteamCommon.h"
#include <steam/steam_api.h>
#include "port.h"
#include "quakedef.h"
#include "engine_launcher_api.h"
#include "engine_hlds_api.h"
#include "idedicatedexports.h"
#include "iengine.h"
#include "igame.h"
#include "iregistry.h"
#include "traceinit.h"
#include "buildnum.h"
#include <netdb.h>
#include <unistd.h>
#include "../common/stricmp.h"
#ifdef HW_ENGINE
#include "vgui/KeyCode.h"
#include "ivideomode.h"
#include "kbutton.h"
#include <stddef.h>
#include <SDL2/SDL.h>
#include <locale.h>

static_assert( sizeof( SteamNetworkingIdentity ) == 136 && offsetof( SteamNetworkingIdentity, m_eType ) == 0,
	"i386 SteamNetworkingIdentity layout" );
#endif

extern "C"
{
#ifdef HW_ENGINE
	extern void (*VID_FlipScreen)( void );
	extern char *g_pPostRestartCmdLineArgs;
	void Sys_InitFloatTime( void );
	void Sys_ShutdownFloatTime( void );
	void Steam_InitClient( void );
	void Steam_ShutdownClient( void );
	int GL_SetMode( HWND mainwindow, HDC *pmaindc, HGLRC *pbaseRC, int fD3D, const char *pszDriver, const char *pszCmdLine );
	void GL_Shutdown( HWND hwnd, HDC hdc, HGLRC hglrc );
	struct kbutton_s *ClientDLL_FindKey( const char *name );
	char *Key_KeynumToString( int keynum );
	int Key_StringToKeynum( char *str );
	void ClientDLL_ActivateMouse( void );
	void ClientDLL_DeactivateMouse( void );
	void ClientDLL_ClearStates( void );
	const char *Key_BindingForKey( int keynum );
	vgui2::KeyCode GetVGUI2KeyCodeForBind( const char *bind );
#endif
	extern void (*Launcher_ConsolePrintf)( char *, ... );
	extern char *argv[50];
	extern BOOL gHasMMXTechnology;
	extern qboolean g_bMajorMapChange;
	extern qboolean g_bPrintingKeepAliveDots;
}

int FileSystem_Init( char *basedir, void *voidfilesystemFactory );
void FileSystem_Shutdown();

static IDedicatedExports *dedicated;
int (*D_SurfaceCacheForRes)( int, int );

extern "C" const char *GetCurrentSteamAppName( void )
{
	if ( !stricmp( com_gamedir, "cstrike" ) || !stricmp( com_gamedir, "cstrike_beta" ) )
		return "Counter-Strike";
	if ( !stricmp( com_gamedir, "valve" ) )
		return "Half-Life";
	if ( !stricmp( com_gamedir, "ricochet" ) )
		return "Ricochet";
	if ( !stricmp( com_gamedir, "dod" ) )
		return "Day of Defeat";
	if ( !stricmp( com_gamedir, "tfc" ) )
		return "Team Fortress Classic";
	if ( !stricmp( com_gamedir, "dmc" ) )
		return "Deathmatch Classic";
	if ( !stricmp( com_gamedir, "czero" ) )
		return "Condition Zero";
	return "Half-Life";
}

extern "C" void SetRateRegistrySetting( const char *pchRate )
{
	registry->WriteString( "rate", pchRate );
}

extern "C" const char *GetRateRegistrySetting( const char *pchDef )
{
	return registry->ReadString( "rate", pchDef );
}

extern "C" void F( IEngineAPI **api )
{
	*api = (IEngineAPI *)Sys_GetFactoryThis()( VENGINE_LAUNCHER_API_VERSION, NULL );
}

#ifdef HW_ENGINE
HGLRC baseRC;
HDC maindc;

void Sys_VID_FlipScreen( void )
{
#ifdef SW_ENGINE
	videomode->FlipScreen();
#else
	if ( pmainwindow )
		SDL_GL_SwapWindow( (SDL_Window *)*pmainwindow );
#endif

}

int Sys_GetSurfaceCacheSize( int width, int height )
{
	int size, pix, i;
	i = COM_CheckParm( "-surfcachesize" );
	if ( i )
		return atoi( com_argv[i + 1] ) * 1024;
	size = 3 * 1024 * 1024;
	pix = width * height * 2;
	if ( pix > 64000 )
		size += (pix - 64000) * 3;
	return size;
}
#endif

extern "C" void Sys_GetCDKey( char *pszCDKey, int *nLength, int *bDedicated )
{
	char key[65];
	char hostname[4096];
	if ( !gethostname( hostname, sizeof( hostname ) ) )
	{
		struct hostent *hostinfo = gethostbyname( hostname );
		if ( hostinfo && hostinfo->h_length == 4 && hostinfo->h_addr )
		{
			snprintf( key, sizeof( key ), "%u.%u.%u.%u",
				(byte)hostinfo->h_addr[0], (byte)hostinfo->h_addr[1],
				(byte)hostinfo->h_addr[2], (byte)hostinfo->h_addr[3] );
		}
		else
		{
			// In the dedicated build the fallback processes the hostname without CRC32_Init.
			CRC32_t crc;
			CRC32_ProcessBuffer( &crc, hostname, strlen( hostname ) );
			snprintf( key, sizeof( key ), "%u", crc );
		}
	}
	else
	{
		int val = RandomLong( 0, 0x7fffffff );
		snprintf( key, sizeof( key ), "%u", val );
	}

	key[sizeof( key ) - 1] = 0;
	strcpy( pszCDKey, key );
	if ( nLength )
		*nLength = strlen( key );
	if ( bDedicated )
		*bDedicated = 0;
}

void Legacy_ErrorMessage( int nLevel, const char *pszErrorMessage )
{
}

void Legacy_Sys_Printf( char *fmt, ... )
{
	va_list argptr;
	char text[1024];
	va_start( argptr, fmt );
	vsnprintf( text, sizeof( text ), fmt, argptr );
	va_end( argptr );
	if ( dedicated )
		dedicated->Sys_Printf( text );
}

void Legacy_MP3subsys_Suspend_Audio() {}
void Legacy_MP3subsys_Resume_Audio() {}

void Sys_SetupLegacyAPIs( void )
{
#ifdef HW_ENGINE
	VID_FlipScreen = Sys_VID_FlipScreen;
	D_SurfaceCacheForRes = Sys_GetSurfaceCacheSize;
#endif
	Launcher_ConsolePrintf = Legacy_Sys_Printf;
}

qboolean g_bIsWin95;
qboolean g_bIsWin98;

int Sys_IsWin95( void )
{
	return g_bIsWin95;
}

int Sys_IsWin98( void )
{
	return g_bIsWin98;
}

void Sys_CheckOSVersion() {}

void Sys_Init()
{
#ifdef HW_ENGINE
	Sys_InitFloatTime();
#endif
}

void Sys_Shutdown()
{
#ifdef HW_ENGINE
	Sys_ShutdownFloatTime();
	Steam_ShutdownClient();
#ifndef SW_ENGINE
	GL_Shutdown( *pmainwindow, maindc, baseRC );
#endif
#endif
}

static char *const empty_string = "";

void Sys_InitArgv( char *lpCmdLine )
{
	host_parms.argc = 1;
	argv[0] = empty_string;
	while ( *lpCmdLine && host_parms.argc < 50 )
	{
		while ( *lpCmdLine && ( *lpCmdLine <= ' ' || *lpCmdLine > '~' ) )
			lpCmdLine++;
		if ( *lpCmdLine )
		{
			argv[host_parms.argc++] = lpCmdLine;
			while ( *lpCmdLine > ' ' && *lpCmdLine <= '~' )
				lpCmdLine++;
			if ( *lpCmdLine )
				*lpCmdLine++ = 0;
		}
	}
	host_parms.argv = argv;
	COM_InitArgv( host_parms.argc, host_parms.argv );
	host_parms.argc = com_argc;
	host_parms.argv = com_argv;
}

void Sys_ShutdownArgv() {}

#define MINIMUM_MEMORY (14*1024*1024)
#define MAXIMUM_MEMORY (128*1024*1024)

// The dedicated i386 engine has separate stores for the default heap
// and the upper limit. Preserve both under Scout's GCC 5.4 build.
#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ == 5 && __GNUC_MINOR__ == 4 && defined(__i386__)
HLSDK_GCC_OPTIMIZE("no-tree-dce", "no-gcse")
#endif
void Sys_InitMemory( void )
{
	int i;
	bool bDidDefault;

	i = COM_CheckParm( "-heapsize" );
	if ( i && i < com_argc - 1 )
		host_parms.memsize = atoi( com_argv[i+1] ) * 1024;

	bDidDefault = false;
	if ( host_parms.memsize < MINIMUM_MEMORY )
	{
		uint64_t nPhysMemBytes = 0;
		nPhysMemBytes = (uint64_t)sysconf( _SC_PHYS_PAGES ) * sysconf( _SC_PAGESIZE );
		if ( nPhysMemBytes && nPhysMemBytes < 15 * 1024 * 1024 )
			Sys_Error( "Available memory less than 15MB!!! %i\n", host_parms.memsize );

		if ( !nPhysMemBytes || nPhysMemBytes >= (1ULL << 31) )
		{
			host_parms.memsize = MAXIMUM_MEMORY;
		}
		else
		{
			host_parms.memsize = nPhysMemBytes >> 1;
		}
	}

	if ( host_parms.memsize < MINIMUM_MEMORY )
		host_parms.memsize = MINIMUM_MEMORY;
	if ( host_parms.memsize > MAXIMUM_MEMORY )
		host_parms.memsize = MAXIMUM_MEMORY;
	if ( COM_CheckParm( "-minmemory" ) )
		host_parms.memsize = MINIMUM_MEMORY;

	host_parms.membase = malloc( host_parms.memsize );
	if ( !host_parms.membase )
		Sys_Error( "Unable to allocate %.2f MB\n", host_parms.memsize / (1024.0 * 1024.0) );
}

void Sys_ShutdownMemory( void )
{
	free( host_parms.membase );
	host_parms.membase = NULL;
	host_parms.memsize = 0;
}

HINSTANCE g_hinstOpenGlEarly;

void Sys_InitLauncherInterface( void )
{
	gHasMMXTechnology = true;
	Sys_SetupLegacyAPIs();
}

void Sys_ShutdownLauncherInterface() {}

void Sys_InitAuthentication( void )
{
	Sys_Printf( "STEAM Auth Server\r\n" );
}

void Sys_ShutdownAuthentication() {}

static double g_flLastSteamProgressUpdateTime;

void Sys_ShowProgressTicks( char *specialProgressMsg )
{
	static int32 numTics;
	static bool recursionGuard;
	if ( recursionGuard )
		return;
	recursionGuard = true;
	if ( !COM_CheckParm( "-steam" ) )
	{
		recursionGuard = false;
		return;
	}

	double currentTime = Sys_FloatTime();
	if ( currentTime < g_flLastSteamProgressUpdateTime + 2.0 )
	{
		recursionGuard = false;
		return;
	}

	g_flLastSteamProgressUpdateTime = currentTime;
	numTics++;
	if ( g_bIsDedicatedServer )
	{
		if ( g_bMajorMapChange )
		{
			g_bPrintingKeepAliveDots = true;
			Sys_Printf( "." );
		}
	}
	else
	{
		char msg[128];
		strcpy( msg, "Updating game resources" );
		int numTicsToPrint = numTics % 5 + 1;
		for ( int i = 0; i < numTicsToPrint; i++ )
			strcat( msg, "." );
		SetLoadingProgressBarStatusText( msg );
	}
	recursionGuard = false;
}

int Sys_InitGame( char *lpOrgCmdLine, char *pBaseDir, void *pwnd, int bIsDedicated )
{
	host_initialized = false;
#ifdef HW_ENGINE
	if ( !bIsDedicated )
	{
		pmainwindow = (HWND *)pwnd;
		videomode->UpdateWindowPosition();
	}
#endif
	g_bIsDedicatedServer = (qboolean)bIsDedicated;
	if ( COM_CheckParm( "-dev" ) )
		developer.value = 1.0;

	memset( &gmodinfo, 0, sizeof( gmodinfo ) );
	SV_ResetModInfo();
	TRACEINIT( Sys_Init(), Sys_Shutdown() );
	FS_LogLevelLoadStarted( "Launcher" );
	SeedRandomNumberGenerator();

	TRACEINIT( Sys_InitMemory(), Sys_ShutdownMemory() );
	TRACEINIT( Sys_InitLauncherInterface(), Sys_ShutdownLauncherInterface() );
#if defined(HW_ENGINE) && !defined(SW_ENGINE)
	bool gD3DMode = false;
	if ( !GL_SetMode( *pmainwindow, &maindc, &baseRC, gD3DMode, "opengl32.dll", lpOrgCmdLine ) )
		return 0;
#endif
	TRACEINIT( Host_Init( &host_parms ), Host_Shutdown() );
	if ( !host_initialized )
		return 0;

	TRACEINIT( Sys_InitAuthentication(), Sys_ShutdownAuthentication() );
	if ( g_bIsDedicatedServer )
	{
		Host_InitializeGameDLL();
		NET_Config( true );
	}
#ifdef HW_ENGINE
	else
		ClientDLL_ActivateMouse();

	const char en_US[] = "en_US.UTF-8";
	const char *CurrentLocale = setlocale( LC_ALL, NULL );
	if ( !CurrentLocale )
		CurrentLocale = "c";
	if ( stricmp( CurrentLocale, en_US ) )
	{
		char MessageText[512];
		snprintf( MessageText, sizeof( MessageText ),
			"SetLocale('%s') failed. Using '%s'.\nYou may have limited glyph support.\nPlease install '%s' locale.",
			en_US, CurrentLocale, en_US );
		SDL_ShowSimpleMessageBox( 0, "Warning", MessageText, (SDL_Window *)*pmainwindow );
	}
#endif
	return 1;
}

void Sys_ShutdownGame( void )
{
#ifdef HW_ENGINE
	if ( !g_bIsDedicatedServer )
		ClientDLL_DeactivateMouse();
#endif
	TRACESHUTDOWN( Host_Shutdown() );
	if ( g_bIsDedicatedServer )
		NET_Config( false );
	TRACESHUTDOWN( Sys_ShutdownLauncherInterface() );
	TRACESHUTDOWN( Sys_ShutdownAuthentication() );
	TRACESHUTDOWN( Sys_ShutdownMemory() );
	TRACESHUTDOWN( Sys_Shutdown() );
}

void ClearIOStates( void )
{
#ifdef HW_ENGINE
	int i;
	for ( i = 0; i < 256; i++ )
		Key_Event( i, false );
	Key_ClearStates();
	ClientDLL_ClearStates();
#endif
}

#ifdef HW_ENGINE
int RunListenServer( void *instance, char *basedir, char *cmdline, char *postRestartCmdLineArgs,
	CreateInterfaceFn launcherFactory, CreateInterfaceFn filesystemFactory )
{
	int result = ENGINE_RESULT_NONE;
	static char OrigCmd[1024];

	g_pPostRestartCmdLineArgs = postRestartCmdLineArgs;
	Q_strncpy_s( OrigCmd, cmdline, sizeof( OrigCmd ) );
	TRACEINIT( Sys_InitArgv( OrigCmd ), Sys_ShutdownArgv() );
	eng->SetQuitting( IEngine::QUIT_NOTQUITTING );
	registry->Init();
	Steam_InitClient();

	TraceInit( "FileSystem_Init(basedir, (void *)filesystemFactory)", "FileSystem_Shutdown()" );
	if ( !FileSystem_Init( basedir, (void *)filesystemFactory ) )
		return ENGINE_RESULT_NONE;

	VideoMode_Create();
	registry->WriteInt( "CrashInitializingVideoMode", 1 );

	if ( videomode->Init( instance ) )
	{
		registry->WriteInt( "CrashInitializingVideoMode", 0 );
		if ( game->Init( instance ) )
		{
			if ( eng->Load( false, basedir, cmdline ) )
			{
				videomode->PlayStartupSequence();
				while ( true )
				{
					game->SleepUntilInput( 0 );
					if ( eng->GetQuitting() )
					{
						result = eng->GetQuitting() == IEngine::QUIT_TODESKTOP ?
							ENGINE_RESULT_NONE : ENGINE_RESULT_RESTART;
						break;
					}
					eng->Frame();
				}
				eng->Unload();
			}
			else
				result = ENGINE_RESULT_UNSUPPORTEDVIDEO;
			game->Shutdown();
		}
		videomode->Shutdown();
	}
	else
		result = ENGINE_RESULT_UNSUPPORTEDVIDEO;

	TRACESHUTDOWN( FileSystem_Shutdown() );
	registry->Shutdown();
	TRACESHUTDOWN( Sys_ShutdownArgv() );
	return result;
}
#endif

class CEngineAPI : public IEngineAPI
{
public:
	virtual int Run( void *instance, char *basedir, char *cmdline, char *postRestartCmdLineArgs,
		CreateInterfaceFn launcherFactory, CreateInterfaceFn filesystemFactory );
};

int CEngineAPI::Run( void *instance, char *basedir, char *cmdline, char *postRestartCmdLineArgs, CreateInterfaceFn launcherFactory, CreateInterfaceFn filesystemFactory )
{
#ifdef HW_ENGINE
	if ( !strstr( cmdline, "-nobreakpad" ) )
		SteamAPI_UseBreakpadCrashHandler( va( "%d", build_number() ), ENGINE_BUILD_DATE, ENGINE_BUILD_TIME, false, NULL, NULL );
	return RunListenServer( instance, basedir, cmdline, postRestartCmdLineArgs, launcherFactory, filesystemFactory );
#else
	return 0;
#endif
}

EXPOSE_SINGLE_INTERFACE( CEngineAPI, IEngineAPI, VENGINE_LAUNCHER_API_VERSION );

class CDedicatedServerAPI : public IDedicatedServerAPI
{
public:
	virtual bool Init( char *basedir, char *cmdline, CreateInterfaceFn launcherFactory, CreateInterfaceFn filesystemFactory );
	virtual int Shutdown();
	virtual bool RunFrame();
	virtual void AddConsoleText( char *text );
	virtual void UpdateStatus( float *fps, int *nActive, int *nMaxPlayers, char *pszMap );

private:
	char m_OrigCmd[1024];
};

char *szCommonPreloads = "multiplayer_preloads";
char *szReslistsBaseDir = "reslists";
char *szReslistsExt = ".lst";

int BuildMapCycleListHints( char **hints )
{
	char szMap[262];
	unsigned int length;
	char *pFileList;
	char szMod[260];
	char cszMapCycleTxtFile[260];
	FileHandle_t pFile;

	COM_FileBase( com_gamedir, szMod );
	snprintf( cszMapCycleTxtFile, sizeof( cszMapCycleTxtFile ), "%s/%s", szMod, mapcyclefile.string );
	pFile = FS_Open( cszMapCycleTxtFile, "rb" );
	if ( !pFile )
	{
		Con_Printf( "Unable to open %s\n", cszMapCycleTxtFile );
		return 0;
	}

	snprintf( szMap, sizeof( szMap ), "%s\\%s\\%s%s\r\n", szReslistsBaseDir, GetCurrentSteamAppName(), szCommonPreloads, szReslistsExt );
	*hints = (char *)malloc( strlen( szMap ) + 1 );
	if ( !*hints )
	{
		Con_Printf( "Unable to allocate memory for map cycle hints list" );
		return 0;
	}

	strcpy( *hints, szMap );
	length = FS_Size( pFile );
	if ( length )
	{
		pFileList = (char *)malloc( length );
		if ( pFileList )
		{
			if ( FS_Read( pFileList, length, 1, pFile ) == 1 )
			{
				while ( 1 )
				{
					pFileList = COM_Parse( pFileList );
					if ( !com_token[0] )
						break;

					strncpy( szMap, com_token, sizeof( szMap ) - 1 );
					szMap[sizeof( szMap ) - 1] = 0;
					if ( COM_TokenWaiting( pFileList ) )
						pFileList = COM_Parse( pFileList );

					char mapLine[262];
					snprintf( mapLine, sizeof( mapLine ), "%s\\%s\\%s%s\r\n", szReslistsBaseDir, GetCurrentSteamAppName(), szMap, szReslistsExt );
					*hints = (char *)realloc( *hints, strlen( *hints ) + strlen( mapLine ) + 2 );
					if ( !*hints )
					{
						Con_Printf( "Unable to reallocate memory for map cycle hints list" );
						return 0;
					}
					strcat( *hints, mapLine );
				}
			}
			free( pFileList );
		}
	}
	FS_Close( pFile );

	snprintf( szMap, sizeof( szMap ), "%s\\%s\\mp_maps.txt\r\n", szReslistsBaseDir, GetCurrentSteamAppName() );
	*hints = (char *)realloc( *hints, strlen( *hints ) + strlen( szMap ) + 2 );
	strcat( *hints, szMap );
	return 1;
}

bool CDedicatedServerAPI::Init( char *basedir, char *cmdline, CreateInterfaceFn launcherFactory, CreateInterfaceFn filesystemFactory )
{
	dedicated = (IDedicatedExports *)launcherFactory( VENGINE_DEDICATEDEXPORTS_API_VERSION, NULL );
	if ( !dedicated )
		return false;

	strcpy( m_OrigCmd, cmdline );
	if ( !strstr( cmdline, "-nobreakpad" ) )
		SteamAPI_UseBreakpadCrashHandler( va( "%d", build_number() ), ENGINE_BUILD_DATE, ENGINE_BUILD_TIME, false, NULL, NULL );

	TRACEINIT( Sys_InitArgv( m_OrigCmd ), Sys_ShutdownArgv() );
	eng->SetQuitting( IEngine::QUIT_NOTQUITTING );
	registry->Init();
	g_bIsDedicatedServer = true;

	TraceInit( "FileSystem_Init(basedir, (void *)filesystemFactory)", "FileSystem_Shutdown()" );
	if ( !FileSystem_Init( basedir, (void *)filesystemFactory ) )
		return false;
	if ( !game->Init( NULL ) )
		return false;
	if ( eng->Load( true, basedir, cmdline ) )
	{
		char szCommand[256];
		snprintf( szCommand, sizeof( szCommand ) - 1, "exec %s\n", servercfgfile.string );
		szCommand[sizeof( szCommand ) - 1] = 0;
		Cbuf_InsertText( szCommand );
		return true;
	}
	return false;
}

int CDedicatedServerAPI::Shutdown( void )
{
	eng->Unload();
	game->Shutdown();

	TRACESHUTDOWN( FileSystem_Shutdown() );
	registry->Shutdown();
	TRACESHUTDOWN( Sys_ShutdownArgv() );
	dedicated = NULL;
	return giActive;
}

bool CDedicatedServerAPI::RunFrame( void )
{
	if ( eng->GetQuitting() )
		return false;

	eng->Frame();
	return true;
}

void CDedicatedServerAPI::AddConsoleText( char *text )
{
	Cbuf_AddText( text );
}

void CDedicatedServerAPI::UpdateStatus( float *fps, int *nActive, int *nMaxPlayers, char *pszMap )
{
	Host_GetHostInfo( fps, nActive, NULL, nMaxPlayers, pszMap );
}

EXPOSE_SINGLE_INTERFACE( CDedicatedServerAPI, IDedicatedServerAPI, VENGINE_HLDS_API_VERSION );

#ifdef HW_ENGINE
#include "igameuifuncs.h"

class CGameUIFuncs : public IGameUIFuncs
{
public:
	virtual bool IsKeyDown( const char *keyname, bool &isdown )
	{
		kbutton_t *key = ClientDLL_FindKey( keyname );
		if ( !key )
			return false;
		isdown = key->state & 1;
		return true;
	}

	virtual const char *Key_NameForKey( int keynum )
	{
		return Key_KeynumToString( keynum );
	}

	virtual const char *Key_BindingForKey( int keynum )
	{
		return ::Key_BindingForKey( keynum );
	}

	virtual vgui2::KeyCode GetVGUI2KeyCodeForBind( const char *bind )
	{
		return ::GetVGUI2KeyCodeForBind( bind );
	}

	virtual void GetVideoModes( vmode_s **liststart, int *count )
	{
		VideoMode_GetVideoModes( liststart, count );
	}

	virtual void GetCurrentVideoMode( int *wide, int *tall, int *bpp )
	{
		VideoMode_GetCurrentVideoMode( wide, tall, bpp );
	}

	virtual void GetCurrentRenderer( char *name, int namelen, int *windowed, int *hdmodels, int *addons_folder )
	{
		VideoMode_GetCurrentRenderer( name, namelen, windowed, hdmodels, addons_folder );
	}

	virtual bool IsConnectedToVACSecureServer( void )
	{
		if ( cls.state != ca_connected && cls.state != ca_active )
			return false;
		return cls.isVAC2Secure != 0;
	}

	virtual int Key_KeyStringToKeyNum( const char *pchKey )
	{
		return Key_StringToKeynum( (char *)pchKey );
	}
};

EXPOSE_SINGLE_INTERFACE( CGameUIFuncs, IGameUIFuncs, "VENGINE_GAMEUIFUNCS_VERSION001" );
#endif
