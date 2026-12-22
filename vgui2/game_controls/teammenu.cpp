#include "UtlVector.h"
#include "game_controls/teammenu.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/RichText.h"
#include "vgui/IScheme.h"
#include "vgui/KeyValues.h"
#include "FileSystem.h"
#include "game_controls/iviewport.h"
#include "igameuifuncs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using namespace vgui2;

extern IGameUIFuncs *gameuifuncs;
void DuckMessage( const char *message );

const char *GetStringTeamColor( int i )
{
	switch ( (unsigned)i )
	{
	case 0: return "team0";
	case 1: return "team1";
	case 2: return "team2";
	case 3: return "team3";
	default: return "team4";
	}
}

CTeamMenu::CTeamMenu( Panel *parent ) : Frame( parent, "TeamMenu", true, false )
{
	m_iNumTeams = 0;
	m_iJumpKey = 0;
	m_iScoreBoardKey = 0;

	SetTitle( "", true );
	SetScheme( "ClientScheme" );
	SetMoveable( false );
	SetSizeable( false );
	SetTitleBarVisible( false );
	SetProportional( true );

	m_pMapInfo = new RichText( this, "MapInfo", true );
	m_pMapName = new Label( this, "mapname", "" );
	for ( int i = 0; i < 6; ++i )
	{
		char name[20];
		snprintf( name, sizeof(name), "teambutton%i", i );
		Button *newButton = new Button( this, name, "" );
		newButton->SetVisible( false );
		m_pTeamButtons.AddToTail( newButton );
	}
	LoadControlSettings( "Resource/UI/TeamMenu.res", NULL );
	InvalidateLayout( false, false );
}

CTeamMenu::~CTeamMenu()
{
}

void CTeamMenu::ApplySchemeSettings( IScheme *pScheme )
{
	Frame::ApplySchemeSettings( pScheme );
	m_pMapInfo->SetFgColor( pScheme->GetColor( "MapDescriptionText", Color( 255, 255, 255, 0 ) ) );
}

void CTeamMenu::AutoAssign()
{
	OnTeamButton( m_iNumTeams );
}

void CTeamMenu::Activate()
{
	Frame::Activate();
	if ( !m_iJumpKey )
		m_iJumpKey = gameuifuncs->GetVGUI2KeyCodeForBind( "jump" );
	if ( !m_iScoreBoardKey )
		m_iScoreBoardKey = gameuifuncs->GetVGUI2KeyCodeForBind( "showscores" );
}

void CTeamMenu::Update( const char *mapName, bool allowSpectators, const char **teamNames, int numTeams )
{
	m_pMapName->SetText( mapName );
	LoadMapPage( mapName );
	if ( teamNames && teamNames[0] )
		MakeTeamButtons( teamNames, numTeams );
}

void CTeamMenu::LoadMapPage( const char *mapName )
{
	char mapRES[4096];
	snprintf( mapRES, sizeof(mapRES), "maps/%s.txt", mapName );
	if ( !filesystem()->FileExists( mapRES ) )
	{
		if ( !filesystem()->FileExists( "maps/default.txt" ) )
			return;
		snprintf( mapRES, sizeof(mapRES), "maps/default.txt" );
	}

	FileHandle_t f = filesystem()->Open( mapRES, "r", NULL );
	int fileSize = filesystem()->Size( f );
	wchar_t *memBlock = (wchar_t *)malloc( fileSize + sizeof(wchar_t) );
	memset( memBlock, 0, fileSize + sizeof(wchar_t) );
	filesystem()->Read( memBlock, fileSize, f );
	memBlock[fileSize / sizeof(wchar_t)] = 0;
	if ( memBlock[0] == 0xfeff )
		m_pMapInfo->SetText( memBlock + 1 );
	else
		m_pMapInfo->SetText( (const char *)memBlock );
	m_pMapInfo->GotoTextStart();
	filesystem()->Close( f );
	free( memBlock );
	InvalidateLayout( false, false );
	Repaint();
}

void CTeamMenu::MakeTeamButtons( const char **teamNames, int numTeams )
{
	int i;
	m_iNumTeams = numTeams;
	for ( i = 0; i < m_pTeamButtons.Count(); ++i )
		m_pTeamButtons[i]->SetVisible( false );

	for ( i = 0; i <= numTeams + 1; ++i )
	{
		char buttonText[32];
		snprintf( buttonText, sizeof(buttonText), "&%i %s", i + 1, teamNames[i] );
		m_pTeamButtons[i]->SetText( buttonText );
		m_pTeamButtons[i]->SetCommand( new KeyValues( "TeamButton", "team", i ) );

		IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
		m_pTeamButtons[i]->SetArmedColor(
			pScheme->GetColor( GetStringTeamColor( i ), Color( 255, 255, 255, 255 ) ),
			pScheme->GetColor( "SelectionBG", Color( 255, 255, 255, 0 ) ) );
		m_pTeamButtons[i]->SetDepressedColor(
			pScheme->GetColor( GetStringTeamColor( i ), Color( 255, 255, 255, 255 ) ),
			pScheme->GetColor( "ButtonArmedBgColor", Color( 255, 255, 255, 0 ) ) );
		m_pTeamButtons[i]->SetDefaultColor(
			pScheme->GetColor( GetStringTeamColor( i ), Color( 255, 255, 255, 255 ) ),
			pScheme->GetColor( "ButtonDepressedBgColor", Color( 255, 255, 255, 0 ) ) );
		m_pTeamButtons[i]->SetVisible( true );
	}
}

void CTeamMenu::OnTeamButton( int team )
{
	char cmd[64];
	if ( team >= m_iNumTeams )
	{
		if ( team == m_iNumTeams )
			snprintf( cmd, sizeof(cmd), "jointeam 5" );
		else
		{
			// The original spectator path leaves cmd uninitialized before ClientCmd.
			DuckMessage( "#Spec_Duck" );
			gViewPortInterface->HideBackGround();
		}
	}
	else
		snprintf( cmd, sizeof(cmd), "jointeam %i", team + 1 );
	gViewPortInterface->GetClientDllInterface()->ClientCmd( cmd );
	SetVisible( false );
	OnClose();
}

void CTeamMenu::SetLabelText( const char *textEntryName, const char *text )
{
	Label *entry = dynamic_cast<Label *>( FindChildByName( textEntryName, false ) );
	if ( entry )
		entry->SetText( text );
}

void CTeamMenu::OnKeyCodePressed( KeyCode code )
{
	if ( code == KEY_PAD_ENTER || ( m_iJumpKey && m_iJumpKey == code ) )
		AutoAssign();
	else if ( m_iScoreBoardKey && m_iScoreBoardKey == code )
	{
		if ( !gViewPortInterface->IsScoreBoardVisible() )
		{
			gViewPortInterface->HideBackGround();
			gViewPortInterface->ShowScoreBoard();
			SetVisible( false );
		}
	}
	else
		Frame::OnKeyCodePressed( code );
}
