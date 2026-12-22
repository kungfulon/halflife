#include <VGUI_TextImage.h>
#include <VGUI_App.h>
#include <VGUI_Font.h>
#include <string.h>

using namespace vgui;

void TextImage::init( int textBufferLen, const char *text )
{
	_schemeFont = Scheme::sf_primary1;
	_text = null;
	_font = null;
	_textBufferLen = 0;
	int wide, tall;
	setText( text );
	getTextSize( wide, tall );
	setSize( wide, tall );
}

TextImage::TextImage( int textBufferLen, const char *text )
{
	init( textBufferLen, text );
}

TextImage::TextImage( const char *text )
{
	init( strlen( text ) + 1, text );
}

void TextImage::setText( int textBufferLen, const char *text )
{
	if ( textBufferLen > _textBufferLen )
	{
		// The original uses scalar delete here even though the buffer is allocated as an array.
		delete _text;
		_textBufferLen = textBufferLen;
		_text = new char[_textBufferLen];
		if ( _text == null )
			_textBufferLen = 0;
	}
	if ( _text != null )
		vgui_strcpy( _text, _textBufferLen, text );
	int wide, tall;
	getTextSize( wide, tall );
	Image::setSize( wide, tall );
}

void TextImage::setText( const char *text )
{
	setText( strlen( text ) + 1, text );
}

void TextImage::setFont( Scheme::SchemeFont schemeFont )
{
	_schemeFont = schemeFont;
}

void TextImage::setFont( Font *font )
{
	_font = font;
}

Font *TextImage::getFont()
{
	if ( _font == null )
		return App::getInstance()->getScheme()->getFont( _schemeFont );
	return _font;
}

void TextImage::setSize( int wide, int tall )
{
	Image::setSize( wide, tall );
}

void TextImage::paint( Panel *panel )
{
	int wide, tall;
	getSize( wide, tall );
	if ( _text == null )
		return;
	Color color;
	getColor( color );
	int r, g, b, a;
	color.getColor( r, g, b, a );
	drawSetTextColor( r, g, b, a );
	Font *font = getFont();
	drawSetTextFont( font );
	int yAdd = font->getTall();
	int x = 0, y = 0;
	for ( int i = 0;; i++ )
	{
		char ch = _text[i];
		int a, b, c;
		font->getCharABCwide( ch, a, b, c );
		int len = a + b + c;
		if ( ch == 0 )
			break;
		if ( ch == '\r' )
			continue;
		if ( ch == '\n' )
		{
			x = 0;
			y += yAdd;
			continue;
		}
		if ( ch == ' ' )
		{
			char nextch;
			nextch = _text[i + 1];
			font->getCharABCwide( ' ', a, b, c );
			if ( nextch != 0 && nextch != '\n' && nextch != '\r' )
			{
				x += a + b + c;
				if ( x > wide )
				{
					x = 0;
					y += yAdd;
				}
			}
			continue;
		}
		int ctr;
		for ( ctr = 1;; ctr++ )
		{
			ch = _text[i + ctr];
			if ( ch == 0 || ch == '\n' || ch == ' ' || ch == '\r' )
				break;
			int a, b, c;
			font->getCharABCwide( ch, a, b, c );
			len += a + b + c;
		}
		if ( x + len > wide )
		{
			x = 0;
			y += yAdd;
		}
		for ( int j = 0; j < ctr; j++ )
		{
			ch = _text[i + j];
			font->getCharABCwide( ch, a, b, c );
			drawPrintChar( x, y, ch );
			x += a + b + c;
		}
		i += ctr - 1;
	}
}

void TextImage::getTextSizeWrapped( int &wideo, int &tallo )
{
	wideo = 0;
	tallo = 0;
	if ( _text == null )
		return;
	int wide, tall;
	getSize( wide, tall );
	Font *font = getFont();
	int yAdd = font->getTall();
	int x = 0, y = 0;
	for ( int i = 0;; i++ )
	{
		char ch = _text[i];
		int a, b, c;
		font->getCharABCwide( ch, a, b, c );
		int len = a + b + c;
		if ( ch == 0 )
			break;
		if ( ch == '\r' )
			continue;
		if ( ch == '\n' )
		{
			x = 0;
			y += yAdd;
			continue;
		}
		if ( ch == ' ' )
		{
			char nextch;
			nextch = _text[i + 1];
			font->getCharABCwide( ' ', a, b, c );
			if ( nextch != 0 && nextch != '\n' && nextch != '\r' )
			{
				x += a + b + c;
				if ( x > wide )
				{
					x = 0;
					y += yAdd;
				}
			}
			continue;
		}
		int ctr;
		for ( ctr = 1;; ctr++ )
		{
			ch = _text[i + ctr];
			if ( ch == 0 || ch == '\n' || ch == ' ' || ch == '\r' )
				break;
			int a, b, c;
			font->getCharABCwide( ch, a, b, c );
			len += a + b + c;
		}
		if ( x + len > wide )
		{
			x = 0;
			y += yAdd;
		}
		for ( int j = 0; j < ctr; j++ )
		{
			ch = _text[i + j];
			font->getCharABCwide( ch, a, b, c );
			if ( x + a + b + c > wideo )
				wideo = x + a + b + c;
			if ( y + yAdd > tallo )
				tallo = y + yAdd;
			x += a + b + c;
		}
		i += ctr - 1;
	}
}

void TextImage::getTextSize( int &wide, int &tall )
{
	wide = 0;
	tall = 0;
	if ( _text == null )
		return;
	Font *font = getFont();
	if ( font != null )
		font->getTextSize( _text, wide, tall );
}
