#include "vgui_controls/Image.h"
#include "vgui_controls/Controls.h"

using namespace vgui2;

Image::Image()
{
	SetPos( 0, 0 );
	_size[0] = _size[1] = 0;
	SetColor( Color( 255, 255, 255, 255 ) );
	SetAdditive( false );
}

Image::~Image()
{
}

void Image::SetPos( int x, int y )
{
	_pos[0] = x;
	_pos[1] = y;
}

void Image::GetPos( int &x, int &y )
{
	x = _pos[0];
	y = _pos[1];
}

void Image::GetSize( int &wide, int &tall )
{
	wide = _size[0];
	tall = _size[1];
}

void Image::GetContentSize( int &wide, int &tall )
{
	GetSize( wide, tall );
}

void Image::SetAdditive( bool bAdditive )
{
	_additive = bAdditive;
}

void Image::SetSize( int wide, int tall )
{
	_size[0] = wide;
	_size[1] = tall;
}

void Image::DrawSetColor( Color col )
{
	surface()->DrawSetColor( col[0], col[1], col[2], col[3] );
}

void Image::DrawSetColor( int r, int g, int b, int a )
{
	surface()->DrawSetColor( r, g, b, a );
}

void Image::DrawFilledRect( int x0, int y0, int x1, int y1 )
{
	x0 += _pos[0];
	y0 += _pos[1];
	x1 += _pos[0];
	y1 += _pos[1];
	surface()->DrawFilledRect( x0, y0, x1, y1 );
}

void Image::DrawOutlinedRect( int x0, int y0, int x1, int y1 )
{
	x0 += _pos[0];
	y0 += _pos[1];
	x1 += _pos[0];
	y1 += _pos[1];
	surface()->DrawOutlinedRect( x0, y0, x1, y1 );
}

void Image::DrawLine( int x0, int y0, int x1, int y1 )
{
	x0 += _pos[0];
	y0 += _pos[1];
	x1 += _pos[0];
	y1 += _pos[1];
	surface()->DrawLine( x0, y0, x1, y1 );
}

void Image::DrawPolyLine( int *px, int *py, int numPoints )
{
	for ( int i = 0; i < numPoints; i++ )
	{
		px[i] += _pos[0];
		py[i] += _pos[1];
	}
	surface()->DrawPolyLine( px, py, numPoints );
}

void Image::DrawSetTextFont( HFont font )
{
	surface()->DrawSetTextFont( font );
}

void Image::DrawSetTextColor( Color sc )
{
	surface()->DrawSetTextColor( sc[0], sc[1], sc[2], sc[3] );
}

void Image::DrawSetTextColor( int r, int g, int b, int a )
{
	surface()->DrawSetTextColor( r, g, b, a );
}

void Image::DrawSetTextPos( int x, int y )
{
	x += _pos[0];
	y += _pos[1];
	surface()->DrawSetTextPos( x, y );
}

void Image::DrawPrintText( const wchar_t *str, int strlen )
{
	surface()->DrawPrintText( str, strlen );
}

void Image::DrawPrintText( int x, int y, const wchar_t *str, int strlen )
{
	x += _pos[0];
	y += _pos[1];
	surface()->DrawSetTextPos( x, y );
	surface()->DrawPrintText( str, strlen );
}

void Image::DrawPrintChar( wchar_t ch )
{
	surface()->DrawUnicodeChar( ch );
}

void Image::DrawPrintChar( int x, int y, wchar_t ch )
{
	x += _pos[0];
	y += _pos[1];
	surface()->DrawSetTextPos( x, y );
	surface()->DrawUnicodeChar( ch );
}

void Image::DrawSetTexture( int id )
{
	surface()->DrawSetTexture( id );
}

void Image::DrawTexturedRect( int x0, int y0, int x1, int y1 )
{
	surface()->DrawTexturedRect( x0, y0, x1, y1 );
}

void Image::Paint()
{
}

void Image::SetColor( Color color )
{
	_color = color;
	DrawSetTextColor( color );
}

Color Image::GetColor()
{
	return _color;
}
