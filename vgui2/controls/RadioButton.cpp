#include "vgui/ILocalize.h"
#include "vgui_controls/RadioButton.h"
#include "vgui_controls/Image.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"
#include "vgui/IPanel.h"
#include "vgui/IVGui.h"
#include "vgui/KeyValues.h"
#include <stdio.h>

using namespace vgui2;

enum direction
{
	UP = -1,
	DOWN = 1
};

class RadioImage : public Image
{
public:
	RadioImage( RadioButton *radioButton )
	{
		_radioButton = radioButton;
		m_pSelected = scheme()->GetImage( "resource/icon_radiosel", true );
		m_pDefault = scheme()->GetImage( "resource/icon_radiounsel", true );
		if ( radioButton )
		{
			SetSize( radioButton->GetProportionalScaledValue( 20 ), radioButton->GetProportionalScaledValue( 13 ) );
		}
		else
		{
			SetSize( 20, 13 );
		}
	}
	virtual void ApplySchemeSettings( IScheme *pScheme, bool proportional )
	{
		_bgColor = _radioButton->GetSchemeColor( "CheckBgColor", Color( 150, 150, 150, 0 ), pScheme );
		_borderColor1 = _radioButton->GetSchemeColor( "CheckButtonBorder1", Color( 20, 20, 20, 0 ), pScheme );
		_borderColor2 = _radioButton->GetSchemeColor( "CheckButtonBorder2", Color( 90, 90, 90, 0 ), pScheme );
		_checkColor = _radioButton->GetSchemeColor( "CheckButtonCheck", Color( 20, 20, 20, 0 ), pScheme );
	}
	virtual void Paint()
	{
		if ( !_radioButton )
			return;
		IImage *pImage = _radioButton->IsSelected() ? m_pSelected : m_pDefault;
		if ( !pImage )
			return;
		int originalWide, originalTall;
		pImage->GetSize( originalWide, originalTall );
		pImage->SetSize( _radioButton->GetProportionalScaledValue( originalWide ),
			_radioButton->GetProportionalScaledValue( originalTall ) );
		pImage->Paint();
		pImage->SetSize( originalWide, originalTall );
	}
private:
	RadioButton *_radioButton;
	Color _borderColor1;
	Color _borderColor2;
	Color _checkColor;
	Color _bgColor;
	IImage *m_pSelected;
	IImage *m_pDefault;
};

RadioButton::RadioButton( Panel *parent, const char *panelName, const char *text )
	: ToggleButton( parent, panelName, text )
{
	SetContentAlignment( a_west );
	SetProportionalScaleImages( false );
	_radioBoxImage = new RadioImage( this );
	_oldTabPosition = 0;
	_subTabPosition = 0;
	SetTextImageIndex( 1 );
	SetImageAtIndex( 0, _radioBoxImage, 0 );
	SetButtonActivationType( ACTIVATE_ONPRESSED );
}

RadioButton::~RadioButton()
{
	delete _radioBoxImage;
}

void RadioButton::ApplySchemeSettings( IScheme *pScheme )
{
	ToggleButton::ApplySchemeSettings( pScheme );
	_radioBoxImage->ApplySchemeSettings( pScheme, IsProportional() );
	SetFgColor( GetSchemeColor( "FgColor", pScheme ) );
	_selectedFgColor = GetSchemeColor( "BrightControlText", GetSchemeColor( "ControlText", pScheme ), pScheme );
	SetContentAlignment( a_west );
	SetImageAtIndex( 0, _radioBoxImage, 0 );
	SetPaintBackgroundEnabled( false );
}

IBorder *RadioButton::GetBorder( bool depressed, bool armed, bool selected, bool keyfocus )
{
	return NULL;
}

int RadioButton::GetSubTabPosition()
{
	return _subTabPosition;
}

void RadioButton::SetSubTabPosition( int position )
{
	_subTabPosition = position;
}

int RadioButton::GetRadioTabPosition()
{
	return _oldTabPosition;
}

void RadioButton::SetSelected( bool state )
{
	if ( state )
	{
		if ( !IsEnabled() )
		{
			return;
		}
		SetTabPosition( _oldTabPosition );
		KeyValues *msg = new KeyValues( "RadioButtonChecked" );
		msg->SetPtr( "panel", this );
		msg->SetInt( "tabposition", _oldTabPosition );
		VPANEL radioParent = GetVParent();
		if ( radioParent )
		{
			for ( int i = 0; i < ipanel()->GetChildCount( radioParent ); ++i )
			{
				VPANEL child = ipanel()->GetChild( radioParent, i );
				if ( child != GetVPanel() )
				{
					ivgui()->PostMessage( child, msg->MakeCopy(), GetVPanel(), 0.0f );
				}
			}
		}
		RequestFocus( 0 );
		PostActionSignal( msg );
	}
	else
	{
		if ( GetTabPosition() )
		{
			_oldTabPosition = GetTabPosition();
		}
		SetTabPosition( 0 );
	}
	InvalidateLayout( false, false );
	Repaint();
	Button::SetSelected( state );
}

void RadioButton::PerformLayout()
{
	if ( IsSelected() )
	{
		SetFgColor( _selectedFgColor );
	}
	else
	{
		SetFgColor( GetButtonFgColor() );
	}
	Button::PerformLayout();
}

void RadioButton::ApplySettings( KeyValues *inResourceData )
{
	Button::ApplySettings( inResourceData );
	SetTextColorState( CS_NORMAL );
	_subTabPosition = inResourceData->GetInt( "SubTabPosition", 0 );
	_oldTabPosition = GetTabPosition();
	SetImageAtIndex( 0, _radioBoxImage, 0 );
}

void RadioButton::GetSettings( KeyValues *outResourceData )
{
	Button::GetSettings( outResourceData );
	outResourceData->SetInt( "SubTabPosition", _subTabPosition );
	outResourceData->SetInt( "TabPosition", GetRadioTabPosition() );
}

const char *RadioButton::GetDescription()
{
	static char buf[1024];
	snprintf( buf, sizeof( buf ), "%s, int SubTabPosition", Button::GetDescription() );
	return buf;
}

void RadioButton::OnRadioButtonChecked( int tabPosition )
{
	if ( _oldTabPosition == tabPosition )
	{
		SetSelected( false );
	}
}

void RadioButton::Paint()
{
	Button::Paint();
}

void RadioButton::DoClick()
{
	SetSelected( true );
}

void RadioButton::OnKeyCodeTyped( KeyCode code )
{
	switch ( code )
	{
	case KEY_ENTER:
	case KEY_SPACE:
		if ( !IsSelected() )
		{
			SetSelected( true );
		}
		else
		{
			Button::OnKeyCodeTyped( code );
		}
		break;
	case KEY_TAB:
		FindBestRadioButton( DOWN );
		break;
	case KEY_DOWN:
	case KEY_RIGHT:
		{
			RadioButton *bestRadio = FindBestRadioButton( DOWN );
			if ( bestRadio ) bestRadio->SetSelected( true );
		}
		break;
	case KEY_UP:
	case KEY_LEFT:
		{
			RadioButton *bestRadio = FindBestRadioButton( UP );
			if ( bestRadio ) bestRadio->SetSelected( true );
		}
		break;
	default:
		ToggleButton::OnKeyCodeTyped( code );
		break;
	}
}

RadioButton *RadioButton::FindBestRadioButton( int direction )
{
	RadioButton *bestRadio = NULL;
	int highestRadio = 0;
	Panel *pr = GetParent();
	if ( !pr )
	{
		return bestRadio;
	}
	for ( int i = 0; i < pr->GetChildCount(); ++i )
	{
		RadioButton *child = dynamic_cast<RadioButton *>( pr->GetChild( i ) );
		if ( child && child->GetRadioTabPosition() == _oldTabPosition )
		{
			if ( child->GetSubTabPosition() == _subTabPosition + direction )
			{
				bestRadio = child;
				break;
			}
			else if ( child->GetSubTabPosition() == 0 && direction == DOWN )
			{
				bestRadio = child;
			}
			else if ( child->GetSubTabPosition() > highestRadio && direction == UP )
			{
				bestRadio = child;
				highestRadio = child->GetSubTabPosition();
			}
			else if ( !bestRadio )
			{
				bestRadio = child;
			}
		}
	}
	if ( bestRadio )
	{
		bestRadio->RequestFocus( 0 );
	}
	InvalidateLayout( false, false );
	Repaint();
	return bestRadio;
}
