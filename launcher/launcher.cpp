// Linux launcher for the shared filesystem and rendering engines.
#include <steam/steamtypes.h>
#include "engine_launcher_api.h"
#include "FileSystem.h"
#include "icommandline.h"
#include "iregistry.h"

#include <limits.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

IFileSystem *g_pFileSystem;
char g_szEXEName[PATH_MAX];
char com_gamedir[260];
char szBaseDir[PATH_MAX];

char *UTIL_GetBaseDir( void )
{
	return szBaseDir;
}

void SetEngineDLL( const char **ppEngineDLL )
{
	*ppEngineDLL = "hw.so";

	const char *regentry = registry->ReadString( "EngineDLL", "hw.so" );
	if ( !stricmp( regentry, "hw.so" ) )
	{
		*ppEngineDLL = "hw.so";
	}
	else if ( !stricmp( regentry, "sw.so" ) )
	{
		*ppEngineDLL = "sw.so";
	}

	if ( cmdline->CheckParm( "-soft" ) ||
	     cmdline->CheckParm( "-software" ) )
	{
		*ppEngineDLL = "sw.so";
	}
	else if ( cmdline->CheckParm( "-gl" ) ||
	          cmdline->CheckParm( "-d3d" ) )
	{
		*ppEngineDLL = "hw.so";
	}

	registry->WriteString( "EngineDLL", *ppEngineDLL );
}

bool OnVideoModeFailed( void )
{
	fprintf( stderr, "The specified video mode is not supported.\nThe game will now exit.\n" );
	return false;
}

int Sys_GetExecutableName( char *out, int len )
{
	strncpy( out, g_szEXEName, len );
	return 1;
}

CSysModule *LoadFilesystemModule( const char *exename, bool bRunningSteam )
{
	CSysModule *filesystemModule;
	const char *filesystemModuleName = "filesystem_stdio.so";

	filesystemModule = Sys_LoadModule( filesystemModuleName );
	if ( !filesystemModule )
	{
		fprintf( stderr, "Failed to load filesystem library, exiting...\n" );
	}
	return filesystemModule;
}

int main( int argc, const char **argv )
{
	const char en_US[] = "en_US.UTF-8";

	setenv( "LC_ALL", en_US, 1 );
	setlocale( LC_ALL, en_US );

	const char *CurrentLocale = setlocale( LC_ALL, NULL );
	if ( stricmp( CurrentLocale, en_US ) )
	{
		fprintf( stderr, "WARNING: setlocale('%s') failed, using locale:'%s'. International characters may not work.\n", en_US, CurrentLocale );
	}

	void *hInstance = NULL;
	snprintf( g_szEXEName, sizeof( g_szEXEName ), "%s", argv[0] );
	snprintf( szBaseDir, sizeof( szBaseDir ), "%s", argv[0] );
	char *szFirstSep = strrchr( szBaseDir, '/' );
	if ( szFirstSep )
		*szFirstSep = 0;

	const char *enginedll;
	cmdline->CreateCmdLine( argc, argv );
	bool bRunningSteam = cmdline->CheckParm( "-steam" ) != NULL;

	char exename[256];
	Sys_GetExecutableName( exename, sizeof( exename ) );

	// The original expects a path containing a slash and a four-character
	// suffix on a renamed launcher. Keep these assumptions for fidelity.
	char *mod = strrchr( exename, '/' );
	const char *hl_binary_name = "hl_linux";
	mod++;
	if ( stricmp( hl_binary_name, mod ) )
	{
		const char *game = cmdline->CheckParm( "-game" );
		if ( !game )
		{
			mod[strlen( mod ) - 4] = 0;
			cmdline->AppendParm( "-game", mod );
		}
	}

	const char *game = cmdline->CheckParm( "-game" );
	if ( game )
		strncpy( com_gamedir, game, sizeof( com_gamedir ) );
	else
		strcpy( com_gamedir, "valve" );

	bool restart = true;
	while ( restart )
	{
		restart = false;
		CSysModule *filesystemModule = LoadFilesystemModule( exename, bRunningSteam );
		if ( !filesystemModule )
			break;

		g_pFileSystem = (IFileSystem *)Sys_GetFactory( filesystemModule )( FILESYSTEM_INTERFACE_VERSION, NULL );
		g_pFileSystem->Mount();
		g_pFileSystem->AddSearchPath( UTIL_GetBaseDir(), "ROOT" );

		int engineResult = ENGINE_RESULT_NONE;
		static char szNewCommandParams[2048];
		szNewCommandParams[0] = 0;

		SetEngineDLL( &enginedll );
		CSysModule *engineModule = Sys_LoadModule( enginedll );
		if ( engineModule )
		{
			CreateInterfaceFn engineFactory = Sys_GetFactory( engineModule );
			if ( engineFactory )
			{
				IEngineAPI *engineAPI = (IEngineAPI *)engineFactory( VENGINE_LAUNCHER_API_VERSION, NULL );
				if ( engineAPI )
				{
					engineResult = engineAPI->Run( hInstance, UTIL_GetBaseDir(),
						(char *)cmdline->GetCmdLine(), szNewCommandParams,
						Sys_GetFactoryThis(), Sys_GetFactory( filesystemModule ) );
				}
			}
			Sys_UnloadModule( engineModule );
		}
		else
		{
			fprintf( stderr, "Could not load %s.\nPlease try again at a later time.", enginedll );
		}

		switch ( engineResult )
		{
		case ENGINE_RESULT_RESTART:
			restart = true;
			break;
		case ENGINE_RESULT_UNSUPPORTEDVIDEO:
			restart = OnVideoModeFailed();
			break;
		}

		if ( restart )
		{
			void *engine = dlopen( enginedll, RTLD_NOLOAD );
			int maxref = 0;
			while ( engine && maxref < 10 )
			{
				dlclose( engine );
				engine = dlopen( enginedll, RTLD_NOLOAD );
				maxref++;
			}
			if ( engine )
			{
				fprintf( stderr, "Failed to unload engine on exit (%s).", enginedll );
			}
		}

		cmdline->RemoveParm( "-sw" );
		cmdline->RemoveParm( "-startwindowed" );
		cmdline->RemoveParm( "-windowed" );
		cmdline->RemoveParm( "-window" );
		cmdline->RemoveParm( "-full" );
		cmdline->RemoveParm( "-fullscreen" );

		cmdline->RemoveParm( "-soft" );
		cmdline->RemoveParm( "-software" );
		cmdline->RemoveParm( "-gl" );
		cmdline->RemoveParm( "-d3d" );
		cmdline->RemoveParm( "-w" );
		cmdline->RemoveParm( "-width" );
		cmdline->RemoveParm( "-h" );
		cmdline->RemoveParm( "-height" );
		cmdline->RemoveParm( "+connect" );

		cmdline->SetParm( "-novid", 0 );

		if ( strstr( szNewCommandParams, "-game" ) )
		{
			cmdline->RemoveParm( "-game" );
		}

		if ( strstr( szNewCommandParams, "+load" ) )
		{
			cmdline->RemoveParm( "+load" );
		}

		cmdline->AppendParm( szNewCommandParams, NULL );

		g_pFileSystem->Unmount();
		Sys_UnloadModule( filesystemModule );
	}

	return 0;
}
