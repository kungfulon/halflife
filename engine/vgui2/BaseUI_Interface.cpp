#include <stdio.h>
#include <string.h>
#include "ienginevgui.h"
#include "BaseUI_Interface.h"
#include "vgui_controls/Panel.h"
#include "BaseUISurface.h"
#include "html/ichromehtmlwrapper.h"
#include "BasePanel.h"
#include "vgui/IVGui.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "vgui/ISystem.h"
#include "vgui_controls/Controls.h"
#include "GameUI/IGameConsole.h"
#include "GameUI/IGameUI.h"
#include "iclientvgui.h"
#include "quakedef.h"
#include "port.h"
#include "SystemWrapper.h"
#include "keydefs.h"

class ICareerUI;
namespace vgui2
{
	class IInputInternal;
	ISurface *g_pSurface;
}
using namespace vgui2;

extern "C"
{
void ClientDLL_ActivateMouse( void );
void ClientDLL_DeactivateMouse( void );
void COM_FixSlashes( char *pname );
void FS_GetLocalCopy( const char *pFileName );
int COM_CheckParm( char *parm );
extern HINSTANCE hClientDLL;
extern cldll_func_t cl_funcs;
extern int toggleconsole_key;
}

typedef unsigned int SteamHandle_t;

cl_enginefunc_t gEngfuncs;
static CStaticPanel *staticPanel;
CEnginePanel *staticClientDLLPanel;
CEnginePanel *staticGameUIPanel;
BaseUISurface *staticSurface;
IMouseControl *mousecontrol;
CBaseUI *g_pBaseUI;
static CBaseUI g_BaseUI;
IGameUI *staticGameUIFuncs;
IGameConsole *staticGameConsole;
ICareerUI *staticCareerUI;
IClientVGUI *staticClient;
bool m_bConsoleShowing;
extern IInputInternal *g_InputInternal;
extern CUtlVector<char *> g_fallbackLocalizationFiles;

EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CBaseUI, IBaseUI, "BaseUI001", g_BaseUI );

CBaseUI &BaseUI( void )
{
	return g_BaseUI;
}

CBaseUI::CBaseUI( void )
{
	g_pBaseUI = this;
	m_hVGuiModule = NULL;
	m_hStaticGameUIModule = NULL;
	m_bConsoleShowing = false;
	m_bHidingGameUI = false;
}

CBaseUI::~CBaseUI( void )
{
	g_pBaseUI = NULL;
}

void CBaseUI::Initialize( CreateInterfaceFn *factories, int count )
{
	if ( staticGameUIFuncs )
		return;

	CreateInterfaceFn engineFactory = factories[0];
	CreateInterfaceFn fileSystemFactory = factories[1];
	IFileSystem *fs = (IFileSystem *)fileSystemFactory( "VFileSystem009", NULL );
	(void)fs;

	m_hVGuiModule = Sys_LoadModule( "vgui2.so" );
	CreateInterfaceFn vguiFactory = Sys_GetFactory( m_hVGuiModule );
	m_hChromeModule = Sys_LoadModule( "chromehtml.so" );
	CreateInterfaceFn chromeFactory = Sys_GetFactory( m_hChromeModule );

	m_iNumFactories = 0;
	m_FactoryList[m_iNumFactories++] = engineFactory;
	m_FactoryList[m_iNumFactories++] = vguiFactory;
	m_FactoryList[m_iNumFactories++] = fileSystemFactory;
	m_FactoryList[m_iNumFactories++] = chromeFactory;

	char szDllName[512];
	_snprintf( szDllName, sizeof( szDllName ), "valve/cl_dlls/gameui.so" );
	COM_FixSlashes( szDllName );
	FS_GetLocalCopy( szDllName );
	m_hStaticGameUIModule = Sys_LoadModule( szDllName );
	CreateInterfaceFn gameUIFactory = Sys_GetFactory( m_hStaticGameUIModule );
	m_FactoryList[m_iNumFactories] = gameUIFactory;
	if ( gameUIFactory )
	{
		staticGameUIFuncs = (IGameUI *)gameUIFactory( "GameUI007", NULL );
		staticGameConsole = (IGameConsole *)gameUIFactory( "GameConsole003", NULL );
		staticCareerUI = (ICareerUI *)gameUIFactory( "CareerUI001", NULL );
		++m_iNumFactories;
	}

	g_InputInternal = (IInputInternal *)vguiFactory( "VGUI_InputInternal001", NULL );
	if ( cl_funcs.pClientFactory )
	{
		CreateInterfaceFn clientDLLFactory = Sys_GetFactory( (CSysModule *)hClientDLL );
		if ( clientDLLFactory )
		{
			m_FactoryList[m_iNumFactories] = clientDLLFactory;
			++m_iNumFactories;
			staticClient = (IClientVGUI *)clientDLLFactory( "VClientVGUI001", NULL );
		}
	}
	else
		m_FactoryList[m_iNumFactories] = NULL;

	VGuiControls_Init( "BaseUI", m_FactoryList, m_iNumFactories );
}

void CBaseUI::Start( struct cl_enginefuncs_s *engineFuncs, int interfaceVersion )
{
	memcpy( &gEngfuncs, engineFuncs, sizeof( gEngfuncs ) );
	staticPanel = new CStaticPanel( NULL, "StaticPanel" );
	staticPanel->SetBounds( 0, 0, 40, 30 );
	staticPanel->SetPaintBorderEnabled( false );
	staticPanel->SetPaintBackgroundEnabled( false );
	staticPanel->SetPaintEnabled( false );
	staticPanel->SetCursor( dc_none );
	staticPanel->SetVisible( true );
	staticPanel->SetZPos( 0 );

	staticSurface = (BaseUISurface *)m_FactoryList[0]( "VGUI_Surface026", NULL );
	g_pSurface = staticSurface;
	staticSurface->Init( staticPanel->GetVPanel(),
		(IEngineSurface *)m_FactoryList[0]( "EngineSurface007", NULL ),
		(IHTMLChromeController *)m_FactoryList[3]( "ChromeHTML_Controller_001", NULL ) );
	mousecontrol = staticSurface;
	staticSurface->IgnoreMouseVisibility( true );

	if ( !scheme()->LoadSchemeFromFile( "resource/trackerscheme.res", "BaseUI" ) )
		gEngfuncs.Con_Printf( "Error loading '%s'\n", "resource/trackerScheme.res" );
	localize()->AddFile( filesystem(), "resource/valve_%language%.txt" );

	char szGameDir[32];
	strncpy( szGameDir, gEngfuncs.pfnGetGameDirectory(), sizeof( szGameDir ) - 1 );
	szGameDir[sizeof( szGameDir ) - 1] = 0;
	for ( int i = 0; i < g_fallbackLocalizationFiles.Count(); ++i )
	{
		char *str = g_fallbackLocalizationFiles[i];
		localize()->AddFile( filesystem(), str );
		delete[] str;
	}
	g_fallbackLocalizationFiles.RemoveAll();
	if ( strcmp( szGameDir, "valve" ) )
	{
		char szFileName[128];
		_snprintf( szFileName, sizeof( szFileName ) - 1, "resource/%s_%%language%%.txt", szGameDir );
		szFileName[sizeof( szFileName ) - 1] = 0;
		localize()->AddFile( filesystem(), szFileName );
		localize()->AddFile( filesystem(), "../valve/resource/gameui_%language%.txt" );
	}

	ivgui()->Start();
	ivgui()->SetSleep( false );

	staticClientDLLPanel = new CEnginePanel( staticPanel, "BaseClientPanel" );
	staticClientDLLPanel->SetPaintBorderEnabled( false );
	staticClientDLLPanel->SetPaintBackgroundEnabled( false );
	staticClientDLLPanel->SetPaintEnabled( false );
	staticClientDLLPanel->SetVisible( true );
	staticClientDLLPanel->SetCursor( dc_none );
	staticClientDLLPanel->SetZPos( 25 );

	staticGameUIPanel = new CEnginePanel( staticPanel, "BaseGameUIPanel" );
	staticGameUIPanel->SetPaintBorderEnabled( false );
	staticGameUIPanel->SetPaintBackgroundEnabled( false );
	staticGameUIPanel->SetPaintEnabled( false );
	staticGameUIPanel->SetVisible( true );
	staticGameUIPanel->SetCursor( dc_none );
	staticGameUIPanel->SetZPos( 50 );

	if ( staticGameUIFuncs )
		staticGameUIFuncs->Initialize( m_FactoryList, m_iNumFactories );
	if ( staticClient )
	{
		staticClient->Initialize( m_FactoryList, m_iNumFactories );
		staticSurface->SetVGUI2MouseControl( true );
	}
	if ( staticGameUIFuncs )
		staticGameUIFuncs->Start( &gEngfuncs, 7, &gSystemWrapper );

	staticClientDLLPanel->SetScheme( "ClientScheme" );
	if ( staticClient )
	{
		staticClient->Start();
		staticClient->SetParent( staticClientDLLPanel->GetVPanel() );
	}
	int swide, stall;
	surface()->GetScreenSize( swide, stall );
	staticPanel->SetBounds( 0, 0, swide, stall );
	staticGameUIPanel->SetBounds( 0, 0, swide, stall );
	staticClientDLLPanel->SetBounds( 0, 0, swide, stall );

	staticGameConsole->Initialize();
	if ( staticGameConsole )
		staticGameConsole->SetParent( staticGameUIPanel->GetVPanel() );
	staticSurface->IgnoreMouseVisibility( false );
	staticGameUIFuncs->ActivateGameUI();
	if ( COM_CheckParm( "-console" ) )
	{
		staticGameConsole->Activate();
		m_bConsoleShowing = true;
	}
}

void CBaseUI::Shutdown( void )
{
	ivgui()->RunFrame();
	staticGameUIFuncs->Shutdown();
	char szGameDir[32];
	strncpy( szGameDir, gEngfuncs.pfnGetGameDirectory(), sizeof( szGameDir ) - 1 );
	szGameDir[sizeof( szGameDir ) - 1] = 0;
	if ( staticClient && ( !stricmp( szGameDir, "cstrike" ) || !stricmp( szGameDir, "czero" ) ) )
		staticClient->Shutdown();

	Sys_UnloadModule( m_hStaticGameUIModule );
	m_hStaticGameUIModule = NULL;
	staticGameUIFuncs = NULL;
	staticGameConsole = NULL;
	staticCareerUI = NULL;
	vgui2::system()->SaveUserConfigFile();
	Sys_UnloadModule( m_hVGuiModule );
	m_hVGuiModule = NULL;
	staticSurface->Shutdown();
	if ( m_hChromeModule )
	{
		Sys_UnloadModule( m_hChromeModule );
		m_hChromeModule = NULL;
	}
}

void CBaseUI::CallEngineSurfaceAppHandler( void *event, void *userData )
{
	if ( staticSurface )
		staticSurface->AppHandler( event, userData );
}

void CBaseUI::HideGameUI( void )
{
	staticGameUIFuncs->HideGameUI();
	staticGameConsole->Hide();
	const char *levelName = gEngfuncs.pfnGetLevelName();
	if ( levelName && *levelName )
	{
		staticGameUIPanel->SetVisible( false );
		staticGameUIPanel->SetPaintBackgroundEnabled( false );
		staticClientDLLPanel->SetVisible( true );
		staticClientDLLPanel->SetMouseInputEnabled( true );
		if ( staticClient )
			staticClient->ActivateClientUI();
	}
	if ( input()->IsMouseDown( MOUSE_LEFT ) )
		m_bHidingGameUI = true;
}

void CBaseUI::ActivateGameUI( void )
{
	staticGameUIFuncs->ActivateGameUI();
	staticGameUIPanel->SetVisible( true );
	staticClientDLLPanel->SetVisible( false );
	staticClientDLLPanel->SetMouseInputEnabled( false );
	if ( staticClient )
	{
		staticClient->HideClientUI();
		staticClient->HideScoreBoard();
	}
	if ( m_bConsoleShowing )
		staticGameConsole->Activate();
}

void CBaseUI::HideConsole( void )
{
	m_bConsoleShowing = false;
	staticGameConsole->Hide();
}

void CBaseUI::ShowConsole( void )
{
	m_bConsoleShowing = true;
	staticGameConsole->Activate();
}

int CBaseUI::Key_Event( int down, int keynum, const char *pszCurrentBinding )
{
	if ( toggleconsole_key && toggleconsole_key == keynum )
		return 0;

	if ( keynum == K_ESCAPE && down )
	{
		const char *levelName = gEngfuncs.pfnGetLevelName();
		if ( staticGameUIFuncs->IsGameUIActive() && levelName && *levelName )
			HideGameUI();
		else
			ActivateGameUI();
		return 1;
	}
	if ( m_bHidingGameUI && keynum == K_MOUSE1 && down )
	{
		m_bHidingGameUI = false;
		return 1;
	}
	return surface()->NeedKBInput();
}

void CBaseUI::Paint( int x, int y, int right, int bottom )
{
	if ( !staticSurface )
		return;
	VPANEL pVPanel = staticSurface->GetEmbeddedPanel();
	if ( !pVPanel )
		return;

	staticGameUIFuncs->RunFrame();
	ivgui()->RunFrame();
	g_BaseUISurface.SetScreenBounds( x, y, right - x, bottom - y );
	staticPanel->SetBounds( 0, 0, right, bottom );
	staticGameUIPanel->SetBounds( 0, 0, right, bottom );
	staticClientDLLPanel->SetBounds( 0, 0, right, bottom );
	staticPanel->Repaint();
	surface()->PaintTraverse( pVPanel );
}

class CEngineVGui : public IEngineVGui
{
	bool m_bVisible;
	SteamHandle_t m_hRefreshLoginHandle;

public:
	CEngineVGui();
	virtual VPANEL GetPanel( VGUIPANEL type );
	virtual bool SteamRefreshLogin( const char *, bool );
	virtual bool SteamProcessCall( bool *, TSteamProgress *, TSteamError * );
	void SetEngineVisible( bool state );
};

CEngineVGui::CEngineVGui( void )
{
	m_bVisible = true;
	m_hRefreshLoginHandle = 0;
}

bool CEngineVGui::SteamRefreshLogin( const char *password, bool isSecure )
{
	return true;
}

bool CEngineVGui::SteamProcessCall( bool *finished, TSteamProgress *progress, TSteamError *steamError )
{
	return true;
}

void CEngineVGui::SetEngineVisible( bool state )
{
	m_bVisible = state;
	if ( !g_bIsDedicatedServer )
	{
		if ( state )
			ClientDLL_ActivateMouse();
		else
			ClientDLL_DeactivateMouse();
	}
}

VPANEL CEngineVGui::GetPanel( VGUIPANEL type )
{
	switch ( type )
	{
	case PANEL_CLIENTDLL: return staticClientDLLPanel->GetVPanel();
	case PANEL_GAMEUIDLL: return staticGameUIPanel->GetVPanel();
	default: return staticPanel->GetVPanel();
	}
}

EXPOSE_SINGLE_INTERFACE( CEngineVGui, IEngineVGui, VENGINE_VGUI_VERSION );
