#include <VGUI_ProgressBar.h>
#include <math.h>

using namespace vgui;

ProgressBar::ProgressBar( int segmentCount ) : Panel( 0, 0, 10, 110 )
{
	_progress = 0;
	_segmentCount = segmentCount;
}

void ProgressBar::paintBackground()
{
	int wide, tall;
	getPaintSize( wide, tall );
	drawSetColor( Scheme::sc_secondary2 );
	drawFilledRect( 0, 0, wide, tall );
	int segmentGap = 2;
	int segmentWide = wide / _segmentCount - segmentGap;
	float rr = 0, gg = 0, bb = 100;
	int x = 0;
	int litSeg = (int)floor( _progress );
	for ( int i = 0; i < litSeg; i++ )
	{
		drawSetColor( rr, gg, bb, 0 );
		drawFilledRect( x, 0, x + segmentWide, tall );
		x += segmentWide + segmentGap;
	}
	if ( _progress < _segmentCount )
	{
		float frac = _progress - floor( _progress );
		float r = rr;
		float g = gg;
		float b = 255 - ( 255 - bb ) * frac;
		drawSetColor( r, g, b, 0 );
		drawFilledRect( x, 0, x + segmentWide, tall );
	}
}

void ProgressBar::setProgress( float progress )
{
	if ( _progress != progress )
	{
		_progress = progress;
		repaint();
	}
}

int ProgressBar::getSegmentCount()
{
	return _segmentCount;
}
