#define USE_BREAKPAD_HANDLER
#include <steam/steam_api.h>
#include "quakedef.h"
#include "FileSystem.h"
#include "iregistry.h"
#include "UtlVector.h"
#include "../common/stricmp.h"

extern IFileSystem *g_pFileSystem;

static CSysModule *g_pFileSystemModule;
CreateInterfaceFn g_FileSystemFactory;

static char s_pBaseDir[512];

CUtlVector<char *> g_fallbackLocalizationFiles;

const char *GetBaseDirectory( void )
{
	return s_pBaseDir;
}

void *GetFileSystemFactory( void )
{
	return (void *)g_FileSystemFactory;
}

static bool FileSystem_LoadDLL( CreateInterfaceFn filesystemFactory )
{
	char *fsmodule = "filesystem_stdio.so";

	if ( filesystemFactory )
		g_FileSystemFactory = filesystemFactory;
	else
	{
		g_pFileSystemModule = Sys_LoadModule( fsmodule );
		if ( !g_pFileSystemModule )
			return false;

		g_FileSystemFactory = Sys_GetFactory( g_pFileSystemModule );
		if ( !g_FileSystemFactory )
			return false;
	}

	g_pFileSystem = (IFileSystem *)g_FileSystemFactory( FILESYSTEM_INTERFACE_VERSION, NULL );
	if ( !g_pFileSystem )
		return false;
	return true;
}

static void FileSystem_UnloadDLL( void )
{
	if ( g_pFileSystemModule )
	{
		Sys_UnloadModule( g_pFileSystemModule );
		g_pFileSystemModule = NULL;
	}
}

bool BEnabledHDAddon( void )
{
	if ( COM_CheckParm( "-nohdmodels" ) )
		return false;
	return registry->ReadInt( "hdmodels", 0 ) > 0;
}

bool BEnableAddonsFolder( void )
{
	if ( COM_CheckParm( "-addons" ) )
		return true;
	return registry->ReadInt( "addons_folder", 0 ) > 0;
}

extern "C" void Host_SetHDModels_f( void )
{
	if ( cls.state == ca_dedicated )
		return;
	if ( Cmd_Argc() != 2 )
		return;

	bool bEnabled = registry->ReadInt( "hdmodels", 0 ) > 0;
	if ( !stricmp( Cmd_Argv( 1 ), "1" ) )
		registry->WriteInt( "hdmodels", 1 );
	else
		registry->WriteInt( "hdmodels", 0 );

	if ( bEnabled != BEnabledHDAddon() )
		COM_SetupDirectories();
}

extern "C" void Host_SetAddonsFolder_f( void )
{
	if ( cls.state == ca_dedicated )
		return;
	if ( Cmd_Argc() != 2 )
		return;

	bool bEnabled = registry->ReadInt( "addons_folder", 0 ) > 0;
	if ( !stricmp( Cmd_Argv( 1 ), "1" ) )
		registry->WriteInt( "addons_folder", 1 );
	else
		registry->WriteInt( "addons_folder", 0 );

	if ( bEnabled != BEnableAddonsFolder() )
		COM_SetupDirectories();
}

void CheckLiblistForFallbackDir( const char *pGameDir, bool bLanguage, const char *pLanguage, bool bLowViolenceBuild )
{
	char szTemp[512];
	bool bSuccess = false;
	snprintf( szTemp, sizeof( szTemp ) - 1, "%s/liblist.gam", pGameDir );
	COM_FixSlashes( szTemp );
	g_pFileSystem->GetLocalCopy( szTemp );

	FileHandle_t hFile;
	if ( !stricmp( com_gamedir, pGameDir ) )
		hFile = FS_Open( "liblist.gam", "rt" );
	else
	{
		snprintf( szTemp, sizeof( szTemp ) - 1, "../%s/liblist.gam", pGameDir );
		COM_FixSlashes( szTemp );
		hFile = FS_Open( szTemp, "rt" );
	}
	if ( hFile )
	{
		char szFallback[128];
		char szLine[512];
		while ( !FS_EndOfFile( hFile ) )
		{
			int outputBufferSize = sizeof( szFallback );
			szLine[0] = 0;
			FS_ReadLine( szLine, sizeof( szLine ) - 1, hFile );
			szLine[sizeof( szLine ) - 1] = 0;
			if ( !strnicmp( szLine, "fallback_dir", 12 ) )
			{
				char *start = strchr( szLine, '"' );
				if ( !start )
					break;
				char *end = strchr( start + 1, '"' );
				if ( !end )
					break;
				int bytesToCopy = end - start - 1;
				if ( bytesToCopy < 0 || bytesToCopy >= outputBufferSize - 1 )
					break;
				if ( bytesToCopy )
				{
					strncpy( szFallback, start + 1, bytesToCopy );
					szFallback[bytesToCopy] = 0;
					bSuccess = true;
					break;
				}
			}
		}

		if ( bSuccess && stricmp( pGameDir, szFallback ) )
		{
			if ( bLowViolenceBuild )
			{
				snprintf( szTemp, sizeof( szTemp ) - 1, "%s/%s_lv", s_pBaseDir, szFallback );
				szTemp[sizeof( szTemp ) - 1] = 0;
				COM_FixSlashes( szTemp );
				g_pFileSystem->AddSearchPathNoWrite( szTemp, "GAME_FALLBACK" );
			}
			if ( BEnableAddonsFolder() )
			{
				snprintf( szTemp, sizeof( szTemp ) - 1, "%s/%s_addon", s_pBaseDir, szFallback );
				szTemp[sizeof( szTemp ) - 1] = 0;
				COM_FixSlashes( szTemp );
				g_pFileSystem->AddSearchPathNoWrite( szTemp, "GAME_FALLBACK" );
			}
			if ( bLanguage && pLanguage )
			{
				snprintf( szTemp, sizeof( szTemp ) - 1, "%s/%s_%s", s_pBaseDir, szFallback, pLanguage );
				szTemp[sizeof( szTemp ) - 1] = 0;
				COM_FixSlashes( szTemp );
				g_pFileSystem->AddSearchPath( szTemp, "GAME_FALLBACK" );

				if ( !COM_CheckParm( "-steam" ) )
				{
					char baseDir[4096];
					Q_strncpy( baseDir, s_pBaseDir, sizeof( baseDir ) - 1 );
					baseDir[sizeof( baseDir ) - 1] = 0;
					char *tempPtr = Q_strstr( baseDir, "\\game" );
					if ( tempPtr )
					{
						*tempPtr = 0;
						snprintf( szTemp, sizeof( szTemp ) - 1, "%s\\localization\\%s_%s", baseDir, szFallback, pLanguage );
						szTemp[sizeof( szTemp ) - 1] = 0;
						COM_FixSlashes( szTemp );
						g_pFileSystem->AddSearchPath( szTemp, "GAME_FALLBACK" );
					}
				}
			}
			if ( BEnabledHDAddon() )
			{
				snprintf( szTemp, sizeof( szTemp ) - 1, "%s/%s_hd", s_pBaseDir, szFallback );
				szTemp[sizeof( szTemp ) - 1] = 0;
				COM_FixSlashes( szTemp );
				g_pFileSystem->AddSearchPathNoWrite( szTemp, "GAME_FALLBACK" );
			}

			snprintf( szTemp, sizeof( szTemp ) - 1, "%s/%s", s_pBaseDir, szFallback );
			szTemp[sizeof( szTemp ) - 1] = 0;
			COM_FixSlashes( szTemp );
			g_pFileSystem->AddSearchPath( szTemp, "GAME_FALLBACK" );
			if ( strcmp( szFallback, "valve" ) )
			{
				const int BufLen = 128;
				char *szFileName = new char[BufLen];
				snprintf( szFileName, BufLen - 1, "Resource/%s_%%language%%.txt", szFallback );
				szFileName[BufLen - 1] = 0;
				g_fallbackLocalizationFiles.AddToTail( szFileName );
				CheckLiblistForFallbackDir( szFallback, bLanguage, pLanguage, bLowViolenceBuild );
			}
		}

		FS_Close( hFile );
	}
}

bool bLowViolenceBuild;

extern "C" int FileSystem_SetGameDirectory( const char *pDefaultDir, const char *pGameDir )
{
	char temp[512];
	bool writeset = false;
	char szBuffer[128];
	szBuffer[0] = 0;

	char language[128];

	g_pFileSystem->RemoveAllSearchPaths();

	language[0] = 0;
	if ( !bLowViolenceBuild && SteamApps() && GetGameAppID() == 70 )
		bLowViolenceBuild = SteamApps()->BIsLowViolence();

	const char *pchLang = SteamApps() ? SteamApps()->GetCurrentGameLanguage() : NULL;
	if ( pchLang )
		strncpy( language, pchLang, sizeof( language ) );
	else
		strncpy( language, "english", sizeof( language ) );

	if ( !g_bIsDedicatedServer && !IsGameSubscribed( pGameDir ) )
		return 0;

	SteamAPI_SetBreakpadAppID( GetGameAppID() );

	bool bEnableHDPack = BEnabledHDAddon();
	bool bLanguage = language[0] && stricmp( language, "english" );

	if ( !pGameDir )
		pGameDir = pDefaultDir;
	if ( pGameDir )
	{
		if ( bLowViolenceBuild )
		{
			snprintf( temp, sizeof( temp ) - 1, "%s/%s_lv", s_pBaseDir, pGameDir );
			temp[sizeof( temp ) - 1] = 0;
			COM_FixSlashes( temp );
			g_pFileSystem->AddSearchPathNoWrite( temp, "GAME" );
		}
		if ( BEnableAddonsFolder() )
		{
			snprintf( temp, sizeof( temp ) - 1, "%s/%s_addon", s_pBaseDir, pGameDir );
			temp[sizeof( temp ) - 1] = 0;
			COM_FixSlashes( temp );
			g_pFileSystem->AddSearchPathNoWrite( temp, "GAME" );
		}
		if ( bLanguage )
		{
			snprintf( temp, sizeof( temp ) - 1, "%s/%s_%s", s_pBaseDir, pGameDir, language );
			temp[sizeof( temp ) - 1] = 0;
			COM_FixSlashes( temp );
			g_pFileSystem->AddSearchPathNoWrite( temp, "GAME" );

			if ( !COM_CheckParm( "-steam" ) )
			{
				char baseDir[4096];
				Q_strncpy( baseDir, s_pBaseDir, sizeof( baseDir ) - 1 );
				baseDir[sizeof( baseDir ) - 1] = 0;
				char *tempPtr = Q_strstr( baseDir, "\\game" );
				if ( tempPtr )
				{
					*tempPtr = 0;
					snprintf( temp, sizeof( temp ) - 1, "%s\\localization\\%s_%s", baseDir, pGameDir, language );
					temp[sizeof( temp ) - 1] = 0;
					COM_FixSlashes( temp );
					g_pFileSystem->AddSearchPathNoWrite( temp, "GAME" );
				}
			}
		}
		if ( bEnableHDPack )
		{
			snprintf( temp, sizeof( temp ) - 1, "%s/%s_hd", s_pBaseDir, pGameDir );
			temp[sizeof( temp ) - 1] = 0;
			COM_FixSlashes( temp );
			g_pFileSystem->AddSearchPathNoWrite( temp, "GAME" );
		}
		snprintf( temp, sizeof( temp ) - 1, "%s/%s", s_pBaseDir, pGameDir );
		temp[sizeof( temp ) - 1] = 0;
		COM_FixSlashes( temp );
		g_pFileSystem->AddSearchPath( temp, "GAME" );
		g_pFileSystem->AddSearchPath( temp, "GAMECONFIG" );

		snprintf( temp, sizeof( temp ) - 1, "%s/%s_downloads", s_pBaseDir, pGameDir );
		temp[sizeof( temp ) - 1] = 0;
		COM_FixSlashes( temp );
		g_pFileSystem->AddSearchPath( temp, "GAMEDOWNLOAD" );

		CheckLiblistForFallbackDir( pGameDir, bLanguage, language, bLowViolenceBuild );
	}

	if ( bLanguage )
	{
		if ( bLowViolenceBuild )
		{
			snprintf( temp, sizeof( temp ) - 1, "%s/%s_lv", s_pBaseDir, pDefaultDir );
			temp[sizeof( temp ) - 1] = 0;
			COM_FixSlashes( temp );
			g_pFileSystem->AddSearchPathNoWrite( temp, "DEFAULTGAME" );
		}
		if ( BEnableAddonsFolder() )
		{
			snprintf( temp, sizeof( temp ) - 1, "%s/%s_addon", s_pBaseDir, pDefaultDir );
			temp[sizeof( temp ) - 1] = 0;
			COM_FixSlashes( temp );
			g_pFileSystem->AddSearchPathNoWrite( temp, "DEFAULTGAME" );
		}
		snprintf( temp, sizeof( temp ) - 1, "%s/%s_%s", s_pBaseDir, pDefaultDir, language );
		temp[sizeof( temp ) - 1] = 0;
		COM_FixSlashes( temp );
		g_pFileSystem->AddSearchPathNoWrite( temp, "DEFAULTGAME" );

		if ( !COM_CheckParm( "-steam" ) )
		{
			char baseDir[4096];
			Q_strncpy( baseDir, s_pBaseDir, sizeof( baseDir ) - 1 );
			baseDir[sizeof( baseDir ) - 1] = 0;
			char *tempPtr = Q_strstr( baseDir, "\\game" );
			if ( tempPtr )
			{
				*tempPtr = 0;
				snprintf( temp, sizeof( temp ) - 1, "%s\\localization\\%s_%s", baseDir, pDefaultDir, language );
				temp[sizeof( temp ) - 1] = 0;
				COM_FixSlashes( temp );
				g_pFileSystem->AddSearchPathNoWrite( temp, "DEFAULTGAME" );
			}
		}
	}

	if ( bEnableHDPack )
	{
		snprintf( temp, sizeof( temp ) - 1, "%s/%s_hd", s_pBaseDir, pDefaultDir );
		temp[sizeof( temp ) - 1] = 0;
		COM_FixSlashes( temp );
		g_pFileSystem->AddSearchPathNoWrite( temp, "DEFAULTGAME" );
	}

	snprintf( temp, sizeof( temp ) - 1, "%s", s_pBaseDir );
	temp[sizeof( temp ) - 1] = 0;
	COM_FixSlashes( temp );
	g_pFileSystem->AddSearchPath( temp, "BASE" );

	snprintf( temp, sizeof( temp ) - 1, "%s/%s", s_pBaseDir, pDefaultDir );
	temp[sizeof( temp ) - 1] = 0;
	COM_FixSlashes( temp );
	g_pFileSystem->AddSearchPathNoWrite( temp, "DEFAULTGAME" );

	snprintf( temp, sizeof( temp ) - 1, "%s/platform", s_pBaseDir );
	temp[sizeof( temp ) - 1] = 0;
	COM_FixSlashes( temp );
	g_pFileSystem->AddSearchPath( temp, "PLATFORM" );
	return 1;
}

extern "C" int FileSystem_AddFallbackGameDir( const char *pGameDir )
{
	char language[128];
	language[0] = 0;
	const char *pchLang = SteamApps() ? SteamApps()->GetCurrentGameLanguage() : NULL;
	if ( pchLang )
		strncpy( language, pchLang, sizeof( language ) );
	else
		strncpy( language, "english", sizeof( language ) );

	if ( language[0] && stricmp( language, "english" ) )
	{
		char temp[4096];
		snprintf( temp, sizeof( temp ), "%s/%s_%s", s_pBaseDir, pGameDir, language );
		temp[sizeof( temp ) - 1] = 0;
		g_pFileSystem->AddSearchPath( temp, "GAME" );
	}
	g_pFileSystem->AddSearchPath( pGameDir, "GAME" );
	return 1;
}

int FileSystem_Init( char *basedir, void *voidfilesystemFactory )
{
	CreateInterfaceFn filesystemFactory = (CreateInterfaceFn)voidfilesystemFactory;
	strcpy( s_pBaseDir, basedir );
	host_parms.basedir = s_pBaseDir;

	if ( !FileSystem_LoadDLL( filesystemFactory ) )
		return 0;
	if ( !COM_SetupDirectories() )
		return 0;
	return 1;
}

void FileSystem_Shutdown( void )
{
	g_pFileSystem->RemoveAllSearchPaths();
	FileSystem_UnloadDLL();
}
