#include "vgui_controls/ToggleButton.h"
#include "vgui/IScheme.h"
#include "vgui/KeyValues.h"

using namespace vgui2;

ToggleButton::ToggleButton( Panel *parent, const char *panelName, const char *text )
	: Button( parent, panelName, text )
{
	SetButtonActivationType( ACTIVATE_ONPRESSED );
}

void ToggleButton::OnMouseDoublePressed( MouseCode code )
{
	OnMousePressed( code );
}

Color ToggleButton::GetButtonFgColor()
{
	if ( IsSelected() )
	{
		return _selectedColor;
	}
	return Button::GetButtonFgColor();
}

bool ToggleButton::CanBeDefaultButton()
{
	return false;
}

void ToggleButton::DoClick()
{
	if ( IsSelected() )
	{
		ForceDepressed( false );
	}
	else if ( !IsSelected() )
	{
		ForceDepressed( true );
	}
	SetSelected( !IsSelected() );
	FireActionSignal();
	KeyValues *msg = new KeyValues( "ButtonToggled" );
	msg->SetInt( "state", IsSelected() );
	PostActionSignal( msg );
	Repaint();
}

void ToggleButton::ApplySchemeSettings( IScheme *pScheme )
{
	Button::ApplySchemeSettings( pScheme );
	_selectedColor = GetSchemeColor( "BrightControlText", pScheme );
}

void ToggleButton::OnKeyCodeTyped( KeyCode code )
{
	bool bFallthrough = true;
	switch ( code )
	{
	case KEY_ENTER:
	case KEY_SPACE:
		bFallthrough = false;
		break;
	}
	if ( bFallthrough )
	{
		Button::OnKeyCodeTyped( code );
	}
}

void ToggleButton::OnKeyCodePressed( KeyCode code )
{
	bool bFallthrough = true;
	switch ( code )
	{
	case KEY_SPACE:
		DoClick();
		bFallthrough = false;
		break;
	}
	if ( bFallthrough )
	{
		Button::OnKeyCodePressed( code );
	}
}
