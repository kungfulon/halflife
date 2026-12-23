#include "../common/compiler.h"
#include "VGuiSystemModuleLoader.h"
#include "IVGuiModule.h"
#include "Taskbar.h"
#include "vgui_controls/Controls.h"
#include "vgui/IVGui.h"
#include "vgui/ILocalize.h"
#include "vgui/KeyValues.h"
#include "FileSystem.h"
#include <string.h>
#include "../common/stricmp.h"
#include HLSDK_ALLOCA_HEADER

using namespace vgui2;

CVGuiSystemModuleLoader g_VModuleLoader;

EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CVGuiSystemModuleLoader, IVGuiModuleLoader, "VGuiModuleLoader003", g_VModuleLoader );

CVGuiSystemModuleLoader::CVGuiSystemModuleLoader()
{
	m_bModulesInitialized = false;
	m_bPlatformShouldRestartAfterExit = false;
	m_pPlatformModuleData = NULL;
}

CVGuiSystemModuleLoader::~CVGuiSystemModuleLoader()
{
}

bool CVGuiSystemModuleLoader::IsPlatformReady()
{
	return m_bModulesInitialized;
}

bool CVGuiSystemModuleLoader::InitializeAllModules( CreateInterfaceFn *factorylist, int factorycount )
{
	bool bSuccess = true;
	int i;
	for ( i = 0; i < m_Modules.Count(); ++i )
	{
		if ( !m_Modules[i].moduleInterface->Initialize( factorylist, factorycount ) )
		{
			ivgui()->DPrintf2( "Platform Error: module failed to initialize\n" );
			bSuccess = false;
		}
	}
	CreateInterfaceFn *moduleFactories = (CreateInterfaceFn *)HLSDK_ALLOCA( sizeof( CreateInterfaceFn ) * ( factorycount + m_Modules.Count() ) );
	for ( i = 0; i < factorycount; ++i ) moduleFactories[i] = factorylist[i];
	for ( i = 0; i < m_Modules.Count(); ++i ) moduleFactories[factorycount + i] = Sys_GetFactory( m_Modules[i].module );
	for ( i = 0; i < m_Modules.Count(); ++i )
	{
		if ( !m_Modules[i].moduleInterface->PostInitialize( moduleFactories, factorycount + m_Modules.Count() ) )
		{
			ivgui()->DPrintf2( "Platform Error: module failed to initialize\n" );
			bSuccess = false;
		}
		m_Modules[i].moduleInterface->SetParent( g_pTaskbar->GetVPanel() );
		g_pTaskbar->AddTask( m_Modules[i].moduleInterface->GetPanel() );
	}
	m_bModulesInitialized = true;
	return bSuccess;
}

bool CVGuiSystemModuleLoader::LoadPlatformModules( CreateInterfaceFn *factorylist, int factorycount, bool useSteamModules )
{
	bool bSuccess = true;
	KeyValues *kv = new KeyValues( "Platform" );
	if ( !kv->LoadFromFile( filesystem(), "steam/games/PlatformMenu.vdf", "PLATFORM" ) )
	{
		kv->deleteThis();
		return false;
	}
	KeyValues *menuKeys = kv->FindKey( "Menu", true );
	for ( KeyValues *it = menuKeys->GetFirstSubKey(); it; it = it->GetNextKey() )
	{
		if ( !useSteamModules && it->GetInt( "SteamApp", 0 ) ) continue;
		const char *pchInterface = it->GetString( "interface", "" );
		if ( !stricmp( pchInterface, "VGuiModuleTracker001" ) ) continue;
		const char *dllWinPath = it->GetString( "dll", "" );
		char dllPath[512];
		strncpy( dllPath, dllWinPath, sizeof( dllPath ) );
		char *szLastDot = strrchr( dllPath, '.' );
		if ( szLastDot ) *szLastDot = 0;
		const char *szExt = "_linux.so";
		strcat( dllPath, szExt );
		char szDir[512];
		if ( !filesystem()->GetLocalPath( dllPath, szDir, sizeof( szDir ) ) )
		{
			ivgui()->DPrintf2( "Platform Error: couldn't find %s, not loading\n", it->GetString( "dll", "" ) );
			bSuccess = false;
			continue;
		}
		filesystem()->GetLocalCopy( szDir );
		CSysModule *mod = Sys_LoadModule( szDir );
		if ( !mod )
		{
			ivgui()->DPrintf2( "Platform Error: bad module '%s', not loading\n", it->GetString( "dll", "" ) );
			bSuccess = false;
			continue;
		}
		IVGuiModule *moduleInterface = (IVGuiModule *)Sys_GetFactory( mod )( pchInterface, NULL );
		if ( !moduleInterface )
		{
			ivgui()->DPrintf2( "Platform Error: module version ('%s, %s) invalid, not loading\n",
				it->GetString( "dll", "" ), it->GetString( "interface", "" ) );
			bSuccess = false;
			continue;
		}
		int newIndex = m_Modules.AddToTail();
		m_Modules[newIndex].module = mod;
		m_Modules[newIndex].moduleInterface = moduleInterface;
		m_Modules[newIndex].data = it;
	}
	m_pPlatformModuleData = kv;
	bSuccess &= InitializeAllModules( factorylist, factorycount );
	return bSuccess;
}

void CVGuiSystemModuleLoader::ShutdownPlatformModules()
{
	static bool runningFunction = false;
	if ( runningFunction ) return;
	runningFunction = true;
	DeactivatePlatformModules();
	int i;
	for ( i = 0; i < m_Modules.Count(); ++i )
	{
		ivgui()->PostMessage( m_Modules[i].moduleInterface->GetPanel(), new KeyValues( "Command", "command", "Quit" ), 0, 0.0f );
	}
	for ( i = 0; i < m_Modules.Count(); ++i ) m_Modules[i].moduleInterface->Shutdown();
	runningFunction = false;
}

void CVGuiSystemModuleLoader::DeactivatePlatformModules()
{
	for ( int i = 0; i < m_Modules.Count(); ++i ) m_Modules[i].moduleInterface->Deactivate();
}

void CVGuiSystemModuleLoader::ReactivatePlatformModules()
{
	for ( int i = 0; i < m_Modules.Count(); ++i ) m_Modules[i].moduleInterface->Reactivate();
}

void CVGuiSystemModuleLoader::UnloadPlatformModules()
{
	for ( int i = 0; i < m_Modules.Count(); ++i ) Sys_UnloadModule( m_Modules[i].module );
	m_Modules.RemoveAll();
	if ( m_pPlatformModuleData )
	{
		m_pPlatformModuleData->deleteThis();
		m_pPlatformModuleData = NULL;
	}
}

void CVGuiSystemModuleLoader::RunFrame()
{
	for ( int i = 0; i < m_Modules.Count(); ++i ) m_Modules[i].moduleInterface->RunFrame();
}

int CVGuiSystemModuleLoader::GetModuleCount()
{
	return m_Modules.Size();
}

const char *CVGuiSystemModuleLoader::GetModuleLabel( int moduleIndex )
{
	return m_Modules[moduleIndex].data->GetString( "MenuName", "< unknown >" );
}

bool CVGuiSystemModuleLoader::IsModuleHidden( int moduleIndex )
{
	return m_Modules[moduleIndex].data->GetInt( "Hidden", 0 ) != 0;
}

bool CVGuiSystemModuleLoader::ActivateModule( int moduleIndex )
{
	if ( !m_Modules.IsValidIndex( moduleIndex ) ) return false;
	m_Modules[moduleIndex].moduleInterface->Activate();
	if ( g_pTaskbar )
	{
		wchar_t *wTitle = localize()->Find( m_Modules[moduleIndex].data->GetName() );
		wchar_t w_szTitle[1024];
		if ( !wTitle )
		{
			localize()->ConvertANSIToUnicode( m_Modules[moduleIndex].data->GetName(), w_szTitle, sizeof( w_szTitle ) );
			wTitle = w_szTitle;
		}
		g_pTaskbar->SetTitle( m_Modules[moduleIndex].moduleInterface->GetPanel(), wTitle );
	}
	return true;
}

bool CVGuiSystemModuleLoader::ActivateModule( const char *moduleName )
{
	for ( int i = 0; i < GetModuleCount(); ++i )
	{
		if ( !stricmp( GetModuleLabel( i ), moduleName ) ||
			!stricmp( m_Modules[i].data->GetName(), moduleName ) )
		{
			ActivateModule( i );
			return true;
		}
	}
	return false;
}

CreateInterfaceFn CVGuiSystemModuleLoader::GetModuleFactory( int moduleIndex )
{
	return Sys_GetFactory( m_Modules[moduleIndex].module );
}

void CVGuiSystemModuleLoader::PostMessageToAllModules( KeyValues *message )
{
	for ( int i = 0; i < m_Modules.Count(); ++i )
	{
		ivgui()->PostMessage( m_Modules[i].moduleInterface->GetPanel(), message->MakeCopy(), 0, 0.0f );
	}
	message->deleteThis();
}

void CVGuiSystemModuleLoader::SetPlatformToRestart()
{
	m_bPlatformShouldRestartAfterExit = true;
}

bool CVGuiSystemModuleLoader::ShouldPlatformRestart()
{
	return m_bPlatformShouldRestartAfterExit;
}
