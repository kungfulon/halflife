#include "vgui_controls/TextImage.h"
#include "vgui_controls/Controls.h"
#include <algorithm>
#include <wchar.h>
#include <wctype.h>
#include <string.h>

using namespace vgui2;

TextImage::TextImage( const char *text )
{
	_utext = NULL;
	_textBufferLen = 0;
	_font = 0;
	_fallbackFont = 0;
	_unlocalizedTextSymbol = (StringIndex_t)-1;
	_drawWidth = 0;
	_textLen = 0;
	m_bWrap = false;
	m_pwszEllipsesPosition = NULL;
	m_bUseFallbackFont = false;
	m_bRenderUsingFallbackFont = false;
	SetText( text );
}

TextImage::TextImage( const wchar_t *wszText )
{
	_utext = NULL;
	_textBufferLen = 0;
	_font = 0;
	_fallbackFont = 0;
	_unlocalizedTextSymbol = (StringIndex_t)-1;
	_drawWidth = 0;
	_textLen = 0;
	m_bWrap = false;
	m_bUseFallbackFont = false;
	m_bRenderUsingFallbackFont = false;
	SetText( wszText );
}

TextImage::~TextImage()
{
	if ( _utext )
	{
		delete [] _utext;
	}
}

void TextImage::SetText( const char *text )
{
	if ( !text )
	{
		text = "";
	}
	if ( text[0] == '#' )
	{
		_unlocalizedTextSymbol = localize()->FindIndex( text + 1 );
		if ( _unlocalizedTextSymbol != (StringIndex_t)-1 )
		{
			wchar_t *unicode = localize()->GetValueByIndex( _unlocalizedTextSymbol );
			SetText( unicode );
			return;
		}
	}
	wchar_t unicode[1024];
	localize()->ConvertANSIToUnicode( text, unicode, sizeof( unicode ) );
	SetText( unicode );
}

void TextImage::SetDrawWidth( int width )
{
	m_bRecalculateTruncation = true;
	_drawWidth = width;
}

void TextImage::GetDrawWidth( int &width )
{
	width = _drawWidth;
}

void TextImage::SetText( const wchar_t *unicode )
{
	if ( !unicode )
	{
		unicode = L"";
	}
	_textLen = wcslen( unicode );
	if ( _textBufferLen <= _textLen )
	{
		if ( _utext )
		{
			delete [] _utext;
		}
		_textBufferLen = _textLen + 1;
		_utext = new wchar_t[_textBufferLen];
	}
	m_LineBreaks.RemoveAll();
	wcscpy( _utext, unicode );
	m_bRecalculateTruncation = true;
	if ( m_bWrap )
	{
		RecalculateNewLinePositions();
	}
}

void TextImage::GetText( char *buffer, int bufferSize )
{
	localize()->ConvertUnicodeToANSI( _utext, buffer, bufferSize );
}

void TextImage::GetText( wchar_t *buffer, int bufferLength )
{
	wcsncpy( buffer, _utext, bufferLength );
}

void TextImage::GetUnlocalizedText( char *buffer, int bufferSize )
{
	if ( _unlocalizedTextSymbol != (StringIndex_t)-1 )
	{
		const char *text = localize()->GetNameByIndex( _unlocalizedTextSymbol );
		buffer[0] = '#';
		strncpy( buffer + 1, text, bufferSize - 1 );
		buffer[bufferSize - 1] = 0;
	}
	else
	{
		GetText( buffer, bufferSize );
	}
}

StringIndex_t TextImage::GetUnlocalizedTextSymbol()
{
	return _unlocalizedTextSymbol;
}

void TextImage::SetFont( HFont font )
{
	m_bRecalculateTruncation = true;
	_font = font;
}

HFont TextImage::GetFont()
{
	return m_bRenderUsingFallbackFont ? _fallbackFont : _font;
}

void TextImage::SetSize( int wide, int tall )
{
	Image::SetSize( wide, tall );
	m_bRecalculateTruncation = true;
	_drawWidth = wide;
}

void TextImage::Paint()
{
	int wide, tall;
	GetSize( wide, tall );
	if ( !_utext || !GetFont() )
	{
		return;
	}
	if ( m_bRecalculateTruncation )
	{
		RecalculateEllipsesPosition();
	}
	DrawSetTextColor( GetColor() );
	HFont font = GetFont();
	DrawSetTextFont( font );
	int lineHeight = surface()->GetFontTall( font );
	int x = 0, y = 0;
	int px, py;
	GetPos( px, py );
	int currentLineBreak = 0;
	for ( wchar_t *wsz = _utext; *wsz; wsz++ )
	{
		wchar_t ch = *wsz;
		if ( ch == L'\r' )
			continue;
		if ( ch == L'\n' )
		{
			x = 0;
			y += lineHeight;
			continue;
		}
		if ( ch == L'&' )
		{
			if ( wsz[1] != L'&' )
				continue;
			wsz++;
		}
		if ( wsz == m_pwszEllipsesPosition )
		{
			for ( int i = 0; i < 3; i++ )
			{
				surface()->DrawSetTextPos( x + px, y + py );
				surface()->DrawUnicodeChar( L'.' );
				x += surface()->GetCharacterWidth( font, L'.' );
			}
			return;
		}
		if ( m_LineBreaks.Count() != currentLineBreak )
		{
			if ( m_LineBreaks[currentLineBreak] == wsz )
			{
				x = 0;
				y += lineHeight;
				currentLineBreak++;
			}
		}
		surface()->DrawSetTextPos( x + px, y + py );
		if ( surface()->IsAdditive( font ) )
		{
			surface()->DrawUnicodeCharAdd( ch );
		}
		else
		{
			surface()->DrawUnicodeChar( ch );
		}
		x += surface()->GetCharacterWidth( font, ch );
	}
}

void TextImage::GetTextSize( int &wide, int &tall )
{
	tall = wide = 0;
	HFont font = _font;
	if ( !font )
	{
		return;
	}
	const wchar_t *text = _utext;
	if ( m_bWrap )
	{
		RecalculateNewLinePositions();
	}
	int fontHeight = surface()->GetFontTall( GetFont() );
	tall = fontHeight;
	int textLen = wcslen( text );
	int maxWide = 0;
	for ( int i = 0; i < textLen; i++ )
	{
		if ( text[i] == L'&' && text[i + 1] )
		{
			i++;
		}
		int a, b, c;
		surface()->GetCharABCwide( font, text[i], a, b, c );
		wide += a + b + c;
		if ( text[i] == L'\n' )
		{
			tall += fontHeight;
			if ( maxWide < wide )
				maxWide = wide;
			wide = 0;
		}
		if ( m_bWrap )
		{
			for ( int j = 0; j < m_LineBreaks.Count(); j++ )
			{
				if ( m_LineBreaks[j] == text + i )
				{
					tall += fontHeight;
					if ( maxWide < wide )
						maxWide = wide;
					wide = 0;
				}
			}
		}
	}
	if ( wide < maxWide )
	{
		wide = maxWide;
	}
}

void TextImage::GetContentSize( int &wide, int &tall )
{
	GetTextSize( wide, tall );
}

void TextImage::ResizeImageToContent()
{
	int wide, tall;
	GetContentSize( wide, tall );
	SetSize( wide, tall );
}

void TextImage::RecalculateNewLinePositions()
{
	HFont font = GetFont();
	int charWidth;
	int x = 0;
	m_LineBreaks.RemoveAll();
	wchar_t *wordStartIndex = _utext;
	int wordLength = 0;
	bool hasWord = false;
	bool justStartedNewLine = true;
	bool wordStartedOnNewLine = true;
	int startChar = 0;
	if ( _utext[0] == L'\r' || _utext[0] == L'\n' )
	{
		startChar = 1;
	}
	for ( wchar_t *wsz = _utext + startChar; *wsz; wsz++ )
	{
		wchar_t ch = *wsz;
		if ( iswspace( ch ) )
		{
			hasWord = false;
		}
		else if ( !hasWord )
		{
			wordStartIndex = wsz;
			hasWord = true;
			wordStartedOnNewLine = justStartedNewLine;
		}
		charWidth = surface()->GetCharacterWidth( font, ch );
		if ( iswprint( ch ) )
		{
			justStartedNewLine = false;
		}
		x += charWidth;
		if ( x >= _drawWidth || ch == L'\r' || ch == L'\n' )
		{
			justStartedNewLine = true;
			hasWord = false;
			if ( ch == L'\r' || ch == L'\n' )
			{
				// The renderer handles explicit newlines without a stored wrap point.
			}
			else if ( wordStartedOnNewLine )
			{
				m_LineBreaks.AddToTail( wsz );
			}
			else
			{
				m_LineBreaks.AddToTail( wordStartIndex );
				wsz = wordStartIndex;
			}
			x = 0;
		}
	}
}

void TextImage::RecalculateEllipsesPosition()
{
	m_pwszEllipsesPosition = NULL;
	m_bRecalculateTruncation = false;
	if ( m_bWrap || wcschr( _utext, L'\n' ) )
	{
		return;
	}
	for ( int check = 0; check < ( m_bUseFallbackFont ? 2 : 1 ); check++ )
	{
		HFont font = GetFont();
		if ( check == 1 && _fallbackFont )
		{
			m_pwszEllipsesPosition = NULL;
			font = _fallbackFont;
			m_bRenderUsingFallbackFont = true;
		}
		int ellipsesWidth = 3 * surface()->GetCharacterWidth( font, L'.' );
		int x = 0;
		for ( wchar_t *wsz = _utext; *wsz; wsz++ )
		{
			wchar_t ch = *wsz;
			if ( ch == L'\r' )
				continue;
			if ( ch == L'&' )
			{
				if ( wsz[1] != L'&' )
					continue;
				wsz++;
			}
			if ( wsz == _utext )
				continue;
			int len = surface()->GetCharacterWidth( font, ch );
			if ( x + len + ellipsesWidth > _drawWidth )
			{
				int remainingLength = len;
				for ( const wchar_t *rwsz = wsz + 1; *rwsz; rwsz++ )
				{
					if ( *rwsz == L'\r' )
						continue;
					if ( *rwsz == L'&' )
					{
						if ( rwsz[1] != L'&' )
							continue;
						rwsz++;
					}
					remainingLength += surface()->GetCharacterWidth( font, *rwsz );
				}
				if ( x + remainingLength > _drawWidth )
				{
					m_pwszEllipsesPosition = wsz;
					break;
				}
			}
			x += len;
		}
		if ( !m_pwszEllipsesPosition )
		{
			return;
		}
	}
}

void TextImage::SetWrap( bool bWrap )
{
	m_bWrap = bWrap;
}

void TextImage::SetUseFallbackFont( bool bState, HFont hFallback )
{
	m_bUseFallbackFont = bState;
	_fallbackFont = hFallback;
}

void TextImage::ResizeImageToContentMaxWidth( int nMaxWidth )
{
	_drawWidth = nMaxWidth;
	if ( m_bRecalculateTruncation )
	{
		m_bRenderUsingFallbackFont = false;
		RecalculateEllipsesPosition();
	}
	ResizeImageToContent();
}

void TextImage::DrawTruncatedText( HFont font, wchar_t *pwchText, int iMaxX )
{
	int ellipsesWidth = 3 * surface()->GetCharacterWidth( font, L'.' );
	int x = 0;
	wchar_t *pwch = pwchText;
	wchar_t *pwchEllipsesCrossover = NULL;
	for ( ; *pwch; pwch++ )
	{
		x += surface()->GetCharacterWidth( font, *pwch );
		if ( !pwchEllipsesCrossover && x + ellipsesWidth >= iMaxX )
			pwchEllipsesCrossover = pwch;
		if ( x >= iMaxX )
		{
			break;
		}
	}
	if ( x >= iMaxX && pwchEllipsesCrossover )
	{
		surface()->DrawPrintText( pwchText, std::max( (int)( pwchEllipsesCrossover - pwchText ), 1 ) );
		surface()->DrawPrintText( L"...", 3 );
	}
	else
	{
		surface()->DrawPrintText( pwchText, pwch - pwchText );
	}
}
