#include "Taskbar.h"
#include "TaskButton.h"
#include "BackgroundMenuButton.h"
#include "CareerGame.h"
#include "GameUI_Interface.h"
#include "MusicManager.h"
#include "NewGameDialog.h"
#include "LoadGameDialog.h"
#include "SaveGameDialog.h"
#include "OptionsDialog.h"
#include "PlayerListDialog.h"
#include "BaseUI/IBaseUI.h"
#include "VGuiSystemModuleLoader.h"
#include "DemoPlayerDialog.h"
#include "CreateMultiplayerGameDialog.h"
#include "CareerMapFrame.h"
#include "CareerBotFrame.h"
#include "CareerProfileFrame.h"
#include "ModInfo.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/Menu.h"
#include "vgui_controls/MenuItem.h"
#include "vgui_controls/QueryBox.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui/IPanel.h"
#include "vgui/IInput.h"
#include "vgui/ISystem.h"
#include "vgui/IImage.h"
#include "vgui/KeyValues.h"
#include "tier0/platform.h"
#include "EngineInterface.h"
#include "vgui_controls/Controls.h"
#include <algorithm>
#include <stdio.h>
#include <strings.h>
#include <stdlib.h>
#include <string.h>

extern CCareerGame *TheCareerGame;
extern IBaseUI *baseuifuncs;
class CLoadingDialog;
extern vgui2::DHANDLE<CLoadingDialog> g_hLoadingDialog;

using namespace vgui2;

class CConsoleButton : public Button
{
public:
	class CConsoleButton_RegisterMap
	{
	public:
		CConsoleButton_RegisterMap(  );
	};
	CConsoleButton_RegisterMap m_RegisterClass;
	static void AddToMap( const char * arg1, MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
	static void ChainToMap(  );
	virtual PanelMessageMap *GetMessageMap()
	{
		static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
		return s_pMap;
	}
	static const char *GetPanelClassName() { return "CConsoleButton"; }
	static const char * GetPanelBaseClassName(  );
	CConsoleButton( Panel * arg1, const char * arg2, const char * arg3 );
	CConsoleButton( Panel * arg1, const char * arg2, const wchar_t * arg3 );
	virtual void ApplySchemeSettings( IScheme * arg1 );
	virtual void DoClick(  );
};

void CConsoleButton::ApplySchemeSettings( IScheme *pScheme )
{
	int wide, tall;
	surface()->GetScreenSize( wide, tall );
	Button::ApplySchemeSettings( pScheme );
	SetSize( GetProportionalScaledValue( 148 ), GetProportionalScaledValue( 32 ) );
	SetPos( wide - GetProportionalScaledValue( 180 ), GetProportionalScaledValue( 20 ) );
	SetFgColor( GetSchemeColor( "InGameDesktop/MenuColor", pScheme ) );
	SetBgColor( Color( 0, 0, 0, 0 ) );
	SetDefaultColor( GetSchemeColor( "InGameDesktop/MenuColor", pScheme ), Color( 0, 0, 0, 0 ) );
	SetArmedColor( GetSchemeColor( "InGameDesktop/ArmedMenuColor", pScheme ), Color( 0, 0, 0, 0 ) );
	SetDepressedColor( GetSchemeColor( "InGameDesktop/DepressedMenuColor", pScheme ), Color( 0, 0, 0, 0 ) );
	SetContentAlignment( a_east );
	SetBorder( NULL );
	SetDefaultBorder( NULL );
	SetDepressedBorder( NULL );
	SetKeyFocusBorder( NULL );
	SetFont( pScheme->GetFontEx( "MenuLarge", IsProportional(), IsHDProportional() ) );
	SetDepressedSound( "sound/UI/launch_selectmenu.wav" );
	SetButtonActivationType( ACTIVATE_ONPRESSED );
	SetTextInset( -GetProportionalScaledValue( 4 ), 0 );
}

void CConsoleButton::DoClick()
{
	Button::DoClick();
	engine->pfnClientCmd( "toggleconsole" );
	engine->pfnClientCmd( "show_osk 609 273" );
}

class CareerQueryBox : public QueryBox
{
public:
	CareerQueryBox( const char * arg1, const char * arg2, Panel * arg3 );
	virtual void ApplySchemeSettings( IScheme * arg1 );
};

CareerQueryBox::CareerQueryBox( const char *title, const char *query, Panel *parent )
	: QueryBox( title, query, parent )
{
}

void CareerQueryBox::ApplySchemeSettings( IScheme *pScheme )
{
	MessageBox::ApplySchemeSettings( pScheme );
	m_pOkButton->SetArmedSound( "sound/UI/buttonrollover.wav" );
	m_pOkButton->SetDepressedSound( "sound/UI/buttonclick.wav" );
	m_pOkButton->SetReleasedSound( "sound/UI/buttonclickrelease.wav" );
	m_pCancelButton->SetArmedSound( "sound/UI/buttonrollover.wav" );
	m_pCancelButton->SetDepressedSound( "sound/UI/buttonclick.wav" );
	m_pCancelButton->SetReleasedSound( "sound/UI/buttonclickrelease.wav" );
}

class CGameMenuItemHelpText : public Label
{
public:
	CGameMenuItemHelpText( Panel *parent, const char *name )
		: Label( parent, name, "GameMenuHelpText" )
	{
		SetHDProportional( true );
		SetPaintEnabled( true );
		SetMouseInputEnabled( false );
	}
	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		SetProportional( true );
		Label::ApplySchemeSettings( pScheme );
		int wide, tall;
		surface()->GetScreenSize( wide, tall );
		SetFgColor( GetSchemeColor( "InGameDesktop/MenuHintColor", pScheme ) );
		SetBgColor( Color( 0, 0, 0, 0 ) );
		SetContentAlignment( a_west );
		SetBorder( NULL );
		if ( wide > 1023 )
		{
			SetFont( pScheme->GetFontEx( "MenuHintLarge", IsProportional(), IsHDProportional() ) );
		}
		else
		{
			SetFont( pScheme->GetFontEx( "MenuHintSmall", IsProportional(), IsHDProportional() ) );
		}
		SetTextInset( GetProportionalScaledValue( 4 ), 0 );
		SetContentAlignment( a_west );
		SetSize( GetProportionalScaledValue( 600 ), GetProportionalScaledValue( 30 ) );
	}
};

class CGameMenuItemHighlight : public Label
{
public:
	const float m_flFadeTime;
public:
	CGameMenuItemHighlight( Panel *parent, const char *name )
		: Label( parent, name, "GameMenuItemHighlight" ), m_flFadeTime( 0.8f )
	{
		m_bRightAligned = false;
		SetPaintEnabled( true );
		SetMouseInputEnabled( false );
	}
	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		Label::ApplySchemeSettings( pScheme );
		m_Color = GetSchemeColor( "InGameDesktop/BlurMenuColor", pScheme );
		SetProportional( true );
		SetFgColor( m_Color );
		SetBgColor( Color( 0, 0, 0, 0 ) );
		SetContentAlignment( a_west );
		SetBorder( NULL );
		SetFont( pScheme->GetFontEx( "MenuBlurLarge", IsProportional(), IsHDProportional() ) );
		SetTextInset( GetProportionalScaledValue( 4 ), 0 );
		m_flTimeStartedFadeOut = -999.0f;
		m_flTimeUntilFadeOut = 0.0f;
		m_bFadeOut = true;
		if ( m_bRightAligned ) SetContentAlignment( a_east );
	}
	void SetRightAlignedText( bool state )
	{
		m_bRightAligned = state;
	}
	void Show()
	{
		InvalidateLayout( false, false );
		SetVisible( true );
		SetFgColor( m_Color );
		m_bFadeOut = false;
	}
	void FadeOut()
	{
		InvalidateLayout( false, false );
		m_bFadeOut = true;
		m_flTimeStartedFadeOut = Plat_FloatTime();
		m_flTimeUntilFadeOut = m_flFadeTime;
	}
	virtual void PerformLayout()
	{
		Label::PerformLayout();
		if ( m_bFadeOut )
		{
			float flCurTime = Plat_FloatTime();
			float flTimeFading = flCurTime - m_flTimeStartedFadeOut;
			if ( flTimeFading > m_flFadeTime ) SetVisible( false );
			else
			{
				float flAlpha = 1.0f - flTimeFading / m_flFadeTime;
				Color fgColor = m_Color;
				fgColor.SetColor( fgColor.r() * flAlpha, fgColor.g() * flAlpha,
					fgColor.b() * flAlpha, 255 * flAlpha );
				SetFgColor( fgColor );
				InvalidateLayout( false, false );
			}
		}
	}
private:
	Color m_Color;
	bool m_bRightAligned;
	bool m_bFadeOut;
	float m_flTimeUntilFadeOut;
	float m_flTimeStartedFadeOut;
};

class CGameMenuItem : public MenuItem
{
public:
	CGameMenuItem( Menu *parent, const char *name )
		: MenuItem( parent, name, "GameMenuItem", NULL, false )
	{
		m_bRightAligned = false;
		SetPaintEnabled( false );
		m_pHelpText = NULL;
		m_pHighlight = new CGameMenuItemHighlight( GetParent(), name );
		m_pHighlight->MakeReadyForUse();
		m_pHighlight->SetVisible( false );
	}
	virtual void SetText( const char *tokenName )
	{
		Label::SetText( tokenName );
		m_pHighlight->SetText( tokenName );
		m_pHighlight->InvalidateLayout( true, false );
	}
	virtual void SetText( const wchar_t *unicodeString )
	{
		Label::SetText( unicodeString );
		m_pHighlight->SetText( unicodeString );
		m_pHighlight->InvalidateLayout( true, false );
	}
	void ShowHelpText( bool bShow )
	{
		if ( m_pHelpText ) m_pHelpText->SetVisible( bShow );
	}
	void SetHelpText( const char *pszHelpText )
	{
		if ( pszHelpText && !m_pHelpText )
		{
			Panel *parent = GetParent();
			if ( parent->GetParent() ) parent = parent->GetParent();
			if ( parent->GetParent() ) parent = parent->GetParent();
			m_pHelpText = new CGameMenuItemHelpText( parent, "HelpText" );
			m_pHelpText->SetText( pszHelpText );
		}
	}
	virtual void PerformLayout()
	{
		MenuItem::PerformLayout();
		if ( m_pHelpText )
		{
			int x, y, xParent, yParent, w, h, wide, tall;
			GetSize( w, h );
			GetPos( x, y );
			GetParent()->GetPos( xParent, yParent );
			surface()->GetScreenSize( wide, tall );
			int nGapX = 270, nGapY = 10;
			if ( wide <= 1023 ) { nGapX = 190; nGapY = 12; }
			m_pHelpText->SetPos( xParent + x + GetProportionalScaledValue( nGapX ),
				yParent + y + GetProportionalScaledValue( nGapY ) );
		}
		if ( m_pHighlight && m_pHighlight->IsVisible() ) m_pHighlight->Repaint();
	}
	virtual void OnArmed()
	{
		int x, y;
		int w, h;
		GetSize( w, h );
		GetPos( x, y );
		w += GetProportionalScaledValue( 18 );
		h += GetProportionalScaledValue( 16 );
		y -= GetProportionalScaledValue( 8 );
		m_pHighlight->SetSize( w, h );
		m_pHighlight->SetPos( x, y );
		m_pHighlight->Show();
		m_pHighlight->Repaint();
		Repaint();
	}
	virtual void OnDisarmed()
	{
		m_pHighlight->FadeOut();
	}
	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		SetProportional( true );
		MenuItem::ApplySchemeSettings( pScheme );
		SetFgColor( GetSchemeColor( "InGameDesktop/MenuColor", pScheme ) );
		SetBgColor( Color( 0, 0, 0, 0 ) );
		SetDefaultColor( GetSchemeColor( "InGameDesktop/MenuColor", pScheme ), Color( 0, 0, 0, 0 ) );
		SetArmedColor( GetSchemeColor( "InGameDesktop/ArmedMenuColor", pScheme ), Color( 0, 0, 0, 0 ) );
		SetDepressedColor( GetSchemeColor( "InGameDesktop/DepressedMenuColor", pScheme ), Color( 0, 0, 0, 0 ) );
		SetContentAlignment( a_west );
		SetBorder( NULL );
		SetDefaultBorder( NULL );
		SetDepressedBorder( NULL );
		SetKeyFocusBorder( NULL );
		SetFont( pScheme->GetFontEx( "MenuLarge", IsProportional(), IsHDProportional() ) );
		SetTextInset( GetProportionalScaledValue( 4 ), 0 );
		SetDepressedSound( "sound/UI/launch_selectmenu.wav" );
		SetButtonActivationType( ACTIVATE_ONPRESSED );
		if ( m_bRightAligned ) SetContentAlignment( a_east );
	}
	void SetRightAlignedText( bool state )
	{
		m_pHighlight->SetRightAlignedText( state );
		m_bRightAligned = state;
	}
private:
	bool m_bRightAligned;
	CGameMenuItemHighlight * m_pHighlight;
	CGameMenuItemHelpText * m_pHelpText;
};

class CGameMenu : public Menu
{
public:
	CGameMenu( Panel *parent, const char *name ) : Menu( parent, name )
	{
		m_bRestartListUpdate = false;
		m_bAnimatingList = false;
		m_flListAnimateStartTime = 0.0f;
		SetMenuItemBlurOffset( 12 );
	}
	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		Menu::ApplySchemeSettings( pScheme );
		SetProportional( true );
		SetMenuItemHeight( atoi( pScheme->GetResourceString( "InGameDesktop/MenuItemHeight" ) ) );
		SetBgColor( Color( 0, 0, 0, 0 ) );
		SetBorder( NULL );
		m_flMenuItemVisibilityRate = atof( pScheme->GetResourceString( "InGameDesktop/MenuItemVisibilityRate" ) );
		if ( m_flMenuItemVisibilityRate < 0.0000001 ) m_flMenuItemVisibilityRate = 0.0000001;
	}
	virtual void LayoutMenuBorder()
	{}
	void OnHide()
	{
		SetVisible( false );
		SetCurrentlySelectedItem( -1 );
	}
	virtual void SetVisible( bool state )
	{
		Menu::SetVisible( true );
		if ( !state ) ipanel()->MoveToBack( GetVPanel() );
	}
	virtual int AddMenuItem( const char *itemName, const char *itemText, const char *command,
		Panel *target, const char *pszHelpText, KeyValues *userData )
	{
		CGameMenuItem *item = new CGameMenuItem( this, itemName );
		item->AddActionSignalTarget( target );
		item->SetCommand( command );
		item->SetText( itemText );
		item->SetUserData( userData );
		item->SetHelpText( pszHelpText );
		return Menu::AddMenuItem( item );
	}
	virtual int AddMenuItem( const char *itemName, const char *itemText, KeyValues *command,
		Panel *target, const char *pszHelpText, KeyValues *userData )
	{
		CGameMenuItem *item = new CGameMenuItem( this, itemName );
		item->AddActionSignalTarget( target );
		item->SetCommand( command );
		item->SetText( itemText );
		item->SetRightAlignedText( true );
		item->SetUserData( userData );
		item->SetHelpText( pszHelpText );
		return Menu::AddMenuItem( item );
	}
	virtual void OnThink()
	{
		Panel::OnThink();
		if ( TheCareerGame ) TheCareerGame->Update();
		if ( m_bRestartListUpdate )
		{
			SetCurrentlySelectedItem( -1 );
			m_bAnimatingList = true;
			m_flListAnimateStartTime = system()->GetFrameTime();
			m_bRestartListUpdate = false;
		}
		if ( !m_bAnimatingList )
		{
			return;
		}
		int menuItemsVisible = ( system()->GetFrameTime() - m_flListAnimateStartTime ) / m_flMenuItemVisibilityRate;
		if ( menuItemsVisible >= GetChildCount() )
		{
			menuItemsVisible = GetChildCount();
			m_bAnimatingList = false;
		}
		int nFirstVisibleIdx;
		for ( int i = 0; i < GetChildCount(); ++i )
		{
			Panel *child = GetChild( i );
			if ( child )
			{
				nFirstVisibleIdx = GetChildCount() - menuItemsVisible;
				if ( i >= nFirstVisibleIdx ) child->SetPaintEnabled( true );
				else child->SetPaintEnabled( false );
			}
		}
		if ( !m_bAnimatingList )
		{
			for ( int i = 0; i < GetChildCount(); ++i )
			{
				Panel *child = GetChild( i );
				if ( child && child->IsVisible() && child->IsEnabled() )
				{
					CGameMenuItem *pItem = dynamic_cast<CGameMenuItem *>( child );
					if ( pItem )
					{
						int nIdx = GetMenuItemID( pItem );
						SetCurrentlyHighlightedItem( nIdx );
						break;
					}
				}
			}
		}
		InvalidateLayout( false, false );
		Repaint();
	}
	virtual void OnCommand( const char *command )
	{
		if ( !strcasecmp( command, "Open" ) )
		{
			MoveToFront();
			RequestFocus( 0 );
			StartMenuOpeningAnimation();
		}
		else Menu::OnCommand( command );
	}
	void StartMenuOpeningAnimation()
	{
		m_bRestartListUpdate = true;
	}
	virtual void OnKillFocus()
	{
		Menu::OnKillFocus();
		surface()->MovePopupToBack( GetVPanel() );
	}
	void UpdateMenuItemState( bool isInGame, bool isMultiplayer, bool isInCareerGame, bool bForceHidden )
	{
		bool isSteam = engine->CheckParm( "-steam", NULL );
		if ( bForceHidden ) StartMenuOpeningAnimation();
		for ( int i = 0; i < GetChildCount(); ++i )
		{
			Panel *child = GetChild( i );
			CGameMenuItem *menuItem = child ? dynamic_cast<CGameMenuItem *>( child ) : NULL;
			if ( menuItem )
			{
				bool shouldBeVisible = true;
				KeyValues *kv = menuItem->GetUserData();
				if ( kv )
				{
					if ( bForceHidden ) shouldBeVisible = false;
					else if ( isInGame && !isInCareerGame && kv->GetInt( "OnlyInCareerGame", 0 ) ) shouldBeVisible = false;
					if ( isInGame && isInCareerGame && kv->GetInt( "NotInCareerGame", 0 ) ) shouldBeVisible = false;
					if ( !isInGame && kv->GetInt( "OnlyInGame", 0 ) ) shouldBeVisible = false;
					else if ( isMultiplayer && kv->GetInt( "notmulti", 0 ) ) shouldBeVisible = false;
					else if ( isInGame && !isMultiplayer && kv->GetInt( "notsingle", 0 ) ) shouldBeVisible = false;
					else if ( isSteam && kv->GetInt( "notsteam", 0 ) ) shouldBeVisible = false;
					menuItem->ShowHelpText( shouldBeVisible && !isInGame );
					menuItem->SetVisible( shouldBeVisible );
				}
			}
		}
		InvalidateLayout( false, false );
	}
private:
	bool m_bRestartListUpdate;
	bool m_bAnimatingList;
	float m_flListAnimateStartTime;
	float m_flMenuItemVisibilityRate;
};

CTaskbar::CTaskbar( Panel *parent, const char *panelName ) : EditablePanel( parent, panelName )
{
	m_bIsInGame = false;
	m_flTimeTransitionedBetweenInGame = -1.0f;
	SetHDProportional( true );
	SetProportional( true );
	m_iGameMenuInset = GetProportionalScaledValue( 24 );
	m_bPlatformMenuInitialized = false;
	m_bShowPlatformMenu = false;
	m_pGameMenuButton = new CBackgroundMenuButton( this, "GameMenuButton" );
	m_pGameMenuButton->SetCommand( "OpenGameMenu" );
	m_pGameMenuButton->SetEnabled( false );
	m_pPlatformMenuButton = new CBackgroundMenuButton( this, "PlatformMenuButton" );
	m_pPlatformMenuButton->SetCommand( "OpenPlatformMenu" );
	m_pPlatformMenuButton->SetEnabled( false );
	if ( !m_bShowPlatformMenu ) m_pPlatformMenuButton->SetVisible( false );
	m_pPlatformMenu = NULL;
	m_pGameMenu = NULL;
	CreateMusicManager();
	CreateGameMenu();
}

CTaskbar::~CTaskbar()
{
	ShutdownMusicManager();
}

void CTaskbar::CreatePlatformMenu()
{
	m_pPlatformMenu = new CGameMenu( m_pPlatformMenuButton, "PlatformMenu" );
	for ( int i = 0; i < g_VModuleLoader.GetModuleCount(); ++i )
	{
		m_pPlatformMenu->AddMenuItem( g_VModuleLoader.GetModuleLabel( i ), g_VModuleLoader.GetModuleLabel( i ),
			new KeyValues( "ActivateModule", "moduleIndex", i ), this, NULL, NULL );
	}
	m_pPlatformMenuButton->SetVisible( true );
}

void CTaskbar::CreateGameMenu()
{
	KeyValues *datafile = new KeyValues( "GameMenu" );
	if ( datafile->LoadFromFile( filesystem(), "resource/GameMenu.res", NULL ) )
	{
		m_pGameMenu = RecursiveLoadGameMenu( datafile );
		datafile->deleteThis();
	}
}

void CTaskbar::UpdateGameMenus()
{
	int wide, tall;
	surface()->GetScreenSize( wide, tall );
	if ( m_pPlatformMenu )
	{
		m_pPlatformMenu->SetPos( wide - m_iGameMenuInset - m_pPlatformMenu->GetWide(),
			tall - m_pPlatformMenu->GetTall() - GetProportionalScaledValue( 44 ) );
		m_pPlatformMenu->SetVisible( true );
	}
	bool isInGame = false, isMulti = false;
	static bool isInCareerGame = false;
	if ( isInCareerGame && !TheCareerGame->IsPlayingMatch() )
	{
		TheCareerGame->StopMatch( 0, 0 );
		isInCareerGame = false;
	}
	const char *lvl = engine->pfnGetLevelName();
	if ( lvl && *lvl )
	{
		isInGame = true;
		if ( engine->GetMaxClients() > 1 )
		{
			isMulti = true;
			if ( TheCareerGame && TheCareerGame->IsPlayingMatch() ) isInCareerGame = true;
		}
	}
	float flCurTime = Plat_FloatTime();
	bool bForceSelectFirstIndex = false;
	if ( isInGame != m_bIsInGame )
	{
		m_bIsInGame = isInGame;
		m_flTimeTransitionedBetweenInGame = flCurTime;
	}
	if ( TheMusicManager )
	{
		if ( !g_hLoadingDialog.Get() && !isInGame && !TheMusicManager->IsPlayingTrack( TRACKTYPE_SPLASH ) )
			TheMusicManager->StartTrack( TRACKTYPE_SPLASH, true );
		else if ( g_hLoadingDialog.Get() && !isInGame && isInCareerGame && !TheMusicManager->IsPlayingTrack( TRACKTYPE_SPLASH ) )
			TheMusicManager->StartTrack( TRACKTYPE_SPLASH, true );
		else if ( g_hLoadingDialog.Get() && !isInCareerGame && TheMusicManager->IsPlayingTrack( TRACKTYPE_SPLASH ) )
			TheMusicManager->FadeOutTrack();
		else if ( isInGame && TheMusicManager->IsPlayingTrack( TRACKTYPE_SPLASH ) )
			TheMusicManager->FadeOutTrack();
	}
	bool bForceHidden = flCurTime - m_flTimeTransitionedBetweenInGame < 0.25f;
	m_bUseAnimatedLogo = !bForceHidden && !isInGame && ModInfo().BShowAnimatedTitle();
	m_pGameMenu->UpdateMenuItemState( isInGame, isMulti, isInCareerGame, bForceHidden );
	m_pGameMenu->SetPos( m_iGameMenuInset, tall - m_pGameMenu->GetTall() - GetProportionalScaledValue( 44 ) );
	m_pGameMenu->SetVisible( true );
}

void CTaskbar::UpdateTaskButtons()
{
	// Count the tasks to display and keep their buttons together.
	VPANEL focus = input()->GetFocus();
	int validTasks = 0;
	int reorderedButtons = 0;
	int i;
	for ( i = 0; i < g_Tasks.Count(); ++i )
	{
		if ( focus && ipanel()->HasParent( focus, g_Tasks[i]->GetTaskPanel() ) )
		{
			g_Tasks[i]->SetSelected( true );
		}
		else
		{
			g_Tasks[i]->SetSelected( false );
		}

		if ( !g_Tasks[i]->GetTaskPanel() )
		{
			// The task panel has gone away.
			g_Tasks[i]->SetVisible( false );
			g_Tasks[i]->MarkForDeletion();

			g_Tasks.Remove( i );

			// The vector shifted. Restart at zero after the loop increment
			// and count the remaining tasks again.
			i = -1;
			validTasks = 0;
			continue;
		}

		if ( g_Tasks[i]->ShouldDisplay() )
		{
			++validTasks;

			if ( !g_Tasks[i]->IsVisible() && reorderedButtons < 100 )
			{

				// Move the new button to the right unless it is already last.
				if ( i == g_Tasks.Count() - 1 )
					continue;

				CTaskButton *tmp = g_Tasks[i];
				g_Tasks[i] = g_Tasks[i + 1];
				g_Tasks[i + 1] = tmp;

				// Bound the swaps even if several buttons stay hidden.
				i = -1;
				validTasks = 0;
				++reorderedButtons;
				continue;
			}
		}
	}

	// Leave room for the controls on the left and avoid division
	// by zero if no task buttons are visible.
	int buttonWide = ( GetWide() - 256 ) / ( validTasks > 0 ? validTasks : 1 );
	int buttonTall = GetProportionalScaledValue( 24 );

	// Limit the width on a sparsely populated taskbar.
	if ( buttonWide > GetProportionalScaledValue( 128 ) )
	{
		buttonWide = GetProportionalScaledValue( 128 );
	}

	int x = GetProportionalScaledValue( 280 ), y = GetProportionalScaledValue( 20 );

	// Lay out only the buttons that should be displayed.
	for ( i = 0; i < g_Tasks.Count(); ++i )
	{
		if ( !g_Tasks[i]->ShouldDisplay() )
		{
			g_Tasks[i]->SetVisible( false );
			continue;
		}

		g_Tasks[i]->SetVisible( true );
		g_Tasks[i]->SetBounds( x, y, buttonWide - 8, buttonTall );
		x += buttonWide;
	}
}

CGameMenu *CTaskbar::RecursiveLoadGameMenu( KeyValues *datafile )
{
	CGameMenu *menu = new CGameMenu( this, datafile->GetName() );
	for ( KeyValues *kv = datafile->GetFirstSubKey(); kv; kv = kv->GetNextKey() )
	{
		const char *label = kv->GetString( "label", "<unknown>" );
		const char *command = kv->GetString( "command", NULL );
		const char *name = kv->GetString( "name", label );
		const char *help = kv->GetString( "HelpText", NULL );
		menu->AddMenuItem( name, label, command, this, help, kv );
	}
	return menu;
}

void CTaskbar::RunFrame()
{
	InvalidateLayout( false, false );
	if ( !m_bPlatformMenuInitialized && g_VModuleLoader.IsPlatformReady() )
	{
		if ( m_bShowPlatformMenu )
		{
			CreatePlatformMenu();
			PostMessage( m_pPlatformMenu, new KeyValues( "Command", "command", "Open" ), 0.0f );
		}
		m_bPlatformMenuInitialized = true;
	}
}

void CTaskbar::SetTitle( VPANEL panel, const wchar_t *title )
{
	CTaskButton *task = FindTask( panel );
	if ( task ) task->SetTitle( title );
}

void CTaskbar::PerformLayout()
{
	int wide, tall;
	surface()->GetScreenSize( wide, tall );
	static int count = 2;
	if ( count-- == 0 ) GameUI().ValidateCDKey( false, false );
	SetPos( 0, tall - GetProportionalScaledValue( 44 ) );
	SetSize( wide, GetProportionalScaledValue( 44 ) );
	m_pGameMenuButton->SetPos( m_iGameMenuInset, ( GetProportionalScaledValue( 44 ) - m_iGameMenuInset ) / 2 );
	m_pGameMenuButton->SetSize( GetProportionalScaledValue( 240 ), m_iGameMenuInset + GetProportionalScaledValue( 4 ) );
	m_pPlatformMenuButton->SetPos( wide - ( m_pPlatformMenuButton->GetWide() + m_iGameMenuInset ), GetProportionalScaledValue( 6 ) );
	m_pPlatformMenuButton->SetSize( GetProportionalScaledValue( 240 ), GetProportionalScaledValue( m_iGameMenuInset + 4 ) );
	m_pPlatformMenuButton->SetContentAlignment( Label::a_east );
	if ( m_bUseAnimatedLogo )
	{
		float flCurTime = Plat_FloatTime();
		float flDelta = std::max( std::min( flCurTime - m_flPrevFrameTime, 0.3f ), 0.0001f );
		float flCurX;
		if ( m_fLogoImageX < m_nLogoImageXGoal )
		{
			flCurX = m_fLogoImageX + flDelta * m_fLogoSpeed;
			if ( flCurX >= m_nLogoImageXGoal || flCurTime >= m_flTimeLogoNewGoal )
			{
				m_flTimeLogoNewGoal = (float)( flCurTime + m_flTimeLogoNewGoalMin ) + rand() / ( (float)RAND_MAX / ( m_flTimeLogoNewGoalMax - m_flTimeLogoNewGoalMin ) );
				m_fLogoSpeed = rand() / ( (float)RAND_MAX / ( m_fLogoSpeedMax - m_fLogoSpeedMin ) ) + m_fLogoSpeedMin;
				m_nLogoImageXGoal = m_nLogoImageXMin;
			}
		}
		else
		{
			flCurX = m_fLogoImageX - flDelta * m_fLogoSpeed;
			if ( flCurX <= m_nLogoImageXGoal || flCurTime >= m_flTimeLogoNewGoal )
			{
				m_flTimeLogoNewGoal = (float)( flCurTime + m_flTimeLogoNewGoalMin ) + rand() / ( (float)RAND_MAX / ( m_flTimeLogoNewGoalMax - m_flTimeLogoNewGoalMin ) );
				m_fLogoSpeed = rand() / ( (float)RAND_MAX / ( m_fLogoSpeedMax - m_fLogoSpeedMin ) ) + m_fLogoSpeedMin;
				m_nLogoImageXGoal = m_nLogoImageXMax;
			}
		}
		float flBlipTime = 0.06f;
		if ( m_nLogoBlipType == E_LOGO_BLIP_STAGGER ) flBlipTime = 0.09f;
		else if ( m_nLogoBlipType == E_LOGO_BLIP_BOTH_SHOW_BLIP_LOGO_ONLY ) flBlipTime = 0.07f;
		if ( flCurTime > m_flTimeLogoBlip )
		{
			m_hLogoImage->SetVisible( true );
			m_hLogoImageBlip->SetVisible( false );
			m_hLogoImageBlip2->SetVisible( false );
			for ( int i = 0; i < NUM_LOGO_BG_SLICES; ++i )
			{
				m_hLogoBackgroundImages[i]->SetVisible( true );
				m_hLogoBackgroundBlipImages[i]->SetVisible( false );
			}
			m_flTimeLogoBlip = (float)( flCurTime + m_flTimeUntilLogoBlipMin ) + rand() / ( (float)RAND_MAX / ( m_flTimeUntilLogoBlipMax - m_flTimeUntilLogoBlipMin ) );
			float flRandBlipChance = rand() / (float)RAND_MAX;
			if ( flRandBlipChance > 0.6f ) m_nLogoBlipType = E_LOGO_BLIP_BOTH;
			else if ( flRandBlipChance > 0.4f ) m_nLogoBlipType = E_LOGO_BLIP_STAGGER;
			else if ( flRandBlipChance > 0.25f ) m_nLogoBlipType = E_LOGO_BLIP_JUST_LOGO;
			else if ( flRandBlipChance > 0.1f ) m_nLogoBlipType = E_LOGO_BLIP_BOTH_SHOW_BLIP_LOGO_ONLY;
			else m_nLogoBlipType = E_LOGO_BLIP_JUST_BG;
		}
		else if ( flCurTime + flBlipTime > m_flTimeLogoBlip )
		{
			bool bBlipLogo = true;
			bool bBlipBG = true;
			bool bShowOnlyBlipLogo = false;
			switch ( m_nLogoBlipType )
			{
			case E_LOGO_BLIP_STAGGER:
				if ( flCurTime + flBlipTime / 2 > m_flTimeLogoBlip ) bBlipLogo = false;
				break;
			case E_LOGO_BLIP_JUST_BG: bBlipLogo = false; break;
			case E_LOGO_BLIP_JUST_LOGO: bBlipBG = false; break;
			case E_LOGO_BLIP_BOTH_SHOW_BLIP_LOGO_ONLY: bShowOnlyBlipLogo = true; break;
			}
			m_hLogoImageBlip->SetVisible( bBlipLogo );
			m_hLogoImageBlip2->SetVisible( bShowOnlyBlipLogo );
			for ( int i = 0; i < NUM_LOGO_BG_SLICES; ++i )
			{
				m_hLogoBackgroundImages[i]->SetVisible( !bBlipBG );
				m_hLogoBackgroundBlipImages[i]->SetVisible( bBlipBG );
			}
		}
		m_fLogoImageX = flCurX;
		int nLogoPosX = (int)flCurX;
		m_hLogoImage->SetPos( nLogoPosX, m_nLogoImageY );
		m_hLogoImageBlip->SetPos( nLogoPosX, m_nLogoImageY );
		m_hLogoImageBlip2->SetPos( nLogoPosX, m_nLogoImageY );
		float flPctLogoX = ( m_fLogoImageX - m_nLogoImageXMin ) / ( m_nLogoImageXMax - m_nLogoImageXMin );
		float fScaleX = 1.85f;
		float flHalfBGRangeX = fScaleX * ( m_nLogoImageXMax - m_nLogoImageXMin );
		float flLogoBGOffsetXMin = m_nLogoBGOffsetX - flHalfBGRangeX;
		float flLogoBGOffsetXMax = m_nLogoBGOffsetX + flHalfBGRangeX;
		int nLogoBGPosX = (int)(float)( flPctLogoX * ( flLogoBGOffsetXMax - flLogoBGOffsetXMin ) + flLogoBGOffsetXMin );
		for ( int i = 0; i < NUM_LOGO_BG_SLICES; ++i )
		{
			m_hLogoBackgroundImages[i]->SetPos( nLogoBGPosX + m_nLogoBackgroundImageOffsets[i], m_nLogoBGOffsetY );
			m_hLogoBackgroundBlipImages[i]->SetPos( nLogoBGPosX + m_nLogoBackgroundBlipImageOffsets[i], m_nLogoBGOffsetY );
		}
		m_flPrevFrameTime = flCurTime;
	}
	else
	{
		if ( m_hLogoImage ) m_hLogoImage->SetVisible( false );
		if ( m_hLogoImageBlip ) m_hLogoImageBlip->SetVisible( false );
		for ( int i = 0; i < NUM_LOGO_BG_SLICES; ++i )
		{
			if ( m_hLogoBackgroundImages[i] ) m_hLogoBackgroundImages[i]->SetVisible( false );
			if ( m_hLogoBackgroundBlipImages[i] ) m_hLogoBackgroundBlipImages[i]->SetVisible( false );
		}
	}
	UpdateTaskButtons();
	UpdateGameMenus();
}

void CTaskbar::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	SetBorder( NULL );
	int wide, tall;
	surface()->GetScreenSize( wide, tall );
	m_iGameMenuInset = GetProportionalScaledValue( atoi( pScheme->GetResourceString( "InGameDesktop/GameMenuInset" ) ) );
	if ( wide <= 1024 ) m_iGameMenuInset = (int)(float)( m_iGameMenuInset * 0.7f );
	m_pPlatformMenuButton->SetImages( scheme()->GetImage( "resource/steam_menu", false ),
		scheme()->GetImage( "resource/steam_menu_mouseover", false ) );
	m_bUseAnimatedLogo = ModInfo().BShowAnimatedTitle();
	if ( m_bUseAnimatedLogo )
	{
		char renderer[128];
		gameuifuncs->GetCurrentRenderer( renderer, sizeof( renderer ), NULL, NULL, NULL );
		bool bIsSoftware = !strcmp( "software", renderer );
		float flLogoScale = wide / 1024.0f;
		bool bScaleLogo = true;
		if ( bIsSoftware )
		{
			flLogoScale = 1.0f;
			bScaleLogo = false;
		}
		int nScreenCenterX = wide / 2;
		IImage *pImg = scheme()->GetImage( "resource/logo", true );
		int imgW, imgH;
		pImg->GetContentSize( imgW, imgH );
		imgW = (int)(float)( imgW * flLogoScale );
		imgH = (int)(float)( imgH * flLogoScale );
		int nLogoLeftCenteredX = nScreenCenterX - imgW / 2;
		int nTopGap = tall > 600 ? 60 : 20;
		m_nLogoImageXMin = (int)(float)( nLogoLeftCenteredX - 88.0f * flLogoScale );
		m_nLogoImageXMax = (int)(float)( nLogoLeftCenteredX + 32.0f * flLogoScale );
		m_nLogoImageXGoal = m_nLogoImageXMax;
		m_nLogoImageY = GetProportionalScaledValue( nTopGap );
		m_nNextLogoBlipType = E_LOGO_BLIP_BOTH;
		m_flTimeLogoNewGoalMin = 0.4f;
		m_flTimeLogoNewGoalMax = 1.95f;
		m_flTimeUntilLogoBlipMin = 0.5f;
		m_flTimeUntilLogoBlipMax = 1.4f;
		m_nLogoBGOffsetX = (int)(float)( -320.0f * flLogoScale );
		m_nLogoBGOffsetY = (int)(float)( m_nLogoImageY - 54.0f * flLogoScale );
		m_fLogoSpeedMin = 13.0f * flLogoScale;
		m_fLogoSpeedMax = 65.0f * flLogoScale;
		float flCurTime = Plat_FloatTime();
		m_flPrevFrameTime = flCurTime;
		m_flTimeLogoNewGoal = (float)( flCurTime + m_flTimeLogoNewGoalMin ) + rand() / ( (float)RAND_MAX / ( m_flTimeLogoNewGoalMax - m_flTimeLogoNewGoalMin ) );
		m_fLogoSpeed = rand() / ( (float)RAND_MAX / ( m_fLogoSpeedMax - m_fLogoSpeedMin ) ) + m_fLogoSpeedMin;
		m_fLogoImageX = m_nLogoImageXMin + ( m_nLogoImageXMax - m_nLogoImageXMin ) / 2;
		m_flTimeLogoBlip = (float)( flCurTime + m_flTimeUntilLogoBlipMin ) + rand() / ( (float)RAND_MAX / ( m_flTimeUntilLogoBlipMax - m_flTimeUntilLogoBlipMin ) );
		m_hLogoImage = new ImagePanel( GetParent(), "BigGameLogo" );
		pImg->SetAdditive( true );
		m_hLogoImage->SetSize( imgW, imgH );
		m_hLogoImage->SetImage( pImg, bScaleLogo );
		m_hLogoImage->SetPos( (int)m_fLogoImageX, m_nLogoImageY );
		m_hLogoImage->SetMouseInputEnabled( false );
		m_hLogoImageBlip = new ImagePanel( GetParent(), "BigGameLogoBlip" );
		pImg = scheme()->GetImage( "resource/logo_blip", true );
		pImg->GetContentSize( imgW, imgH );
		pImg->SetAdditive( true );
		imgW = (int)(float)( imgW * flLogoScale );
		imgH = (int)(float)( imgH * flLogoScale );
		m_hLogoImageBlip->SetSize( imgW, imgH );
		m_hLogoImageBlip->SetImage( pImg, bScaleLogo );
		m_hLogoImageBlip->SetPos( (int)m_fLogoImageX, m_nLogoImageY );
		m_hLogoImageBlip->SetVisible( false );
		m_hLogoImageBlip->SetMouseInputEnabled( false );
		m_hLogoImageBlip2 = new ImagePanel( GetParent(), "BigGameLogoBlip2" );
		pImg = scheme()->GetImage( "resource/logo_blip2", true );
		pImg->GetContentSize( imgW, imgH );
		pImg->SetAdditive( true );
		imgW = (int)(float)( imgW * flLogoScale );
		imgH = (int)(float)( imgH * flLogoScale );
		m_hLogoImageBlip2->SetSize( imgW, imgH );
		m_hLogoImageBlip2->SetImage( pImg, bScaleLogo );
		m_hLogoImageBlip2->SetPos( (int)m_fLogoImageX, m_nLogoImageY );
		m_hLogoImageBlip2->SetVisible( false );
		m_hLogoImageBlip2->SetMouseInputEnabled( false );
		char sz[128];
		int startX = m_nLogoBGOffsetX + (int)m_fLogoImageX;
		int offsetX = 0;
		for ( int i = 0; i < NUM_LOGO_BG_SLICES; ++i )
		{
			sprintf( sz, "BigGameLogoBG_%i", i );
			m_hLogoBackgroundImages[i] = new ImagePanel( GetParent(), sz );
			sprintf( sz, "resource/logo_big_blurred_%i", i );
			pImg = scheme()->GetImage( sz, true );
			pImg->GetContentSize( imgW, imgH );
			pImg->SetAdditive( true );
			imgW = (int)(float)( imgW * flLogoScale );
			imgH = (int)(float)( imgH * flLogoScale );
			m_nLogoBackgroundImageOffsets[i] = offsetX;
			m_hLogoBackgroundImages[i]->SetSize( imgW, imgH );
			m_hLogoBackgroundImages[i]->SetImage( pImg, bScaleLogo );
			m_hLogoBackgroundImages[i]->SetPos( startX + offsetX, m_nLogoBGOffsetY );
			m_hLogoBackgroundImages[i]->SetMouseInputEnabled( false );
			offsetX += imgW;
		}
		startX = m_nLogoBGOffsetX + (int)m_fLogoImageX;
		offsetX = 0;
		for ( int i = 0; i < NUM_LOGO_BG_SLICES; ++i )
		{
			sprintf( sz, "BigGameLogoBGBlip_%i", i );
			m_hLogoBackgroundBlipImages[i] = new ImagePanel( GetParent(), sz );
			sprintf( sz, "resource/logo_big_blurred_blip_%i", i );
			pImg = scheme()->GetImage( sz, true );
			pImg->GetContentSize( imgW, imgH );
			pImg->SetAdditive( true );
			imgW = (int)(float)( imgW * flLogoScale );
			imgH = (int)(float)( imgH * flLogoScale );
			m_nLogoBackgroundBlipImageOffsets[i] = offsetX;
			m_hLogoBackgroundBlipImages[i]->SetSize( imgW, imgH );
			m_hLogoBackgroundBlipImages[i]->SetImage( pImg, bScaleLogo );
			m_hLogoBackgroundBlipImages[i]->SetPos( startX + offsetX, m_nLogoBGOffsetY );
			m_hLogoBackgroundBlipImages[i]->SetVisible( false );
			m_hLogoBackgroundBlipImages[i]->SetMouseInputEnabled( false );
			offsetX += imgW;
		}
		if ( m_pGameMenuButton )
		{
			m_pGameMenuButton->SetVisible( false );
			m_pGameMenuButton->SetEnabled( false );
		}
	}
	else
	{
		m_pGameMenuButton->SetImages( scheme()->GetImage( "resource/game_menu", true ),
			scheme()->GetImage( "resource/game_menu_mouseover", true ) );
	}
	m_pConsoleButton = NULL;
	SetBgColor( GetSchemeColor( "InGameDesktop/WidescreenBarColor", pScheme ) );
	InvalidateLayout( false, false );
}

void CTaskbar::AddTask( VPANEL panel )
{
	int x, y, ww, wt, wide, tall;
	surface()->GetWorkspaceBounds( x, y, ww, wt );
	ipanel()->GetSize( panel, wide, tall );
	ipanel()->SetPos( panel, x + ( ww - wide ) / 2, y + ( wt - tall ) / 2 );
}

CTaskButton *CTaskbar::FindTask( VPANEL panel )
{
	for ( int i = 0; i < g_Tasks.Count(); ++i )
	{
		if ( g_Tasks[i]->GetTaskPanel() == panel ) return g_Tasks[i];
	}
	return NULL;
}

void CTaskbar::OnActivateModule( int moduleIndex )
{
	g_VModuleLoader.ActivateModule( moduleIndex );
}

void CTaskbar::OnGameUIActivated()
{
	if ( m_pGameMenu ) m_pGameMenu->StartMenuOpeningAnimation();
	if ( m_pPlatformMenu ) m_pPlatformMenu->StartMenuOpeningAnimation();
}

void CTaskbar::OnHide()
{
	if ( m_pGameMenu ) m_pGameMenu->OnHide();
	if ( m_pPlatformMenu ) m_pPlatformMenu->OnHide();
}

void CTaskbar::OnCommand( const char *command )
{
	if ( !strcasecmp( command, "OpenGameMenu" ) )
	{
		if ( m_pGameMenu ) PostMessage( m_pGameMenu, new KeyValues( "Command", "command", "Open" ), 0.0f );
	}
	else if ( !strcasecmp( command, "OpenPlatformMenu" ) )
	{
		if ( m_pPlatformMenu && m_bShowPlatformMenu ) PostMessage( m_pPlatformMenu, new KeyValues( "Command", "command", "Open" ), 0.0f );
	}
	else if ( !strcasecmp( command, "OpenPlayerListDialog" ) ) OnOpenPlayerListDialog();
	else if ( !strcasecmp( command, "OpenNewGameDialog" ) ) OnOpenNewGameDialog();
	else if ( !strcasecmp( command, "OpenLoadGameDialog" ) ) OnOpenLoadGameDialog();
	else if ( !strcasecmp( command, "OpenSaveGameDialog" ) ) OnOpenSaveGameDialog();
	else if ( !strcasecmp( command, "OpenOptionsDialog" ) ) OnOpenOptionsDialog();
	else if ( !strcasecmp( command, "OpenServerBrowser" ) ) OnOpenServerBrowser();
	else if ( !strcasecmp( command, "OpenLoadDemoDialog" ) ) OnOpenDemoDialog();
	else if ( !strcasecmp( command, "OpenCreateMultiplayerGameDialog" ) ) OnOpenCreateMultiplayerGameDialog();
	else if ( !strcasecmp( command, "OpenNewCareerNameDialog" ) )
	{
		if ( !strcasecmp( ModInfo().GetGameDescription(), "Condition Zero" ) ) OnOpenNewCareerNameDialog();
	}
	else if ( !strcasecmp( command, "OpenPlayOnLineDialog" ) )
	{
		QueryBox *box = new QueryBox( "#CZero_PlayOnLine", "#CZero_PlayOnLineText", NULL );
		box->AddActionSignalTarget( this );
		box->SetOKCommand( new KeyValues( "Command", "command", "QuitToPlayOnLine" ) );
		box->DoModal( NULL );
	}
	else if ( !strncasecmp( command, "OpenCareerMapDialog", 19 ) )
	{
		if ( !strcasecmp( ModInfo().GetGameDescription(), "Condition Zero" ) ) OnOpenCareerMapDialog( !strcasecmp( command, "OpenCareerMapDialog 1" ) );
	}
	else if ( !strcasecmp( command, "OpenCareerBotDialog" ) )
	{
		if ( !strcasecmp( ModInfo().GetGameDescription(), "Condition Zero" ) ) OnOpenCareerBotDialog();
	}
	else if ( !strcasecmp( command, "OpenCreateCareerGameDialog" ) )
	{
		if ( !strcasecmp( ModInfo().GetGameDescription(), "Condition Zero" ) ) OnOpenCreateCareerGameDialog();
	}
	else if ( !strcasecmp( command, "OpenChangeGameDialog" ) ) OnOpenChangeGameDialog();
	else if ( !strcasecmp( command, "Quit" ) ) OnOpenQuitConfirmationDialog();
	else if ( !strcasecmp( command, "QuitNoConfirm" ) )
	{
		if ( TheCareerGame && TheCareerGame->IsPlayingMatch() ) TheCareerGame->StopMatch( 0, 0 );
		engine->pfnClientCmd( "quit\n" );
		SetVisible( false );
		surface()->RestrictPaintToSinglePanel( GetVPanel() );
	}
	else if ( !strcasecmp( command, "QuitToPlayOnLine" ) )
	{
		if ( TheCareerGame && TheCareerGame->IsPlayingMatch() ) TheCareerGame->StopMatch( 0, 0 );
		engine->pfnClientCmd( "quit\n" );
		SetVisible( false );
		surface()->RestrictPaintToSinglePanel( GetVPanel() );
		system()->ShellExecute( "open", "steaminstall.exe" );
	}
	else if ( !strcasecmp( command, "ResumeGame" ) )
	{
		if ( baseuifuncs ) baseuifuncs->HideGameUI();
	}
	else if ( !strcasecmp( command, "Surrender" ) )
	{
		QueryBox *box = new QueryBox( "#Career_Surrender", "#GameUI_QuitConfirmationText", this );
		box->SetProportional( false );
		box->SetOKCommand( new KeyValues( "Command", "command", "ReallySurrender" ) );
		box->AddActionSignalTarget( this );
		box->SetScheme( "TrackerScheme" );
		box->DoModal( NULL );
	}
	else if ( !strcasecmp( command, "ReallySurrender" ) )
	{
		engine->pfnClientCmd( "disconnect\n" );
		TheCareerGame->OnRoundEndMenuClose( false );
	}
	else if ( !strcasecmp( command, "EndRound" ) )
	{
		QueryBox *box = new QueryBox( "#Career_EndRound", "#Career_EndRoundText", this );
		box->SetProportional( false );
		box->SetOKCommand( new KeyValues( "Command", "command", "engine career_endround\n" ) );
		box->AddActionSignalTarget( this );
		box->SetScheme( "TrackerScheme" );
		box->DoModal( NULL );
	}
	else if ( !strcasecmp( command, "Disconnect" ) ) engine->pfnClientCmd( "disconnect\n" );
	else if ( !strcasecmp( command, "ReleaseModalWindow" ) ) surface()->RestrictPaintToSinglePanel( 0 );
	else if ( !strcasecmp( command, "RestartCareer" ) )
	{
		TheCareerGame->StopMatch( 0, 0 );
		surface()->RestrictPaintToSinglePanel( 0 );
		engine->pfnClientCmd( "disconnect\n" );
		OnOpenNewCareerNameDialog();
	}
	else
	{
		const char *engineCommand = strstr( command, "engine " );
		if ( engineCommand )
		{
			if ( engineCommand[7] ) gEngfuncs.pfnClientCmd( (char *)engineCommand + 7 );
			if ( baseuifuncs ) baseuifuncs->HideGameUI();
		}
		else Panel::OnCommand( command );
	}
}

void CTaskbar::OnOpenQuitConfirmationDialog()
{
	QueryBox *box = new QueryBox( "#GameUI_QuitConfirmationTitle", "#GameUI_QuitConfirmationText", this );
	box->SetOKButtonText( "#GameUI_Quit" );
	box->SetOKCommand( new KeyValues( "Command", "command", "QuitNoConfirm" ) );
	box->SetCancelCommand( new KeyValues( "Command", "command", "ReleaseModalWindow" ) );
	box->AddActionSignalTarget( this );
	box->DoModal( NULL );
	surface()->RestrictPaintToSinglePanel( box->GetVPanel() );
}

void CTaskbar::OnOpenNewGameDialog()
{
	if ( !m_hNewGameDialog.Get() )
	{
		m_hNewGameDialog = new CNewGameDialog( this );
		PositionDialog( m_hNewGameDialog );
	}
	m_hNewGameDialog->Activate();
}

void CTaskbar::OnOpenLoadGameDialog()
{
	if ( !m_hLoadGameDialog.Get() )
	{
		m_hLoadGameDialog = new CLoadGameDialog( this );
		PositionDialog( m_hLoadGameDialog );
	}
	m_hLoadGameDialog->Activate();
}

void CTaskbar::OnOpenSaveGameDialog()
{
	if ( !m_hSaveGameDialog.Get() )
	{
		m_hSaveGameDialog = new CSaveGameDialog( this );
		PositionDialog( m_hSaveGameDialog );
	}
	m_hSaveGameDialog->Activate();
}

void CTaskbar::OnOpenOptionsDialog()
{
	if ( !m_hOptionsDialog.Get() )
	{
		m_hOptionsDialog = new COptionsDialog( this );
		PositionDialog( m_hOptionsDialog );
	}
	m_hOptionsDialog->Activate();
}

void CTaskbar::OnOpenServerBrowser()
{
	g_VModuleLoader.ActivateModule( "Servers" );
}

void CTaskbar::OnOpenDemoDialog()
{
	if ( !m_hDemoPlayerDialog.Get() )
	{
		m_hDemoPlayerDialog = new CDemoPlayerDialog( this );
		PositionDialog( m_hDemoPlayerDialog );
	}
	m_hDemoPlayerDialog->Activate();
}

void CTaskbar::OnOpenCreateMultiplayerGameDialog()
{
	if ( !m_hCreateMultiplayerGameDialog.Get() )
	{
		m_hCreateMultiplayerGameDialog = new CCreateMultiplayerGameDialog( this );
		PositionDialog( m_hCreateMultiplayerGameDialog );
	}
	m_hCreateMultiplayerGameDialog->Activate();
}

Frame *CTaskbar::OnOpenResumeCareerGameDialog( CareerDifficultyType difficulty )
{
	CCareerGame::Create();
	TheCareerGame->Reset();
	if ( TheCareerGame->LoadProfile( difficulty ) )
	{
		if ( !m_hCareerMapDialog.Get() )
		{
			m_hCareerMapDialog = new CCareerMapFrame( this );
			PositionDialog( m_hCareerMapDialog );
		}
		m_hCareerMapDialog->Activate();
	}
	return m_hCareerMapDialog;
}

void CTaskbar::OnOpenNewCareerNameDialog()
{
	if ( TheCareerGame && TheCareerGame->IsPlayingMatch() )
	{
		QueryBox *box = new CareerQueryBox( "#Career_RestartConfirmationTitle", "#Career_RestartConfirmationText", this );
		box->SetOKButtonText( "#Career_Restart" );
		box->SetOKCommand( new KeyValues( "Command", "command", "RestartCareer" ) );
		box->SetCancelCommand( new KeyValues( "Command", "command", "ReleaseModalWindow" ) );
		box->AddActionSignalTarget( this );
		box->DoModal( NULL );
		surface()->RestrictPaintToSinglePanel( box->GetVPanel() );
	}
	else
	{
		engine->pfnClientCmd( "disconnect\n" );
		OnOpenCareerProfileFrame();
	}
}

void CTaskbar::OnOpenCareerProfileFrame()
{
	if ( m_hCareerDifficultyDialog ) m_hCareerDifficultyDialog->Close();
	if ( !m_hCareerProfileDialog.Get() )
	{
		m_hCareerProfileDialog = new CCareerProfileFrame( this );
		PositionDialog( m_hCareerProfileDialog );
	}
	m_hCareerProfileDialog->Activate();
}

void CTaskbar::OnOpenCareerMapDialog( bool promptOnOverwrite )
{
	if ( !m_hCareerMapDialog.Get() )
	{
		m_hCareerMapDialog = new CCareerMapFrame( this );
		PositionDialog( m_hCareerMapDialog );
	}
	m_hCareerMapDialog->Activate();
}

void CTaskbar::OnOpenCareerBotDialog()
{
	if ( !m_hCareerBotDialog.Get() )
	{
		m_hCareerBotDialog = new CCareerBotFrame( this );
		PositionDialog( m_hCareerBotDialog );
	}
	m_hCareerBotDialog->Activate();
}

void CTaskbar::OnOpenCreateCareerGameDialog()
{
	if ( TheCareerGame && TheCareerGame->IsPlayingMatch() )
	{
		QueryBox *box = new CareerQueryBox( "#Career_RestartConfirmationTitle", "#Career_RestartConfirmationText", this );
		box->SetOKButtonText( "#Career_Restart" );
		box->SetOKCommand( new KeyValues( "Command", "command", "RestartCareer" ) );
		box->SetCancelCommand( new KeyValues( "Command", "command", "ReleaseModalWindow" ) );
		box->AddActionSignalTarget( this );
		box->DoModal( NULL );
		surface()->RestrictPaintToSinglePanel( box->GetVPanel() );
	}
	else
	{
		CCareerGame::Create();
		TheCareerGame->Reset();
		OnOpenCareerProfileFrame();
	}
}

void CTaskbar::OnOpenChangeGameDialog() {}

void CTaskbar::OnOpenPlayerListDialog()
{
	if ( !m_hPlayerListDialog.Get() )
	{
		m_hPlayerListDialog = new CPlayerListDialog( this );
		PositionDialog( m_hPlayerListDialog );
	}
	m_hPlayerListDialog->Activate();
}

void CTaskbar::PositionDialog( PHandle dlg )
{
	if ( dlg.Get() )
	{
		int x, y, ww, wt, wide, tall;
		surface()->GetWorkspaceBounds( x, y, ww, wt );
		dlg->GetSize( wide, tall );
		dlg->SetPos( x + ( ww - wide ) / 2, y + ( wt - tall ) / 2 );
	}
}

void CTaskbar::ActivateGameUI()
{
	baseuifuncs->ActivateGameUI();
}
