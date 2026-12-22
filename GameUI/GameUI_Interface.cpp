#include "GameUI_Interface.h"
#include "EngineInterface.h"
#include "BasePanel.h"
#include "Taskbar.h"
#include "LoadingDialog.h"
#include "CareerGame.h"
#include "ModInfo.h"
#include "VGuiSystemModuleLoader.h"
#include "Sys_Utils.h"
#include "BaseUI/IBaseUI.h"
#include "ienginevgui.h"
#include "cl_dll/IGameClientExports.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/TestScriptController.h"
#include "vgui/ILocalize.h"
#include "vgui/ISurface.h"
#include "vgui/ISystem.h"
#include "vgui/IVGui.h"
#include "vgui/KeyValues.h"
#include "FileSystem.h"
#include <sys/stat.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

using namespace vgui2;

class IFriendsUser;

char g_szEXEName[4096];
IGameUIFuncs *gameuifuncs;
IEngineVGui *enginevguifuncs;
ISurface *enginesurfacefuncs;
IBaseUI *baseuifuncs;
IFriendsUser *g_pFriendsUser;
cl_enginefunc_t gEngfuncs;
cl_enginefunc_t *engine;
IBaseSystem *g_pSystemWrapper;
CTaskbar *g_pTaskbar;
static CBasePanel *staticPanel;
CGameUI *g_pGameUI;
DHANDLE<CLoadingDialog> g_hLoadingDialog;
static CGameUI g_GameUI;
const WHANDLE g_hMutex = 0;
const WHANDLE g_hWaitMutex = 0;
static IGameClientExports *g_pGameClientExports;
IEngineVGui *g_pEngineVGUI;

EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CGameUI, IGameUI, "GameUI007", g_GameUI );

IGameClientExports *GameClientExports()
{
	return g_pGameClientExports;
}

CGameUI &GameUI()
{
	return g_GameUI;
}

IEngineVGui &EngineVGUI()
{
	return *g_pEngineVGUI;
}

CGameUI::CGameUI()
{
	g_pGameUI = this;
	m_bTryingToLoadTracker = false;
	m_iGameIP = 0;
	m_iGamePort = 0;
	m_flProgressStartTime = 0.0f;
	m_pszCurrentProgressType = "";
	m_bActivatedUI = false;
	m_bIsRunningOnDeck = false;
}

CGameUI::~CGameUI()
{
	g_pGameUI = NULL;
}

void CGameUI::Initialize( CreateInterfaceFn *factories, int count )
{
	CreateInterfaceFn fileSystemFactory = factories[2];
	CreateInterfaceFn vguiFactory = factories[1];
	CreateInterfaceFn engineFactory = factories[0];
	CreateInterfaceFn clientFactory = NULL;
	if ( count > 5 )
		clientFactory = factories[5];
	m_FactoryList[0] = Sys_GetFactoryThis();
	m_iNumFactories = count;
	m_FactoryList[1] = engineFactory;
	m_FactoryList[2] = vguiFactory;
	m_FactoryList[3] = fileSystemFactory;
	m_FactoryList[4] = clientFactory;
	VGuiControls_Init( "GameUI", m_FactoryList, count );
	localize()->AddFile( filesystem(), "resource/gameui_%language%.txt" );
	staticPanel = new CBasePanel;
	staticPanel->SetBounds( 0, 0, 400, 300 );
	staticPanel->SetPaintBorderEnabled( false );
	staticPanel->SetPaintBackgroundEnabled( true );
	staticPanel->SetPaintEnabled( false );
	staticPanel->SetVisible( true );
	staticPanel->SetMouseInputEnabled( false );
	staticPanel->SetKeyBoardInputEnabled( false );
	g_pEngineVGUI = (IEngineVGui *)engineFactory( "VEngineVGui001", NULL );
	if ( g_pEngineVGUI )
	{
		VPANEL rootpanel = g_pEngineVGUI->GetPanel( PANEL_GAMEUIDLL );
		staticPanel->SetParent( rootpanel );
	}
	gameuifuncs = (IGameUIFuncs *)engineFactory( "VENGINE_GAMEUIFUNCS_VERSION001", NULL );
	enginesurfacefuncs = (ISurface *)engineFactory( "VGUI_Surface026", NULL );
	baseuifuncs = (IBaseUI *)engineFactory( "BaseUI001", NULL );
	if ( clientFactory )
		g_pGameClientExports = (IGameClientExports *)clientFactory( "GameClientExports001", NULL );
	m_flRetryPlatformReleaseMessageTime = 0.0f;
}



void RunVguiTestScript()
{
}

void CGameUI::RunVguiTestScript( const char *script )
{
	if ( !m_hTestScriptController.Get() )
		m_hTestScriptController = new TestScriptController;
	m_hTestScriptController->ExecuteScript( script );
}

void CGameUI::Start( cl_enginefuncs_s *engineFuncs, int interfaceVersion, IBaseSystem *system )
{
	m_pMaster = NULL;
	memcpy( &gEngfuncs, engineFuncs, sizeof( gEngfuncs ) );
	engine = &gEngfuncs;
	g_pSystemWrapper = system;
	ModInfo().LoadCurrentGameInfo();
	FindPlatformDirectory( m_szPlatformDir, sizeof( m_szPlatformDir ) );
	{
		char szConfigDir[512];
		strcpy( szConfigDir, m_szPlatformDir );
		strcat( szConfigDir, "/" );
		strcat( szConfigDir, "config" );
		filesystem()->AddSearchPath( szConfigDir, "CONFIG" );
		mkdir( szConfigDir, 0777 );
		ivgui()->DPrintf( "Platform config directory: %s\n", szConfigDir );
		vgui2::system()->SetUserConfigFile( "InGameDialogConfig.vdf", "CONFIG" );
	}
	localize()->AddFile( filesystem(), "resource/platform_%language%.txt" );
	localize()->AddFile( filesystem(), "resource/vgui_%language%.txt" );
	g_pTaskbar = new CTaskbar( staticPanel, "TaskBar" );
	g_pTaskbar->SetVisible( false );
	if ( m_szPlatformDir[0] )
	{
		ivgui()->DPrintf2( "Initializing platform...\n" );
		Sys_SetLastError( SYS_NO_ERROR );
		m_bTryingToLoadTracker = true;
	}
	staticPanel->SetBackgroundRenderState( CBasePanel::BACKGROUND_DESKTOPIMAGE );
	engine->pfnClientCmd( "mp3 loop media/gamestartup.mp3\n" );
}

bool CGameUI::FindPlatformDirectory( char *platformDir, int bufferSize )
{
	strncpy( platformDir, "platform", bufferSize );
	return true;
}

void CGameUI::ValidateCDKey( bool force, bool inConnect )
{
}

void CGameUI::Shutdown()
{
	g_VModuleLoader.ShutdownPlatformModules();
	g_VModuleLoader.UnloadPlatformModules();
	ModInfo().FreeModInfo();
}

bool CGameUI::IsGameUIActive()
{
	if ( !m_bActivatedUI ) return false;
	return staticPanel->IsVisible();
}

int CGameUI::ActivateGameUI()
{
	if ( IsGameUIActive() )
		return 1;
	m_bActivatedUI = true;
	staticPanel->SetVisible( true );
	g_pTaskbar->SetVisible( true );
	engine->pfnClientCmd( "inputset_menu" );
	engine->pfnClientCmd( "setpause" );
	if ( g_pTaskbar )
		g_pTaskbar->OnGameUIActivated();
	engine->pfnClientCmd( "richpresence_update\n" );
	return 1;
}

int CGameUI::ActivateDemoUI()
{
	if ( !g_pTaskbar )
		return 0;
	g_pTaskbar->OnOpenDemoDialog();
	return 1;
}

void CGameUI::HideGameUI()
{
	const char *levelName = engine->pfnGetLevelName();
	if ( levelName && levelName[0] )
	{
		staticPanel->SetVisible( false );
		g_pTaskbar->OnHide();
		engine->pfnClientCmd( "inputset_game" );
		if ( !TheCareerGame || !TheCareerGame->IsPlayingMatch() || TheCareerGame->CanUnpause() )
			engine->pfnClientCmd( "unpause" );
		engine->pfnClientCmd( "hideconsole" );
	}
	engine->pfnClientCmd( "richpresence_update\n" );
}

int CGameUI::HasExclusiveInput()
{
	return IsGameUIActive();
}

void CGameUI::RunFrame()
{
	int wide, tall;
	surface()->GetScreenSize( wide, tall );
	staticPanel->SetSize( wide, tall );
	g_VModuleLoader.RunFrame();
	if ( g_pTaskbar )
		g_pTaskbar->RunFrame();
	if ( m_bTryingToLoadTracker )
	{
		m_bTryingToLoadTracker = false;
		m_flRetryPlatformReleaseMessageTime = 0.0f;
		g_VModuleLoader.LoadPlatformModules( m_FactoryList, m_iNumFactories, false );
		for ( int i = 0; i < g_VModuleLoader.GetModuleCount(); ++i )
		{
			if ( !g_pFriendsUser && g_VModuleLoader.GetModuleFactory( i ) )
				g_pFriendsUser = (IFriendsUser *)g_VModuleLoader.GetModuleFactory( i )( "FriendsUser001", NULL );
		}
		Sys_ReleaseMutex( g_hMutex );
		KeyValues *message = new KeyValues( "ActiveGameName" );
		message->SetString( "name", engine->pfnGetGameDirectory() );
		message->SetInt( "type", 1 );
		message->SetInt( "appid", engine->pfnGetAppID() );
		message->SetString( "game", ModInfo().GetGameDescription() );
		g_VModuleLoader.PostMessageToAllModules( message );
		if ( m_iGameIP )
		{
			message = new KeyValues( "ConnectedToGame" );
			message->SetInt( "ip", m_iGameIP );
			message->SetInt( "connectionport", m_iGamePort );
			message->SetInt( "queryport", m_iGamePort );
			g_VModuleLoader.PostMessageToAllModules( message );
		}
	}
	if ( surface()->GetModalPanel() )
		surface()->PaintTraverse( staticPanel->GetVPanel() );
}

void CGameUI::FinishCareerLoad()
{
	engine->pfnClientCmd( "mp3 stop\n" );
	engine->pfnClientCmd( "_careeraudio\n" );
	baseuifuncs->HideGameUI();
	staticPanel->SetBackgroundRenderState( CBasePanel::BACKGROUND_DESKTOPIMAGE );
}

void CGameUI::ConnectToServer( const char *game, int IP, int port )
{
	if ( TheCareerGame && TheCareerGame->IsPlayingMatch() )
	{
		baseuifuncs->ActivateGameUI();
		StartProgressBar( "CareerPause", 1 );
		staticPanel->SetBackgroundRenderState( CBasePanel::BACKGROUND_CAREERLOAD );
		ContinueProgressBar( 1, 100.0f );
		SetProgressBarStatusText( "#Career_Start" );
		g_hLoadingDialog->SwitchToPausedCareerDialog();
		TheCareerGame->FinishMatchStart();
	}
	else
	{
		if ( strcasecmp( game, "valve" ) )
			engine->pfnClientCmd( "mp3 stop\n" );
		char cmd[128];
		strncpy( cmd, engine->pfnGetCvarString( "ui_cmd_on_connect" ), sizeof( cmd ) );
		if ( strlen( cmd ) > 2 )
		{
			engine->pfnClientCmd( cmd );
			engine->pfnClientCmd( "ui_cmd_on_connect 0\n" );
		}
		baseuifuncs->HideGameUI();
	}
	m_iGameIP = IP;
	m_iGamePort = port;
	KeyValues *message = new KeyValues( "ConnectedToGame" );
	message->SetInt( "ip", m_iGameIP );
	message->SetInt( "connectionport", m_iGamePort );
	message->SetInt( "queryport", m_iGamePort );
	g_VModuleLoader.PostMessageToAllModules( message );
}

void CGameUI::DisconnectFromServer()
{
	ActivateGameUI();
	m_iGameIP = 0;
	m_iGamePort = 0;
	KeyValues *message = new KeyValues( "DisconnectedFromGame" );
	g_VModuleLoader.PostMessageToAllModules( message );
}

void CGameUI::OnDisconnectFromServer( int eSteamLoginFailure, const char *username )
{
	DisconnectFromServer();
	if ( eSteamLoginFailure == STEAMLOGINFAILURE_NOSTEAMLOGIN )
	{
		if ( g_hLoadingDialog )
			g_hLoadingDialog->DisplayNoSteamConnectionError();
	}
	else if ( eSteamLoginFailure == STEAMLOGINFAILURE_VACBANNED )
	{
		if ( g_hLoadingDialog )
			g_hLoadingDialog->DisplayVACBannedError();
	}
	else if ( ( eSteamLoginFailure >= STEAMLOGINFAILURE_LOGGED_IN_ELSEWHERE &&
		  eSteamLoginFailure <= STEAMLOGINFAILURE_NOCONNECTION ) ||
		eSteamLoginFailure == STEAMLOGINFAILURE_BADTICKET )
	{
		if ( g_hLoadingDialog )
			g_hLoadingDialog->DisplaySteamConnectionError( username, (ESteamLoginFailure)eSteamLoginFailure );
	}
}

void CGameUI::LoadingStarted( const char *resourceType, const char *resourceName )
{
	g_VModuleLoader.PostMessageToAllModules( new KeyValues( "LoadingStarted", "type", resourceType, "name", resourceName ) );
	if ( !strcasecmp( resourceType, "transition" ) )
		staticPanel->SetBackgroundRenderState( CBasePanel::BACKGROUND_LOADINGTRANSITION );
	else
		staticPanel->SetBackgroundRenderState( CBasePanel::BACKGROUND_LOADING );
}

void CGameUI::LoadingFinished( const char *resourceType, const char *resourceName )
{
	g_VModuleLoader.PostMessageToAllModules( new KeyValues( "LoadingFinished", "type", resourceType, "name", resourceName ) );
	staticPanel->SetBackgroundRenderState( CBasePanel::BACKGROUND_DESKTOPIMAGE );
	baseuifuncs->HideGameUI();
}

void CGameUI::StartProgressBar( const char *progressType, int progressSteps )
{
	if ( !g_hLoadingDialog.Get() )
		g_hLoadingDialog = new CLoadingDialog( staticPanel );
	staticPanel->SetBackgroundRenderState( CBasePanel::BACKGROUND_LOADING );
	m_pszCurrentProgressType = progressType;
	if ( m_flProgressStartTime < 0.001f )
		m_flProgressStartTime = vgui2::system()->GetCurrentTime();
	g_hLoadingDialog->SetProgressRange( 0, progressSteps );
	g_hLoadingDialog->SetProgressPoint( 0 );
	g_hLoadingDialog->DisplayProgressBar( progressType, "invalid" );
	if ( progressType && ( !strncasecmp( progressType, "http://", 7 ) || !strncasecmp( progressType, "https://", 8 ) ) )
		g_hLoadingDialog->SwitchToHttpDownloadDialog( progressType );
}

int CGameUI::ContinueProgressBar( int progressPoint, float progressFraction )
{
	if ( !g_hLoadingDialog.Get() )
		return 0;
	g_hLoadingDialog->SetProgressPoint( progressPoint );
	return 1;
}

void CGameUI::StopProgressBar( bool bError, const char *failureReason, const char *extendedReason )
{
	if ( !g_hLoadingDialog.Get() && bError )
		g_hLoadingDialog = new CLoadingDialog( staticPanel );
	if ( g_hLoadingDialog.Get() )
	{
		if ( bError )
			g_hLoadingDialog->DisplayGenericError( failureReason, extendedReason );
		else
		{
			g_hLoadingDialog->Close();
			g_hLoadingDialog = NULL;
		}
		staticPanel->SetBackgroundRenderState( CBasePanel::BACKGROUND_DESKTOPIMAGE );
	}
}

int CGameUI::SetProgressBarStatusText( const char *statusText )
{
	if ( !g_hLoadingDialog.Get() )
		return 0;
	g_hLoadingDialog->SetStatusText( statusText );
	return 1;
}

void CGameUI::SetSecondaryProgressBar( float progress )
{
	if ( g_hLoadingDialog.Get() )
		g_hLoadingDialog->SetSecondaryProgress( progress );
}

void CGameUI::SetSecondaryProgressBarText( const char *statusText )
{
	if ( g_hLoadingDialog.Get() )
		g_hLoadingDialog->SetSecondaryProgressText( statusText );
}
