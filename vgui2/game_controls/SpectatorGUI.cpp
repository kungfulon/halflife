#include "../../common/compiler.h"
#include "game_controls/SpectatorGUI.h"
#include "game_controls/iviewport.h"
#include "game_controls/CreateCommandMenu.h"
#include "igameuifuncs.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/ComboBox.h"
#include "vgui_controls/ImagePanel.h"
#include "vgui_controls/Menu.h"
#include "vgui_controls/MenuItem.h"
#include "vgui_controls/TextImage.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "vgui/KeyValues.h"
#include HLSDK_ALLOCA_HEADER
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "../../common/stricmp.h"

using namespace vgui2;

extern IGameUIFuncs *gameuifuncs;
extern void DuckMessage( const char *str );
extern float *GetClientColor( int clientIndex );
extern const char *GetSpectatorLabel( int iMode );

class InsetBox : public vgui2::Label
{
	vgui2::Panel *m_pBottomPanel;

public:
	InsetBox( vgui2::Panel *parent, const char *name, vgui2::Panel *bottom ) : vgui2::Label( parent, name, (const char *)NULL )
	{
		m_pBottomPanel = bottom;
	}

private:
	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		Label::ApplySchemeSettings( pScheme );
		SetBgColor( GetSchemeColor( "Spectator/InsetBoxBorder", pScheme ) );
	}

	virtual void Paint( void )
	{
		Label::Paint();
		int x0 = 0, y0 = 0, x1, y1;
		int wide, tall;
		GetSize( wide, tall );
		x1 = wide;
		y1 = tall;
		Color bgColor = GetBgColor();
		surface()->DrawSetTextColor( bgColor.r(), bgColor.g(), bgColor.b(), bgColor.a() );
		surface()->DrawLine( x0, y0, x1, y0 );
		surface()->DrawLine( x0, y0, x0, y1 );
		surface()->DrawLine( x0, y1, x1, y1 );
		surface()->DrawLine( x1, y0, x1, y1 );
	}

	virtual void OnMousePressed( MouseCode code )
	{
		if ( code == MOUSE_LEFT )
			gViewPortInterface->GetClientDllInterface()->ClientCmd( "spec_toggleinset\n" );
		else
			Label::OnMousePressed( code );
	}

	virtual void OnSetFocus( void )
	{
		Label::OnSetFocus();
		m_pBottomPanel->MoveToFront();
	}
};

class CLeftButton : public vgui2::Button
{
public:
	CLeftButton( vgui2::Panel *parent, const char *name ) : vgui2::Button( parent, name, "" ) {}

private:
	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		Button::ApplySchemeSettings( pScheme );
		SetFont( pScheme->GetFontEx( "Marlett", IsProportional(), IsHDProportional() ) );
		SetText( "3" );
	}
};

class CRightButton : public vgui2::Button
{
public:
	CRightButton( vgui2::Panel *parent, const char *name ) : vgui2::Button( parent, name, "" ) {}

private:
	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		Button::ApplySchemeSettings( pScheme );
		SetFont( pScheme->GetFontEx( "Marlett", IsProportional(), IsHDProportional() ) );
		SetText( "4" );
	}
};

class CBottomBar : public vgui2::Frame
{
public:
	DECLARE_CLASS_SIMPLE( CBottomBar, vgui::Frame );

private:
	DECLARE_PANEL_MESSAGE( OnTextChanged, "TextChanged", 1, DATATYPE_KEYVALUES, NULL, DATATYPE_VOID, NULL );
	class CommandComboBox : public vgui2::ComboBox
	{
	public:
		CommandComboBox( vgui2::Panel *parent, const char *name, int numLines, bool allowEdit ) : vgui2::ComboBox( parent, name, numLines, allowEdit ) {}
		virtual ~CommandComboBox( void ) {}
		virtual void OnShowMenu( Menu *menu )
		{
			SetMenuCvarChecks( menu );
		}

	private:
		virtual void OnCommand( const char *pszCommand )
		{
			if ( !stricmp( pszCommand, "ButtonClicked" ) )
				ComboBox::OnCommand( pszCommand );
			else
				gViewPortInterface->GetClientDllInterface()->ClientCmd( pszCommand );
		}

		void SetMenuCvarChecks( Menu *menu )
		{
			if ( !menu )
				return;

			for ( int i = 0; i < menu->GetItemCount(); ++i )
			{
				MenuItem *item = menu->GetMenuItem( menu->GetMenuID( i ) );
				if ( item->IsCheckable() )
				{
					KeyValues *kv = new KeyValues( "GetCommand" );
					item->RequestInfo( kv );
					const char *cmd = kv->GetString( "command" );
					if ( strstr( cmd, "spec_mode" ) )
						item->SetChecked( !gViewPortInterface->GetClientDllInterface()->PipInsetOff() );
					else if ( strstr( cmd, "togglescores" ) )
						item->SetChecked( gViewPortInterface->IsScoreBoardVisible() );
					else
					{
						char cvar_name[64];
						snprintf( cvar_name, sizeof( cvar_name ), "%s_internal", cmd );
						float val = gViewPortInterface->GetClientDllInterface()->CvarGetFloat( cvar_name );
						item->SetChecked( val > 0.0f );
					}
				}

				if ( item->HasMenu() )
					SetMenuCvarChecks( item->GetMenu() );
			}
		}
	};

	vgui2::ComboBox *m_pPlayerList;
	CommandComboBox *m_pViewOptions;
	CommandComboBox *m_pConfigSettings;
	InsetBox *m_pInsetBox;
	CLeftButton *m_pLeftButton;
	CRightButton *m_pRightButton;
	bool m_bChooseTeamCommand;
	vgui2::KeyCode m_iChooseTeamKey;

public:
	CBottomBar(vgui2::Panel *, const char *);
	virtual ~CBottomBar( void ) {}
	void SetViewText( const char *text ) { m_pViewOptions->SetText( text ); }
	void SetPlayerText(const wchar_t *);
	void SetPlayerFgColor( Color color ) { m_pPlayerList->SetFgColor( color ); }
	void PlayerClear( void ) { m_pPlayerList->DeleteAllItems(); }
	int PlayerAddItem(int, wchar_t *, KeyValues *);
	virtual void SetVisible(bool);
	virtual vgui2::Panel *GetInsetBox( void ) { return m_pInsetBox; }

private:
	virtual void OnTextChanged(KeyValues *);
	virtual void OnCommand(const char *);
	virtual void OnKeyCodePressed(vgui2::KeyCode);
	virtual void ApplySchemeSettings(vgui2::IScheme *);
};

CBottomBar::CBottomBar( Panel *parent, const char *name ) : Frame( parent, name, true, false )
{
	m_iChooseTeamKey = KEY_NONE;
	m_bChooseTeamCommand = false;
	SetMouseInputEnabled( true );
	SetKeyBoardInputEnabled( true );
	SetTitleBarVisible( false );
	SetMoveable( false );
	SetSizeable( false );
	SetScheme( "ClientScheme" );

	m_pPlayerList = new ComboBox( this, "playercombo", 10, false );
	HFont hFallbackFont = scheme()->GetIScheme( GetScheme() )->GetFont( "DefaultVerySmallFallBack", false );
	if ( hFallbackFont )
		m_pPlayerList->SetUseFallbackFont( true, hFallbackFont );

	m_pViewOptions = new CommandComboBox( this, "viewcombo", 10, false );
	m_pConfigSettings = new CommandComboBox( this, "settingscombo", 10, false );
	m_pLeftButton = new CLeftButton( this, "playerprev" );
	m_pRightButton = new CRightButton( this, "playernext" );
	m_pInsetBox = new InsetBox( parent, "bottombarinset", this );
	m_pInsetBox->SetPaintBackgroundEnabled( false );
	m_pInsetBox->SetVisible( false );
	m_pInsetBox->MakePopup( true, false );
	m_pInsetBox->SetMouseInputEnabled( true );
	m_pInsetBox->SetKeyBoardInputEnabled( false );

	m_pPlayerList->SetText( "" );
	m_pViewOptions->SetText( "#CAM_OPTIONS" );
	m_pConfigSettings->SetText( "#SPECT_OPTIONS" );
	m_pPlayerList->SetOpenDirection( ComboBox::UP );
	m_pViewOptions->SetOpenDirection( ComboBox::UP );
	m_pConfigSettings->SetOpenDirection( ComboBox::UP );

	int teamNumber = gViewPortInterface->GetClientDllInterface()->TeamNumber();
	CreateCommandCombo()->CreateCommandComboMenu( "spectcammenu.txt", m_pViewOptions, teamNumber );
	CreateCommandCombo()->CreateCommandComboMenu( "spectatormenu.txt", m_pConfigSettings, teamNumber );
	m_pConfigSettings->GetMenu()->AddActionSignalTarget( this );

	int wide, tall;
	surface()->GetScreenSize( wide, tall );
	SetSize( wide, GetTall() );
	LoadControlSettings( "Resource/UI/BottomSpectator.res", NULL );
}

void CBottomBar::ApplySchemeSettings( IScheme *pScheme )
{
	Frame::ApplySchemeSettings( pScheme );
	m_pConfigSettings->GetMenu()->MakeReadyForUse();
	m_pViewOptions->GetMenu()->MakeReadyForUse();
	m_pPlayerList->GetMenu()->MakeReadyForUse();
	m_pConfigSettings->GetMenu()->SetBgColor( Color( 0, 0, 0, 196 ) );
	m_pViewOptions->GetMenu()->SetBgColor( Color( 0, 0, 0, 196 ) );
	m_pPlayerList->GetMenu()->SetBgColor( Color( 0, 0, 0, 196 ) );
}

void CBottomBar::OnTextChanged( KeyValues *data )
{
	Panel *panel = (Panel *)data->GetPtr( "panel" );
	ComboBox *box = dynamic_cast<ComboBox *>( panel );
	if ( box == m_pConfigSettings )
	{
		box->SetText( "#SPECT_OPTIONS" );
	}
	else if ( box == m_pPlayerList )
	{
		KeyValues *kv = box->GetActiveItemUserData();
		if ( kv )
		{
			const char *player = kv->GetString( "player" );
			gViewPortInterface->GetClientDllInterface()->FindPlayer( player );
		}
	}
}

void CBottomBar::OnCommand( const char *command )
{
	if ( !stricmp( command, "playernext" ) )
		gViewPortInterface->GetClientDllInterface()->FindNextPlayer( true );
	else if ( !stricmp( command, "playerprev" ) )
		gViewPortInterface->GetClientDllInterface()->FindNextPlayer( false );
}

void CBottomBar::SetVisible( bool state )
{
	Frame::SetVisible( state );
	if ( m_iChooseTeamKey == KEY_NONE )
	{
		m_iChooseTeamKey = gameuifuncs->GetVGUI2KeyCodeForBind( "chooseteam" );
		if ( m_iChooseTeamKey == KEY_NONE )
			m_iChooseTeamKey = gameuifuncs->GetVGUI2KeyCodeForBind( "changeteam" );
		else
			m_bChooseTeamCommand = true;
	}
}

int CBottomBar::PlayerAddItem( int itemID, wchar_t *name, KeyValues *data )
{
	if ( m_pPlayerList->IsItemIDValid( itemID ) )
	{
		m_pPlayerList->UpdateItem( itemID, name, data );
		return itemID + 1;
	}
	return m_pPlayerList->AddItem( name, data ) + 1;
}

void CBottomBar::OnKeyCodePressed( KeyCode code )
{
	if ( m_iChooseTeamKey != KEY_NONE && m_iChooseTeamKey == code )
	{
		gViewPortInterface->HideSpectatorGUI();
		if ( m_bChooseTeamCommand )
			gViewPortInterface->GetClientDllInterface()->ClientCmd( "chooseteam\n" );
		else
			gViewPortInterface->GetClientDllInterface()->ClientCmd( "changeteam\n" );
	}
	else
		Panel::OnKeyCodePressed( code );
}

void CBottomBar::SetPlayerText( const wchar_t *text )
{
	char *ansiText = (char *)HLSDK_ALLOCA( wcslen( text ) + 1 );
	localize()->ConvertUnicodeToANSI( text, ansiText, wcslen( text ) + 1 );
	m_pPlayerList->SetText( ansiText );
}

CSpectatorGUI::CSpectatorGUI( Panel *parent ) : Frame( parent, "SpectatorGUI", true, false )
{
	m_bHelpShown = false;
	m_bInsetVisible = false;
	m_iDuckKey = KEY_NONE;
	SetVisible( false );
	SetTitle( "SpectatorGUI", true );
	SetProportional( true );
	SetScheme( "ClientScheme" );
	SetMoveable( false );
	SetSizeable( false );
	SetMouseInputEnabled( false );
	SetKeyBoardInputEnabled( false );
	SetTitleBarVisible( false );

	m_pTopBar = new Panel( this, "topbar" );
	m_pBottomBar = new CBottomBar( this, "bottombar" );
	m_pBottomBarBlank = new Panel( this, "bottombarblank" );
	m_pBannerImage = new ImagePanel( m_pTopBar, "banner" );
	m_pInsetBox = new InsetBox( this, "insetBox", this );
	m_pPlayerLabel = new Label( this, "playerlabel", "" );
	m_pPlayerLabel->SetVisible( false );
	m_pPlayerLabel->SetText( "" );

	TextImage *image = m_pPlayerLabel->GetTextImage();
	if ( image )
	{
		HFont hFallbackFont = scheme()->GetIScheme( GetScheme() )->GetFont( "DefaultVerySmallFallBack", false );
		if ( hFallbackFont )
			image->SetUseFallbackFont( true, hFallbackFont );
	}

	int wide, tall;
	surface()->GetScreenSize( wide, tall );
	int propSize = GetProportionalScaledValue( 64 );
	SetSize( wide, propSize );
	m_pTopBar->SetSize( wide, propSize );
	m_pBottomBar->SetSize( wide, propSize );
	m_pBottomBarBlank->SetSize( wide, propSize );
	LoadControlSettings( "Resource/UI/Spectator.res", NULL );
	SetPaintBorderEnabled( false );
	SetPaintBackgroundEnabled( false );
	m_pInsetBox->SetPaintBackgroundEnabled( false );
	m_pInsetBox->SetVisible( false );
	m_pBottomBarBlank->SetVisible( true );
	m_pBannerImage->SetVisible( false );
	InvalidateLayout( false, false );
	m_pTimerLabel = dynamic_cast<Label *>( FindChildByName( "timerlabel", false ) );
	m_pExtraInfoLabel = dynamic_cast<Label *>( FindChildByName( "extrainfo", false ) );
}

CSpectatorGUI::~CSpectatorGUI()
{
}

void CSpectatorGUI::OnThink()
{
	if ( IsVisible() )
	{
		int wide, tall;
		static int lastWide = 0, lastTall = 0;
		surface()->GetScreenSize( wide, tall );
		if ( lastWide != wide || lastTall != tall )
		{
			lastWide = wide;
			lastTall = tall;
			int propSize = GetProportionalScaledValue( 64 );
			SetSize( wide, propSize );
			m_pTopBar->SetSize( wide, propSize );
			m_pBottomBar->SetSize( wide, propSize );
			m_pBottomBar->SetPos( 0, tall - propSize );
			m_pBottomBarBlank->SetSize( wide, propSize );
			m_pBottomBarBlank->SetPos( 0, tall - propSize );
			InvalidateLayout( false, false );
		}
	}
}

void CSpectatorGUI::OnCommand( const char *command )
{
	if ( !stricmp( command, "okay" ) )
	{
		m_pPlayerLabel->SetVisible( true );
		m_pPlayerLabel->MoveToFront();
		m_pBottomBar->SetVisible( false );
	}
	Frame::OnCommand( command );
}

void CSpectatorGUI::ApplySchemeSettings( IScheme *pScheme )
{
	Frame::ApplySchemeSettings( pScheme );
	SetBgColor( Color() );
	m_pTopBar->SetBgColor( Color( 0, 0, 0, 196 ) );
	m_pBottomBarBlank->SetBgColor( Color( 0, 0, 0, 196 ) );
	m_pBottomBar->SetBgColor( Color() );
	SetPaintBorderEnabled( false );
	SetBorder( NULL );
}

void CSpectatorGUI::PerformLayout()
{
	int w, h;
	surface()->GetScreenSize( w, h );
	SetBounds( 0, 0, w, h );
}

void CSpectatorGUI::Activate()
{
	Frame::Activate();
	m_bHelpShown = false;
	SetVisible( true );
	m_pPlayerLabel->SetVisible( true );
	m_pPlayerLabel->MoveToFront();
	m_pPlayerLabel->SetText( "" );
	m_pBottomBar->SetVisible( false );
	m_pBannerImage->SetVisible( true );
	if ( !gViewPortInterface->GetClientDllInterface()->PipInsetOff() )
		EnableInsetView( !gViewPortInterface->GetClientDllInterface()->PipInsetOff() );
}

void CSpectatorGUI::ShowBottomBar()
{
	SetKeyBoardInputEnabled( true );
	m_pBottomBar->SetVisible( true );
	UpdateSpectatorPlayerList();
	m_pPlayerLabel->SetVisible( false );
	m_pPlayerLabel->SetText( "" );
	m_pBottomBar->SetPlayerText( L"" );
	m_pBottomBar->MoveToFront();
}

void CSpectatorGUI::HideGUI()
{
	DeactivateGUI();
	SetVisible( false );
	m_pPlayerLabel->SetVisible( true );
	m_pPlayerLabel->MoveToFront();
	m_pPlayerLabel->SetText( "" );
	m_pInsetBox->SetVisible( false );
	m_pBottomBar->SetVisible( false );
	m_pBottomBar->GetInsetBox()->SetVisible( false );
	SetImage( NULL );
}

void CSpectatorGUI::DeactivateGUI()
{
	m_pPlayerLabel->SetVisible( true );
	m_pBottomBar->SetPlayerText( L"" );
	m_pInsetBox->SetVisible( false );
	SetKeyBoardInputEnabled( false );
	m_pBottomBar->SetVisible( false );
}

bool CSpectatorGUI::IsGUIVisible()
{
	return Frame::IsVisible();
}

bool CSpectatorGUI::IsActiveGUIVisible()
{
	return m_pBottomBar->IsVisible();
}

void CSpectatorGUI::SetImage( const char *image )
{
	if ( image && m_pBannerImage )
	{
		char *fixedName = (char *)HLSDK_ALLOCA( strlen( image ) + 1 );
		strcpy( fixedName, image );

		char *ext = strstr( fixedName, ".tga" );
		if ( ext )
			*ext = 0;
		m_pBannerImage->SetImage( scheme()->GetImage( fixedName, false ) );
		m_pBannerImage->InvalidateLayout( false, false );
		m_pBannerImage->SetPos( 0, 0 );
		int propSize = GetProportionalScaledValue( 64 );
		m_pBannerImage->SetSize( 256, propSize );
		m_pBannerImage->SetVisible( true );
	}
	else
	{
		m_pBannerImage->SetVisible( false );
	}
}

void CSpectatorGUI::EnableInsetView( int value )
{
	int sw, sh;
	surface()->GetScreenSize( sw, sh );

	if ( value )
	{
		int x, y, wide, tall;
		gViewPortInterface->GetClientDllInterface()->InsetValues( x, y, wide, tall );
		m_pInsetBox->SetBounds( x, y, wide, tall );
		m_pBottomBar->GetInsetBox()->SetBounds( x, y, wide, tall );
		m_pTopBar->SetPos( x + wide + 2, 0 );
		m_pInsetBox->SetVisible( true );
		if ( m_pBottomBar->IsVisible() )
		{
			m_pBottomBar->GetInsetBox()->SetVisible( true );
			m_bInsetVisible = true;
		}
	}
	else
	{
		m_pInsetBox->SetVisible( false );
		if ( m_pBottomBar->IsVisible() )
		{
			m_pBottomBar->GetInsetBox()->SetVisible( false );
			m_bInsetVisible = false;
		}
		m_pTopBar->SetPos( 0, 0 );
	}
}

void CSpectatorGUI::SetLabelText( const char *textEntryName, const char *text )
{
	Label *label = dynamic_cast<Label *>( FindChildByName( textEntryName, false ) );
	if ( label )
		label->SetText( text );
}

void CSpectatorGUI::SetLabelText( const char *textEntryName, wchar_t *text )
{
	Label *label = dynamic_cast<Label *>( FindChildByName( textEntryName, false ) );
	if ( label )
		label->SetText( text );
}

void CSpectatorGUI::MoveLabelToFront( const char *textEntryName )
{
	Label *label = dynamic_cast<Label *>( FindChildByName( textEntryName, false ) );
	if ( label )
		label->MoveToFront();
}

void CSpectatorGUI::GetPlayerLabelText( int playernum, wchar_t *playerText, int playerTextLen )
{
	wchar_t playerName[64], health[10];
	wcscpy( playerText, L"Unable to find #Spec_PlayerItem*" );
	memset( playerName, 0, sizeof( playerName ) );
	VGuiLibraryPlayer_t playerInfo = gViewPortInterface->GetClientDllInterface()->GetPlayerInfo( playernum );
	if ( playerInfo.name )
	{
		int bufsize = strlen( playerInfo.name ) * 2;
		char *newName = (char *)HLSDK_ALLOCA( bufsize );
		gViewPortInterface->MakeSafeName( playerInfo.name, newName, bufsize );
		localize()->ConvertANSIToUnicode( newName, playerName, sizeof( playerName ) );
	}
	else
		localize()->ConvertANSIToUnicode( playerInfo.name, playerName, sizeof( playerName ) );

	if ( playerInfo.health > 0 )
	{
		swprintf( health, 10, L"%i", playerInfo.health );
		localize()->ConstructString( playerText, playerTextLen, localize()->Find( "#Spec_PlayerItem_Team" ), 2, playerName, health );
	}
	else
	{
		localize()->ConstructString( playerText, playerTextLen, localize()->Find( "#Spec_PlayerItem" ), 1, playerName );
	}
}

void CSpectatorGUI::GetPlayerLabelColor( int playernum, Color &c )
{
	if ( playernum )
	{
		float *color = GetClientColor( playernum );
		int r = (int)( color[0] * 255 );
		int g = (int)( color[1] * 255 );
		int b = (int)( color[2] * 255 );
		c = Color( r, g, b, 255 );
	}
	else
	{
		IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
		c = pScheme->GetColor( "BaseText", Color( 255, 255, 255, 0 ) );
	}
}

void CSpectatorGUI::Update( const char *player, int playernum, int User1, bool spectate_only, int spec_num, const char *mapname )
{
	m_pBottomBar->SetViewText( GetSpectatorLabel( User1 ) );
	if ( !m_bHelpShown && !m_pBottomBar->IsVisible() && User1 )
	{
		m_bHelpShown = true;
		DuckMessage( "#Spec_Duck" );
	}

	Color c;
	GetPlayerLabelColor( playernum, c );
	m_pBottomBar->SetPlayerFgColor( c );
	m_pPlayerLabel->SetFgColor( c );
	wchar_t playerText[80];
	GetPlayerLabelText( playernum, playerText, 80 );
	m_pBottomBar->SetPlayerText( playerText );
	m_pPlayerLabel->SetText( playerText );

	wchar_t string1[1024];
	if ( spectate_only )
	{
		char numplayers[6];
		wchar_t wNumPlayers[6];
		snprintf( numplayers, sizeof( numplayers ), "%i", spec_num );
		localize()->ConvertANSIToUnicode( numplayers, wNumPlayers, sizeof( wNumPlayers ) );
		localize()->ConstructString( string1, sizeof( string1 ), localize()->Find( "#Spectators" ), 1, wNumPlayers );
		wcscat( string1, L" " );
		wcscat( string1, wNumPlayers );
	}
	else
	{
		wchar_t wMapName[64];
		localize()->ConvertANSIToUnicode( mapname, wMapName, sizeof( wMapName ) );
		localize()->ConstructString( string1, sizeof( string1 ), localize()->Find( "#Spec_Map" ), 1, wMapName );
	}
	if ( m_pExtraInfoLabel )
		m_pExtraInfoLabel->SetText( string1 );
}

bool CSpectatorGUI::CanSpectateTeam( int iTeam )
{
	return true;
}

void CSpectatorGUI::UpdateSpectatorPlayerList()
{
	if ( !m_pBottomBar->IsVisible() )
		return;

	int itemID = 0;

	m_pBottomBar->PlayerClear();

	for ( int iPlayerIndex = 1; iPlayerIndex < gViewPortInterface->GetClientDllInterface()->GetMaxPlayers(); ++iPlayerIndex )
	{
		VGuiLibraryPlayer_t playerInfo = gViewPortInterface->GetClientDllInterface()->GetPlayerInfo( iPlayerIndex );
		if ( !playerInfo.name || playerInfo.thisplayer )
			continue;
		if ( playerInfo.dead || !CanSpectateTeam( playerInfo.teamnumber ) )
			continue;

		wchar_t playerText[80], playerName[64], *team, teamText[64];
		char localizeTeamName[64];
		localize()->ConvertANSIToUnicode( playerInfo.name, playerName, sizeof( playerName ) );
		if ( playerInfo.teamname )
		{
			snprintf( localizeTeamName, sizeof( localizeTeamName ), "#%s", playerInfo.teamname );
			team = localize()->Find( localizeTeamName );
			if ( !team )
			{
				localize()->ConvertANSIToUnicode( playerInfo.teamname, teamText, sizeof( teamText ) );
				team = teamText;
			}
			localize()->ConstructString( playerText, sizeof( playerText ), localize()->Find( "#Spec_PlayerItem_Team" ), 2, playerName, team );
		}
		else
		{
			localize()->ConstructString( playerText, sizeof( playerText ), localize()->Find( "#Spec_PlayerItem" ), 1, playerName );
		}

		KeyValues *kv = new KeyValues( "UserData", "player", playerInfo.name );
		itemID = m_pBottomBar->PlayerAddItem( itemID, playerText, kv );
	}
}

void CSpectatorGUI::UpdateTimer()
{
	wchar_t szText[63];
	int timer = 0;
	swprintf( szText, 63, L"%d:%02d\n", timer / 60, timer % 60 );
	szText[62] = 0;
	m_pTimerLabel->SetText( szText );
}

void CSpectatorGUI::OnKeyCodePressed( KeyCode code )
{
	m_iDuckKey = gameuifuncs->GetVGUI2KeyCodeForBind( "duck" );
	if ( m_iDuckKey != KEY_NONE && code == m_iDuckKey )
	{
		SetKeyBoardInputEnabled( false );
		m_pBottomBar->SetVisible( false );
		if ( m_bInsetVisible )
		{
			m_pBottomBar->GetInsetBox()->SetVisible( false );
			m_pInsetBox->SetVisible( true );
		}
		m_pPlayerLabel->SetVisible( true );
		m_pPlayerLabel->MoveToFront();
	}
	else
		Frame::OnKeyCodePressed( code );
}
