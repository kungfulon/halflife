#include "hud.h"
#include "cl_util.h"
#include "screenfade.h"
#include "cl_entity.h"
#include "parsemsg.h"
#include "demo_api.h"
#include "interface.h"
#include "vgui_TeamFortressViewport.h"
#include "CreateCommandMenu.h"
#include "vgui_controls/Menu.h"
#include "ClientScoreBoardDialog.h"
#include "SpectatorGUI.h"
#include "classmenu.h"
#include "clientmotd.h"
#include "teammenu.h"
#include "igameuifuncs.h"
#include "pm_shared.h"
#include "keydefs.h"
#include "../../../../common/stricmp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using namespace vgui2;

extern void COM_FileBase( const char *in, char *out );

int g_iPlayerClass;
int g_iTeamNumber;
int g_iUser1;
int g_iUser2;
int g_iUser3;

IViewPort *gViewPortInterface;
IViewPortMsgs *gViewPortMsgs;
IGameUIFuncs *gameuifuncs;

Panel *g_lastPanel;

char *sTFClassSelection[12] =
{
	"civilian", "scout", "sniper", "soldier", "demoman", "medic",
	"hwguy", "pyro", "spy", "engineer", "randompc", NULL
};

void DuckMessage( const char *str )
{
	static client_textmessage_t tst;
	static char tempString[128];

	strncpy( tempString, str, sizeof( tempString ) );
	client_textmessage_t *tempMessage = &tst;
	tempMessage->effect = 2;
	tempMessage->r1 = 255;
	tempMessage->g1 = 200;
	tempMessage->b1 = 0;
	tempMessage->a1 = 200;

	tempMessage->r2 = 0;
	tempMessage->g2 = 255;
	tempMessage->b2 = 0;
	tempMessage->a2 = 200;

	tempMessage->x = -1.0;
	tempMessage->y = -1.0;
	tempMessage->fadein = 0.01;
	tempMessage->fadeout = 0.7;
	tempMessage->fxtime = 0.07;
	tempMessage->holdtime = 6.0;
	tempMessage->pMessage = tempString;
	tempMessage->pName = "Spec_Duck";

	gHUD.m_Message.MessageAdd( tempMessage );
}

TeamFortressViewport::TeamFortressViewport()
{
	gViewPortInterface = this;
	gViewPortMsgs = this;
	m_bInitialized = false;
	m_iNumTeams = 0;
	m_szServerName[0] = 0;
}

TeamFortressViewport::~TeamFortressViewport()
{
	m_bInitialized = false;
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
	gameuifuncs = (IGameUIFuncs *)engineFactory( "VENGINE_GAMEUIFUNCS_VERSION001", NULL );
}

void TeamFortressViewport::Start()
{
	m_pBackGround = new CBackGroundPanel( NULL );
	m_pBackGround->SetZPos( -20 );
	m_pBackGround->SetVisible( false );

	m_pPrivateClientScoreBoard = new CClientScoreBoardDialog( NULL );
	m_pClientScoreBoard = m_pPrivateClientScoreBoard;
	m_pMOTD = new CClientMOTD( NULL );
	m_pPrivateSpectatorGUI = new CSpectatorGUI( NULL );
	m_pSpectatorGUI = m_pPrivateSpectatorGUI;
	m_pTeamMenu = new CTeamMenu( NULL );
	m_pClassMenu = new CClassMenu( NULL );
	m_pSpecHelp = new CSpecHelpWindow( NULL, m_pSpectatorGUI );
	m_pClassHelp = new CVGUITextWindow( NULL );
	m_pMapBriefing = new CVGUITextWindow( NULL );

	m_iCurrentTeamNumber = 0;
	m_pCommandMenu = CreateCommandMenu( "commandmenu.txt", g_iTeamNumber, m_pMOTD );

	HideAllVGUIMenu();

	m_iGotAllMOTD = 1;
	m_iRandomPC = 0;
	m_flScoreBoardLastUpdated = 0;
	g_iPlayerClass = 0;
	g_iTeamNumber = 0;
	strcpy( m_sMapName, "" );
	strcpy( m_szServerName, "" );
	for ( int i = 0; i < 5; ++i )
	{
		m_iValidClasses[i] = 0;
		strcpy( m_sTeamNames[i], "" );
	}
	m_bInitialized = true;
}

void TeamFortressViewport::ShowSpectatorGUI()
{
	if ( !m_bInitialized )
		return;

	m_pBackGround->SetVisible( false );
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

	if ( m_pSpectatorGUI->IsVisible() && g_iUser1 )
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
	if ( gEngfuncs.GetMaxClients() <= 1 )
		return;
	GetAllPlayersInfo();
	if ( !m_bInitialized )
		return;

	m_pClientScoreBoard->Activate( false );
	m_pClientScoreBoard->MoveToFront();
}

bool TeamFortressViewport::IsScoreBoardVisible()
{
	if ( !m_bInitialized )
		return false;

	return m_pClientScoreBoard->IsVisible();
}

void TeamFortressViewport::HideScoreBoard()
{
	if ( gHUD.m_iIntermission || !m_bInitialized )
		return;
	m_pClientScoreBoard->SetVisible( false );
	GetClientVoice()->StopSquelchMode();
}

void TeamFortressViewport::UpdateSpectatorPanel()
{
	char bottomText[128];
	int player = -1;
	const char *name;

	sprintf( bottomText, "#Spec_Mode%d", g_iUser1 );
	gHUD.m_Spectator.CheckSettings();
	if ( g_iUser2 > 0 && g_iUser2 <= gEngfuncs.GetMaxClients() && g_iUser1 != OBS_ROAMING )
		player = g_iUser2;

	// Preserve the original -1 sentinel, including its use as an index.
	if ( g_iUser1 == OBS_MAP_FREE && !gHUD.m_Spectator.m_pip->value )
		name = NULL;
	else
		name = g_PlayerInfoList[player].name;
	if ( player && name )
		strcpy( bottomText, name );

	char szMapName[64];
	COM_FileBase( gEngfuncs.pfnGetLevelName(), szMapName );
	m_pSpectatorGUI->Update( bottomText, player, g_iUser1, gEngfuncs.IsSpectateOnly(),
		gHUD.m_Spectator.m_iSpectatorNumber, szMapName );
	m_pSpectatorGUI->UpdateSpectatorPlayerList();
}

void TeamFortressViewport::ShowVGUIMenu( int iMenu )
{
	if ( !m_bInitialized )
		return;
	if ( gEngfuncs.pDemoAPI->IsPlayingback() )
		return;
	if ( gHUD.m_iIntermission && iMenu != MENU_INTRO )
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

void TeamFortressViewport::DisplayVGUIMenu( int iMenu )
{
	char cTitle[32];
	char sz[64];
	char *pfile;
	char *cText;
	char *pTitle;

	m_pBackGround->SetVisible( true );
	if ( m_pSpectatorGUI->IsGUIVisible() )
		HideSpectatorGUI();

	switch ( iMenu )
	{
	case MENU_TEAM:
		COM_FileBase( gEngfuncs.pfnGetLevelName(), m_sMapName );
		m_pTeamMenu->Update( m_sMapName, m_iAllowSpectators != 0, m_sTeamNames, m_iNumTeams );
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

	case MENU_CLASSHELP:
		switch ( g_iPlayerClass )
		{
		case 1: pTitle = "#Title_scout"; break;
		case 2: pTitle = "#Title_sniper"; break;
		case 3: pTitle = "#Title_soldier"; break;
		case 4: pTitle = "#Title_demoman"; break;
		case 5: pTitle = "#Title_medic"; break;
		case 6: pTitle = "#Title_hwguy"; break;
		case 7: pTitle = "#Title_pyro"; break;
		case 8: pTitle = "#Title_spy"; break;
		case 9: pTitle = "#Title_engineer"; break;
		case 11: pTitle = "#Title_civilian"; break;
		default: return;
		}
		if ( g_iPlayerClass == 11 )
			sprintf( sz, "classes/long_civilian.txt" );
		else
			sprintf( sz, "classes/long_%s.txt", sTFClassSelection[g_iPlayerClass] );
		cText = (char *)gEngfuncs.COM_LoadFile( sz, 5, NULL );
		m_pClassHelp->Activate( pTitle, cText );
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
			const char *level = gEngfuncs.pfnGetLevelName();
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

		pfile = (char *)gEngfuncs.COM_LoadFile( sz, 5, NULL );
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
		return m_pTeamMenu->IsVisible();

	case MENU_INTRO:
		return m_pMOTD->IsVisible();

	case MENU_CLASSHELP:
		return m_pClassHelp->IsVisible();

	case MENU_SPECHELP:
		return m_pSpecHelp->IsVisible();

	case MENU_MAPBRIEFING:
		return m_pMapBriefing->IsVisible();

	case MENU_CLASS:
		return m_pClassMenu->IsVisible();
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
	gHUD.m_TextMessage.MsgFunc_TextMsg( NULL, strlen( str ) + 1, str );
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
	if ( g_iUser1 != m_iUser1 || g_iUser2 != m_iUser2 )
	{
		m_iUser1 = g_iUser1;
		m_iUser2 = g_iUser2;
		UpdateSpectatorPanel();
	}

	if ( g_iUser1 && !IsSpectatorGUIVisible() && !IsAnyVGUIMenuActive() )
	{
		GetAllPlayersInfo();
		ShowSpectatorGUI();
	}
	else if ( !g_iUser1 && IsSpectatorGUIVisible() )
	{
		HideSpectatorGUI();
	}

	if ( IsSpectatorGUIVisible() )
	{
		GetAllPlayersInfo();
	}

	if ( m_pClientScoreBoard->IsVisible() && gHUD.m_flTime > m_flScoreBoardLastUpdated )
	{
		m_flScoreBoardLastUpdated = gHUD.m_flTime + 1.0;
		GetAllPlayersInfo();
		m_pClientScoreBoard->Update( m_szServerName, gHUD.m_Teamplay != 0, m_pSpectatorGUI->IsVisible() );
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
	}
}

int TeamFortressViewport::KeyInput( int down, int keynum, const char *pszCurrentBinding )
{
	if ( m_iUser1 && !gEngfuncs.Con_IsVisible() )
	{
		if ( down && ( keynum == K_ENTER || keynum == K_KP_ENTER ) )
			ShowVGUIMenu( MENU_TEAM );
	}

	return 1;
}

void TeamFortressViewport::InputPlayerSpecial()
{
	if ( m_bInitialized && g_iPlayerClass != 8 && g_iPlayerClass != 9 )
		gEngfuncs.pfnClientCmd( "_special" );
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
	m_pClientScoreBoard->SetMouseInput( false );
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
	m_pClientScoreBoard->RebuildTeams( m_szServerName, gHUD.m_Teamplay != 0, m_pSpectatorGUI->IsVisible() );
}

void TeamFortressViewport::DeathMsg( int killer, int victim )
{
	m_pClientScoreBoard->DeathMsg( killer, victim );
	if ( victim == gEngfuncs.GetLocalPlayer()->index )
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
	m_PendingDialogs.Purge();
}

void TeamFortressViewport::OnLevelChange()
{
	strcpy( m_sMapName, "" );
	gViewPortInterface->HideAllVGUIMenu();
}

const char *TeamFortressViewport::GetMapName()
{
	if ( !m_sMapName[0] )
		COM_FileBase( gEngfuncs.pfnGetLevelName(), m_sMapName );

	return m_sMapName;
}

void TeamFortressViewport::ShowCommandMenu()
{
	m_pCommandMenu->SetVisible( true );
}

void TeamFortressViewport::HideCommandMenu()
{
	m_pCommandMenu->SetVisible( false );
}

int TeamFortressViewport::IsCommandMenuVisible()
{
	return m_pCommandMenu->IsVisible();
}

void EXPORT HUD_ChatInputPosition( int *x, int *y )
{
	if ( gViewPortInterface )
		gViewPortInterface->ChatInputPosition( x, y );
}

void TeamFortressViewport::ChatInputPosition( int *x, int *y )
{
	if ( g_iUser1 || gEngfuncs.IsSpectateOnly() )
	{
		if ( !gHUD.m_Spectator.m_pip->value )
			*y = m_pSpectatorGUI->GetTopBarHeight() + 5;
		else
			*y = gHUD.m_Spectator.m_OverviewData.insetWindowHeight + 5;
	}
}

int TeamFortressViewport::MsgFunc_ValClass( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	for ( int i = 0; i < 5; i++ )
		m_iValidClasses[i] = READ_SHORT();

	m_pClassMenu->Update( m_iValidClasses, 5 );
	return 1;
}

int TeamFortressViewport::MsgFunc_TeamNames( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iNumTeams = READ_BYTE();
	for ( int i = 0; i < m_iNumTeams; i++ )
	{
		strncpy( m_sTeamNames[i], READ_STRING(), sizeof( m_sTeamNames[i] ) );
		strcpy( g_TeamInfo[i + 1].name, m_sTeamNames[i] );
	}
	strncpy( m_sTeamNames[m_iNumTeams], "#Team_AutoAssign", sizeof( m_sTeamNames[0] ) );
	strncpy( m_sTeamNames[m_iNumTeams + 1], "#Menu_Spectate", sizeof( m_sTeamNames[0] ) );
	if ( m_pTeamMenu )
		m_pTeamMenu->Update( m_sMapName, m_iAllowSpectators, m_sTeamNames, m_iNumTeams );
	return 1;
}

int TeamFortressViewport::MsgFunc_Feign( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_bIsFeigning = READ_BYTE() != 0;
	return 1;
}

int TeamFortressViewport::MsgFunc_Detpack( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_bIsSettingDetpack = READ_BYTE() != 0;
	return 1;
}

int TeamFortressViewport::MsgFunc_VGUIMenu( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	int iMenu = READ_BYTE();
	if ( iMenu == MENU_MAPBRIEFING )
	{
		strncpy( m_sMapName, READ_STRING(), sizeof( m_sMapName ) );
		m_sMapName[sizeof( m_sMapName ) - 1] = 0;
	}
	ShowVGUIMenu( iMenu );
	return 1;
}

int TeamFortressViewport::MsgFunc_MOTD( const char *pszName, int iSize, void *pbuf )
{
	if ( m_iGotAllMOTD )
		m_szMOTD[0] = 0;

	BEGIN_READ( pbuf, iSize );
	m_iGotAllMOTD = READ_BYTE();
	int roomInArray = sizeof( m_szMOTD ) - strlen( m_szMOTD ) - 1;
	strncat( m_szMOTD, READ_STRING(), roomInArray > 0 ? roomInArray : 0 );
	m_szMOTD[sizeof( m_szMOTD ) - 1] = 0;

	if ( m_iGotAllMOTD && !gEngfuncs.IsSpectateOnly() )
		ShowVGUIMenu( MENU_INTRO );
	return 1;
}

int TeamFortressViewport::MsgFunc_BuildSt( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iBuildState = READ_SHORT();
	return 1;
}

int TeamFortressViewport::MsgFunc_RandomPC( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iRandomPC = READ_BYTE();
	return 1;
}

int TeamFortressViewport::MsgFunc_ServerName( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	strncpy( m_szServerName, READ_STRING(), sizeof( m_szServerName ) );
	m_szServerName[sizeof( m_szServerName ) - 1] = 0;
	return 1;
}

int TeamFortressViewport::MsgFunc_ScoreInfo( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	short cl = READ_BYTE();
	short frags = READ_SHORT();
	short deaths = READ_SHORT();
	short playerclass = READ_SHORT();
	short teamnumber = READ_SHORT();

	if ( cl > 0 && cl <= MAX_PLAYERS )
	{
		g_PlayerExtraInfo[cl].frags = frags;
		g_PlayerExtraInfo[cl].deaths = deaths;
		g_PlayerExtraInfo[cl].playerclass = playerclass;
		g_PlayerExtraInfo[cl].teamnumber = teamnumber;
		if ( g_PlayerExtraInfo[cl].teamnumber < 0 )
			g_PlayerExtraInfo[cl].teamnumber = 0;

		if ( m_pTeamMenu )
			m_pTeamMenu->Update( m_sMapName, m_iAllowSpectators, m_sTeamNames, m_iNumTeams );

		GetAllPlayersInfo();
		m_pClientScoreBoard->Update( m_szServerName, gHUD.m_Teamplay, m_pSpectatorGUI->IsVisible() );
		m_pSpectatorGUI->UpdateSpectatorPlayerList();
	}
	return 1;
}

int TeamFortressViewport::MsgFunc_TeamScore( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	const char *TeamName = READ_STRING();
	int i;
	for ( i = 1; i <= m_iNumTeams; ++i )
	{
		if ( !strnicmp( TeamName, g_TeamInfo[i].name, strlen( TeamName ) ) )
			break;
	}

	if ( i > m_iNumTeams && i < MAX_PLAYERS )
	{
		++m_iNumTeams;
		strcpy( g_TeamInfo[i].name, TeamName );
	}
	g_TeamInfo[i].scores_overriden = TRUE;
	g_TeamInfo[i].frags = READ_SHORT();
	g_TeamInfo[i].deaths = READ_SHORT();
	return 1;
}

int TeamFortressViewport::MsgFunc_TeamInfo( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	short cl = READ_BYTE();
	if ( cl > 0 && cl <= MAX_PLAYERS )
	{
		strncpy( g_PlayerExtraInfo[cl].teamname, READ_STRING(), sizeof( g_PlayerExtraInfo[cl].teamname ) );
	}

	GetAllPlayersInfo();
	m_pClientScoreBoard->RebuildTeams( m_szServerName, gHUD.m_Teamplay, m_pSpectatorGUI->IsVisible() );
	return 1;
}

int TeamFortressViewport::MsgFunc_Spectator( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	short cl = READ_BYTE();
	if ( cl > 0 && cl <= MAX_PLAYERS )
		g_IsSpectator[cl] = READ_BYTE();
	return 1;
}

int TeamFortressViewport::MsgFunc_AllowSpec( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iAllowSpectators = READ_BYTE();
	if ( m_pTeamMenu )
		m_pTeamMenu->Update( m_sMapName, m_iAllowSpectators, m_sTeamNames, m_iNumTeams );
	return 1;
}

int TeamFortressViewport::MsgFunc_ResetFade( const char *pszName, int iSize, void *pbuf )
{
	return 1;
}

int TeamFortressViewport::MsgFunc_SpecFade( const char *pszName, int iSize, void *pbuf )
{
	return 1;
}

void TeamFortressViewport::Shutdown()
{
}
