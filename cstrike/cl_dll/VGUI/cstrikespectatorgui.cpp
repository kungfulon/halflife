#include <algorithm>
#include "hud.h"
#include "cl_util.h"
#include "cstrikespectatorgui.h"
#include "icstrikeviewport.h"
#include "game_controls/iviewport.h"
#include "vgui_controls/Label.h"
#include <wchar.h>
#include "../../../common/stricmp.h"

using namespace vgui2;

extern bool IsBombPlanted();

CCSSpectatorGUI::CCSSpectatorGUI( Panel *parent ) : CSpectatorGUI( parent )
{
	m_pCTLabel = dynamic_cast<Label *>( FindChildByName( "CTScoreLabel", false ) );
	m_pCTScore = dynamic_cast<Label *>( FindChildByName( "CTScoreValue", false ) );
	m_pTerLabel = dynamic_cast<Label *>( FindChildByName( "TerScoreLabel", false ) );
	m_pTerScore = dynamic_cast<Label *>( FindChildByName( "TerScoreValue", false ) );
	m_pTimer = FindChildByName( "timerimage", false );
	m_pTimerLabel = dynamic_cast<Label *>( FindChildByName( "timerlabel", false ) );
	m_pDivider = FindChildByName( "DividerBar", false );
	m_pExtraInfo = dynamic_cast<Label *>( FindChildByName( "extrainfo", false ) );
	m_modifiedWidths = false;
	m_extraInfoWidth = m_scoreWidth = 0;
	m_pIGA = NULL;
	m_pTopBar = FindChildByName( "topbar", false );
	m_pBanner = m_pTopBar->FindChildByName( "banner", false );
}

CCSSpectatorGUI::~CCSSpectatorGUI()
{
}

void CCSSpectatorGUI::StoreWidths()
{
	if ( !ControlsOK() )
		return;

	if ( !m_modifiedWidths )
	{
		m_scoreWidth = m_pCTScore->GetWide();
		int terScoreWidth = m_pTerScore->GetWide();
		m_extraInfoWidth = m_pExtraInfo->GetWide();
		if ( m_scoreWidth != terScoreWidth )
			m_pTerScore = NULL;
	}
}

void CCSSpectatorGUI::SizeControls()
{
	LayoutAd();

	int x1, y1, w1, t1;
	int x2, y2, w2, t2;
	StoreWidths();
	if ( !ControlsOK() )
		return;

	int wCT, hCT, wTer, hTer;
	m_pCTScore->GetBounds( x1, y1, w1, t1 );
	m_pCTScore->GetContentSize( wCT, hCT );
	m_pTerScore->GetBounds( x2, y2, w2, t2 );
	m_pTerScore->GetContentSize( wTer, hTer );

	int desiredScoreWidth = m_scoreWidth;
	desiredScoreWidth = std::max( desiredScoreWidth, wCT );
	desiredScoreWidth = std::max( desiredScoreWidth, wTer );

	int diff = desiredScoreWidth - w1;
	if ( diff )
	{
		m_pCTScore->GetBounds( x1, y1, w1, t1 );
		m_pCTScore->SetBounds( x1 - diff, y1, w1 + diff, t1 );
		m_pTerScore->GetBounds( x1, y1, w1, t1 );
		m_pTerScore->SetBounds( x1 - diff, y1, w1 + diff, t1 );
		m_pCTLabel->GetPos( x1, y1 );
		m_pCTLabel->SetPos( x1 - diff, y1 );
		m_pTerLabel->GetPos( x1, y1 );
		m_pTerLabel->SetPos( x1 - diff, y1 );
		m_modifiedWidths = true;
	}

	int wExtra, hExtra;
	m_pExtraInfo->GetBounds( x1, y1, w1, t1 );
	m_pExtraInfo->GetContentSize( wExtra, hExtra );
	int desiredExtraWidth = m_extraInfoWidth;
	desiredExtraWidth = std::max( wExtra, desiredExtraWidth );
	diff = desiredExtraWidth - w1;
	if ( diff )
	{
		m_pExtraInfo->GetBounds( x1, y1, w1, t1 );
		m_pExtraInfo->SetBounds( x1 - diff, y1, w1 + diff, t1 );
		m_pTimer->GetPos( x1, y1 );
		m_pTimer->SetPos( x1 - diff, y1 );
		m_pTimerLabel->GetPos( x1, y1 );
		m_pTimerLabel->SetPos( x1 - diff, y1 );
		m_pDivider->GetPos( x1, y1 );
		m_pDivider->SetPos( x1 - diff, y1 );
		m_pCTScore->GetPos( x1, y1 );
		m_pCTScore->SetPos( x1 - diff, y1 );
		m_pCTLabel->GetPos( x1, y1 );
		m_pCTLabel->SetPos( x1 - diff, y1 );
		m_pTerScore->GetPos( x1, y1 );
		m_pTerScore->SetPos( x1 - diff, y1 );
		m_pTerLabel->GetPos( x1, y1 );
		m_pTerLabel->SetPos( x1 - diff, y1 );
		m_modifiedWidths = true;
	}
}

bool CCSSpectatorGUI::ControlsOK()
{
	return m_pCTLabel && m_pCTScore && m_pTerLabel && m_pTerScore &&
		m_pTimer && m_pTimerLabel && m_pDivider && m_pExtraInfo;
}

void CCSSpectatorGUI::UpdateSpectatorPlayerList()
{
	CSpectatorGUI::UpdateSpectatorPlayerList();
	bool bFoundT = false, bFoundCT = false;

	for ( int j = 0; j < MAX_PLAYERS; j++ )
	{
		VGuiLibraryTeamInfo_t team_info = gViewPortInterface->GetPlayerTeamInfo( j );
		if ( !team_info.name )
			continue;
		if ( !stricmp( team_info.name, "TERRORIST" ) )
		{
			wchar_t frags[10];
			swprintf( frags, 10, L"%i", team_info.frags );
			SetLabelText( "TERScoreValue", frags );
			bFoundT = true;
		}
		else if ( !stricmp( team_info.name, "CT" ) )
		{
			wchar_t frags[10];
			swprintf( frags, 10, L"%i", team_info.frags );
			SetLabelText( "CTScoreValue", frags );
			bFoundCT = true;
		}

		if ( bFoundT && bFoundCT )
			break;
	}
	if ( bFoundT && bFoundCT )
		SizeControls();
}

void CCSSpectatorGUI::LayoutAd()
{
	if ( m_pIGA )
	{
		bool bShouldRender = true;
		m_pIGA->SetVisible( !bShouldRender );
		m_pBanner->SetVisible( bShouldRender );
	}
}

void CCSSpectatorGUI::UpdateTimer()
{
	if ( IsBombPlanted() )
	{
		SetLabelText( "timerlabel", "" );
		return;
	}

	wchar_t szText[63];
	int timer = (int)( gHUD.m_roundTimer.m_flTimeEnd - gHUD.m_flTime );
	if ( timer < 0 )
		timer = 0;

	swprintf( szText, 63, L"%d:%02d", timer / 60, timer % 60 );
	szText[62] = 0;
	SetLabelText( "timerlabel", szText );
	LayoutAd();
}

bool CCSSpectatorGUI::CanSpectateTeam( int iTeam )
{
	bool bRetVal = true;
	int iTeamOnly = gCSViewPortInterface->GetForceCamera();
	if ( g_iTeamNumber && !gEngfuncs.IsSpectateOnly() && iTeamOnly )
		bRetVal = ( g_iTeamNumber == iTeam );
	return bRetVal;
}

void CCSSpectatorGUI::Update( const char *player, int playernum, int User1, bool spectate_only, int spec_num, const char *mapname )
{
	wchar_t szText[63];
	CSpectatorGUI::Update( player, playernum, User1, spectate_only, spec_num, mapname );
	if ( g_iTeamNumber == 1 || g_iTeamNumber == 2 )
	{
		swprintf( szText, 63, L"$%i", gHUD.m_accountBalance.GetBalance() );
		szText[62] = 0;
		SetLabelText( "extrainfo", szText );
	}
	SizeControls();
}
