#include <VGUI_Slider.h>
#include <VGUI_App.h>
#include <VGUI_MouseCode.h>
#include <VGUI_KeyCode.h>
#include <VGUI_InputSignal.h>
#include <VGUI_IntChangeSignal.h>

using namespace vgui;

namespace
{
class FooDefaultSliderSignal : public InputSignal
{
public:
	FooDefaultSliderSignal( Slider *slider )
	{
		_slider = slider;
	}
	virtual void cursorMoved( int x, int y, Panel *panel )
	{
		_slider->privateCursorMoved( x, y, panel );
	}
	virtual void cursorEntered( Panel * ) {}
	virtual void cursorExited( Panel * ) {}
	virtual void mouseDoublePressed( MouseCode, Panel * ) {}
	virtual void mousePressed( MouseCode code, Panel *panel )
	{
		_slider->privateMousePressed( code, panel );
	}
	virtual void mouseReleased( MouseCode code, Panel *panel )
	{
		_slider->privateMouseReleased( code, panel );
	}
	virtual void mouseWheeled( int delta, Panel *panel ) {}
	virtual void keyPressed( KeyCode, Panel * ) {}
	virtual void keyTyped( KeyCode, Panel * ) {}
	virtual void keyReleased( KeyCode code, Panel *panel ) {}
	virtual void keyFocusTicked( Panel *panel ) {}

protected:
	Slider *_slider;
};
} // namespace

Slider::Slider( int x, int y, int wide, int tall, bool vertical ) : Panel( x, y, wide, tall )
{
	_vertical = vertical;
	_dragging = false;
	_value = 0;
	_range[0] = 0;
	_range[1] = 299;
	_rangeWindow = 0;
	_rangeWindowEnabled = false;
	_buttonOffset = 0;
	recomputeNobPosFromValue();
	addInputSignal( new FooDefaultSliderSignal( this ) );
}

void Slider::setSize( int wide, int tall )
{
	Panel::setSize( wide, tall );
	recomputeNobPosFromValue();
}

bool Slider::isVertical()
{
	return _vertical;
}

void Slider::setValue( int value )
{
	int oldValue = _value;
	if ( value < _range[0] )
		value = _range[0];
	if ( value > _range[1] )
		value = _range[1];
	_value = value;
	recomputeNobPosFromValue();
	if ( oldValue != _value )
		fireIntChangeSignal();
}

int Slider::getValue()
{
	return _value;
}

void Slider::recomputeNobPosFromValue()
{
	int wide, tall;
	getPaintSize( wide, tall );
	float fwide = wide;
	float ftall = tall;
	float frange = _range[1] - _range[0];
	float fvalue = _value - _range[0];
	float fper = fvalue / frange;
	float frangewindow = _rangeWindow;
	if ( frangewindow < 0 )
		frangewindow = 0;
	if ( !_rangeWindowEnabled )
		frangewindow = frange;
	if ( frangewindow > 0 )
	{
		if ( _vertical )
		{
			float fnobsize = ( ftall / frangewindow ) * ftall;
			float freepixels = ftall - fnobsize;
			float firstpixel = fper * freepixels;
			_nobPos[0] = (int)firstpixel;
			_nobPos[1] = (int)( firstpixel + fnobsize );
			if ( _nobPos[1] > tall )
			{
				_nobPos[0] = tall - (int)fnobsize;
				_nobPos[1] = tall;
			}
		}
		else
		{
			float fnobsize = ( fwide / frangewindow ) * fwide;
			float freepixels = fwide - fnobsize;
			float firstpixel = fper * freepixels;
			_nobPos[0] = (int)firstpixel;
			_nobPos[1] = (int)( firstpixel + fnobsize );
			if ( _nobPos[1] > wide )
			{
				_nobPos[0] = wide - (int)fnobsize;
				_nobPos[1] = wide;
			}
		}
	}
	repaint();
}

void Slider::recomputeValueFromNobPos()
{
	int wide, tall;
	getPaintSize( wide, tall );
	float fwide = wide;
	float ftall = tall;
	float frange = _range[1] - _range[0];
	float fvalue = _value - _range[0];
	float fnob = _nobPos[0];
	float frangewindow = _rangeWindow;
	if ( frangewindow < 0 )
		frangewindow = 0;
	if ( !_rangeWindowEnabled )
		frangewindow = frange;
	if ( frangewindow > 0 )
	{
		if ( _vertical )
		{
			float fnobsize = ftall / frangewindow * ftall;
			fvalue = ( fnob / ( ftall - fnobsize ) ) * frange;
		}
		else
		{
			float fnobsize = fwide / frangewindow * fwide;
			fvalue = ( fnob / ( fwide - fnobsize ) ) * frange;
		}
	}
	int value = (int)( fvalue + _range[0] + 0.5 );
	_value = value > _range[1] ? _range[1] : value;
}

bool Slider::hasFullRange()
{
	int wide, tall;
	getPaintSize( wide, tall );
	float fwide = wide;
	float ftall = tall;
	float frange = _range[1] - _range[0];
	float frangewindow = _rangeWindow;
	if ( frangewindow < 0 )
		frangewindow = 0;
	if ( !_rangeWindowEnabled )
		frangewindow = frange;
	if ( frangewindow > 0 )
	{
		if ( _vertical )
		{
			if ( ftall + _buttonOffset >= frangewindow )
				return true;
		}
		else
		{
			if ( fwide + _buttonOffset >= frangewindow )
				return true;
		}
	}
	return false;
}

void Slider::addIntChangeSignal( IntChangeSignal *s )
{
	_intChangeSignalDar.putElement( s );
}

void Slider::fireIntChangeSignal()
{
	for ( int i = 0; i < _intChangeSignalDar.getCount(); i++ )
		_intChangeSignalDar[i]->intChanged( getValue(), this );
}

void Slider::paintBackground()
{
	int wide, tall;
	getPaintSize( wide, tall );
	if ( _vertical )
	{
		drawSetColor( Scheme::sc_secondary1 );
		drawFilledRect( 0, 0, wide, 1 );
		drawFilledRect( 0, tall - 1, wide, tall );
		drawFilledRect( 0, 1, 1, tall - 1 );
		drawFilledRect( wide - 1, 1, wide, tall - 1 );
		drawSetColor( Scheme::sc_secondary2 );
		drawFilledRect( 1, 1, wide - 1, 2 );
		drawFilledRect( 1, 2, 3, tall - 1 );
		drawFilledRect( 2, _nobPos[1], wide - 1, _nobPos[1] + 1 );
		drawSetColor( Scheme::sc_secondary3 );
		drawFilledRect( 2, 2, wide - 1, tall - 1 );
		drawSetColor( Scheme::sc_primary1 );
		drawFilledRect( 0, _nobPos[0], wide, _nobPos[0] + 1 );
		drawFilledRect( 0, _nobPos[1], wide, _nobPos[1] + 1 );
		drawFilledRect( 0, _nobPos[0] + 1, 1, _nobPos[1] );
		drawFilledRect( wide - 1, _nobPos[0] + 1, wide, _nobPos[1] );
		drawSetColor( Scheme::sc_primary3 );
		drawFilledRect( 1, _nobPos[0] + 1, wide - 1, _nobPos[0] + 2 );
		drawFilledRect( 1, _nobPos[0] + 2, 2, _nobPos[1] );
		drawSetColor( Scheme::sc_primary2 );
		drawFilledRect( 2, _nobPos[0] + 2, wide - 1, _nobPos[1] );
	}
	else
	{
		drawSetColor( Scheme::sc_secondary3 );
		drawFilledRect( 0, 0, wide, tall );
		drawSetColor( Scheme::sc_black );
		drawOutlinedRect( 0, 0, wide, tall );
		drawSetColor( Scheme::sc_primary2 );
		drawFilledRect( _nobPos[0], 0, _nobPos[1], tall );
		drawSetColor( Scheme::sc_black );
		drawOutlinedRect( _nobPos[0], 0, _nobPos[1], tall );
	}
}

void Slider::setRange( int min, int max )
{
	if ( max < min )
		max = min;
	_range[0] = min;
	_range[1] = max;
}

void Slider::getRange( int &min, int &max )
{
	min = _range[0];
	max = _range[1];
}

void Slider::privateCursorMoved( int x, int y, Panel *panel )
{
	if ( !_dragging )
		return;
	getApp()->getCursorPos( x, y );
	screenToLocal( x, y );
	int wide, tall;
	getPaintSize( wide, tall );
	if ( _vertical )
	{
		_nobPos[0] = _nobDragStartPos[0] + ( y - _dragStartPos[1] );
		_nobPos[1] = _nobDragStartPos[1] + ( y - _dragStartPos[1] );
		if ( _nobPos[1] > tall )
		{
			_nobPos[0] = tall - ( _nobPos[1] - _nobPos[0] );
			_nobPos[1] = tall;
		}
		if ( _nobPos[0] < 0 )
		{
			_nobPos[1] = _nobPos[1] - _nobPos[0];
			_nobPos[0] = 0;
		}
	}
	else
	{
		_nobPos[0] = _nobDragStartPos[0] + ( x - _dragStartPos[0] );
		_nobPos[1] = _nobDragStartPos[1] + ( x - _dragStartPos[0] );
		if ( _nobPos[1] > wide )
		{
			_nobPos[0] = wide - ( _nobPos[1] - _nobPos[0] );
			_nobPos[1] = wide;
		}
		if ( _nobPos[0] < 0 )
		{
			_nobPos[1] = _nobPos[1] - _nobPos[0];
			_nobPos[0] = 0;
		}
	}
	recomputeValueFromNobPos();
	repaint();
	fireIntChangeSignal();
}

void Slider::privateMousePressed( MouseCode code, Panel *panel )
{
	int x, y;
	getApp()->getCursorPos( x, y );
	screenToLocal( x, y );
	if ( _vertical )
	{
		if ( y >= _nobPos[0] && y < _nobPos[1] )
		{
			_dragging = true;
			getApp()->setMouseCapture( this );
			_nobDragStartPos[0] = _nobPos[0];
			_nobDragStartPos[1] = _nobPos[1];
			_dragStartPos[0] = x;
			_dragStartPos[1] = y;
		}
	}
	else
	{
		if ( x >= _nobPos[0] && x < _nobPos[1] )
		{
			_dragging = true;
			getApp()->setMouseCapture( this );
			_nobDragStartPos[0] = _nobPos[0];
			_nobDragStartPos[1] = _nobPos[1];
			_dragStartPos[0] = x;
			_dragStartPos[1] = y;
		}
	}
}

void Slider::privateMouseReleased( MouseCode code, Panel *panel )
{
	_dragging = false;
	getApp()->setMouseCapture( null );
}

void Slider::getNobPos( int &min, int &max )
{
	min = _nobPos[0];
	max = _nobPos[1];
}

void Slider::setRangeWindow( int rangeWindow )
{
	_rangeWindow = rangeWindow;
}

void Slider::setRangeWindowEnabled( bool state )
{
	_rangeWindowEnabled = state;
}

void Slider::setButtonOffset( int buttonOffset )
{
	_buttonOffset = buttonOffset;
}
