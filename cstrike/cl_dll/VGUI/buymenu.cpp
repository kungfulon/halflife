#include <algorithm>
#include <stdio.h>
#include "hud.h"
#include "cl_util.h"
#include "buymenu.h"
#include "buysubmenu.h"
#include "buy_presets.h"
#include "GameUI/ICareerUI.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/BuildGroup.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui/ILocalize.h"
#include "shared_util.h"

using namespace vgui2;

extern ICareerUI *g_pCareerUI;
int GetAlternateProportionalValueFromScaled( int scaledValue );
void RepositionControl( Panel *pPanel );

CBuyMenu::CBuyMenu( Panel *parent ) : WizardPanel( parent, "BuyMenu" )
{
	if ( g_pCareerUI && g_pCareerUI->IsPlayingMatch() )
	{
		SetScheme( "CareerClientScheme" );
		SetProportional( true );
		m_isCareer = true;
	}
	else
	{
		SetScheme( "ClientScheme" );
		SetProportional( true );
		m_isCareer = false;
	}

	SetTitle( "#Cstrike_Buy_Menu", true );
	SetMoveable( false );
	SetSizeable( false );
	SetTitleBarVisible( false );
	SetAutoDelete( false );

	_mainMenu = new CBuySubMenu( this, "mainmenu" );
	for ( int i = 0; i < 4; ++i )
	{
		if ( gHUD.IsGame( "czero" ) )
		{
			char nameBuf[32];
			sprintf( nameBuf, "BuyPresetButton%c", 'A' + i );
			m_pBuyPresetButtons[i] = new Button( _mainMenu, nameBuf, "" );
		}
		else
			m_pBuyPresetButtons[i] = NULL;
	}
	if ( gHUD.IsGame( "czero" ) )
	{
		m_pMoney = new Label( _mainMenu, "money", "" );
		m_pMainBackground = new Panel( _mainMenu, "mainBackground" );
	}
	else
	{
		m_pMoney = NULL;
		m_pMainBackground = NULL;
	}
	m_lastMoney = -1;
	_mainMenu->LoadControlSettings( "Resource/UI/MainBuyMenu.res", NULL );
	_mainMenu->SetVisible( false );

	_equipMenu = new CBuySubMenu( this, "equipmenu" );
	switch ( g_iTeamNumber )
	{
	case 1:
		_equipMenu->LoadControlSettings( "Resource/UI/BuyEquipment_TER.res", NULL );
		break;
	default:
		_equipMenu->LoadControlSettings( "Resource/UI/BuyEquipment_CT.res", NULL );
		break;
	}
	_equipMenu->SetVisible( false );
	LoadControlSettings( "Resource/UI/BuyMenu.res", NULL );
	ShowButtons( false );
}

CBuyMenu::~CBuyMenu()
{
}

void CBuyMenu::ActivateBuyMenu()
{
	gEngfuncs.pfnServerCmd( "setpause\n" );
	_equipMenu->SetVisible( false );
	Run( _mainMenu );
	UpdateBuyPresets( true );
}

void CBuyMenu::ActivateEquipmentMenu()
{
	gEngfuncs.pfnServerCmd( "setpause\n" );
	_mainMenu->SetVisible( false );
	Run( _equipMenu );
}

void CBuyMenu::OnClose()
{
	gEngfuncs.pfnServerCmd( "unpause\n" );
	WizardPanel::OnClose();
	_mainMenu->DeleteSubPanels();
	_equipMenu->DeleteSubPanels();
	ResetHistory();
	SetVisible( false );
}

void CBuyMenu::ApplySchemeSettings( IScheme *pScheme )
{
	WizardPanel::ApplySchemeSettings( pScheme );
	if ( m_pMainBackground )
	{
		m_pMainBackground->SetBorder( pScheme->GetBorder( "ButtonDepressedBorder" ) );
		m_pMainBackground->SetBgColor( GetSchemeColor( "ButtonBgColor", GetBgColor(), pScheme ) );
	}
}

void CBuyMenu::Paint()
{
	if ( m_pMoney && m_lastMoney != gHUD.m_accountBalance.m_iAccount )
	{
		m_lastMoney = gHUD.m_accountBalance.m_iAccount;
		const int BufLen = 128;
		wchar_t wbuf[BufLen] = L"";
		wchar_t *formatStr = localize()->Find( "#Cstrike_Current_Money" );
		if ( !formatStr )
			formatStr = (wchar_t *)L"%s1";
		localize()->ConstructString( wbuf, sizeof(wbuf), formatStr, 1, NumAsWString( m_lastMoney ) );
		m_pMoney->SetText( wbuf );
	}
	WizardPanel::Paint();
}

void CBuyMenu::UpdateBuyPresets( bool showDefaultPanel )
{
	bool setPanelVisible = false;
	int i;
	if ( !TheBuyPresets )
	{
		for ( i = 0; i < 4; ++i )
		{
			if ( m_pBuyPresetButtons[i] )
			{
				m_pBuyPresetButtons[i]->SetVisible( false );
				m_pBuyPresetButtons[i]->SetEnabled( false );
			}
		}
		return;
	}

	int numPresets = TheBuyPresets->GetNumPresets();
	if ( numPresets > 4 ) numPresets = 4;
	for ( i = 0; i < numPresets; ++i )
	{
		if ( !m_pBuyPresetButtons[i] )
			continue;

		const BuyPreset *preset = TheBuyPresets->GetPreset( i );
		int setIndex;
		int currentCost = -1;
		WeaponSet currentSet;
		for ( setIndex = 0; setIndex < preset->GetNumSets(); ++setIndex )
		{
			const WeaponSet *itemSet = preset->GetSet( setIndex );
			if ( itemSet )
			{
				itemSet->GetCurrent( currentCost, currentSet, false );
				if ( currentCost >= 0 )
					break;
			}
		}

		int displayCost = currentCost;
		if ( displayCost < 0 )
			displayCost = 0;
		const int BufLen = 1024;
		wchar_t wBuf[BufLen];
		char aBuf[BufLen];
		snprintf( aBuf, BufLen, "#Cstrike_BuyMenuPreset%d", i + 1 );
		localize()->ConstructString( wBuf, sizeof(wBuf), localize()->Find( aBuf ), 2,
			preset->GetName(), NumAsWString( displayCost ) );
		m_pBuyPresetButtons[i]->SetText( wBuf );
		snprintf( aBuf, BufLen, "buy_preset %d", i + 1 );
		m_pBuyPresetButtons[i]->SetCommand( aBuf );
		m_pBuyPresetButtons[i]->SetVisible( true );
		if ( currentCost < 0 )
			m_pBuyPresetButtons[i]->SetEnabled( false );
		else
			m_pBuyPresetButtons[i]->SetEnabled( true );
	}
	for ( i = numPresets + 1; i < 4; ++i )
	{
		if ( m_pBuyPresetButtons[i] )
		{
			m_pBuyPresetButtons[i]->SetVisible( false );
			m_pBuyPresetButtons[i]->SetEnabled( true );
		}
	}
}

void FitToFullScreen( EditablePanel *pBasePanel )
{
	if ( !pBasePanel || !pBasePanel->IsProportional() )
		return;
	pBasePanel->SetPos( 0, 0 );

	int screenW, screenH;
	surface()->GetScreenSize( screenW, screenH );
	int wide, tall;
	pBasePanel->GetSize( wide, tall );
	if ( wide == screenW && tall == screenH )
		return;

	pBasePanel->SetSize( screenW, screenH );
	wide = GetAlternateProportionalValueFromScaled( scheme()->GetProportionalScaledValue( 640 ) );
	tall = GetAlternateProportionalValueFromScaled( scheme()->GetProportionalScaledValue( 480 ) );
	int offsetX = (screenW - wide) / 2;
	int offsetY = (screenH - tall) / 2;
	if ( offsetX && offsetY )
	{
		if ( offsetX > offsetY )
		{
			offsetX -= offsetY;
			offsetY = 0;
		}
		else
		{
			offsetY -= offsetX;
			offsetX = 0;
		}
	}

	if ( !pBasePanel->GetBuildGroup() || !pBasePanel->GetBuildGroup()->GetPanelList() )
		return;

	CUtlVector<PHandle> *panelList = pBasePanel->GetBuildGroup()->GetPanelList();
	CUtlVector<Panel *> resizedPanels;
	CUtlVector<Panel *> movedPanels;
	for ( int i = 0; i < panelList->Count(); ++i )
	{
		PHandle handle = (*panelList)[i];
		Panel *panel = handle.Get();
		bool found = false;
		for ( int j = 0; j < resizedPanels.Count(); ++j )
		{
			if ( resizedPanels[j] == panel )
				found = true;
		}
		if ( panel )
		{
			if ( !found )
			{
				resizedPanels.AddToTail( panel );
				if ( pBasePanel != panel )
				{
					RepositionControl( panel );
				}
			}
		}
	}
	for ( int i = 0; i < panelList->Count(); ++i )
	{
		PHandle handle = (*panelList)[i];
		Panel *panel = handle.Get();
		bool found = false;
		for ( int j = 0; j < movedPanels.Count(); ++j )
		{
			if ( movedPanels[j] == panel )
				found = true;
		}
		if ( panel )
		{
			if ( !found )
			{
				movedPanels.AddToTail( panel );
				if ( pBasePanel != panel )
				{
					int x, y;
					panel->GetPos( x, y );
					panel->SetPos( x + offsetX, y + offsetY );
				}
			}
		}
	}
}

void CBuyMenu::Activate()
{
	WizardPanel::Activate();
	FitToFullScreen( this );
}
