#include <algorithm>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "hud.h"
#include "cl_util.h"
#include "cl_entity.h"
#include "r_studioint.h"
#include "CareerBox.h"
#include "buypreset_listbox.h"
#include "buy_preset_weapon_info.h"
#include "WeaponSetLabel.h"
#include "vgui_controls/ComboBox.h"
#include "vgui_controls/TextImage.h"
#include "vgui_controls/Menu.h"
#include "vgui/IImage.h"
#include <math.h>
#include "BaseUI/IBaseUI.h"
#include "GameUI/ICareerUI.h"
#include "GameUI_Interfaces.h"
#include "vgui_controls/TextEntry.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/BuildGroup.h"
#include "vgui_controls/BitmapImagePanel.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/Controls.h"
#include "vgui/IInput.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "vgui/KeyValues.h"
#include "shared_util.h"

using namespace vgui2;

extern engine_studio_api_t IEngineStudio;

CCareerBaseBox *CCareerBaseBox::s_currentBox = NULL;

CCareerBaseBox::CCareerBaseBox( Panel *parent, const char *panelName, bool loadResources )
	: Frame( parent, panelName, false, false )
{
	CloseOpenBoxes( true );
	s_currentBox = this;
	if ( g_pCareerUI && g_pCareerUI->IsPlayingMatch() )
		SetScheme( "CareerClientScheme" );
	else
		SetScheme( "ClientScheme" );
	SetProportional( true );
	SetMoveable( false );
	SetSizeable( false );
	m_pTopLeftPanel = new CBitmapImagePanel( this, "TopLeftPanel", "gfx/vgui/round_corner_nw" );
	m_pTopRightPanel = new CBitmapImagePanel( this, "TopRightPanel", "gfx/vgui/round_corner_ne" );
	m_pBottomLeftPanel = new CBitmapImagePanel( this, "BottomLeftPanel", "gfx/vgui/round_corner_sw" );
	m_pBottomRightPanel = new CBitmapImagePanel( this, "BottomRightPanel", "gfx/vgui/round_corner_se" );
	m_pTopLeftBorderPanel = new CBitmapImagePanel( this, "TopLeftBorderPanel", "gfx/vgui/round_corner_small_nw" );
	m_pTopRightBorderPanel = new CBitmapImagePanel( this, "TopRightBorderPanel", "gfx/vgui/round_corner_small_ne" );
	m_pBottomLeftBorderPanel = new CBitmapImagePanel( this, "BottomLeftBorderPanel", "gfx/vgui/round_corner_small_sw" );
	m_pBottomRightBorderPanel = new CBitmapImagePanel( this, "BottomRightBorderPanel", "gfx/vgui/round_corner_small_se" );
	m_pGapPanel = new Panel( this, "GapPanel" );
	m_pIconPanel = new CBitmapImagePanel( this, "IconPanel", "gfx/vgui/icon_!" );
	m_pTextLabel = new Label( this, "TextLabel", "" );
	m_pOkButton = new Button( this, "OkButton", "" );
	m_pOkButton->SetVisible( false );
	new Button( this, "CancelButton", "" );

	m_shouldAutoClose = true;
	if ( loadResources )
	{
		char *buf = new char[strlen( panelName ) + 17];
		strcpy( buf, "resource/UI/" );
		strcat( buf, panelName );
		strcat( buf, ".res" );
		LoadControlSettings( buf, NULL );
		delete[] buf;
	}
}

CCareerBaseBox::~CCareerBaseBox()
{
	if ( this == s_currentBox )
		s_currentBox = NULL;
}

void CCareerBaseBox::ActivateBuildMode()
{
	SetProportional( false );
	SetScheme( "TrackerScheme" );
	InvalidateLayout( false, true );
	if ( GetBuildGroup() && GetBuildGroup()->GetResourceName() )
	{
		char *tmpStr = CloneString( GetBuildGroup()->GetResourceName() );
		LoadControlSettings( tmpStr, NULL );
		delete[] tmpStr;
	}
	Frame::ActivateBuildMode();
}

void CCareerBaseBox::FriendLoadResources( const char *resources )
{
	if ( resources )
		LoadControlSettings( resources, NULL );
}

void CCareerBaseBox::CloseOpenBoxes( bool force )
{
	if ( s_currentBox && ( force || s_currentBox->m_shouldAutoClose ) )
	{
		s_currentBox->Close();
		s_currentBox = NULL;
	}
}

void CCareerBaseBox::BringToFront()
{
	if ( s_currentBox && s_currentBox->IsVisible() )
	{
		s_currentBox->MoveToFront();
		s_currentBox->DoModal();
	}
}

void CCareerBaseBox::SetLabelText( const wchar_t *text )
{
	m_pTextLabel->SetText( text );
}

void CCareerBaseBox::SetLabelText( const char *text )
{
	m_pTextLabel->SetText( text );
}

void CCareerBaseBox::ApplySchemeSettings( IScheme *pScheme )
{
	Frame::ApplySchemeSettings( pScheme );
	m_bgColor = GetSchemeColor( "CareerBoxBG", GetSchemeColor( "ControlBG", pScheme ), pScheme );
	m_borderColor = GetSchemeColor( "BorderBuyPreset", pScheme );
	if ( !IEngineStudio.IsHardware() )
		m_bgColor[3] = 255;

	int r, g, b, a;
	m_bgColor.GetColor( r, g, b, a );
	Color imageColor( 255, 255, 255, a );
	m_pTopLeftPanel->setImageColor( imageColor );
	m_pTopRightPanel->setImageColor( imageColor );
	m_pBottomLeftPanel->setImageColor( imageColor );
	m_pBottomRightPanel->setImageColor( imageColor );
	m_pIconPanel->setImageColor( GetSchemeColor( "BaseText", pScheme ) );
	m_borderColor = GetSchemeColor( "BorderBuyPreset", pScheme );
	m_pTopLeftBorderPanel->setImageColor( m_borderColor );
	m_pTopRightBorderPanel->setImageColor( m_borderColor );
	m_pBottomLeftBorderPanel->setImageColor( m_borderColor );
	m_pBottomRightBorderPanel->setImageColor( m_borderColor );
	SetBorder( NULL );
}

void CCareerBaseBox::PerformLayout()
{
	Frame::PerformLayout();
	int x, y, w, h;
	GetBounds( x, y, w, h );
	int screenWide, screenTall;
	surface()->GetScreenSize( screenWide, screenTall );
	if ( x + w / 2 != screenWide / 2 )
	{
		SetPos( screenWide / 2 - w / 2, screenTall / 2 - h / 2 );
		GetBounds( x, y, w, h );
	}

	int cornerSize = 10;
	if ( IEngineStudio.IsHardware() != 1 )
		cornerSize = 0;
	m_pTopLeftPanel->SetBounds( 0, 0, cornerSize, cornerSize );
	m_pTopRightPanel->SetBounds( w - cornerSize - 1, 0, cornerSize, cornerSize );
	m_pBottomLeftPanel->SetBounds( 0, h - cornerSize - 1, cornerSize, cornerSize );
	m_pBottomRightPanel->SetBounds( w - cornerSize - 1, h - cornerSize - 1, cornerSize, cornerSize );
	m_pTopLeftBorderPanel->SetBounds( 0, 0, cornerSize, cornerSize );
	m_pTopRightBorderPanel->SetBounds( w - cornerSize - 1, 0, cornerSize, cornerSize );
	m_pBottomLeftBorderPanel->SetBounds( 0, h - cornerSize - 1, cornerSize, cornerSize );
	m_pBottomRightBorderPanel->SetBounds( w - cornerSize - 1, h - cornerSize - 1, cornerSize, cornerSize );
	m_pTopLeftBorderPanel->MoveToFront();
	m_pTopRightBorderPanel->MoveToFront();
	m_pBottomLeftBorderPanel->MoveToFront();
	m_pBottomRightBorderPanel->MoveToFront();

	int gapWide, gapTall, gapX, gapY;
	m_pGapPanel->GetBounds( gapX, gapY, gapWide, gapTall );
	if ( gapTall > gapWide )
		m_pGapPanel->SetBounds( gapX, 0, gapWide, h );
	else if ( gapWide > gapTall )
		m_pGapPanel->SetBounds( 0, gapY, w, gapTall );
}

void CCareerBaseBox::Paint()
{
	Frame::Paint();
	surface()->DrawSetColor( m_borderColor );
	surface()->DrawSetTextColor( m_borderColor );
	int x1, x2, y1, y2;

	m_pTopLeftPanel->GetPos( x1, y1 );
	m_pBottomLeftPanel->GetPos( x2, y2 );
	y1 += m_pTopLeftPanel->GetTall();
	surface()->DrawFilledRect( x1, y1, x2 + 1, y2 + 1 );

	m_pTopLeftPanel->GetPos( x1, y1 );
	m_pTopRightPanel->GetPos( x2, y2 );
	x1 += m_pTopLeftPanel->GetWide();
	surface()->DrawFilledRect( x1, y1, x2 + 1, y2 + 1 );

	m_pBottomLeftPanel->GetPos( x1, y1 );
	m_pBottomRightPanel->GetPos( x2, y2 );
	x1 += m_pBottomLeftPanel->GetWide();
	y1 += m_pBottomLeftPanel->GetTall();
	y2 += m_pBottomRightPanel->GetTall();
	surface()->DrawFilledRect( x1, y1, x2 + 1, y2 + 1 );

	m_pTopRightPanel->GetPos( x1, y1 );
	m_pBottomRightPanel->GetPos( x2, y2 );
	y1 += m_pTopRightPanel->GetTall();
	x1 += m_pTopRightPanel->GetWide();
	x2 += m_pBottomRightPanel->GetWide();
	surface()->DrawFilledRect( x1, y1, x2 + 1, y2 + 1 );
}

void CCareerBaseBox::PaintBackground()
{
	int x1, x2, y1, y2;
	surface()->DrawSetColor( m_bgColor );
	if ( m_pGapPanel->GetTall() > m_pGapPanel->GetWide() )
	{
		m_pTopLeftPanel->GetPos( x1, y1 );
		m_pBottomLeftPanel->GetPos( x2, y2 );
		y1 += m_pTopLeftPanel->GetTall();
		x2 += m_pBottomLeftPanel->GetWide();
		surface()->DrawFilledRect( x1, y1, x2, y2 );

		m_pTopLeftPanel->GetPos( x1, y1 );
		m_pGapPanel->GetPos( x2, y2 );
		x1 += m_pTopLeftPanel->GetWide();
		y2 += m_pGapPanel->GetTall();
		surface()->DrawFilledRect( x1, y1, x2, y2 );

		m_pGapPanel->GetPos( x1, y1 );
		m_pBottomRightPanel->GetPos( x2, y2 );
		x1 += m_pGapPanel->GetWide();
		y2 += m_pBottomRightPanel->GetTall();
		surface()->DrawFilledRect( x1, y1, x2, y2 );

		m_pTopRightPanel->GetPos( x1, y1 );
		m_pBottomRightPanel->GetPos( x2, y2 );
		y1 += m_pTopRightPanel->GetTall();
		x2 += m_pBottomRightPanel->GetWide();
		surface()->DrawFilledRect( x1, y1, x2, y2 );
	}
	else
	{
		m_pTopLeftPanel->GetPos( x1, y1 );
		m_pTopRightPanel->GetPos( x2, y2 );
		x1 += m_pTopLeftPanel->GetWide();
		y2 += m_pTopRightPanel->GetTall();
		surface()->DrawFilledRect( x1, y1, x2, y2 );

		m_pTopLeftPanel->GetPos( x1, y1 );
		m_pGapPanel->GetPos( x2, y2 );
		y1 += m_pTopLeftPanel->GetTall();
		x2 += m_pGapPanel->GetWide();
		surface()->DrawFilledRect( x1, y1, x2, y2 );

		m_pGapPanel->GetPos( x1, y1 );
		m_pBottomRightPanel->GetPos( x2, y2 );
		y1 += m_pGapPanel->GetTall();
		x2 += m_pBottomRightPanel->GetWide();
		surface()->DrawFilledRect( x1, y1, x2, y2 );

		m_pBottomLeftPanel->GetPos( x1, y1 );
		m_pBottomRightPanel->GetPos( x2, y2 );
		x1 += m_pBottomLeftPanel->GetWide();
		y2 += m_pBottomRightPanel->GetTall();
		surface()->DrawFilledRect( x1, y1, x2, y2 );
	}
}

void CCareerBaseBox::ShowWindow()
{
	SetVisible( true );
	SetEnabled( true );
	MoveToFront();
}

void CCareerBaseBox::DoModal()
{
	ShowWindow();
	input()->SetAppModalSurface( GetVPanel() );
}

void CCareerBaseBox::UndoModal()
{
	if ( s_currentBox && s_currentBox->GetVPanel() == input()->GetAppModalSurface() )
		input()->SetAppModalSurface( 0 );
}

void CCareerBaseBox::OnKeyCodeTyped( KeyCode code )
{
	if ( code == KEY_ESCAPE )
	{
		OnCommand( "Cancel" );
		if ( g_pBaseUI )
			g_pBaseUI->HideGameUI();
	}
	if ( code == KEY_ENTER )
		OnCommand( "Ok" );
	else
		Frame::OnKeyCodeTyped( code );
}

void CCareerBaseBox::OnCommand( const char *command )
{
	if ( !strncmp( command, "engine ", 7 ) )
		gEngfuncs.pfnClientCmd( SharedVarArgs( "%s\n", command + 7 ) );
	else if ( strcasecmp( command, "close" ) )
		PostActionSignal( new KeyValues( "Command", "command", command ) );
	Frame::OnCommand( command );
	Close();
}

void CCareerBaseBox::OnClose()
{
	if ( s_currentBox == this )
		s_currentBox = NULL;
	Frame::OnClose();
	MarkForDeletion();
}

CCareerQueryBox::CCareerQueryBox( const char *title, const char *labelText, const char *panelName, Panel *parent )
	: CCareerBaseBox( parent, panelName, true )
{
}

CCareerQueryBox::CCareerQueryBox( const wchar_t *title, const wchar_t *labelText, const char *panelName, Panel *parent )
	: CCareerBaseBox( parent, panelName, true )
{
}

CCareerQueryBox::CCareerQueryBox( Panel *parent, const char *panelName )
	: CCareerBaseBox( parent, panelName, true )
{
}

CCareerQueryBox::~CCareerQueryBox()
{
}

CCareerTextEntryBox::CCareerTextEntryBox( Panel *parent, const char *title, const char *labelText,
	const char *command, TextEntryCallback *callback ) : CCareerBaseBox( parent, "TextEntryBox", false )
{
	Label *titleLabel = title ? new Label( this, "TitleLabel", L"" ) : NULL;
	m_pEntry = new TextEntry( this, "TextEntry" );
	LoadControlSettings( "resource/UI/TextEntryBox.res", NULL );
	m_callback = callback;
	m_command = NULL;
	SetCommand( command );
	if ( titleLabel )
		titleLabel->SetText( title );
	if ( labelText )
		SetLabelText( labelText );
	m_pEntry->SetText( L"" );
}

CCareerTextEntryBox::~CCareerTextEntryBox()
{
}

void CCareerTextEntryBox::ShowWindow()
{
	CCareerBaseBox::ShowWindow();
	m_pEntry->RequestFocus( 0 );
	InvalidateLayout( false, false );
}

void CCareerTextEntryBox::SetCommand( const char *command )
{
	if ( m_command )
	{
		delete[] m_command;
		m_command = NULL;
	}
	if ( command )
		m_command = CloneString( command );
}

void CCareerTextEntryBox::OnCommand( const char *command )
{
	if ( !strcasecmp( command, "Ok" ) )
	{
		if ( m_callback )
			m_callback( m_pEntry );
		if ( m_command )
			CCareerBaseBox::OnCommand( m_command );
		else
			CCareerBaseBox::OnCommand( "Ok" );
	}
	else
		CCareerBaseBox::OnCommand( command );
}

void CCareerTextEntryBox::OnKeyCodeTyped( KeyCode code )
{
	if ( code == KEY_ESCAPE )
	{
		OnCommand( "Cancel" );
		if ( g_pBaseUI )
			g_pBaseUI->HideGameUI();
	}
	else if ( code == KEY_ENTER )
		OnCommand( "Ok" );
	else
		Frame::OnKeyCodeTyped( code );
}

const int NUM_SECONDARY_WEAPONS = 7;
static WeaponIdType s_secondaryWeapons[NUM_SECONDARY_WEAPONS] =
{
	WEAPON_NONE, WEAPON_USP, WEAPON_GLOCK18, WEAPON_DEAGLE,
	WEAPON_ELITE, WEAPON_P228, WEAPON_FIVESEVEN
};

const int NUM_PRIMARY_WEAPONS = 24;
static WeaponIdType s_primaryWeapons[NUM_PRIMARY_WEAPONS] =
{
	WEAPON_NONE,
	(WeaponIdType)-WEAPONCLASS_RIFLE,
	WEAPON_SG552, WEAPON_AUG, WEAPON_AK47, WEAPON_M4A1, WEAPON_GALIL, WEAPON_FAMAS,
	(WeaponIdType)-WEAPONCLASS_SNIPERRIFLE,
	WEAPON_AWP, WEAPON_SG550, WEAPON_G3SG1, WEAPON_SCOUT,
	(WeaponIdType)-WEAPONCLASS_SUBMACHINEGUN,
	WEAPON_P90, WEAPON_UMP45, WEAPON_MP5N, WEAPON_MAC10, WEAPON_TMP,
	(WeaponIdType)-WEAPONCLASS_SHOTGUN,
	WEAPON_M249, WEAPON_XM1014, WEAPON_M3, WEAPON_SHIELDGUN
};

class CWeaponButton : public vgui2::Button
{
protected:
	static CWeaponButton *s_current;
	BuyPresetListBox *m_pListBox;
	BuyPresetWeapon m_weapon;
	vgui2::IImage *m_pImage;
	vgui2::TextImage *m_pTitleImage;
	vgui2::TextImage *m_pCostImage;
	int m_imageWide;
	int m_imageTall;
	int m_imageX;
	int m_imageY;
	Color m_selectedBgColor;
	Color m_selectedFgColor;
	bool m_isPrimary;

public:
	CWeaponButton( BuyPresetListBox *pListBox, WeaponIdType id, bool isPrimary )
		: Button( pListBox->GetParent(), SharedVarArgs( "WeaponButton%d", id ), "" )
	{
		m_isPrimary = isPrimary;
		m_pImage = NULL;
		m_pTitleImage = new TextImage( WeaponIDToDisplayName( id ) );
		m_pCostImage = new TextImage( L"" );
		m_pListBox = pListBox;
		SetWeapon( BuyPresetWeapon( id ) );
	}
	virtual ~CWeaponButton() { delete m_pTitleImage; delete m_pCostImage; }
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	virtual Color GetBgColor( void ) { return IsCurrent() ? m_selectedBgColor : Button::GetBgColor(); }
	virtual Color GetFgColor( void ) { return IsCurrent() ? m_selectedFgColor : Button::GetFgColor(); }
	void SetCurrent( void ) { s_current = this; }
	bool IsCurrent( void ) const { return this == s_current; }
	void SetWeapon(const BuyPresetWeapon &);
	const BuyPresetWeapon &GetWeapon( void ) { return m_weapon; }
	virtual void Paint( void );
	virtual void PerformLayout( void );
	virtual void OnMousePressed( vgui2::MouseCode code )
	{
		if ( code == MOUSE_LEFT )
		{
			SetCurrent();
			m_pListBox->GetParent()->OnCommand( "select_weapon" );
		}
		Button::OnMousePressed( code );
	}
	virtual void OnMouseDoublePressed( vgui2::MouseCode code )
	{
		if ( code == MOUSE_LEFT )
		{
			SetCurrent();
			m_pListBox->GetParent()->OnCommand( "select_weapon" );
			m_pListBox->GetParent()->OnCommand( "popup_ok" );
		}
		Button::OnMouseDoublePressed( code );
	}
};

CWeaponButton *CWeaponButton::s_current = NULL;

void CWeaponButton::ApplySchemeSettings( IScheme *pScheme )
{
	CWeaponButton *current = s_current;
	s_current = NULL;
	Button::ApplySchemeSettings( pScheme );
	m_selectedBgColor = GetSchemeColor( "ButtonArmedBgColor", Button::GetBgColor(), pScheme );
	m_selectedFgColor = GetSchemeColor( "ButtonArmedFgColor", Button::GetFgColor(), pScheme );
	s_current = current;

	m_pTitleImage->SetColor( pScheme->GetColor( "BaseText", Color() ) );
	m_pTitleImage->SetFont( pScheme->GetFont( "Default", IsProportional() ) );
	m_pTitleImage->SetWrap( true );
	m_pCostImage->SetColor( pScheme->GetColor( "BaseText", Color() ) );
	m_pCostImage->SetFont( pScheme->GetFont( "Default", IsProportional() ) );
	m_pCostImage->SetWrap( true );
	SetWeapon( m_weapon );
}

void CWeaponButton::SetWeapon( const BuyPresetWeapon &weapon )
{
	m_weapon = weapon;
	const wchar_t *name = m_weapon.GetName();
	if ( name )
	{
		m_pTitleImage->SetText( name );
		const WeaponInfoStruct *info = GetWeaponInfo( m_weapon.GetWeaponID() );
		if ( info )
		{
			const int BufLen = 256;
			wchar_t wbuf[BufLen];
			localize()->ConstructString( wbuf, sizeof( wbuf ), SharedFindString( "#Cstrike_BuyPresetPlainCost" ),
				1, NumAsWString( info->cost ) );
			m_pCostImage->SetText( wbuf );
		}
		else
			m_pCostImage->SetText( L"" );
	}
	else
	{
		m_pTitleImage->SetText( L"" );
		m_pCostImage->SetText( L"" );
	}
	m_pTitleImage->ResizeImageToContent();
	m_pCostImage->ResizeImageToContent();
	InvalidateLayout( true, false );
	m_pImage = scheme()->GetImage( ImageFnameFromWeaponID( m_weapon.GetWeaponID(), m_isPrimary ), true );
}

void CWeaponButton::PerformLayout()
{
	Label::PerformLayout();
	int oldWide, oldTall;
	GetSize( oldWide, oldTall );
	const float IMAGE_PERCENT = 0.42f;
	const float TITLE_PERCENT = 0.45f;
	const float COST_PERCENT = 1.0f - TITLE_PERCENT - IMAGE_PERCENT;
	int maxTitleWide = (int)( TITLE_PERCENT * oldWide );
	int maxImageWide = (int)( IMAGE_PERCENT * oldWide );
	int maxCostWide = (int)( COST_PERCENT * oldWide );
	int textTall = 2 * surface()->GetFontTall( m_pTitleImage->GetFont() );
	if ( oldTall != textTall )
	{
		oldTall = textTall;
		SetSize( oldWide, oldTall );
		m_pListBox->InvalidateLayout( false, false );
	}

	{
		m_pTitleImage->SetSize( maxTitleWide, oldTall );
		m_pTitleImage->RecalculateNewLinePositions();
		m_pTitleImage->ResizeImageToContent();
		int textContentWide, textContentTall;
		m_pTitleImage->GetSize( textContentWide, textContentTall );
		if ( textContentTall < textTall )
		{
			m_pTitleImage->SetSize( maxTitleWide, textContentTall );
			m_pTitleImage->SetPos( maxImageWide, ( textTall - textContentTall ) / 2 );
		}
		else
			m_pTitleImage->SetPos( maxImageWide, 0 );
	}

	{
		m_pCostImage->SetSize( maxCostWide, oldTall );
		m_pCostImage->RecalculateNewLinePositions();
		m_pCostImage->ResizeImageToContent();
		int textContentWide, textContentTall;
		m_pCostImage->GetSize( textContentWide, textContentTall );
		if ( textContentTall < textTall )
		{
			m_pCostImage->SetSize( maxCostWide, textContentTall );
			m_pCostImage->SetPos( oldWide - maxCostWide, ( textTall - textContentTall ) / 2 );
		}
		else
			m_pCostImage->SetPos( oldWide - maxCostWide, 0 );
	}

	m_pImage = scheme()->GetImage( ImageFnameFromWeaponID( m_weapon.GetWeaponID(), m_isPrimary ), true );
	m_pImage->GetContentSize( m_imageWide, m_imageTall );
	int maxImageTall = textTall;
	if ( m_imageTall > maxImageTall )
	{
		m_imageWide = (int)( (float)m_imageWide * maxImageTall / m_imageTall );
		m_imageTall = maxImageTall;
	}
	if ( m_imageWide > maxImageWide )
	{
		m_imageTall = (int)( (float)m_imageTall * maxImageWide / m_imageWide );
		m_imageWide = maxImageWide;
	}
	m_imageY = ( maxImageTall - m_imageTall ) / 2;
	m_imageX = (int)( ( IMAGE_PERCENT * oldWide - m_imageWide ) * 0.5f );
}

void CWeaponButton::Paint()
{
	if ( m_pImage )
	{
		m_pImage->SetSize( m_imageWide, m_imageTall );
		m_pImage->SetPos( m_imageX, m_imageY );
		m_pImage->Paint();
		m_pImage->SetSize( 0, 0 );
	}
	m_pTitleImage->Paint();
	m_pCostImage->Paint();
	Label::Paint();
}

class WeaponComboBox : public ComboBox
{
	CWeaponSelectBox *m_pBox;

public:
	WeaponComboBox( CWeaponSelectBox *pBox, const char *panelName, int numLines, bool allowEdit )
		: ComboBox( pBox, panelName, numLines, allowEdit ), m_pBox( pBox )
	{
	}

	virtual void OnSetText( const wchar_t *newText )
	{
		ComboBox::OnSetText( newText );
		if ( m_pBox )
			m_pBox->UpdateClips();
	}
};

CWeaponSelectBox::CWeaponSelectBox( Panel *parent, WeaponSet *pWeaponSet, bool isSecondary )
	: CCareerBaseBox( parent, "BuyBoxSelectWeapon", false )
{
	m_pWeaponSet = pWeaponSet;
	m_isSecondary = isSecondary;
	m_numWeapons = NUM_PRIMARY_WEAPONS;
	m_weaponIDs = s_primaryWeapons;
	BuyPresetWeapon *weapon;
	if ( !m_isSecondary )
	{
		weapon = &m_pWeaponSet->m_primaryWeapon;
		if ( !IsPrimaryWeapon( weapon->GetWeaponID() ) && weapon->GetWeaponID() != WEAPON_NONE )
		{
			BuyPresetWeapon tmp( WEAPON_NONE );
			m_pWeaponSet->m_primaryWeapon = tmp;
		}
	}
	else
	{
		m_numWeapons = NUM_SECONDARY_WEAPONS;
		m_weaponIDs = s_secondaryWeapons;
		weapon = &m_pWeaponSet->m_secondaryWeapon;
		if ( !IsSecondaryWeapon( weapon->GetWeaponID() ) && weapon->GetWeaponID() != WEAPON_NONE )
		{
			BuyPresetWeapon tmp( WEAPON_NONE );
			*weapon = tmp;
		}
	}

	int maxClips = 4;
	const WeaponInfoStruct *info = GetWeaponInfo( weapon->GetWeaponID() );
	if ( info )
		maxClips = info->buyClipSize > 0 ? (int)ceilf( (float)info->maxRounds / info->buyClipSize ) : 0;
	m_pClips = new WeaponComboBox( this, "Clips", 2 * maxClips + 1, false );
	m_pClips->SetOpenDirection( ComboBox::UP );
	m_pListBox = new BuyPresetListBox( this, "WeaponListBox" );
	m_pBullets = new Label( this, "bullets", "" );

	int selectedWeaponIndex = -1;
	for ( int i = 0; i < m_numWeapons; ++i )
	{
		if ( (int)m_weaponIDs[i] < 0 )
		{
			const char *text = SharedVarArgs( "weaponlabel%d", i );
			Label *pLabel = new Label( m_pListBox, text, "" );
			m_pListBox->AddItem( pLabel, NULL );
		}
		else
		{
			CWeaponButton *pWeaponButton = new CWeaponButton( m_pListBox, m_weaponIDs[i], !m_isSecondary );
			m_pListBox->AddItem( pWeaponButton, NULL );
			if ( m_weaponIDs[i] == weapon->GetWeaponID() )
			{
				pWeaponButton->SetCurrent();
				selectedWeaponIndex = i;
			}
		}
	}
	m_pListBox->MakeItemVisible( selectedWeaponIndex );
	LoadControlSettings( "resource/UI/BuyBoxSelectWeapon.res", NULL );
	PopulateControls();
}

CWeaponSelectBox::~CWeaponSelectBox()
{
}

void CWeaponSelectBox::ActivateBuildMode()
{
	SetClipsVisible( true );
	m_pListBox->DeleteAllItems();
	CCareerBaseBox::ActivateBuildMode();
}

void CWeaponSelectBox::SetClipsVisible( bool visible )
{
	SetLabelVisible( visible );
	m_pClips->SetVisible( visible );
}

void CWeaponSelectBox::PopulateControls()
{
	BuyPresetWeapon *weapon;
	if ( !m_isSecondary )
		weapon = &m_pWeaponSet->m_primaryWeapon;
	else
		weapon = &m_pWeaponSet->m_secondaryWeapon;
	int i;
	int maxClips = 0;
	const WeaponInfoStruct *info = GetWeaponInfo( weapon->GetWeaponID() );
	if ( info )
		maxClips = info->buyClipSize > 0 ? (int)ceilf( (float)info->maxRounds / info->buyClipSize ) : 0;
	else
		maxClips = 4;
	m_pClips->SetNumberOfEditLines( maxClips * 2 + 1 );
	SetClipsVisible( maxClips != 0 );
	m_pClips->DeleteAllItems();
	m_pClips->AddItem( "#Cstrike_BuyPresetEditWeaponFullClips", NULL );

	const int BufLen = 64;
	wchar_t buf[BufLen];
	for ( i = maxClips - 1; i >= 0; --i )
	{
		char *clipsOrMore = "#Cstrike_BuyPresetEditClipsOrMore";
		char *clips = "#Cstrike_BuyPresetEditClips";
		if ( i == 1 )
		{
			clipsOrMore = "#Cstrike_BuyPresetEditClipOrMore";
			clips = "#Cstrike_BuyPresetEditClip";
		}
		localize()->ConstructString( buf, sizeof( buf ), SharedFindString( clipsOrMore ), 1, NumAsWString( i ) );
		m_pClips->AddItem( buf, NULL );
		localize()->ConstructString( buf, sizeof( buf ), SharedFindString( clips ), 1, NumAsWString( i ) );
		m_pClips->AddItem( buf, NULL );
	}
	int clipIndexToSelect = weapon->GetFillAmmo();
	clipIndexToSelect += 2 * weapon->GetAmmoAmount();
	clipIndexToSelect = 2 * maxClips - clipIndexToSelect;
	m_pClips->ActivateItemByRow( clipIndexToSelect );
	if ( m_isSecondary )
	{
		Panel *pPanel = FindChildByName( "TitleLabel", false );
		if ( pPanel )
		{
			const wchar_t *title = localize()->Find( "#Cstrike_BuyPresetWizardSecondary" );
			if ( title )
				PostMessage( pPanel, new KeyValues( "SetText", "text", title ), 0 );
		}
	}
	UpdateClips();
}

void CWeaponSelectBox::UpdateClips()
{
	if ( !m_pClips )
		return;
	int numEntries = m_pClips->GetItemCount();
	int activeID = m_pClips->GetActiveItem();
	int combined = numEntries - activeID + 1;
	int numClips = combined / 2 - 1;
	BuyPresetWeapon *weapon = m_isSecondary ? &m_pWeaponSet->m_secondaryWeapon : &m_pWeaponSet->m_primaryWeapon;
	const WeaponInfoStruct *info = GetWeaponInfo( weapon->GetWeaponID() );
	if ( info )
	{
		m_pBullets->SetVisible( true );
		const int BufLen = 64;
		wchar_t buf[BufLen];
		localize()->ConstructString( buf, sizeof( buf ), localize()->Find( "#Cstrike_BuyPresetsBullets" ), 2,
			NumAsWString( std::min( numClips * info->buyClipSize, info->maxRounds ) ), NumAsWString( info->maxRounds ) );
		m_pBullets->SetText( buf );
	}
	else
		m_pBullets->SetVisible( false );
}

void CWeaponSelectBox::ApplySchemeSettings( IScheme *pScheme )
{
	CCareerBaseBox::ApplySchemeSettings( pScheme );
	HFont font = pScheme->GetFont( "Default", IsProportional() );
	int tall = surface()->GetFontTall( font );
	if ( font )
	{
		Menu *pMenu = m_pClips->GetMenu();
		pMenu->SetMenuItemHeight( tall + 2 );
	}
	for ( int i = 0; i < m_pListBox->GetItemCount(); ++i )
	{
		if ( (int)m_weaponIDs[i] >= 0 )
		{
			CWeaponButton *pButton = (CWeaponButton *)m_pListBox->GetItemPanel( i );
			if ( pButton && pButton->IsCurrent() )
				m_pListBox->MakeItemVisible( i );
		}
		else
		{
			Label *pLabel = (Label *)m_pListBox->GetItemPanel( i );
			if ( pLabel )
			{
				pLabel->SetContentAlignment( Label::a_center );
				pLabel->SetBorder( pScheme->GetBorder( "ButtonBorder" ) );
				pLabel->SetBgColor( pScheme->GetColor( "ControlDarkBG", Color( 0, 0, 0, 255 ) ) );
			}
		}
	}
}

WeaponIdType CWeaponSelectBox::GetSelectedWeaponID()
{
	int selectedIndex = -1;
	for ( int i = 0; i < m_pListBox->GetItemCount(); ++i )
	{
		// The original tests the previous selection here, including the initial -1.
		if ( (int)m_weaponIDs[selectedIndex] >= 0 )
		{
			CWeaponButton *pButton = (CWeaponButton *)m_pListBox->GetItemPanel( i );
			if ( pButton && pButton->IsCurrent() )
				selectedIndex = i;
		}
	}
	return selectedIndex < 0 ? WEAPON_NONE : m_weaponIDs[selectedIndex];
}

void CWeaponSelectBox::OnCommand( const char *command )
{
	if ( !strcasecmp( command, "select_weapon" ) )
	{
		WeaponIdType weaponID = GetSelectedWeaponID();
		BuyPresetWeapon weapon( weaponID );
		if ( m_isSecondary )
			m_pWeaponSet->m_secondaryWeapon = weapon;
		else
			m_pWeaponSet->m_primaryWeapon = weapon;
		PopulateControls();
	}
	else if ( !strcasecmp( command, "popup_ok" ) )
	{
		if ( !m_pClips )
			return;
		int numEntries = m_pClips->GetItemCount();
		int activeID = m_pClips->GetActiveItem();
		int combined = numEntries - activeID + 1;
		int numClips = combined / 2 - 1;
		bool isFill = ( combined & 1 ) != 0;
		BuyPresetWeapon weapon( GetSelectedWeaponID() );
		weapon.SetAmmoType( AMMO_CLIPS );
		weapon.SetAmmoAmount( numClips );
		weapon.SetFillAmmo( isFill );
		if ( m_isSecondary )
			m_pWeaponSet->m_secondaryWeapon = weapon;
		else
			m_pWeaponSet->m_primaryWeapon = weapon;
		CCareerBaseBox::OnCommand( command );
	}
	else
		CCareerBaseBox::OnCommand( command );
}

class EquipmentComboBox : public ComboBox
{
	CBaseSelectBox *m_pBox;

public:
	EquipmentComboBox( CBaseSelectBox *pBox, const char *panelName, int numLines, bool allowEdit )
		: ComboBox( pBox, panelName, numLines, allowEdit ), m_pBox( pBox )
	{
	}

	virtual void OnSetText( const wchar_t *newText )
	{
		ComboBox::OnSetText( newText );
		m_pBox->OnControlChanged();
	}
};

CGrenadeSelectBox::CGrenadeSelectBox( Panel *parent, WeaponSet *pWeaponSet )
	: CBaseSelectBox( parent, "BuyBoxSelectGrenades", false )
{
	m_pWeaponSet = pWeaponSet;
	m_pHEGrenade = new EquipmentComboBox( this, "hegrenade", 2, false );
	m_pSmokeGrenade = new EquipmentComboBox( this, "smokegrenade", 2, false );
	m_pFlashbangs = new EquipmentComboBox( this, "flashbangs", 3, false );

	m_pHEGrenadeImage = new EquipmentLabel( this, "HEGrenadeImage", NULL );
	m_pSmokeGrenadeImage = new EquipmentLabel( this, "SmokeGrenadeImage", NULL );
	m_pFlashbangImage = new EquipmentLabel( this, "FlashbangImage", NULL );

	m_pHELabel = new Label( this, "HECost", "" );
	m_pSmokeLabel = new Label( this, "SmokeCost", "" );
	m_pFlashLabel = new Label( this, "FlashCost", "" );

	LoadControlSettings( "Resource/UI/BuyBoxWizardGrenades.res", NULL );

	m_pHEGrenade->AddItem( "0", NULL );
	m_pHEGrenade->AddItem( "1", NULL );
	m_pSmokeGrenade->AddItem( "0", NULL );
	m_pSmokeGrenade->AddItem( "1", NULL );
	m_pFlashbangs->AddItem( "0", NULL );
	m_pFlashbangs->AddItem( "1", NULL );
	m_pFlashbangs->AddItem( "2", NULL );

	m_pHEGrenade->ActivateItemByRow( m_pWeaponSet->m_HEGrenade );
	m_pSmokeGrenade->ActivateItemByRow( m_pWeaponSet->m_smokeGrenade );
	m_pFlashbangs->ActivateItemByRow( m_pWeaponSet->m_flashbangs );

	m_pHEGrenadeImage->SetItem( "gfx/vgui/buy_presets/hegrenade", 1 );
	m_pSmokeGrenadeImage->SetItem( "gfx/vgui/buy_presets/smokegrenade", 1 );
	m_pFlashbangImage->SetItem( "gfx/vgui/buy_presets/flashbang", 1 );
	OnControlChanged();
}

void CGrenadeSelectBox::OnControlChanged()
{
	const int BufLen = 256;
	wchar_t wbuf[BufLen];

	int numGrenades = m_pHEGrenade->GetActiveItem();
	localize()->ConstructString( wbuf, sizeof( wbuf ), SharedFindString( "#Cstrike_BuyPresetPlainCost" ),
		1, NumAsWString( numGrenades * HEGRENADE_PRICE ) );
	m_pHELabel->SetText( wbuf );

	numGrenades = m_pSmokeGrenade->GetActiveItem();
	localize()->ConstructString( wbuf, sizeof( wbuf ), SharedFindString( "#Cstrike_BuyPresetPlainCost" ),
		1, NumAsWString( numGrenades * SMOKEGRENADE_PRICE ) );
	m_pSmokeLabel->SetText( wbuf );

	numGrenades = m_pFlashbangs->GetActiveItem();
	localize()->ConstructString( wbuf, sizeof( wbuf ), SharedFindString( "#Cstrike_BuyPresetPlainCost" ),
		1, NumAsWString( numGrenades * FLASHBANG_PRICE ) );
	m_pFlashLabel->SetText( wbuf );
}

void CGrenadeSelectBox::OnCommand( const char *command )
{
	if ( !strcasecmp( command, "popup_ok" ) )
	{
		m_pWeaponSet->m_HEGrenade = m_pHEGrenade->GetActiveItem() != 0;
		m_pWeaponSet->m_smokeGrenade = m_pSmokeGrenade->GetActiveItem() != 0;
		m_pWeaponSet->m_flashbangs = m_pFlashbangs->GetActiveItem();
	}
	CCareerBaseBox::OnCommand( command );
}

CEquipmentSelectBox::CEquipmentSelectBox( Panel *parent, WeaponSet *pWeaponSet )
	: CBaseSelectBox( parent, "BuyBoxSelectEquipment", false )
{
	m_pWeaponSet = pWeaponSet;
	m_pKevlar = new EquipmentComboBox( this, "kevlar", 2, false );
	m_pHelmet = new EquipmentComboBox( this, "helmet", 2, false );
	m_pDefuser = new EquipmentComboBox( this, "defuser", 2, false );
	m_pNightvision = new EquipmentComboBox( this, "nightvision", 2, false );

	m_pKevlarLabel = new Label( this, "kevlarCost", "" );
	m_pHelmetLabel = new Label( this, "helmetCost", "" );
	m_pDefuserLabel = new Label( this, "defuserCost", "" );
	m_pNightvisionLabel = new Label( this, "nightvisionCost", "" );

	m_pKevlarImage = new EquipmentLabel( this, "KevlarImage", NULL );
	m_pHelmetImage = new EquipmentLabel( this, "HelmetImage", NULL );
	m_pDefuserImage = new EquipmentLabel( this, "DefuserImage", NULL );
	m_pNightvisionImage = new EquipmentLabel( this, "NightvisionImage", NULL );

	LoadControlSettings( "Resource/UI/BuyBoxWizardEquipment.res", NULL );

	m_pKevlar->AddItem( "0", NULL );
	m_pKevlar->AddItem( "1", NULL );
	m_pHelmet->AddItem( "0", NULL );
	m_pHelmet->AddItem( "1", NULL );
	m_pDefuser->AddItem( "0", NULL );
	m_pDefuser->AddItem( "1", NULL );
	m_pNightvision->AddItem( "0", NULL );
	m_pNightvision->AddItem( "1", NULL );

	m_pKevlar->ActivateItemByRow( m_pWeaponSet->m_armor > 0 );
	m_pHelmet->ActivateItemByRow( m_pWeaponSet->m_armor && m_pWeaponSet->m_helmet );
	m_pDefuser->ActivateItemByRow( m_pWeaponSet->m_defuser );
	m_pNightvision->ActivateItemByRow( m_pWeaponSet->m_nightvision );

	m_pKevlarImage->SetItem( "gfx/vgui/buy_presets/kevlar", 1 );
	m_pHelmetImage->SetItem( "gfx/vgui/buy_presets/helmet", 1 );
	m_pDefuserImage->SetItem( "gfx/vgui/buy_presets/defuser", 1 );
	m_pNightvisionImage->SetItem( "gfx/vgui/buy_presets/nightvision", 1 );
	OnControlChanged();
}

void CEquipmentSelectBox::OnControlChanged()
{
	const int BufLen = 256;
	wchar_t wbuf[BufLen];

	int count = m_pKevlar->GetActiveItem();
	localize()->ConstructString( wbuf, sizeof( wbuf ), SharedFindString( "#Cstrike_BuyPresetPlainCost" ),
		1, NumAsWString( count * KEVLAR_PRICE ) );
	m_pKevlarLabel->SetText( wbuf );
	m_pHelmet->SetEnabled( count != 0 );
	if ( !count && m_pHelmet->GetActiveItem() )
		m_pHelmet->ActivateItemByRow( 0 );

	count = m_pHelmet->GetActiveItem();
	localize()->ConstructString( wbuf, sizeof( wbuf ), SharedFindString( "#Cstrike_BuyPresetPlainCost" ),
		1, NumAsWString( count * HELMET_PRICE ) );
	m_pHelmetLabel->SetText( wbuf );

	count = m_pDefuser->GetActiveItem();
	localize()->ConstructString( wbuf, sizeof( wbuf ), SharedFindString( "#Cstrike_BuyPresetPlainCost" ),
		1, NumAsWString( count * DEFUSEKIT_PRICE ) );
	m_pDefuserLabel->SetText( wbuf );

	count = m_pNightvision->GetActiveItem();
	localize()->ConstructString( wbuf, sizeof( wbuf ), SharedFindString( "#Cstrike_BuyPresetPlainCost" ),
		1, NumAsWString( count * NVG_PRICE ) );
	m_pNightvisionLabel->SetText( wbuf );
}

void CEquipmentSelectBox::OnCommand( const char *command )
{
	if ( !strcasecmp( command, "popup_ok" ) )
	{
		m_pWeaponSet->m_armor = m_pKevlar->GetActiveItem() ? 100 : 0;
		m_pWeaponSet->m_helmet = m_pWeaponSet->m_armor && m_pHelmet->GetActiveItem();
		m_pWeaponSet->m_defuser = m_pDefuser->GetActiveItem() != 0;
		m_pWeaponSet->m_nightvision = m_pNightvision->GetActiveItem() != 0;
	}
	CCareerBaseBox::OnCommand( command );
}
