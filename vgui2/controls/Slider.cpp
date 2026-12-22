#include "vgui_controls/Slider.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/TextImage.h"
#include "vgui/IBorder.h"
#include "vgui/IInput.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui/KeyValues.h"
#include <stdio.h>

using namespace vgui2;

Slider::Slider( Panel *parent, const char *panelName ) : Panel( parent, panelName )
{
	_dragging = false;
	_range[0] = _range[1] = _value = _buttonOffset = 0;
	_sliderBorder = NULL;
	_insetBorder = NULL;
	m_nNumTicks = 10;
	_leftCaption = NULL;
	_rightCaption = NULL;
	SetThumbWidth( GetProportionalScaledValue( 8 ) );
	RecomputeNobPosFromValue();
	Panel::AddActionSignalTarget( this );
}

void Slider::OnSizeChanged( int wide, int tall )
{
	Panel::OnSizeChanged( wide, tall );
	RecomputeNobPosFromValue();
}

void Slider::SetValue( int value, bool bTriggerChangeMessage )
{
	int oldValue = _value;
	if ( value < _range[0] ) value = _range[0];
	if ( value >= _range[1] ) value = _range[1];
	_value = value;
	RecomputeNobPosFromValue();
	if ( _value != oldValue && bTriggerChangeMessage ) SendSliderMovedMessage();
}

int Slider::GetValue() { return _value; }

void Slider::PerformLayout()
{
	Panel::PerformLayout();
	RecomputeNobPosFromValue();
	if ( _leftCaption ) _leftCaption->ResizeImageToContent();
	if ( _rightCaption ) _rightCaption->ResizeImageToContent();
}

void Slider::RecomputeNobPosFromValue()
{
	int wide, tall;
	GetPaintSize( wide, tall );
	float fwide = (float)wide;
	float frange = (float)( _range[1] - _range[0] );
	float fvalue = (float)( _value - _range[0] );
	float fper = fvalue / frange;
	float freepixels = fwide - _nobSize;
	float leftpixel = 0.0f;
	float firstpixel = leftpixel + fper * freepixels;
	_nobPos[0] = (int)firstpixel;
	_nobPos[1] = (int)( firstpixel + _nobSize );
	if ( _nobPos[1] > wide )
	{
		_nobPos[0] = wide - (int)_nobSize;
		_nobPos[1] = wide;
	}
	Repaint();
}

void Slider::RecomputeValueFromNobPos()
{
	int wide, tall;
	GetPaintSize( wide, tall );
	float fwide = (float)wide;
	float frange = (float)( _range[1] - _range[0] );
	float fnob = (float)_nobPos[0];
	float freepixels = fwide - _nobSize;
	float fvalue = fnob / freepixels * frange + _range[0];
	_value = (int)( fvalue + 0.5 );
}

void Slider::SendSliderMovedMessage()
{
	PostActionSignal( new KeyValues( "SliderMoved", "position", _value ) );
}

void Slider::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	SetFgColor( GetSchemeColor( "Slider/SliderFgColor", pScheme ) );
	_sliderBorder = pScheme->GetBorder( "ButtonBorder" );
	_insetBorder = pScheme->GetBorder( "ButtonDepressedBorder" );
	if ( _leftCaption )
	{
		_leftCaption->SetFont( pScheme->GetFontEx( "DefaultVerySmall", IsProportional(), IsHDProportional() ) );
	}
	if ( _rightCaption )
	{
		_rightCaption->SetFont( pScheme->GetFontEx( "DefaultVerySmall", IsProportional(), IsHDProportional() ) );
	}
}

void Slider::GetSettings( KeyValues *outResourceData )
{
	Panel::GetSettings( outResourceData );
	char buf[256];
	if ( _leftCaption )
	{
		_leftCaption->GetText( buf, 255 );
		outResourceData->SetString( "leftText", buf );
	}
	if ( _rightCaption )
	{
		_rightCaption->GetText( buf, 255 );
		outResourceData->SetString( "rightText", buf );
	}
}

void Slider::ApplySettings( KeyValues *inResourceData )
{
	Panel::ApplySettings( inResourceData );
	const char *left = inResourceData->GetString( "leftText", NULL );
	const char *right = inResourceData->GetString( "rightText", NULL );
	int thumbWidth = inResourceData->GetInt( "thumbwidth", 0 );
	if ( thumbWidth ) SetThumbWidth( thumbWidth );
	SetTickCaptions( left, right );
}

const char *Slider::GetDescription()
{
	static char buf[1024];
	snprintf( buf, sizeof( buf ), "%s, string leftText, string rightText", Panel::GetDescription() );
	return buf;
}

void Slider::GetTrackRect( int &x, int &y, int &w, int &h )
{
	int wide, tall;
	GetPaintSize( wide, tall );
	x = 0;
	y = GetProportionalScaledValue( 8 );
	w = (int)( wide - _nobSize );
	h = GetProportionalScaledValue( 4 );
}

void Slider::Paint()
{
	DrawTicks();
	DrawTickLabels();
	DrawNob();
}

void Slider::DrawTicks()
{
	int x, y, wide, tall;
	GetTrackRect( x, y, wide, tall );
	GetPaintSize( wide, tall );
	y += (int)_nobSize;
	float fwide = (float)wide;
	float freepixels = fwide - _nobSize;
	float leftpixel = _nobSize * 0.5;
	float pixelspertick = freepixels / m_nNumTicks;
	int tickHeight = GetProportionalScaledValue( 5 );
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	int onePixelScaled = GetProportionalScaledValue( 1 );
	int twoPixelsScaled = GetProportionalScaledValue( 2 );
	if ( IsEnabled() )
	{
		surface()->DrawSetColor( GetSchemeColor( "SliderTickColor", pScheme ) );
		for ( int i = 0; i <= m_nNumTicks; i++ )
		{
			int xpos = (int)( i * pixelspertick + leftpixel );
			surface()->DrawFilledRect( xpos, y, xpos + onePixelScaled, y + tickHeight );
		}
	}
	else
	{
		int i;
		surface()->DrawSetColor( GetSchemeColor( "DisabledFgColor1", pScheme ) );
		for ( i = 0; i <= m_nNumTicks; i++ )
		{
			int xpos = (int)( i * pixelspertick + leftpixel );
			surface()->DrawFilledRect( xpos + onePixelScaled, y + onePixelScaled,
				xpos + twoPixelsScaled, y + tickHeight + onePixelScaled );
		}
		surface()->DrawSetColor( GetSchemeColor( "DisabledFgColor2", pScheme ) );
		for ( i = 0; i <= m_nNumTicks; i++ )
		{
			int xpos = (int)( i * pixelspertick + leftpixel );
			surface()->DrawFilledRect( xpos, y, xpos + onePixelScaled, y + tickHeight );
		}
	}
}

void Slider::DrawTickLabels()
{
	int x, y, wide, tall;
	GetTrackRect( x, y, wide, tall );
	GetPaintSize( wide, tall );
	y += GetProportionalScaledValue( 12 );
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	if ( IsEnabled() ) surface()->DrawSetTextColor( GetSchemeColor( "SliderTickColor", pScheme ) );
	else surface()->DrawSetTextColor( GetSchemeColor( "DisabledFgColor1", pScheme ) );
	if ( _leftCaption )
	{
		_leftCaption->SetPos( 0, y );
		if ( IsEnabled() ) _leftCaption->SetColor( GetSchemeColor( "SliderTickColor", pScheme ) );
		else _leftCaption->SetColor( GetSchemeColor( "DisabledFgColor1", pScheme ) );
		_leftCaption->Paint();
	}
	if ( _rightCaption )
	{
		int rwide, rtall;
		_rightCaption->GetSize( rwide, rtall );
		_rightCaption->SetPos( wide - rwide, y );
		if ( IsEnabled() ) _rightCaption->SetColor( GetSchemeColor( "SliderTickColor", pScheme ) );
		else _rightCaption->SetColor( GetSchemeColor( "DisabledFgColor1", pScheme ) );
		_rightCaption->Paint();
	}
}

void Slider::DrawNob()
{
	int x, y, wide, tall;
	GetTrackRect( x, y, wide, tall );
	Color col = GetFgColor();
	surface()->DrawSetColor( col );
	int nobheight = GetProportionalScaledValue( 16 );
	surface()->DrawFilledRect( _nobPos[0], y + tall / 2 - nobheight / 2, _nobPos[1], y + tall / 2 + nobheight / 2 );
	if ( _sliderBorder ) _sliderBorder->Paint( _nobPos[0], y + tall / 2 - nobheight / 2, _nobPos[1], y + tall / 2 + nobheight / 2 );
}

void Slider::SetTickCaptions( const char *left, const char *right )
{
	if ( left )
	{
		if ( _leftCaption ) _leftCaption->SetText( left );
		else _leftCaption = new TextImage( left );
	}
	if ( right )
	{
		if ( _rightCaption ) _rightCaption->SetText( right );
		else _rightCaption = new TextImage( right );
	}
	InvalidateLayout( false, false );
}

void Slider::SetTickCaptions( const wchar_t *left, const wchar_t *right )
{
	if ( left )
	{
		if ( _leftCaption ) _leftCaption->SetText( left );
		else _leftCaption = new TextImage( left );
	}
	if ( right )
	{
		if ( _rightCaption ) _rightCaption->SetText( right );
		else _rightCaption = new TextImage( right );
	}
	InvalidateLayout( false, false );
}

void Slider::PaintBackground()
{
	Panel::PaintBackground();
	int x, y, wide, tall;
	GetTrackRect( x, y, wide, tall );
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	surface()->DrawSetColor( GetSchemeColor( "SliderTrackColor", pScheme ) );
	surface()->DrawFilledRect( x, y, x + wide, y + tall );
	if ( _insetBorder ) _insetBorder->Paint( x, y, x + wide, y + tall );
}

void Slider::SetRange( int min, int max )
{
	if ( max >= min )
	{
		_range[0] = min;
		_range[1] = max;
	}
	else
	{
		max = min;
		_range[0] = _range[1] = max;
	}

	if ( _value < min )
	{
		_value = min;
	}
	else if ( _value > max )
	{
		_value = max;
	}
}

void Slider::GetRange( int &min, int &max ) { min = _range[0]; max = _range[1]; }

void Slider::OnCursorMoved( int x, int y )
{
	if ( !_dragging ) return;
	input()->GetCursorPosition( x, y );
	ScreenToLocal( x, y );
	int wide, tall;
	GetPaintSize( wide, tall );
	_nobPos[0] = _nobDragStartPos[0] + ( x - _dragStartPos[0] );
	_nobPos[1] = _nobDragStartPos[1] + ( x - _dragStartPos[0] );
	if ( _nobPos[1] > wide )
	{
		_nobPos[0] = wide - ( _nobPos[1] - _nobPos[0] );
		_nobPos[1] = wide;
	}
	if ( _nobPos[0] < 0 )
	{
		_nobPos[1] -= _nobPos[0];
		_nobPos[0] = 0;
	}
	RecomputeValueFromNobPos();
	Repaint();
	SendSliderMovedMessage();
}

void Slider::OnMousePressed( MouseCode code )
{
	if ( !IsEnabled() ) return;
	int x, y;
	input()->GetCursorPosition( x, y );
	ScreenToLocal( x, y );
	RequestFocus( 0 );
	if ( x >= _nobPos[0] && x < _nobPos[1] )
	{
		_dragging = true;
		input()->SetMouseCapture( GetVPanel() );
		_nobDragStartPos[0] = _nobPos[0];
		_nobDragStartPos[1] = _nobPos[1];
		_dragStartPos[0] = x;
		_dragStartPos[1] = y;
	}
	else
	{
		int min, max;
		GetRange( min, max );
		int wide = GetWide();
		SetValue( min + (int)( (float)( max - min ) / (float)wide * (float)x ), true );
	}
}

void Slider::OnMouseDoublePressed( MouseCode code ) { OnMousePressed( code ); }

void Slider::OnKeyCodeTyped( KeyCode code )
{
	int val = GetValue();
	int min, max;
	GetRange( min, max );
	float range = (float)max - (float)min;
	int nKeyChangeIncrement = (int)( range * 0.02f );
	switch ( code )
	{
	case KEY_ENTER: return;
	case KEY_LEFT: SetValue( val - nKeyChangeIncrement, true ); break;
	case KEY_RIGHT: SetValue( val + nKeyChangeIncrement, true ); break;
	case KEY_PAGEDOWN:
		{
			float pertick = range / m_nNumTicks;
			SetValue( val - (int)pertick, true );
			break;
		}
	case KEY_PAGEUP:
		{
			float pertick = range / m_nNumTicks;
			SetValue( val + (int)pertick, true );
			break;
		}
	case KEY_HOME: SetValue( min, true ); break;
	case KEY_END: SetValue( max, true ); break;
	default: Panel::OnKeyCodeTyped( code ); break;
	}
}

void Slider::OnMouseReleased( MouseCode code )
{
	_dragging = false;
	input()->SetMouseCapture( 0 );
}

void Slider::GetNobPos( int &min, int &max ) { min = _nobPos[0]; max = _nobPos[1]; }

void Slider::SetButtonOffset( int offset ) { _buttonOffset = offset; }

void Slider::SetThumbWidth( int width ) { _nobSize = (float)width; }

void Slider::SetNumTicks( int numTicks ) { m_nNumTicks = numTicks; }
