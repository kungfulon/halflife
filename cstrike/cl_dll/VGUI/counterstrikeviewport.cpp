#include "steam/steam_api.h"
#include <stdlib.h>
#include <string.h>
#include "../../../common/stricmp.h"
#include "hud.h"
#include "cl_util.h"
#include "Exports.h"
#include "cl_entity.h"
#include "r_studioint.h"
#include "parsemsg.h"
#include "voice_status.h"
#include "counterstrikeviewport.h"
#include "cstriketeammenu.h"
#include "cstrikeclassmenu.h"
#include "cstrikespectatorgui.h"
#include "cstrikeclientscoreboard.h"
#include "careermenus.h"
#include "careerroundendmenu.h"
#include "careermatchendmenu.h"
#include "creditsmenu.h"
#include "CareerBox.h"
#include "CSProgressBar.h"
#include "buymenu.h"
#include "buypreset_mainmenu.h"
#include "buypreset_editmenu.h"
#include "GameUI_Interfaces.h"
#include "GameUI/ICareerUI.h"
#include "game_controls/TutorWindowManager.h"
#include "game_controls/clientmotd.h"
#include "game_controls/CreateCommandMenu.h"
#include "game_controls/mouseoverpanelbutton.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"

using namespace vgui2;

extern engine_studio_api_t IEngineStudio;

ICSViewPort *gCSViewPortInterface;
ICSViewPortMsgs *gCSViewPortMsgs;
extern VGuiLibraryInterface_t clientInterface;

CCreateCommandComboMenu g_CreateCommandMenu;

CCreateCommandComboMenu *CreateCommandCombo()
{
	return &g_CreateCommandMenu;
}

CounterStrikeViewport::CounterStrikeViewport()
{
	gCSViewPortInterface = this;
	gCSViewPortMsgs = this;
	m_bOldStyleMenus = false;
	m_inClientUI = false;
	m_pPrivateCSClientScoreBoard = NULL;
}

CounterStrikeViewport::~CounterStrikeViewport()
{
}

void CounterStrikeViewport::Initialize( CreateInterfaceFn *factories, int count )
{
	TeamFortressViewport::Initialize( factories, count );
	scheme()->LoadSchemeFromFile( "Resource/CareerClientScheme.res", "CareerClientScheme" );
	g_pBaseUI = (IBaseUI *)factories[0]( "BaseUI001", NULL );
}

void CounterStrikeViewport::Start()
{
	m_pClassMenu = NULL;
	m_pTeamMenu = new CCSTeamMenu( NULL );
	m_pBuyMenu = NULL;
	SetClientDllInterface( &clientInterface );
	TeamFortressViewport::Start();

	m_pCSBackGround = new CCSBackGroundPanel( NULL );
	m_pBackGround = m_pCSBackGround;
	m_pPrivateSpectatorGUI = new CCSSpectatorGUI( NULL );
	m_pSpectatorGUI = m_pPrivateSpectatorGUI;
	m_pPrivateCSClientScoreBoard = new CCSClientScoreBoardDialog( NULL );
	m_pClientScoreBoard = m_pPrivateCSClientScoreBoard;

	m_pCareerRoundEndMenu = NULL;
	m_pCareerMatchEndMenu = NULL;
	m_pCreditsMenu = NULL;
	m_pBuyPresetMainMenu = NULL;
	m_pBuyPresetEditMenu = NULL;
	m_pProgressBar = NULL;
	m_bCenteredPersistentWindows = false;
	if ( IEngineStudio.IsHardware )
		m_pTutorWindowManager->SetHardwareMode( IEngineStudio.IsHardware() );

	if ( !SteamAPI_Init() )
	{
		gEngfuncs.Con_DPrintf( "Unable to load steam library.\n" );
		exit( -1 );
	}
}

void CounterStrikeViewport::Shutdown()
{
}

void CounterStrikeViewport::SetParent( VPANEL parent )
{
	TeamFortressViewport::SetParent( parent );
	if ( m_pClassMenu )
		m_pClassMenu->SetParent( parent );
	m_pTeamMenu->SetParent( parent );
	if ( m_pBuyMenu )
		m_pBuyMenu->SetParent( parent );
	if ( m_pCareerRoundEndMenu )
		m_pCareerRoundEndMenu->SetParent( parent );
	if ( m_pCareerMatchEndMenu )
		m_pCareerMatchEndMenu->SetParent( parent );
	if ( m_pCreditsMenu )
		m_pCreditsMenu->SetParent( parent );
	if ( m_pProgressBar )
		m_pProgressBar->SetParent( parent );
	if ( m_pBuyPresetMainMenu )
		m_pBuyPresetMainMenu->SetParent( parent );
	if ( m_pBuyPresetEditMenu )
		m_pBuyPresetEditMenu->SetParent( parent );
}

void CounterStrikeViewport::OnLevelChange()
{
	TeamFortressViewport::OnLevelChange();
	const char *value = gEngfuncs.LocalPlayerInfo_ValueForKey( "_vgui_menus" );
	if ( value && *value && !atoi( value ) )
		m_bOldStyleMenus = true;
	else
		m_bOldStyleMenus = false;
	CCareerBaseBox::CloseOpenBoxes( true );
	if ( IEngineStudio.IsHardware )
		m_pTutorWindowManager->SetHardwareMode( IEngineStudio.IsHardware() );
	UpdateScheme();
	GetAllPlayersInfo();
}

void CounterStrikeViewport::UpdateScheme()
{
	const char *schemeName = "ClientScheme";
	if ( g_pCareerUI && g_pCareerUI->IsPlayingMatch() )
		schemeName = "CareerClientScheme";
	if ( m_pPrivateCSClientScoreBoard )
		m_pPrivateCSClientScoreBoard->InvalidateLayout( false, true );
	m_pCSBackGround->SetScheme( schemeName );
	m_pCSBackGround->InvalidateLayout( false, true );
	if ( m_pClassMenu )
	{
		m_pClassMenu->SetScheme( schemeName );
		m_pClassMenu->InvalidateLayout( false, true );
	}
	m_pTeamMenu->SetScheme( schemeName );
	m_pTeamMenu->InvalidateLayout( false, true );
	if ( m_pBuyMenu )
	{
		m_pBuyMenu->SetScheme( schemeName );
		m_pBuyMenu->InvalidateLayout( false, true );
	}
	if ( m_pCareerRoundEndMenu )
	{
		m_pCareerRoundEndMenu->SetScheme( schemeName );
		m_pCareerRoundEndMenu->InvalidateLayout( false, true );
	}
	if ( m_pCareerMatchEndMenu )
	{
		m_pCareerMatchEndMenu->SetScheme( schemeName );
		m_pCareerMatchEndMenu->InvalidateLayout( false, true );
	}
	if ( m_pCreditsMenu )
	{
		m_pCreditsMenu->SetScheme( schemeName );
		m_pCreditsMenu->InvalidateLayout( false, true );
	}
	if ( m_pProgressBar )
	{
		m_pProgressBar->SetScheme( schemeName );
		m_pProgressBar->InvalidateLayout( false, true );
		m_pProgressBar->SetVisible( false );
	}
	if ( m_pBuyPresetMainMenu )
	{
		m_pBuyPresetMainMenu->SetScheme( schemeName );
		m_pBuyPresetMainMenu->InvalidateLayout( false, true );
	}
	if ( m_pBuyPresetEditMenu )
	{
		m_pBuyPresetEditMenu->SetScheme( schemeName );
		m_pBuyPresetEditMenu->InvalidateLayout( false, true );
	}
}

void CounterStrikeViewport::HideAllVGUIMenu()
{
	TeamFortressViewport::HideAllVGUIMenu();
	if ( m_pClassMenu )
		m_pClassMenu->SetVisible( false );
	m_pTeamMenu->SetVisible( false );
	if ( m_pBuyMenu )
		m_pBuyMenu->SetVisible( false );
	if ( m_pCareerRoundEndMenu )
		m_pCareerRoundEndMenu->SetVisible( false );
	if ( m_pCareerMatchEndMenu )
		m_pCareerMatchEndMenu->SetVisible( false );
	if ( m_pCreditsMenu )
		m_pCreditsMenu->SetVisible( false );
	if ( m_pProgressBar )
		m_pProgressBar->SetVisible( false );
	if ( m_pBuyPresetMainMenu )
		m_pBuyPresetMainMenu->SetVisible( false );
	if ( m_pBuyPresetEditMenu )
		m_pBuyPresetEditMenu->SetVisible( false );
}

int CounterStrikeViewport::KeyInput( int down, int keynum, const char *pszCurrentBinding )
{
	return 1;
}

void CounterStrikeViewport::HideVGUIMenu( int iMenu )
{
	switch ( iMenu )
	{
	case MENU_TEAM:
		if ( m_pTeamMenu )
			m_pTeamMenu->SetVisible( false );
		break;
	case MENU_CLASS_T:
	case MENU_CLASS_CT:
		if ( m_pClassMenu )
			m_pClassMenu->SetVisible( false );
		break;
	case MENU_BUY:
	case MENU_EQUIPMENT:
		if ( m_pBuyMenu )
			m_pBuyMenu->SetVisible( false );
		break;
	case MENU_CAREER_ROUND_END:
		if ( m_pCareerRoundEndMenu )
			m_pCareerRoundEndMenu->SetVisible( false );
		break;
	case MENU_CAREER_MATCH_END:
		if ( m_pCareerMatchEndMenu )
			m_pCareerMatchEndMenu->SetVisible( false );
		break;
	case MENU_CREDITS:
		if ( m_pCreditsMenu )
			m_pCreditsMenu->SetVisible( false );
		break;
	case MENU_BUYPRESET_MAIN:
		if ( m_pBuyPresetMainMenu )
			m_pBuyPresetMainMenu->SetVisible( false );
		// Fall through as in the client.
	case MENU_BUYPRESET_EDIT:
		if ( m_pBuyPresetEditMenu )
			m_pBuyPresetEditMenu->SetVisible( false );
		// Fall through as in the client.
	default:
		TeamFortressViewport::HideVGUIMenu( iMenu );
		break;
	}
	TeamFortressViewport::OnTick();
}

bool CounterStrikeViewport::IsVGUIMenuActive( int iMenu )
{
	switch ( iMenu )
	{
	case MENU_TEAM:
		if ( m_pTeamMenu )
			return ( m_pTeamMenu->IsVisible() || m_pClientScoreBoard->IsVisible() );
		return false;
	case MENU_CLASS_T:
	case MENU_CLASS_CT:
		if ( m_pClassMenu )
			return ( m_pClassMenu->IsVisible() || m_pClientScoreBoard->IsVisible() );
		return false;
	case MENU_BUY:
	case MENU_EQUIPMENT:
		if ( m_pBuyMenu )
			return m_pBuyMenu->IsVisible();
		return false;
	case MENU_CAREER_ROUND_END:
		if ( m_pCareerRoundEndMenu )
			return m_pCareerRoundEndMenu->IsVisible();
		return false;
	case MENU_CAREER_MATCH_END:
		if ( m_pCareerMatchEndMenu )
			return m_pCareerMatchEndMenu->IsVisible();
		return false;
	case MENU_CREDITS:
		if ( m_pCreditsMenu )
			return m_pCreditsMenu->IsVisible();
		return false;
	case MENU_BUYPRESET_MAIN:
		if ( m_pBuyPresetMainMenu )
			return m_pBuyPresetMainMenu->IsVisible();
		return false;
	case MENU_BUYPRESET_EDIT:
		if ( m_pBuyPresetEditMenu )
			return m_pBuyPresetEditMenu->IsVisible();
		return false;
	default:
		return TeamFortressViewport::IsVGUIMenuActive( iMenu );
	}
}

bool CounterStrikeViewport::IsAnyVGUIMenuActive()
{
	return m_pBackGround->IsVisible() || IsProgressBarVisible() || CCareerBaseBox::IsBoxOpen();
}

void CounterStrikeViewport::ActivateClientUI()
{
	UpdateBuyPresets();
	CCareerBaseBox::CloseOpenBoxes( false );
	m_inClientUI = true;
}

void CounterStrikeViewport::UpdateBuyPresets()
{
	if ( IsVGUIMenuActive( MENU_BUY ) )
	{
		if ( m_pBuyMenu )
			m_pBuyMenu->UpdateBuyPresets( false );
	}
}

bool CounterStrikeViewport::IsProgressBarVisible()
{
	return m_pProgressBar && m_pProgressBar->IsVisible();
}

void CounterStrikeViewport::StartProgressBar( const char *title, int numTicks, int startTicks, bool isTimeBased )
{
	if ( !m_pProgressBar )
	{
		m_pProgressBar = new CCSProgressBar( NULL );
		m_pProgressBar->SetParent( GetViewPortPanel() );
	}
	m_pProgressBar->Init( title, numTicks, startTicks, isTimeBased );
	m_pProgressBar->Activate();
}

void CounterStrikeViewport::UpdateProgressBar( const char *statusText, int tick )
{
	if ( m_pProgressBar )
		m_pProgressBar->Update( statusText, tick );
}

void CounterStrikeViewport::StopProgressBar()
{
	if ( m_pProgressBar )
		m_pProgressBar->SetVisible( false );
}

void CounterStrikeViewport::HideClientUI()
{
	m_inClientUI = false;
}

void CounterStrikeViewport::CenterWindow( Frame *win )
{
	int winX, winY;
	int bgX, bgY;
	if ( !win || !m_pCSBackGround )
		return;
	win->GetPos( winX, winY );
	m_pCSBackGround->GetOffset( bgX, bgY );
	bgY = (int)( bgY * 0.67f );
	win->SetPos( winX + bgX, winY + bgY );
}

void CounterStrikeViewport::DisplayVGUIMenu( int iMenu )
{
	m_pBackGround->SetVisible( true );
	m_pBackGround->Activate();
	m_pCSBackGround->SetTitleText( "" );
	switch ( iMenu )
	{
	case MENU_CLASS_T:
		if ( m_pClassMenu )
			m_pClassMenu->MarkForDeletion();
		g_lastPanel = NULL;
		m_pClassMenu = new CCSClassMenu( NULL );
		m_pClassMenu->SetParent( GetViewPortPanel() );
		m_pClassMenu->Update( NULL, 1 );
		m_pClassMenu->Activate();
		CenterWindow( m_pClassMenu );
		break;
	case MENU_CLASS_CT:
		if ( m_pClassMenu )
			m_pClassMenu->MarkForDeletion();
		g_lastPanel = NULL;
		m_pClassMenu = new CCSClassMenu( NULL );
		m_pClassMenu->SetParent( GetViewPortPanel() );
		m_pClassMenu->Update( NULL, 2 );
		m_pClassMenu->Activate();
		CenterWindow( m_pClassMenu );
		break;
	case MENU_TEAM:
		m_pTeamMenu->Update( TeamFortressViewport::GetMapName(), TeamFortressViewport::GetAllowSpectators() != 0,
			(const char **)m_sTeamNames, TeamFortressViewport::GetNumberOfTeams() );
		m_pTeamMenu->Activate();
		break;
	case MENU_BUY:
	case MENU_EQUIPMENT:
		m_pCSBackGround->SetTitleText( "" );
		if ( g_pCareerUI && g_pCareerUI->IsPlayingMatch() )
		{
			if ( m_pBuyMenu && !m_pBuyMenu->IsFormattedForCareer() )
			{
				m_pBuyMenu->MarkForDeletion();
				m_pBuyMenu = NULL;
			}
		}
		else if ( m_pBuyMenu && m_pBuyMenu->IsFormattedForCareer() )
		{
			m_pBuyMenu->MarkForDeletion();
			m_pBuyMenu = NULL;
		}
		if ( !m_pBuyMenu )
		{
			m_pBuyMenu = new CBuyMenu( NULL );
			m_pBuyMenu->SetParent( GetViewPortPanel() );
			CenterWindow( m_pBuyMenu );
		}
		if ( iMenu == MENU_BUY )
			m_pBuyMenu->ActivateBuyMenu();
		else
			m_pBuyMenu->ActivateEquipmentMenu();
		break;
	case MENU_CAREER_ROUND_END:
		if ( !m_pCareerRoundEndMenu )
		{
			m_pCareerRoundEndMenu = new CCSCareerRoundEndMenu( NULL );
			m_pCareerRoundEndMenu->SetParent( GetViewPortPanel() );
		}
		m_pCareerRoundEndMenu->Update();
		m_pCareerRoundEndMenu->Activate();
		break;
	case MENU_CAREER_MATCH_END:
		if ( !m_pCareerMatchEndMenu )
		{
			m_pCareerMatchEndMenu = new CCSCareerMatchEndMenu( NULL );
			m_pCareerMatchEndMenu->SetParent( GetViewPortPanel() );
		}
		m_pCareerMatchEndMenu->Update();
		m_pCareerMatchEndMenu->Activate();
		break;
	case MENU_INTRO:
		m_pCSBackGround->SetTitleText( "" );
		gHUD.m_iIntermission = 0;
		TeamFortressViewport::DisplayVGUIMenu( iMenu );
		break;
	case MENU_CREDITS:
		if ( !m_pCreditsMenu )
		{
			m_pCreditsMenu = new CCSCreditsMenu( NULL );
			m_pCreditsMenu->SetParent( GetViewPortPanel() );
		}
		m_pCreditsMenu->Activate();
		break;
	case MENU_BUYPRESET_MAIN:
		m_pCSBackGround->SetTitleText( "" );
		if ( !m_pBuyPresetMainMenu )
		{
			m_pBuyPresetMainMenu = new CBuyPresetEditMainMenu( NULL );
			m_pBuyPresetMainMenu->SetParent( GetViewPortPanel() );
		}
		m_pBuyPresetMainMenu->Update();
		m_pBuyPresetMainMenu->Activate();
		break;
	case MENU_BUYPRESET_EDIT:
		m_pCSBackGround->SetTitleText( "" );
		if ( !m_pBuyPresetEditMenu )
		{
			m_pBuyPresetEditMenu = new CBuyPresetEditMenu( NULL );
			m_pBuyPresetEditMenu->SetParent( GetViewPortPanel() );
		}
		m_pBuyPresetEditMenu->Update();
		m_pBuyPresetEditMenu->Activate();
		break;
	default:
		TeamFortressViewport::DisplayVGUIMenu( iMenu );
		break;
	}

	if ( !m_bCenteredPersistentWindows )
	{
		CenterWindow( m_pMOTD );
		CenterWindow( m_pTeamMenu );
		CenterWindow( m_pSpecHelp );
		CenterWindow( m_pClassHelp );
		CenterWindow( m_pMapBriefing );
		m_bCenteredPersistentWindows = true;
	}
	CCareerBaseBox::BringToFront();
}

void CounterStrikeViewport::UpdateSpectatorPanel()
{
	TeamFortressViewport::UpdateSpectatorPanel();
	m_pSpectatorGUI->UpdateTimer();
}

void CounterStrikeViewport::OnTick()
{
	TeamFortressViewport::OnTick();
	if ( m_pSpectatorGUI->IsGUIVisible() )
		m_pSpectatorGUI->UpdateTimer();
	if ( m_bOldStyleMenus && !IsVGUIMenuActive( MENU_INTRO ) )
		HideBackGround();
	if ( m_inClientUI )
		CCareerBaseBox::BringToFront();
	else
		CCareerBaseBox::UndoModal();
}

int CounterStrikeViewport::GetForceCamera()
{
	int iRetVal = 2;
	if ( !m_iFadeToBlack )
	{
		iRetVal = m_iForceChaseCam;
		if ( !iRetVal )
			iRetVal = m_iForceCamera;
	}
	return iRetVal;
}

int CounterStrikeViewport::MsgFunc_ForceCam( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iForceCamera = READ_BYTE();
	m_iForceChaseCam = READ_BYTE();
	m_iFadeToBlack = READ_BYTE();
	return 1;
}

int CounterStrikeViewport::MsgFunc_Location( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	short cl = READ_BYTE();
	if ( cl > 0 && cl <= MAX_PLAYERS )
	{
		strncpy( g_PlayerExtraInfo[cl].location, READ_STRING(), sizeof( g_PlayerExtraInfo[cl].location ) );
		GetClientVoiceHud()->UpdateLocation( cl, g_PlayerExtraInfo[cl].location );
	}
	return 1;
}

int CounterStrikeViewport::MsgFunc_TeamInfo( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	short cl = READ_BYTE();
	if ( cl > 0 && cl <= MAX_PLAYERS )
	{
		strncpy( g_PlayerExtraInfo[cl].teamname, READ_STRING(), sizeof( g_PlayerExtraInfo[cl].teamname ) );
		if ( !stricmp( g_PlayerExtraInfo[cl].teamname, "CT" ) )
			g_PlayerExtraInfo[cl].teamnumber = 2;
		else if ( !stricmp( g_PlayerExtraInfo[cl].teamname, "TERRORIST" ) )
			g_PlayerExtraInfo[cl].teamnumber = 1;
		else
			g_PlayerExtraInfo[cl].teamnumber = 0;
	}
	GetAllPlayersInfo();
	m_pClientScoreBoard->RebuildTeams( GetServerName(), gHUD.m_Teamplay != 0, m_pSpectatorGUI->IsVisible() );
	return 1;
}

int CounterStrikeViewport::MsgFunc_ScoreInfo( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	short cl = READ_BYTE();
	short frags = READ_SHORT();
	short deaths = READ_SHORT();
	short playerclass = READ_SHORT();
	// TeamInfo supplies the team in this viewport.
	READ_SHORT();

	if ( cl > 0 && cl <= MAX_PLAYERS )
	{
		g_PlayerExtraInfo[cl].frags = frags;
		g_PlayerExtraInfo[cl].deaths = deaths;
		g_PlayerExtraInfo[cl].playerclass = playerclass;
		if ( g_PlayerExtraInfo[cl].teamnumber < 0 )
			g_PlayerExtraInfo[cl].teamnumber = 0;

		if ( m_pTeamMenu )
			m_pTeamMenu->Update( TeamFortressViewport::GetMapName(), TeamFortressViewport::GetAllowSpectators() != 0,
				(const char **)m_sTeamNames, TeamFortressViewport::GetNumberOfTeams() );

		GetAllPlayersInfo();
		m_pClientScoreBoard->Update( GetServerName(), gHUD.m_Teamplay != 0, m_pSpectatorGUI->IsVisible() );
		m_pSpectatorGUI->UpdateSpectatorPlayerList();
	}
	return 1;
}

int CounterStrikeViewport::MsgFunc_TeamScore( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	const char *TeamName = READ_STRING();
	int i;
	for ( i = 1; i <= TeamFortressViewport::GetNumberOfTeams(); ++i )
	{
		if ( !strnicmp( TeamName, m_pClientScoreBoard->GetTeamName( i ), strlen( TeamName ) ) )
			break;
	}

	if ( i > TeamFortressViewport::GetNumberOfTeams() && i < MAX_PLAYERS )
	{
		TeamFortressViewport::SetNumberOfTeams( GetNumberOfTeams() + 1 );
		if ( !m_sTeamNames[i] || strlen( m_sTeamNames[i] ) < strlen( TeamName ) + 1 )
		{
			if ( m_sTeamNames[i] )
				free( m_sTeamNames[i] );
			m_sTeamNames[i] = (char *)malloc( strlen( TeamName ) + 1 );
		}

		strcpy( m_sTeamNames[i], TeamName );
		m_pClientScoreBoard->SetTeamName( i, TeamName );
	}

	m_pClientScoreBoard->SetTeamDetails( i, READ_SHORT(), 0 );
	return 1;
}

extern "C" void CL_DLLEXPORT HUD_ChatInputPosition( int *x, int *y )
{
	if ( gViewPortInterface )
		gViewPortInterface->ChatInputPosition( x, y );
}

EXPOSE_SINGLE_INTERFACE( CounterStrikeViewport, IClientVGUI, "VClientVGUI001" );
