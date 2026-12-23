#include <stdio.h>
#include <string.h>
#include "../../../common/stricmp.h"
#include "hud.h"
#include "cl_util.h"
#include "careermenus.h"
#include "careermatchendmenu.h"
#include "GameUI_Interfaces.h"
#include "GameUI/ICareerUI.h"
#include "game_controls/iviewport.h"
#include "vgui_controls/BitmapImagePanel.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Label.h"
#include "vgui/KeyValues.h"

using namespace vgui2;

void IN_ScoreUp();

CCSCareerMatchEndMenu::CCSCareerMatchEndMenu( Panel *parent )
	: CCSCareerBaseMenu( parent, "CSCareerMatchEnd", false )
{
	bool isCT = true;
	if ( g_pCareerUI && !g_pCareerUI->PlayAsCT() )
		isCT = false;
	int wins = isCT ? TheCareerMatchStatus.ctWins : TheCareerMatchStatus.tWins;
	int losses = isCT ? TheCareerMatchStatus.tWins : TheCareerMatchStatus.ctWins;

	char buf[32];
	sprintf( buf, "#Career_Match_%s", wins > losses ? "Win" : "Lose" );
	m_pResultLabel = new Label( this, "GameResultLabel", buf );
	m_pRetryButton = new Button( this, "retry", "" );
	m_pFinishButton = new Button( this, "ok", "" );
	m_pWinsLabel = new Label( this, "Wins", "" );
	m_pLossesLabel = new Label( this, "Losses", "" );
	m_pNewPointsLabel = new Label( this, "LabelNewPoints", "" );
	m_pNewLocationsLabel = new Label( this, "LabelNewLocations", "" );
	m_pCampaignCompleteLabel = new Label( this, "LabelCampaign", "" );
	m_pMedalEarnedLabel = new Label( this, "LabelEarnedMedal", "" );
	m_pMedalNameLabel = new Label( this, "LabelMedalName", "" );
	m_pMedalPanel = new CBitmapImagePanel( this, "PanelMedal", "" );
	m_pMapCompleteLabel[0] = new Label( this, "LabelMapComplete1", "" );
	m_pMapCompleteLabel[1] = new Label( this, "LabelMapComplete2", "" );
	m_pMapCompleteLabel[2] = new Label( this, "LabelMapComplete3", "" );
	m_pMapLabel[0] = new Label( this, "LabelMap1", "" );
	m_pMapLabel[1] = new Label( this, "LabelMap2", "" );
	m_pMapLabel[2] = new Label( this, "LabelMap3", "" );
	m_pMapPanel[0] = new CBitmapImagePanel( this, "PanelMap1", "" );
	m_pMapPanel[1] = new CBitmapImagePanel( this, "PanelMap2", "" );
	m_pMapPanel[2] = new CBitmapImagePanel( this, "PanelMap3", "" );
	LoadControlSettings( "Resource/UI/CSCareerMatchEnd.res", NULL );
}

CCSCareerMatchEndMenu::~CCSCareerMatchEndMenu()
{
}

void CCSCareerMatchEndMenu::Update()
{
	IN_ScoreUp();
	gEngfuncs.pfnClientCmd( "-score; -attack; -attack2; -voicerecord\n" );

	bool isCT = true;
	if ( g_pCareerUI && !g_pCareerUI->PlayAsCT() )
		isCT = false;
	int wins = isCT ? TheCareerMatchStatus.ctWins : TheCareerMatchStatus.tWins;
	int losses = isCT ? TheCareerMatchStatus.tWins : TheCareerMatchStatus.ctWins;

	char buf[32];
	sprintf( buf, "#Career_Match_%s", wins > losses ? "Win" : "Lose" );
	m_pResultLabel->SetText( buf );
	if ( g_pCareerUI )
		g_pCareerUI->OnMatchEndMenuOpen( wins > losses );
	PopulateWinsAndLosses( isCT, m_pWinsLabel, m_pLossesLabel );
	m_pFinishButton->SetCommand( new KeyValues( "Command", "command", "disconnect" ) );

	if ( !g_pCareerUI || !g_pCareerUI->IsPlayingMatch() )
	{
		m_pRetryButton->SetVisible( false );
		m_pFinishButton->SetVisible( false );
	}
	else
	{
		m_pFinishButton->SetVisible( true );
		if ( wins > losses )
		{
			m_pRetryButton->SetVisible( false );
			m_pFinishButton->RequestFocus( 0 );
		}
		else
		{
			m_pRetryButton->SetVisible( true );
			m_pRetryButton->RequestFocus( 0 );
		}
	}

	if ( g_pCareerUI && wins > losses )
	{
		int pointsGained = g_pCareerUI->GetReputationGained();
		int mapsUnlocked = g_pCareerUI->GetNumMapsUnlocked();
		bool allUnlocked = g_pCareerUI->DoesWinUnlockAll();
		if ( allUnlocked )
		{
			m_pFinishButton->SetCommand( new KeyValues( "Command", "command", "Credits" ) );
			m_pWinsLabel->SetVisible( true );
			m_pLossesLabel->SetVisible( true );
			m_pResultLabel->SetVisible( true );
			m_pNewPointsLabel->SetVisible( false );
			m_pNewLocationsLabel->SetVisible( false );
			m_pCampaignCompleteLabel->SetVisible( true );
			m_pMedalEarnedLabel->SetVisible( true );
			m_pMedalNameLabel->SetVisible( true );
			for ( int i = 0; i < 3; ++i )
			{
				m_pMapCompleteLabel[i]->SetVisible( false );
				m_pMapLabel[i]->SetVisible( false );
				m_pMapPanel[i]->SetVisible( false );
			}
			m_pMedalPanel->SetVisible( true );
			m_pMedalNameLabel->SetVisible( true );

			CareerDifficultyType difficulty = g_pCareerUI->GetDifficulty();
			switch ( difficulty )
			{
			case CAREER_DIFFICULTY_EASY:
				m_pMedalPanel->setTexture( "gfx/career/medals/Medal.01_Active", true );
				m_pMedalNameLabel->SetText( "#Career_EasyMedal" );
				break;
			case CAREER_DIFFICULTY_NORMAL:
				m_pMedalPanel->setTexture( "gfx/career/medals/Medal.02_Active", true );
				m_pMedalNameLabel->SetText( "#Career_NormalMedal" );
				break;
			case CAREER_DIFFICULTY_HARD:
				m_pMedalPanel->setTexture( "gfx/career/medals/Medal.03_Active", true );
				m_pMedalNameLabel->SetText( "#Career_HardMedal" );
				break;
			case CAREER_DIFFICULTY_EXPERT:
				m_pMedalPanel->setTexture( "gfx/career/medals/Medal.04_Active", true );
				m_pMedalNameLabel->SetText( "#Career_ExpertMedal" );
				break;
			default:
				m_pMedalPanel->SetVisible( false );
				m_pMedalNameLabel->SetVisible( false );
				break;
			}
		}
		else
		{
			m_pWinsLabel->SetVisible( true );
			m_pLossesLabel->SetVisible( true );
			m_pResultLabel->SetVisible( true );
			m_pNewPointsLabel->SetVisible( false );
			m_pNewLocationsLabel->SetVisible( false );
			m_pCampaignCompleteLabel->SetVisible( false );
			m_pMedalEarnedLabel->SetVisible( false );
			m_pMedalNameLabel->SetVisible( false );
			for ( int i = 0; i < 3; ++i )
			{
				m_pMapCompleteLabel[i]->SetVisible( false );
				m_pMapLabel[i]->SetVisible( false );
				m_pMapPanel[i]->SetVisible( false );
			}
			m_pMedalPanel->SetVisible( false );
			m_pMedalNameLabel->SetVisible( false );

			MapInfo mapInfo[3];
			int currentMapNum = g_pCareerUI->GetCurrentMapTriplet( mapInfo );
			if ( mapsUnlocked && currentMapNum >= 0 )
			{
				m_pNewPointsLabel->SetVisible( true );
				m_pNewLocationsLabel->SetVisible( true );
				ShowMap( 0, mapInfo[0].name );
				ShowMap( 1, mapInfo[1].name );
				ShowMap( 2, mapInfo[2].name );
			}
			else if ( pointsGained )
			{
				m_pNewPointsLabel->SetVisible( true );
				int slot = 0;
				for ( int i = 0; i < 3; ++i )
				{
					if ( mapInfo[i].defeated )
						ShowMap( slot++, mapInfo[i].name );
				}
			}
		}
	}
	else
	{
		m_pWinsLabel->SetVisible( true );
		m_pLossesLabel->SetVisible( true );
		m_pResultLabel->SetVisible( true );
		m_pNewPointsLabel->SetVisible( false );
		m_pNewLocationsLabel->SetVisible( false );
		m_pCampaignCompleteLabel->SetVisible( false );
		m_pMedalEarnedLabel->SetVisible( false );
		m_pMedalNameLabel->SetVisible( false );
		m_pMedalPanel->SetVisible( false );
		for ( int i = 0; i < 3; ++i )
		{
			m_pMapCompleteLabel[i]->SetVisible( false );
			m_pMapLabel[i]->SetVisible( false );
			m_pMapPanel[i]->SetVisible( false );
		}
	}
	gViewPortInterface->CloseTutorTextWindow();
}

void CCSCareerMatchEndMenu::ShowMap( int tripletIndex, const char *mapName )
{
	m_pMapCompleteLabel[tripletIndex]->SetVisible( true );
	m_pMapLabel[tripletIndex]->SetVisible( true );
	m_pMapPanel[tripletIndex]->SetVisible( true );

	const int BufLen = 64;
	char buf[BufLen];
	snprintf( buf, sizeof( buf ), "gfx/thumbnails/maps/%s", mapName );
	m_pMapPanel[tripletIndex]->setTexture( buf, true );
	gEngfuncs.Con_DPrintf( "Setting map %d filename to [%s]\n", tripletIndex, buf );
	snprintf( buf, sizeof( buf ), "#Career_Map_%s", mapName );
	m_pMapLabel[tripletIndex]->SetText( buf );
	gEngfuncs.Con_DPrintf( "Setting map %d label to [%s]\n", tripletIndex, buf );
	m_pMapCompleteLabel[tripletIndex]->MoveToFront();
}

void CCSCareerMatchEndMenu::OnCommand( const char *command )
{
	if ( !stricmp( command, "Credits" ) )
	{
		ShowCreditsMenu( true );
		OnClose();
		return;
	}
	gEngfuncs.pfnClientCmd( "unpause\n" );
	if ( stricmp( command, "vguicancel" ) )
		gEngfuncs.pfnClientCmd( (char *)command );
	else
		gViewPortInterface->HideBackGround();
	OnClose();
	CCSCareerBaseMenu::OnCommand( command );
	g_pCareerUI->OnMatchEndMenuClose( !strcmp( command, "career_restart" ) );
}
