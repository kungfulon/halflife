#include "game_controls/TutorTextWindow.h"
#include "game_controls/iviewport.h"
#include "vgui_controls/BitmapImagePanel.h"
#include "vgui_controls/Frame.h"
#include "vgui_controls/Controls.h"
#include "vgui/IVGui.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include <stdarg.h>
#include <stdio.h>

using namespace vgui2;

void DebugLog( const char *fmt, ... )
{
	va_list argptr;
	char msg[512];
	va_start( argptr, fmt );
	vsnprintf( msg, sizeof(msg), fmt, argptr );
	va_end( argptr );
	ivgui()->DPrintf2( "%s", msg );
}

static void GetScreenSize( int &wide, int &tall )
{
	int wx, wy, ww, wt;
	surface()->GetWorkspaceBounds( wx, wy, ww, wt );
	wide = ww;
	tall = wt;
}

class CTutorMessageBox : public vgui2::Frame
{
protected:
	int m_msgClass;
	vgui2::Label *m_pMessageLabel;
	bool m_isAnimating;
	int m_hardwareMode;
	vgui2::CBitmapImagePanel *m_pTopLeftPanel;
	vgui2::CBitmapImagePanel *m_pTopRightPanel;
	vgui2::CBitmapImagePanel *m_pBottomLeftPanel;
	vgui2::CBitmapImagePanel *m_pBottomRightPanel;
	vgui2::Panel *m_pGapPanel;
	vgui2::CBitmapImagePanel *m_pIconPanel;
	Color m_bgColor;
	Color m_borderColor;

public:
	CTutorMessageBox(const wchar_t *, int, int);
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	virtual void PerformLayout( void );
	virtual void PaintBackground( void );
	virtual void OnThink( void );
	void SetAnimating(bool);
};

CTutorMessageBox::CTutorMessageBox( const wchar_t *message, int msgClass, int hardwareMode )
	: Frame( NULL, "TutorTextWindow", false, false )
{
	m_hardwareMode = hardwareMode;
	m_msgClass = msgClass;
	m_pMessageLabel = new Label( this, "TutorMessageLabel", message );
	m_pTopLeftPanel = new CBitmapImagePanel( this, "TopLeftPanel", "gfx/career/round_corner_nw" );
	m_pTopRightPanel = new CBitmapImagePanel( this, "TopRightPanel", "gfx/career/round_corner_ne" );
	m_pBottomLeftPanel = new CBitmapImagePanel( this, "BottomLeftPanel", "gfx/career/round_corner_sw" );
	m_pBottomRightPanel = new CBitmapImagePanel( this, "BottomRightPanel", "gfx/career/round_corner_se" );
	m_pGapPanel = new Panel( this, "GapPanel" );
	switch ( m_msgClass )
	{
	case 2:
	case 4:
		m_pIconPanel = new CBitmapImagePanel( this, "IconPanel", "gfx/career/icon_skulls" );
		break;
	default:
		m_pIconPanel = new CBitmapImagePanel( this, "IconPanel", "gfx/career/icon_i" );
		break;
	}

	SetTitle( "", true );
	SetMoveable( false );
	SetSizeable( false );
	SetTitleBarVisible( false );
	SetScheme( "TutorScheme" );
	SetMouseInputEnabled( false );
	SetKeyBoardInputEnabled( false );
	SetMenuButtonVisible( false );
	SetVisible( true );
	SetEnabled( true );
	SetAnimating( false );
	LoadControlSettings( "Resource/UI/TutorTextWindow.res", NULL );
	m_pMessageLabel->SetText( message );
	MoveToFront();
	InvalidateLayout( false, false );
}

void CTutorMessageBox::ApplySchemeSettings( IScheme *pScheme )
{
	Frame::ApplySchemeSettings( pScheme );

	char colorStr[64];
	snprintf( colorStr, sizeof(colorStr), "TutorTextClass%d", m_msgClass );
	Color defaultColor = pScheme->GetColor( "TutorTextClassDefault", Color() );
	Color c = pScheme->GetColor( colorStr, defaultColor );
	m_pMessageLabel->SetFgColor( c );
	m_pMessageLabel->SetContentAlignment( Label::a_west );
	m_bgColor = pScheme->GetColor( "WindowBG", Color( 0, 0, 0, 200 ) );
	m_borderColor = pScheme->GetColor( "BorderBright", Color() );

	int r, g, b, a;
	m_bgColor.GetColor( r, g, b, a );
	Color imageColor( 255, 255, 255, a );
	m_pTopLeftPanel->setImageColor( imageColor );
	m_pTopRightPanel->setImageColor( imageColor );
	m_pBottomLeftPanel->setImageColor( imageColor );
	m_pBottomRightPanel->setImageColor( imageColor );
	m_pIconPanel->setImageColor( c );

	bool showCorners = m_hardwareMode != 0;
	m_pTopLeftPanel->SetVisible( showCorners );
	m_pTopRightPanel->SetVisible( showCorners );
	m_pBottomLeftPanel->SetVisible( showCorners );
	m_pBottomRightPanel->SetVisible( showCorners );
	SetBorder( NULL );
}

void CTutorMessageBox::SetAnimating( bool animating )
{
	m_isAnimating = animating;
}

void CTutorMessageBox::PerformLayout()
{
	int x, y, w, h;
	GetBounds( x, y, w, h );
	int msgW, msgH;
	m_pMessageLabel->GetSize( msgW, msgH );
	m_pMessageLabel->SizeToContents();
	int newW, newH;
	m_pMessageLabel->GetSize( newW, newH );
	if ( m_pIconPanel->GetTall() > newH )
	{
		newH = m_pIconPanel->GetTall();
		m_pMessageLabel->SetSize( m_pMessageLabel->GetWide(), newH );
	}

	int diffW = newW - msgW;
	int diffH = newH - msgH;
	if ( newW != msgW )
	{
		m_pTopRightPanel->GetPos( x, y );
		m_pTopRightPanel->SetPos( x + diffW, y );
		m_pBottomRightPanel->GetPos( x, y );
		m_pBottomRightPanel->SetPos( x + diffW, y );
	}
	if ( newH != msgH )
	{
		m_pBottomLeftPanel->GetPos( x, y );
		m_pBottomLeftPanel->SetPos( x, y + diffH );
		m_pBottomRightPanel->GetPos( x, y );
		m_pBottomRightPanel->SetPos( x, y + diffH );
		m_pGapPanel->SetTall( m_pGapPanel->GetTall() + diffH );
	}
	SetSize( w + diffW, h + diffH );
}

void CTutorMessageBox::PaintBackground()
{
	int x1, x2, y1, y2;
	surface()->DrawSetColor( m_bgColor );
	if ( !m_hardwareMode )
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

void CTutorMessageBox::OnThink()
{
	Frame::OnThink();
	int x, y;
	GetPos( x, y );
	const int offsetY = 10;
	const int offsetX = 10;
	int newX, newY;
	int screenwidth, screenheight;
	GetScreenSize( screenwidth, screenheight );
	newX = screenwidth - GetWide() - offsetX;
	newY = offsetY;
	if ( gViewPortInterface->IsSpectatorGUIVisible() )
		newY += gViewPortInterface->GetSpectatorTopBarHeight();

	if ( m_isAnimating )
	{
		if ( newY != y )
			SetPos( x, newY );
	}
	else if ( newX != x || newY != y )
		SetPos( newX, newY );
}

CTutorTextWindow::CTutorTextWindow( int hardwareMode )
{
	m_messageBox = NULL;
	m_spectatorPosition = 0;
	m_hardwareMode = hardwareMode;
}

CTutorTextWindow::~CTutorTextWindow()
{
	if ( m_messageBox )
	{
		int wide = 0, tall = 0;
		m_messageBox->GetSize( wide, tall );
		m_messageBox->MarkForDeletion();
		m_messageBox = NULL;
	}
}

void CTutorTextWindow::Activate( const wchar_t *message, int msgClass, int isSpectator )
{
	int screenwidth, screenheight;
	GetScreenSize( screenwidth, screenheight );
	m_messageBox = new CTutorMessageBox( message, msgClass, m_hardwareMode );
	if ( !m_messageBox )
		return;

	m_spectatorPosition = isSpectator;
	int wide = 0, tall = 0;
	m_messageBox->GetSize( wide, tall );
	int windowHeight = ComputeWindowHeight( screenheight );
	if ( !windowHeight )
		return;
	m_messageBox->SetPos( screenwidth - wide - 10, windowHeight );
}

void CTutorTextWindow::AnimateOffscreen()
{
	if ( !m_messageBox )
		return;

	int screenwidth, screenheight;
	GetScreenSize( screenwidth, screenheight );
	int windowHeight = ComputeWindowHeight( screenheight );
	if ( !windowHeight )
		return;

	int wide = 0, tall = 0;
	m_messageBox->GetSize( wide, tall );
	m_messageBox->SetAnimating( true );
	m_messageBox->SetPos( screenwidth - wide / 2, windowHeight );
}

void CTutorTextWindow::GetPosition( int &x, int &y )
{
	if ( !m_messageBox )
	{
		x = -1;
		y = -1;
		return;
	}

	m_messageBox->GetPos( x, y );
}

int CTutorTextWindow::ComputeWindowHeight( int screenheight )
{
	int wide = 0, tall = 0;
	if ( !m_messageBox )
		return 0;
	m_messageBox->GetSize( wide, tall );
	if ( m_spectatorPosition )
	{
		int screenwidth, screenheight;
		GetScreenSize( screenwidth, screenheight );
		return screenheight / 8;
	}
	return 10;
}
