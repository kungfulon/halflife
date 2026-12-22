#include "TaskButton.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"
#include "vgui/IPanel.h"
#include "vgui/IVGui.h"
#include "vgui/IScheme.h"

using namespace vgui2;

CTaskButton::CTaskButton( Panel *parent, VPANEL task ) : Label( parent, "TaskButton", "<unknown>" )
{
	m_hTask = ivgui()->PanelToHandle( task );
	m_bHasTitle = false;
	SetTextImageIndex( 1 );
	SetImageAtIndex( 0, &m_WindowStateImage, 4 );
	SetImagePreOffset( 1, 4 );
}

CTaskButton::~CTaskButton() {}

void CTaskButton::SetTitle( const wchar_t *title )
{
	SetText( title );
	if ( title && *title ) m_bHasTitle = true;
}

void CTaskButton::SetSelected( bool state )
{
	if ( m_bSelected == state ) return;
	m_bSelected = state;
	VPANEL task = ivgui()->HandleToPanel( m_hTask );
	if ( !task ) return;
	if ( m_bSelected )
	{
		surface()->SetMinimized( task, false );
		ipanel()->SetVisible( task, true );
		if ( !ipanel()->HasParent( surface()->GetTopmostPopup(), task ) ) ipanel()->MoveToFront( task );
		SetFgColor( m_SelectedColor );
		m_WindowStateImage.SetFocused();
	}
	else
	{
		SetFgColor( m_LabelColor );
		if ( surface()->IsMinimized( task ) ) m_WindowStateImage.SetMinimized();
		else m_WindowStateImage.SetOutOfFocus();
	}
}

bool CTaskButton::ShouldDisplay()
{
	if ( !m_bHasTitle ) return false;
	VPANEL task = ivgui()->HandleToPanel( m_hTask );
	if ( !task ) return false;
	if ( ipanel()->IsVisible( task ) ) return true;
	return surface()->IsMinimized( task );
}

VPANEL CTaskButton::GetTaskPanel()
{
	return ivgui()->HandleToPanel( m_hTask );
}

void CTaskButton::OnMousePressed( MouseCode mouseCode )
{
	if ( m_bSelected )
	{
		VPANEL task = ivgui()->HandleToPanel( m_hTask );
		if ( task ) surface()->SetMinimized( task, true );
	}
	else SetSelected( true );
}

void CTaskButton::OnMouseDoublePressed( MouseCode mouseCode )
{
	OnMousePressed( mouseCode );
}

void CTaskButton::ApplySchemeSettings( IScheme *pScheme )
{
	Label::ApplySchemeSettings( pScheme );
	m_LabelColor = GetSchemeColor( "DisabledText1", pScheme );
	m_SelectedColor = GetSchemeColor( "BrightBaseText", pScheme );
	SetContentAlignment( a_west );
	SetBgColor( Color( 0, 0, 0, 0 ) );
	SetTextImageIndex( 1 );
	SetImageAtIndex( 0, &m_WindowStateImage, 4 );
	SetImagePreOffset( 1, 4 );
	m_WindowStateImage.SetTall( surface()->GetFontTall( GetFont() ) );
}

enum
{
	WINDOW_STATE_FOCUS = 0,
	WINDOW_STATE_OUTOFFOCUS = 1,
	WINDOW_STATE_MINIMIZED = 2
};

CWindowStateImage::CWindowStateImage()
{
	SetSize( 12, 24 );
	m_iState = WINDOW_STATE_OUTOFFOCUS;
}

void CWindowStateImage::SetTall( int tall ) { SetSize( 12, tall ); }
void CWindowStateImage::SetFocused() { m_iState = WINDOW_STATE_FOCUS; }
void CWindowStateImage::SetOutOfFocus() { m_iState = WINDOW_STATE_OUTOFFOCUS; }
void CWindowStateImage::SetMinimized() { m_iState = WINDOW_STATE_MINIMIZED; }

void CWindowStateImage::Paint()
{
	int wide, tall;
	GetSize( wide, tall );
	const int xsize = 8;
	int xpad = ( wide - xsize ) / 2;
	int ypad = tall - 8;
	int yoffs = 3;
	if ( m_iState == WINDOW_STATE_FOCUS )
	{
		DrawSetColor( 255, 255, 255, 255 );
		DrawFilledRect( xpad, ypad - yoffs, wide - xpad, tall - yoffs );
	}
	else if ( m_iState == WINDOW_STATE_OUTOFFOCUS )
	{
		DrawSetColor( 100, 120, 100, 255 );
		DrawFilledRect( xpad, ypad - yoffs, wide - xpad, tall - yoffs );
	}
	else if ( m_iState == WINDOW_STATE_MINIMIZED )
	{
		DrawSetColor( 100, 120, 100, 255 );
		DrawFilledRect( xpad, tall - 4 - yoffs, wide - xpad, tall - yoffs );
	}
}
