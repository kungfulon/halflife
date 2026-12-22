#include "vgui_controls/ScrollBarSlider.h"
#include "vgui_controls/Controls.h"
#include "vgui/IInput.h"
#include "vgui/IBorder.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui/KeyValues.h"
#include <math.h>

using namespace vgui2;

ScrollBarSlider::ScrollBarSlider( Panel *parent, const char *panelName, bool vertical )
	: Panel( parent, panelName )
{
	_vertical = vertical;
	_dragging = false;
	_value = 0;
	_range[0] = 0;
	_range[1] = 0;
	_rangeWindow = 0;
	_buttonOffset = 0;
	_ScrollBarSliderBorder = NULL;
	RecomputeNobPosFromValue();
}

void ScrollBarSlider::SetSize( int wide, int tall )
{
	Panel::SetSize( wide, tall );
	RecomputeNobPosFromValue();
}

bool ScrollBarSlider::IsVertical() { return _vertical; }
void ScrollBarSlider::SetValue( int value )
{
	int oldValue = _value;
	if ( value <= _range[0] ) value = _range[0];
	if ( value > _range[1] - _rangeWindow ) value = _range[1] - _rangeWindow;
	_value = value;
	RecomputeNobPosFromValue();
	if ( oldValue != _value ) SendScrollBarSliderMovedMessage();
}

int ScrollBarSlider::GetValue() { return _value; }
void ScrollBarSlider::PerformLayout()
{
	RecomputeNobPosFromValue();
	Panel::PerformLayout();
}

void ScrollBarSlider::RecomputeNobPosFromValue()
{
	int wide, tall;
	GetPaintSize( wide, tall );
	float fwide = (float)wide;
	float ftall = (float)tall - 1.0f;
	float frange = (float)( _range[1] - _range[0] );
	float fvalue = (float)( _value - _range[0] );
	float frangewindow = (float)_rangeWindow;
	float fper = fvalue / ( frange - frangewindow );
	if ( frangewindow > 0.0f )
	{
		if ( frange <= 0.0f ) frange = 1.0f;
		float width, length;
		if ( _vertical )
		{
			width = fwide;
			length = ftall;
		}
		else
		{
			width = ftall;
			length = fwide;
		}
		float proportion = frangewindow / frange;
		float fnobsize = proportion * length;
		if ( fnobsize < width ) fnobsize = width;
		float freepixels = length - fnobsize;
		float firstpixel = fper * freepixels;
		_nobPos[0] = (int)firstpixel;
		_nobPos[1] = (int)( firstpixel + fnobsize );
		if ( _nobPos[1] > length )
		{
			_nobPos[0] = (int)freepixels;
			_nobPos[1] = (int)length;
		}
	}
	Repaint();
}

void ScrollBarSlider::RecomputeValueFromNobPos()
{
	int wide, tall;
	GetPaintSize( wide, tall );
	float fwide = (float)wide;
	float ftall = (float)tall;
	float frange = (float)( _range[1] - _range[0] );
	float fvalue = (float)( _value - _range[0] );
	float fnob = (float)_nobPos[0];
	float frangewindow = (float)_rangeWindow;
	if ( frangewindow > 0.0f )
	{
		if ( frange <= 0.0f ) frange = 1.0f;
		float width, length;
		if ( _vertical )
		{
			width = fwide;
			length = ftall;
		}
		else
		{
			width = ftall;
			length = fwide;
		}
		float proportion = frangewindow / frange;
		float fnobsize = proportion * length;
		if ( fnobsize < width ) fnobsize = width;
		fvalue = fnob / ( length - fnobsize ) * ( frange - frangewindow );
	}
	if ( fabs( frangewindow + fvalue - _range[1] ) < frange * 0.01f )
		_value = _range[1] - _rangeWindow;
	else
		_value = (int)( fvalue + _range[0] + 0.5 );
	_value = _value > _range[1] - _rangeWindow ? _range[1] - _rangeWindow : _value;
}

bool ScrollBarSlider::HasFullRange()
{
	int wide, tall;
	GetPaintSize( wide, tall );
	float frangewindow = (float)_rangeWindow;
	float checkAgainst = _vertical ? (float)tall : (float)wide;
	if ( frangewindow > 0.0f ) return checkAgainst + _buttonOffset >= frangewindow;
	return false;
}

void ScrollBarSlider::SendScrollBarSliderMovedMessage()
{
	PostActionSignal( new KeyValues( "ScrollBarSliderMoved", "position", _value ) );
}

void ScrollBarSlider::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	SetFgColor( GetSchemeColor( "ScrollBarSlider/ScrollBarSliderFgColor", pScheme ) );
	SetBgColor( GetSchemeColor( "ScrollBarSlider/ScrollBarSliderBgColor", pScheme ) );
	_ScrollBarSliderBorder = pScheme->GetBorder( "ButtonBorder" );
}
void ScrollBarSlider::Paint()
{
	int wide, tall;
	GetPaintSize( wide, tall );
	int itemRange = _range[1] - _range[0];
	if ( itemRange <= 0 || itemRange <= _rangeWindow ) return;
	Color col = GetFgColor();
	surface()->DrawSetColor( col );
	if ( _vertical )
	{
		surface()->DrawFilledRect( 0, _nobPos[0], wide - 1, _nobPos[1] );
		if ( _ScrollBarSliderBorder ) _ScrollBarSliderBorder->Paint( 0, _nobPos[0], wide - 1, _nobPos[1] );
		return;
	}
	surface()->DrawFilledRect( _nobPos[0], 0, _nobPos[1], tall );
	if ( _ScrollBarSliderBorder ) _ScrollBarSliderBorder->Paint( _nobPos[0] - 1, 1, _nobPos[1], tall );
}

void ScrollBarSlider::PaintBackground()
{
	int wide, tall;
	GetPaintSize( wide, tall );
	surface()->DrawSetColor( GetBgColor() );
	surface()->DrawFilledRect( 0, 0, wide - 1, tall - 1 );
}

void ScrollBarSlider::SetRange( int min, int max )
{
	_range[1] = max < min ? min : max;
	_range[0] = min;
	InvalidateLayout( false, false );
}

void ScrollBarSlider::GetRange( int &min, int &max ) { min = _range[0]; max = _range[1]; }
void ScrollBarSlider::OnCursorMoved( int x, int y )
{
	if ( !_dragging ) return;
	int wide, tall;
	GetPaintSize( wide, tall );
	if ( _vertical )
	{
		_nobPos[0] = y - _dragStartPos[1] + _nobDragStartPos[0];
		_nobPos[1] = y - _dragStartPos[1] + _nobDragStartPos[1];
		if ( _nobPos[1] > tall )
		{
			_nobPos[0] = tall - ( _nobPos[1] - _nobPos[0] );
			_nobPos[1] = tall;
			SetValue( _range[1] - _rangeWindow );
		}
	}
	else
	{
		_nobPos[0] = x - _dragStartPos[0] + _nobDragStartPos[0];
		_nobPos[1] = x - _dragStartPos[0] + _nobDragStartPos[1];
		if ( _nobPos[1] > wide )
		{
			_nobPos[0] = wide - ( _nobPos[1] - _nobPos[0] );
			_nobPos[1] = wide;
		}
	}
	if ( _nobPos[0] < 0 )
	{
		_nobPos[1] -= _nobPos[0];
		_nobPos[0] = 0;
		SetValue( 0 );
	}
	InvalidateLayout( false, false );
	RecomputeValueFromNobPos();
	SendScrollBarSliderMovedMessage();
}

void ScrollBarSlider::OnMousePressed( MouseCode code )
{
	int x, y;
	input()->GetCursorPos( x, y );
	ScreenToLocal( x, y );

	if ( _vertical )
	{
		if ( y >= _nobPos[0] && y < _nobPos[1] )
		{
			_dragging = true;
			input()->SetMouseCapture( GetVPanel() );
			_nobDragStartPos[0] = _nobPos[0];
			_nobDragStartPos[1] = _nobPos[1];
			_dragStartPos[0] = x;
			_dragStartPos[1] = y;
		}
		else if ( y < _nobPos[0] )
		{
			// Page back.
			int val = GetValue();
			val -= _rangeWindow;
			SetValue( val );
		}
		else if ( y >= _nobPos[1] )
		{
			// Page forward.
			int val = GetValue();
			val += _rangeWindow;
			SetValue( val );
		}
	}
	else
	{
		if ( x >= _nobPos[0] && x < _nobPos[1] )
		{
			_dragging = true;
			input()->SetMouseCapture( GetVPanel() );
			_nobDragStartPos[0] = _nobPos[0];
			_nobDragStartPos[1] = _nobPos[1];
			_dragStartPos[0] = x;
			_dragStartPos[1] = y;
		}
		else if ( x < _nobPos[0] )
		{
			// Page back.
			int val = GetValue();
			val -= _rangeWindow;
			SetValue( val );
		}
		else if ( x >= _nobPos[1] )
		{
			// Page forward.
			int val = GetValue();
			val += _rangeWindow;
			SetValue( val );
		}
	}
}

void ScrollBarSlider::OnMouseDoublePressed( MouseCode code )
{
	OnMousePressed( code );
}

void ScrollBarSlider::OnMouseReleased( MouseCode code )
{
	_dragging = false;
	input()->SetMouseCapture( 0 );
}

void ScrollBarSlider::GetNobPos( int &min, int &max ) { min = _nobPos[0]; max = _nobPos[1]; }
void ScrollBarSlider::SetRangeWindow( int rangeWindow ) { _rangeWindow = rangeWindow; }
int ScrollBarSlider::GetRangeWindow() { return _rangeWindow; }
void ScrollBarSlider::SetButtonOffset( int buttonOffset ) { _buttonOffset = buttonOffset; }
