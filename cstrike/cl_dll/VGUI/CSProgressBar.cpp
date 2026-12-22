#include "hud.h"
#include "cl_util.h"
#include "cl_entity.h"
#include "r_studioint.h"
#include "CSProgressBar.h"
#include "vgui_controls/BitmapImagePanel.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "GameUI/ICareerUI.h"

using namespace vgui2;

extern engine_studio_api_t IEngineStudio;
extern ICareerUI *g_pCareerUI;

RoundedCornerPanel::RoundedCornerPanel( Panel *parent ) : Panel( parent, "RoundedCornerBackground" )
{
	m_pTopLeftPanel = new CBitmapImagePanel( this, "TopLeftPanel", "gfx/vgui/round_corner_nw" );
	m_pTopRightPanel = new CBitmapImagePanel( this, "TopRightPanel", "gfx/vgui/round_corner_ne" );
	m_pBottomLeftPanel = new CBitmapImagePanel( this, "BottomLeftPanel", "gfx/vgui/round_corner_sw" );
	m_pBottomRightPanel = new CBitmapImagePanel( this, "BottomRightPanel", "gfx/vgui/round_corner_se" );
	m_pTopLeftBorderPanel = new CBitmapImagePanel( this, "TopLeftBorderPanel", "gfx/vgui/round_corner_small_nw" );
	m_pTopRightBorderPanel = new CBitmapImagePanel( this, "TopRightBorderPanel", "gfx/vgui/round_corner_small_ne" );
	m_pBottomLeftBorderPanel = new CBitmapImagePanel( this, "BottomLeftBorderPanel", "gfx/vgui/round_corner_small_sw" );
	m_pBottomRightBorderPanel = new CBitmapImagePanel( this, "BottomRightBorderPanel", "gfx/vgui/round_corner_small_se" );
	m_bgColor = m_borderColor = Color();
}

void RoundedCornerPanel::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	m_bgColor = GetSchemeColor( "BuddyListBgColor", GetBgColor(), pScheme );
	m_borderColor = pScheme->GetColor( "BorderBright", Color() );

	int r, g, b, a;
	m_bgColor.GetColor( r, g, b, a );
	Color imageColor( 255, 255, 255, a );
	m_pTopLeftPanel->setImageColor( imageColor );
	m_pTopRightPanel->setImageColor( imageColor );
	m_pBottomLeftPanel->setImageColor( imageColor );
	m_pBottomRightPanel->setImageColor( imageColor );
	m_pTopLeftBorderPanel->setImageColor( m_borderColor );
	m_pTopRightBorderPanel->setImageColor( m_borderColor );
	m_pBottomLeftBorderPanel->setImageColor( m_borderColor );
	m_pBottomRightBorderPanel->setImageColor( m_borderColor );
}

void RoundedCornerPanel::PerformLayout()
{
	int cornerSize = 10;
	if ( IEngineStudio.IsHardware() != 1 )
		cornerSize = 0;

	bool showCorners = IEngineStudio.IsHardware && IEngineStudio.IsHardware();
	m_pTopLeftPanel->SetVisible( showCorners );
	m_pTopRightPanel->SetVisible( showCorners );
	m_pBottomLeftPanel->SetVisible( showCorners );
	m_pBottomRightPanel->SetVisible( showCorners );
	m_pTopLeftBorderPanel->SetVisible( showCorners );
	m_pTopRightBorderPanel->SetVisible( showCorners );
	m_pBottomLeftBorderPanel->SetVisible( showCorners );
	m_pBottomRightBorderPanel->SetVisible( showCorners );

	int w = GetWide();
	int h = GetTall();
	const int offset = 1;
	m_pTopLeftPanel->SetBounds( 0, 0, cornerSize, cornerSize );
	m_pTopRightPanel->SetBounds( w - cornerSize - offset, 0, cornerSize, cornerSize );
	m_pBottomLeftPanel->SetBounds( 0, h - cornerSize - offset, cornerSize, cornerSize );
	m_pBottomRightPanel->SetBounds( w - cornerSize - offset, h - cornerSize - offset, cornerSize, cornerSize );
	m_pTopLeftBorderPanel->SetBounds( 0, 0, cornerSize, cornerSize );
	m_pTopRightBorderPanel->SetBounds( w - cornerSize - offset, 0, cornerSize, cornerSize );
	m_pBottomLeftBorderPanel->SetBounds( 0, h - cornerSize - offset, cornerSize, cornerSize );
	m_pBottomRightBorderPanel->SetBounds( w - cornerSize - offset, h - cornerSize - offset, cornerSize, cornerSize );

	m_pTopLeftBorderPanel->MoveToFront();
	m_pTopRightBorderPanel->MoveToFront();
	m_pBottomLeftBorderPanel->MoveToFront();
	m_pBottomRightBorderPanel->MoveToFront();
}

void RoundedCornerPanel::Draw()
{
	int x1, x2, y1, y2;
	surface()->DrawSetColor( m_bgColor );
	if ( IEngineStudio.IsHardware() != 1 )
	{
		m_pTopLeftPanel->GetPos( x1, y1 );
		m_pBottomRightPanel->GetPos( x2, y2 );
		x2 += m_pBottomRightPanel->GetWide();
		y2 += m_pBottomRightPanel->GetTall();
		surface()->DrawFilledRect( x1, y1, x2, y2 );
		surface()->DrawSetColor( m_borderColor );
		surface()->DrawOutlinedRect( x1, y1, x2, y2 );
		return;
	}

	m_pTopLeftPanel->GetPos( x1, y1 );
	m_pBottomLeftPanel->GetPos( x2, y2 );
	y1 += m_pTopLeftPanel->GetTall();
	x2 += m_pBottomLeftPanel->GetWide();
	surface()->DrawFilledRect( x1, y1, x2, y2 );

	m_pTopLeftPanel->GetPos( x1, y1 );
	m_pBottomRightPanel->GetPos( x2, y2 );
	x1 += m_pTopLeftPanel->GetWide();
	y2 += m_pBottomRightPanel->GetTall();
	surface()->DrawFilledRect( x1, y1, x2, y2 );

	m_pTopRightPanel->GetPos( x1, y1 );
	m_pBottomRightPanel->GetPos( x2, y2 );
	y1 += m_pTopRightPanel->GetTall();
	x2 += m_pBottomRightPanel->GetWide();
	surface()->DrawFilledRect( x1, y1, x2, y2 );

	surface()->DrawSetColor( m_borderColor );
	surface()->DrawSetTextColor( m_borderColor );
	int offset = 0;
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
	y1 += m_pBottomLeftPanel->GetTall() - offset;
	y2 += m_pBottomRightPanel->GetTall() - offset;
	surface()->DrawFilledRect( x1, y1, x2 + 1, y2 + 1 );

	m_pTopRightPanel->GetPos( x1, y1 );
	m_pBottomRightPanel->GetPos( x2, y2 );
	y1 += m_pTopRightPanel->GetTall();
	x1 += m_pTopRightPanel->GetWide() - offset;
	x2 += m_pBottomRightPanel->GetWide() - offset;
	surface()->DrawFilledRect( x1, y1, x2 + 1, y2 + 1 );
}

CCSProgressBar::CCSProgressBar( Panel *parent ) : Frame( parent, "CSProgressBar", true, false )
{
	m_numTicks = 0;
	m_startTick = 0;
	m_currentTick = 0;
	m_isTimeBased = false;
	m_startTime = 0.0f;

	if ( g_pCareerUI && g_pCareerUI->IsPlayingMatch() )
		SetScheme( "CareerClientScheme" );
	else
		SetScheme( "ClientScheme" );
	SetProportional( true );
	SetMoveable( false );
	SetSizeable( false );

	m_pTitle = new Label( this, "TitleLabel", "" );
	m_pText = new Label( this, "TextLabel", "" );
	m_pProgressBarBorder = new Panel( this, "ProgressBarBorder" );
	m_pProgressBar = new Panel( this, "ProgressBar" );
	m_pProgressBarSizer = new Panel( this, "ProgressBarSizer" );
	m_pBackgroundPanel = new RoundedCornerPanel( this );
	LoadControlSettings( "Resource/UI/CSProgressBar.res", NULL );
}

CCSProgressBar::~CCSProgressBar()
{
}

void CCSProgressBar::ApplySchemeSettings( IScheme *pScheme )
{
	Frame::ApplySchemeSettings( pScheme );
	SetBgColor( Color() );
	SetBorder( NULL );
	m_pProgressBarSizer->SetVisible( false );
	m_pBackgroundPanel->SetVisible( true );
	m_pProgressBarBorder->SetBorder( pScheme->GetBorder( "ButtonDepressedBorder" ) );
	m_pProgressBarBorder->SetBgColor( Color() );
	m_pProgressBar->SetBorder( pScheme->GetBorder( "ButtonBorder" ) );
	m_pProgressBar->SetBgColor( pScheme->GetColor( "SelectionBG", Color() ) );
}

void CCSProgressBar::PerformLayout()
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
	if ( m_numTicks )
	{
		int w = m_pProgressBarSizer->GetWide();
		m_pProgressBar->SetWide( m_currentTick * w / m_numTicks );
	}
	m_pBackgroundPanel->InvalidateLayout( false, false );
}

void CCSProgressBar::PaintBackground()
{
	m_pBackgroundPanel->Draw();
}

void CCSProgressBar::OnThink()
{
}

void CCSProgressBar::Init( const char *title, int numTicks, int startTick, bool isTimeBased )
{
	m_pTitle->SetText( title );
	m_pText->SetText( "" );
	m_startTick = startTick;
	m_currentTick = startTick;
	m_numTicks = numTicks;
	m_isTimeBased = isTimeBased;
	InvalidateLayout( false, false );
}

void CCSProgressBar::Update( const char *statusText, int tick )
{
	m_pText->SetText( statusText );
	m_currentTick = tick;
	InvalidateLayout( false, false );
}
