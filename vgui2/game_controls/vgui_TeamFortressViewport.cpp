#include "game_controls/vgui_TeamFortressViewport.h"
#include "game_controls/ClientScoreBoardDialog.h"
#include "game_controls/SpectatorGUI.h"
#include "game_controls/TutorWindowManager.h"
#include "game_controls/classmenu.h"
#include "game_controls/clientmotd.h"
#include "game_controls/commandmenu.h"
#include "game_controls/teammenu.h"
#include "igameuifuncs.h"
#include "pm_shared.h"
#include "keydefs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using namespace vgui2;

void DuckMessage( const char *str );

IViewPort *gViewPortInterface;
IViewPortMsgs *gViewPortMsgs;
IGameUIFuncs *gameuifuncs;

Panel *g_lastPanel;

TeamFortressViewport::TeamFortressViewport()
{
	gViewPortInterface = this;
	gViewPortMsgs = this;
	m_pClientDllInterface = NULL;
	m_bInitialized = false;
	m_iNumTeams = 0;
	m_szServerName[0] = 0;
}

TeamFortressViewport::~TeamFortressViewport()
{
	m_bInitialized = false;
	for ( int i = 0; i < 5; ++i )
	{
		if ( m_sTeamNames[i] )
			free( m_sTeamNames[i] );
	}
}

void TeamFortressViewport::Initialize( CreateInterfaceFn *factories, int count )
{
	CreateInterfaceFn fileSystemFactory = factories[2];
	CreateInterfaceFn vguiFactory = factories[1];
	CreateInterfaceFn engineFactory = factories[0];
	CreateInterfaceFn gameuiFactory = factories[3];

	m_FactoryList[0] = Sys_GetFactoryThis();
	m_FactoryList[1] = engineFactory;
	m_FactoryList[2] = vguiFactory;
	m_FactoryList[3] = fileSystemFactory;
	m_FactoryList[4] = gameuiFactory;

	VGuiControls_Init( "ClientUI", m_FactoryList, 5 );
	scheme()->LoadSchemeFromFile( "Resource/ClientScheme.res", "ClientScheme" );
	scheme()->LoadSchemeFromFile( "Resource/TutorScheme.res", "TutorScheme" );
	gameuifuncs = (IGameUIFuncs *)engineFactory( "VENGINE_GAMEUIFUNCS_VERSION001", NULL );
}

void TeamFortressViewport::Start()
{
	m_pBackGround = new CBackGroundPanel( NULL );
	m_pBackGround->SetZPos( -20 );
	m_pBackGround->SetVisible( false );

	m_pPrivateClientScoreBoard = SETUP_PANEL( new CClientScoreBoardDialog( NULL ) );
	m_pClientScoreBoard = m_pPrivateClientScoreBoard;
	m_pMOTD = new CClientMOTD( NULL );
	m_pPrivateSpectatorGUI = new CSpectatorGUI( NULL );
	m_pSpectatorGUI = m_pPrivateSpectatorGUI;
	m_pTeamMenu = new CTeamMenu( NULL );
	m_pClassMenu = new CClassMenu( NULL, true );
	m_pSpecHelp = new CSpecHelpWindow( NULL, m_pSpectatorGUI );
	m_pClassHelp = new CVGUITextWindow( NULL );
	m_pMapBriefing = new CVGUITextWindow( NULL );

	m_pTutorWindowManager = new TutorWindowManager;
	m_iCurrentTeamNumber = 0;
	m_pCommandMenu = new CCommandMenu( NULL, "commandmenu.txt" );

	HideAllVGUIMenu();
	m_pClientScoreBoard->Reset();

	m_iGotAllMOTD = 1;
	m_iRandomPC = 0;
	m_flScoreBoardLastUpdated = 0;
	strcpy( m_sMapName, "" );
	strcpy( m_szServerName, "" );
	for ( int i = 0; i < 5; ++i )
	{
		m_iValidClasses[i] = 0;
		m_sTeamNames[i] = NULL;
	}
	m_bInitialized = true;
}

void TeamFortressViewport::Shutdown()
{
}

void TeamFortressViewport::ShowSpectatorGUI()
{
	if ( !m_bInitialized )
		return;

	m_pBackGround->SetVisible( false );
	m_pSpecHelp->SetSpectatorInterface( m_pSpectatorGUI );
	m_pSpectatorGUI->Activate();
}

void TeamFortressViewport::ShowSpectatorGUIBar()
{
	if ( !m_bInitialized )
		return;

	m_pBackGround->SetVisible( false );
	m_pSpectatorGUI->ShowBottomBar();
}

void TeamFortressViewport::HideSpectatorGUI()
{
	if ( !m_bInitialized )
		return;

	if ( m_pSpectatorGUI->IsGUIVisible() && m_pClientDllInterface->IsSpectator() )
		DuckMessage( "#Spec_Duck" );
	m_pSpectatorGUI->HideGUI();
}

void TeamFortressViewport::DeactivateSpectatorGUI()
{
	if ( !m_bInitialized )
		return;

	m_pSpectatorGUI->DeactivateGUI();
	DuckMessage( "#Spec_Duck" );
}

bool TeamFortressViewport::IsSpectatorGUIVisible()
{
	if ( !m_bInitialized )
		return false;

	return m_pSpectatorGUI->IsGUIVisible();
}

bool TeamFortressViewport::IsSpectatorBarVisible()
{
	if ( !m_bInitialized )
		return false;

	return m_pSpectatorGUI->IsActiveGUIVisible();
}

void TeamFortressViewport::SpectatorGUIEnableInsetView( int value )
{
	m_pSpectatorGUI->EnableInsetView( value );
}

void TeamFortressViewport::SetSpectatorBanner( const char *image )
{
	m_pSpectatorGUI->SetImage( image );
}

void TeamFortressViewport::ShowScoreBoard()
{
	if ( !CanShowScoreBoard() )
		return;
	GetAllPlayersInfo();
	if ( !m_bInitialized )
		return;

	m_pClientScoreBoard->Activate( false );
	m_pClientScoreBoard->MoveToFront();
}

bool TeamFortressViewport::CanShowScoreBoard()
{
	return m_pClientDllInterface->GetMaxPlayers() > 1;
}

bool TeamFortressViewport::IsScoreBoardVisible()
{
	if ( !m_bInitialized )
		return false;

	return m_pClientScoreBoard->IsVisible();
}

void TeamFortressViewport::HideScoreBoard()
{
	if ( m_pClientDllInterface->InIntermission() || !m_bInitialized )
		return;

	m_pClientScoreBoard->SetVisible( false );
	if ( m_PendingDialogs.Count() > 0 )
	{
		int menu = m_PendingDialogs.Head();
		m_pBackGround->SetVisible( true );
		if ( m_pSpectatorGUI->IsGUIVisible() )
			HideSpectatorGUI();
		DisplayVGUIMenu( menu );
	}
	m_pClientDllInterface->GameVoice_StopSquelchMode();
}

void TeamFortressViewport::UpdateSpectatorPanel()
{
	char bottomText[128];
	int player = -1;
	const char *name;
	snprintf( bottomText, sizeof( bottomText ), "#Spec_Mode%d", m_pClientDllInterface->SpectatorMode() );

	m_pClientDllInterface->CheckSettings();

	if ( m_pClientDllInterface->SpectatorTarget() > 0 &&
		 m_pClientDllInterface->SpectatorTarget() <= m_pClientDllInterface->GetMaxPlayers() &&
		 m_pClientDllInterface->SpectatorMode() != OBS_ROAMING )
	{
		player = m_pClientDllInterface->SpectatorTarget();
	}

	if ( ( m_pClientDllInterface->SpectatorMode() == OBS_MAP_FREE && !m_pClientDllInterface->PipInsetOff() ) || player == -1 )
		name = NULL;
	else
		name = m_pClientDllInterface->GetPlayerInfo( player ).name;

	if ( player > 0 && name )
	{
		strncpy( bottomText, name, sizeof( bottomText ) );
		bottomText[sizeof( bottomText ) - 1] = 0;
	}

	char szMapName[128];
	m_pClientDllInterface->COM_FileBase( (char *)m_pClientDllInterface->GetLevelName(), szMapName );

	if ( player > 0 )
	{
		m_pSpectatorGUI->Update( bottomText, player, m_pClientDllInterface->SpectatorMode(),
			m_pClientDllInterface->IsSpectateOnly(), m_pClientDllInterface->SpectatorNumber(), szMapName );
		m_pSpectatorGUI->UpdateSpectatorPlayerList();
	}
}

void TeamFortressViewport::ShowVGUIMenu( int iMenu )
{
	if ( !m_bInitialized )
		return;
	if ( m_pClientDllInterface->IsDemoPlayingBack() )
		return;
	if ( m_pClientDllInterface->InIntermission() && iMenu != MENU_INTRO )
		return;

	if ( !m_PendingDialogs.Count() )
	{
		m_PendingDialogs.Insert( iMenu );
		m_pBackGround->SetVisible( true );
		if ( m_pSpectatorGUI->IsGUIVisible() )
			HideSpectatorGUI();
		DisplayVGUIMenu( iMenu );
	}
	else if ( !m_PendingDialogs.Check( iMenu ) )
	{
		m_PendingDialogs.Insert( iMenu );
	}
}

void TeamFortressViewport::ShowTutorTextWindow( const wchar_t *szString, int id, int msgClass, int isSpectator )
{
	if ( m_bInitialized )
		m_pTutorWindowManager->NewTutorWindow( szString, id, msgClass, isSpectator );
}

void TeamFortressViewport::ShowTutorLine( int entindex, int id )
{
	if ( m_bInitialized )
		m_pTutorWindowManager->NewTutorLine( entindex, id );
}

void TeamFortressViewport::ShowTutorState( const wchar_t *szString )
{
}

void TeamFortressViewport::CloseTutorTextWindow()
{
	if ( m_bInitialized )
		m_pTutorWindowManager->CloseTutorTextWindow();
}

bool TeamFortressViewport::IsTutorTextWindowOpen() const
{
	if ( !m_bInitialized )
		return false;

	return m_pTutorWindowManager->IsTutorTextWindowOpen();
}

void TeamFortressViewport::DisplayVGUIMenu( int iMenu )
{
	char cTitle[32];
	char sz[64];
	char *pfile;

	m_pBackGround->SetVisible( true );
	if ( m_pSpectatorGUI->IsGUIVisible() )
		HideSpectatorGUI();

	switch ( iMenu )
	{
	case MENU_TEAM:
		m_pClientDllInterface->COM_FileBase( (char *)m_pClientDllInterface->GetLevelName(), m_sMapName );
		m_pTeamMenu->Update( m_sMapName, m_iAllowSpectators != 0, (const char **)m_sTeamNames, m_iNumTeams );
		m_pTeamMenu->Activate();
		break;

	case MENU_INTRO:
		if ( !m_szServerName || !m_szServerName[0] )
			strncpy( cTitle, "Half-Life", sizeof( cTitle ) );
		else
			strncpy( cTitle, m_szServerName, sizeof( cTitle ) );
		cTitle[sizeof( cTitle ) - 1] = 0;
		m_pMOTD->Activate( cTitle, m_szMOTD );
		break;

	case MENU_MAPBRIEFING:
		if ( m_sMapName && m_sMapName[0] )
		{
			strcpy( sz, "maps/" );
			strcat( sz, m_sMapName );
			strcat( sz, ".txt" );
		}
		else
		{
			const char *level = m_pClientDllInterface->GetLevelName();
			if ( !level )
				return;

			strcpy( sz, level );
			char *ch = strchr( sz, '.' );
			*ch = 0;
			strcat( sz, ".txt" );

			strcpy( m_sMapName, level );
			ch = strchr( m_sMapName, '.' );
			if ( ch )
				*ch = 0;

			ch = strchr( m_sMapName, '/' );
			if ( ch )
				memmove( m_sMapName, ch + 1, strlen( ch ) + 1 );
		}

		pfile = (char *)m_pClientDllInterface->COM_LoadFile( sz, 5, NULL );
		strncpy( cTitle, m_sMapName, sizeof( cTitle ) );
		cTitle[sizeof( cTitle ) - 1] = 0;
		m_pMapBriefing->Activate( cTitle, pfile );
		break;

	case MENU_SPECHELP:
		m_pSpectatorGUI->SetVisible( false );
		m_pSpecHelp->Activate( "#Spec_Help_Title", "#Spec_Help_Text" );
		break;

	case MENU_CLASS:
		m_pClassMenu->Update( m_iValidClasses, 5 );
		m_pClassMenu->Activate();
		break;
	}
}

bool TeamFortressViewport::IsVGUIMenuActive( int iMenu )
{
	switch ( iMenu )
	{
	case MENU_TEAM:
		return m_pTeamMenu->IsVisible() || m_pClientScoreBoard->IsVisible();

	case MENU_INTRO:
		return m_pMOTD->IsVisible() || m_pClientScoreBoard->IsVisible();

	case MENU_CLASSHELP:
		return m_pClassHelp->IsVisible();

	case MENU_SPECHELP:
		return m_pSpecHelp->IsVisible();

	case MENU_MAPBRIEFING:
		return m_pMapBriefing->IsVisible();

	case MENU_CLASS:
		return m_pClassMenu->IsVisible() || m_pClientScoreBoard->IsVisible();
	}
	return false;
}

void TeamFortressViewport::HideVGUIMenu( int iMenu )
{
	switch ( iMenu )
	{
	case MENU_TEAM:
		m_pTeamMenu->SetVisible( false );
		break;
	case MENU_INTRO:
		m_pMOTD->SetVisible( false );
		break;
	case MENU_CLASSHELP:
		m_pClassHelp->SetVisible( false );
		break;
	case MENU_SPECHELP:
		m_pSpecHelp->SetVisible( false );
		break;
	case MENU_MAPBRIEFING:
		m_pMapBriefing->SetVisible( false );
		break;
	case MENU_CLASS:
		m_pClassMenu->SetVisible( false );
		break;
	}
}

bool TeamFortressViewport::AllowedToPrintText()
{
	int iId = GetCurrentMenuID();
	if ( iId == MENU_TEAM || iId == MENU_CLASS || iId == MENU_INTRO || iId == MENU_CLASSHELP )
		return false;
	return true;
}

void HudMessage( char *str )
{
	gViewPortInterface->GetClientDllInterface()->MessageHud( NULL, strlen( str ) + 1, str );
}

int GetValidClasses( int playerClass )
{
	return gViewPortInterface->GetValidClasses( playerClass );
}

void TeamFortressViewport::GetAllPlayersInfo()
{
}

void TeamFortressViewport::OnTick()
{
	if ( m_pClientDllInterface->SpectatorMode() != m_iUser1 || m_pClientDllInterface->SpectatorTarget() != m_iUser2 )
	{
		m_iUser1 = m_pClientDllInterface->SpectatorMode();
		m_iUser2 = m_pClientDllInterface->SpectatorTarget();
		UpdateSpectatorPanel();
	}

	if ( m_pClientDllInterface->SpectatorMode() && !IsSpectatorGUIVisible() && !IsAnyVGUIMenuActive() )
	{
		GetAllPlayersInfo();
		ShowSpectatorGUI();
	}
	else if ( !m_pClientDllInterface->SpectatorMode() && IsSpectatorGUIVisible() )
	{
		HideSpectatorGUI();
	}

	if ( IsSpectatorGUIVisible() )
	{
		GetAllPlayersInfo();
	}

	if ( m_pClientScoreBoard->IsVisible() && m_pClientDllInterface->HudTime() > m_flScoreBoardLastUpdated )
	{
		m_flScoreBoardLastUpdated = m_pClientDllInterface->HudTime() + 1.0;
		GetAllPlayersInfo();
		m_pClientScoreBoard->Update( m_szServerName, m_pClientDllInterface->TeamPlay() != 0, m_pSpectatorGUI->IsVisible() );
	}

	if ( m_PendingDialogs.Count() > 1 && !IsVGUIMenuActive( m_PendingDialogs.Head() ) )
	{
		m_PendingDialogs.RemoveAtHead();
		int menu = m_PendingDialogs.Head();
		m_pBackGround->SetVisible( true );
		if ( m_pSpectatorGUI->IsGUIVisible() )
			HideSpectatorGUI();
		DisplayVGUIMenu( menu );
	}
	else if ( m_PendingDialogs.Count() == 1 && !IsVGUIMenuActive( m_PendingDialogs.Head() ) )
	{
		m_PendingDialogs.RemoveAtHead();
		m_pBackGround->SetVisible( false );
	}
	else if ( m_PendingDialogs.Count() == 0 && m_pBackGround->IsVisible() == true )
	{
		m_pBackGround->SetVisible( false );
	}

	m_pTutorWindowManager->Think( m_pClientDllInterface->HudTime() );
}

int TeamFortressViewport::KeyInput( int down, int keynum, const char *pszCurrentBinding )
{
	if ( m_iUser1 && down && ( keynum == K_ENTER || keynum == K_KP_ENTER ) )
		ShowVGUIMenu( MENU_TEAM );

	return 1;
}

void TeamFortressViewport::InputPlayerSpecial()
{
	if ( m_bInitialized )
		m_pClientDllInterface->ClientCmd( "_special" );
}

void TeamFortressViewport::SetParent( VPANEL parent )
{
	m_pBackGround->SetParent( parent );
	m_pClientScoreBoard->SetParent( parent );
	m_pMOTD->SetParent( parent );
	m_pSpectatorGUI->SetParent( parent );
	m_pTeamMenu->SetParent( parent );
	m_pClassMenu->SetParent( parent );
	m_pSpecHelp->SetParent( parent );
	m_pClassHelp->SetParent( parent );
	m_pMapBriefing->SetParent( parent );
	m_pCommandMenu->SetParent( parent );
	m_pClientScoreBoard->SetMouseInputEnabled( false );
}

void TeamFortressViewport::ActivateClientUI()
{
}

void TeamFortressViewport::HideClientUI()
{
}

void TeamFortressViewport::UpdateScoreBoard()
{
	GetAllPlayersInfo();
	m_pClientScoreBoard->RebuildTeams( m_szServerName, m_pClientDllInterface->TeamPlay() != 0, m_pSpectatorGUI->IsVisible() );
}

void TeamFortressViewport::DeathMsg( int killer, int victim )
{
	m_pClientScoreBoard->DeathMsg( killer, victim );
	if ( victim == m_pClientDllInterface->GetLocalPlayerIndex() )
		UpdateSpectatorPanel();
}

void TeamFortressViewport::HideAllVGUIMenu()
{
	m_pTeamMenu->SetVisible( false );
	m_pClassMenu->SetVisible( false );
	m_pMOTD->SetVisible( false );
	m_pSpecHelp->SetVisible( false );
	m_pClassHelp->SetVisible( false );
	m_pMapBriefing->SetVisible( false );
	m_pSpectatorGUI->SetVisible( false );
	if ( m_pTutorWindowManager )
		m_pTutorWindowManager->CloseAllWindows();
	m_pCommandMenu->HideCommandMenu();
	m_PendingDialogs.Purge();
}

const char *TeamFortressViewport::GetMapName()
{
	if ( !m_sMapName[0] )
		m_pClientDllInterface->COM_FileBase( (char *)m_pClientDllInterface->GetLevelName(), m_sMapName );

	return m_sMapName;
}

void TeamFortressViewport::OnLevelChange()
{
	strcpy( m_sMapName, "" );
	m_flScoreBoardLastUpdated = 0;
	HideAllVGUIMenu();
	m_pClientScoreBoard->Reset();
	if ( m_pSpectatorGUI )
		m_pSpectatorGUI->SetVisible( false );
	if ( m_pClientScoreBoard )
		m_pClientScoreBoard->SetVisible( false );
}

void TeamFortressViewport::ShowCommandMenu()
{
	m_pCommandMenu->ShowCommandMenu();
}

void TeamFortressViewport::UpdateCommandMenu()
{
	m_pCommandMenu->UpdateCommandMenu();
}

void TeamFortressViewport::HideCommandMenu()
{
	m_pCommandMenu->HideCommandMenu();
}

int TeamFortressViewport::IsCommandMenuVisible()
{
	return m_pCommandMenu->IsVisible();
}

bool TeamFortressViewport::SlotInput( int iSlot )
{
	return m_pCommandMenu && m_pCommandMenu->SlotInput( iSlot );
}

void TeamFortressViewport::ChatInputPosition( int *x, int *y )
{
	if ( m_pClientDllInterface->SpectatorMode() || m_pClientDllInterface->IsSpectateOnly() )
	{
		if ( m_pClientDllInterface->PipInsetOff() )
		{
			*y = m_pSpectatorGUI->GetTopBarHeight() + 5;
		}
		else
		{
			int tmpX, tmpY, dummy;
			m_pClientDllInterface->InsetValues( tmpX, tmpY, dummy, dummy );
			*y = tmpY + 5;
		}
	}
}

VGuiLibraryInterface_t *TeamFortressViewport::GetClientDllInterface()
{
	return m_pClientDllInterface;
}

void TeamFortressViewport::SetClientDllInterface( VGuiLibraryInterface_t *clientInterface )
{
	m_pClientDllInterface = clientInterface;
}

void TeamFortressViewport::MakeSafeName( const char *oldName, char *newName, int newNameBufSize )
{
	int newpos = 0;
	for ( const char *p = oldName; *p && newpos < newNameBufSize - 1; ++p )
	{
		if ( p == oldName && *p == '#' )
		{
			newName[newpos] = '*';
			newpos++;
		}
		else if ( *p == '&' )
		{
			// The original checks space once per input character, including doubled ampersands.
			newName[newpos] = '&';
			newName[newpos + 1] = '&';
			newpos += 2;
		}
		else
		{
			newName[newpos] = *p;
			newpos++;
		}
	}
	newName[newpos] = 0;
}
