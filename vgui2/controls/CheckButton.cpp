#include "vgui/ILocalize.h"
#include "vgui_controls/CheckButton.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"
#include "vgui/IImage.h"
#include "vgui/KeyValues.h"

using namespace vgui2;

CheckButton::CheckButton( Panel *parent, const char *panelName, const char *text )
	: ToggleButton( parent, panelName, text )
{
	SetContentAlignment( a_west );
	m_bCheckButtonCheckable = true;
	m_pSelected = scheme()->GetImage( "resource/icon_checked", true );
	m_pDefault = scheme()->GetImage( "resource/icon_emptybox", false );
	_selectedFgColor = Color( 196, 181, 80, 255 );
}

CheckButton::~CheckButton()
{
}

void CheckButton::ApplySchemeSettings( IScheme *pScheme )
{
	ToggleButton::ApplySchemeSettings( pScheme );
	SetDefaultColor( GetSchemeColor( "FgColor", pScheme ), GetBgColor() );
	_selectedFgColor = GetSchemeColor( "BrightControlText", GetSchemeColor( "ControlText", pScheme ), pScheme );
	SetPaintBackgroundEnabled( false );
	SetTextImageIndex( 1 );
	if ( IsSelected() && m_pSelected )
	{
		SetImageAtIndex( 0, m_pSelected, 0 );
	}
	else if ( m_pDefault )
	{
		SetImageAtIndex( 0, m_pDefault, 0 );
	}
}

IBorder *CheckButton::GetBorder( bool depressed, bool armed, bool selected, bool keyfocus )
{
	return NULL;
}

void CheckButton::SetSelected( bool state )
{
	if ( m_bCheckButtonCheckable )
	{
		KeyValues *msg = new KeyValues( "CheckButtonChecked", "state", state );
		PostActionSignal( msg );
		Button::SetSelected( state );
		if ( m_pDefault && !state )
		{
			SetImageAtIndex( 0, m_pDefault, 0 );
		}
		if ( m_pSelected && state )
		{
			SetImageAtIndex( 0, m_pSelected, 0 );
		}
	}
}

void CheckButton::SetCheckButtonCheckable( bool state )
{
	m_bCheckButtonCheckable = state;
	Repaint();
}

Color CheckButton::GetButtonFgColor()
{
	if ( IsSelected() )
	{
		return _selectedFgColor;
	}
	return ToggleButton::GetButtonFgColor();
}

void CheckButton::OnCheckButtonChecked( Panel *panel )
{
}
