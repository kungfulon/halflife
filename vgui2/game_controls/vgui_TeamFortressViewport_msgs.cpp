#include "hud.h"
#include "parsemsg.h"
#include "game_controls/vgui_TeamFortressViewport.h"
#include "game_controls/teammenu.h"
#include "game_controls/classmenu.h"
#include "vgui/ILocalize.h"
#include "../../common/stricmp.h"

#include <stdlib.h>
#include <wchar.h>

using namespace vgui2;

void DuckMessage( const char *str )
{
	static client_textmessage_t tst;
	static char tempString[128];

	strncpy( tempString, str, sizeof( tempString ) );
	client_textmessage_t *tempMessage = &tst;
	tempMessage->effect = 2;
	tempMessage->r1 = 40;
	tempMessage->g1 = 255;
	tempMessage->b1 = 40;
	tempMessage->a1 = 200;

	tempMessage->r2 = 0;
	tempMessage->g2 = 255;
	tempMessage->b2 = 0;
	tempMessage->a2 = 200;

	tempMessage->x = -1.0;
	tempMessage->y = 0.7;
	tempMessage->fadein = 0.01;
	tempMessage->fadeout = 0.7;
	tempMessage->fxtime = 0.07;
	tempMessage->holdtime = 6.0;
	tempMessage->pMessage = tempString;
	tempMessage->pName = "Spec_Duck";

	gViewPortInterface->GetClientDllInterface()->MessageAdd( tempMessage );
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
		int teamNum = i;
		const char *newName = READ_STRING();

		if ( !m_sTeamNames[teamNum] || strlen( m_sTeamNames[teamNum] ) < strlen( newName ) + 1 )
		{
			if ( m_sTeamNames[teamNum] )
				free( m_sTeamNames[teamNum] );

			m_sTeamNames[teamNum] = (char *)malloc( strlen( newName ) + 1 );
			memset( m_sTeamNames[teamNum], 0, strlen( newName ) + 1 );
		}

		strcpy( m_sTeamNames[teamNum], newName );
		m_pClientScoreBoard->SetTeamName( i + 1, m_sTeamNames[teamNum] );
	}

	if ( !m_sTeamNames[m_iNumTeams] )
		m_sTeamNames[m_iNumTeams] = (char *)malloc( sizeof( "#Team_AutoAssign" ) );
	strcpy( m_sTeamNames[m_iNumTeams], "#Team_AutoAssign" );

	if ( !m_sTeamNames[m_iNumTeams + 1] )
		m_sTeamNames[m_iNumTeams + 1] = (char *)malloc( sizeof( "#Menu_Spectate" ) );
	strcpy( m_sTeamNames[m_iNumTeams + 1], "#Menu_Spectate" );

	if ( m_pTeamMenu )
		m_pTeamMenu->Update( m_sMapName, m_iAllowSpectators, (const char **)m_sTeamNames, m_iNumTeams );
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
	m_iIsSettingDetpack = READ_BYTE();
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

int TeamFortressViewport::MsgFunc_TutorText( const char *pszName, int iSize, void *pbuf )
{
	wchar_t str1[1024];
	wchar_t str2[1024];

	BEGIN_READ( pbuf, iSize );
	char *incomingString = READ_STRING();
	wchar_t *translatedString = localize()->Find( incomingString );
	if ( translatedString )
		wcscpy( str1, translatedString );
	else
		swprintf( str1, 1024, L"%hs", incomingString );

	int numArgs = READ_BYTE();
	for ( int arg = 0; arg < numArgs; ++arg )
	{
		wchar_t searchStr[32];
		swprintf( searchStr, 32, L"%%s%d", arg + 1 );
		wchar_t *substr1 = wcsstr( str1, searchStr );
		if ( !substr1 )
			break;

		wcsncpy( str2, str1, substr1 - str1 );
		wchar_t *substr2 = str2 + (substr1 - str1);
		*substr2 = READ_BYTE();
		while ( *substr2 )
			*++substr2 = READ_BYTE();

		wcscpy( substr2, substr1 + wcslen( searchStr ) );
		wcscpy( str1, str2 );
	}

	int id = READ_SHORT();
	int isSpectator = READ_SHORT();
	int msgClass = READ_SHORT();
	ShowTutorTextWindow( str1, id, msgClass, isSpectator );
	return 1;
}

int TeamFortressViewport::MsgFunc_TutorLine( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	int entindex = READ_SHORT();
	int id = READ_SHORT();
	ShowTutorLine( entindex, id );
	return 1;
}

int TeamFortressViewport::MsgFunc_TutorState( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	const char *str = READ_STRING();
	const wchar_t *wstr = localize()->Find( str );
	if ( wstr )
		ShowTutorState( wstr );

	// The original also sends the unlocalized label after a successful lookup.
	wchar_t label[1024];
	swprintf( label, 1024, L"%hs", str );
	ShowTutorState( label );
	return 1;
}

int TeamFortressViewport::MsgFunc_TutorClose( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	CloseTutorTextWindow();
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
			m_pTeamMenu->Update( m_sMapName, m_iAllowSpectators, (const char **)m_sTeamNames, m_iNumTeams );

		GetAllPlayersInfo();
		m_pClientScoreBoard->Update( m_szServerName, m_pClientDllInterface->TeamPlay(), m_pSpectatorGUI->IsVisible() );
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
		if ( !strnicmp( TeamName, m_pClientScoreBoard->GetTeamName( i ), strlen( TeamName ) ) )
			break;
	}

	if ( i > m_iNumTeams && i < MAX_PLAYERS )
	{
		++m_iNumTeams;
		if ( !m_sTeamNames[i] || strlen( m_sTeamNames[i] ) < strlen( TeamName ) + 1 )
		{
			if ( m_sTeamNames[i] )
				free( m_sTeamNames[i] );
			m_sTeamNames[i] = (char *)malloc( strlen( TeamName ) + 1 );
		}

		strcpy( m_sTeamNames[i], TeamName );
		m_pClientScoreBoard->SetTeamName( i, TeamName );
	}

	// The message is read right to left by the target compiler.
	m_pClientScoreBoard->SetTeamDetails( i, READ_SHORT(), READ_SHORT() );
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
	m_pClientScoreBoard->RebuildTeams( m_szServerName, m_pClientDllInterface->TeamPlay(), m_pSpectatorGUI->IsVisible() );
	return 1;
}

int TeamFortressViewport::MsgFunc_Spectator( const char *pszName, int iSize, void *pbuf )
{
	return 1;
}

int TeamFortressViewport::MsgFunc_AllowSpec( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iAllowSpectators = READ_BYTE();
	if ( m_pTeamMenu )
		m_pTeamMenu->Update( m_sMapName, m_iAllowSpectators, (const char **)m_sTeamNames, m_iNumTeams );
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
