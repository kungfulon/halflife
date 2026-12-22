#include <locale.h>
#include <wctype.h>
#include "vgui_surfacelib/FontManager.h"

struct FallbackFont_t
{
	const char *font;
	const char *fallbackFont;
};

static CFontManager s_FontManager;

CFontManager &FontManager( void )
{
	return s_FontManager;
}

static const char *g_szValidAsianFonts[4] = { "Marlett", "WenQuanYi Zen Hei", "unifont", NULL };
FallbackFont_t g_FallbackFonts[2] = {
	{ "DejaVu Sans", NULL },
	{ NULL, "DejaVu Sans" },
};
FallbackFont_t g_ForceReplaceFonts[12] = {
	{ "Trebuchet MS", "Fira Sans" },
	{ "Verdana", "DejaVu Sans" },
	{ "Verdana Bold Italic", "DejaVu Sans" },
	{ "Verdana Bold", "DejaVu Sans" },
	{ "Verdana Italic", "DejaVu Sans" },
	{ "Tahoma", "Liberation Sans" },
	{ "Arial", "Liberation Sans" },
	{ "Arial Bold", "Liberation Sans" },
	{ "Courier", "Liberation Mono" },
	{ "Courier New", "Liberation Mono" },
	{ "Lucida Console", "Liberation Mono" },
	{ NULL, NULL },
};

CFontManager::CFontManager( void )
{
	m_FontAmalgams.EnsureCapacity( 100 );
	m_FontAmalgams.AddToTail();
	m_Win32Fonts.EnsureCapacity( 100 );

	setlocale( LC_CTYPE, "" );
	setlocale( LC_TIME, "" );
	setlocale( LC_COLLATE, "" );
	setlocale( LC_MONETARY, "" );
	FT_Error error = FT_Init_FreeType( &m_Library );
	(void)error;
}

CFontManager::~CFontManager( void )
{
	ClearAllFonts();
	FT_Done_FreeType( m_Library );
}

void CFontManager::SetLanguage( const char *language )
{
	strncpy( m_szLanguage, language, sizeof( m_szLanguage ) );
}

void CFontManager::ClearAllFonts( void )
{
	for ( int i = 0; i < m_Win32Fonts.Count(); ++i )
		delete m_Win32Fonts[i];
	m_Win32Fonts.RemoveAll();
	for ( int i = 0; i < m_FontAmalgams.Count(); ++i )
		m_FontAmalgams[i].RemoveAll();
}

vgui2::HFont CFontManager::CreateFont( void )
{
	int i = m_FontAmalgams.AddToTail();
	return i;
}

bool CFontManager::AddGlyphSetToFont( vgui2::HFont font, const char *windowsFontName, int tall, int weight, int blur, int scanlines, int flags )
{
	if ( m_FontAmalgams[font].GetCount() > 0 )
		return false;

	windowsFontName = GetReplacementFont( windowsFontName );
	CLinuxFont *winFont = CreateOrFindWin32Font( windowsFontName, tall, weight, blur, scanlines, flags );
	do
	{
		if ( IsFontForeignLanguageCapable( windowsFontName ) )
		{
			if ( winFont )
			{
				m_FontAmalgams[font].AddFont( winFont, 0, 0xffff );
				return true;
			}
		}
		else
		{
			const char *localizedFontName = GetForeignFallbackFontName();
			if ( winFont && !stricmp( localizedFontName, windowsFontName ) )
			{
				m_FontAmalgams[font].AddFont( winFont, 0, 0xffff );
				return true;
			}
			CLinuxFont *asianFont = CreateOrFindWin32Font( localizedFontName, tall, weight, blur, scanlines, flags );
			if ( winFont && asianFont )
			{
				m_FontAmalgams[font].AddFont( winFont, 0, 255 );
				m_FontAmalgams[font].AddFont( asianFont, 256, 0xffff );
				return true;
			}
			else if ( asianFont )
			{
				m_FontAmalgams[font].AddFont( asianFont, 0, 0xffff );
				return true;
			}
		}
		windowsFontName = GetFallbackFontName( windowsFontName );
	} while ( windowsFontName );
	return false;
}

CLinuxFont *CFontManager::CreateOrFindWin32Font( const char *windowsFontName, int tall, int weight, int blur, int scanlines, int flags )
{
	CLinuxFont *winFont = NULL;
	int i;
	for ( i = 0; i < m_Win32Fonts.Count(); ++i )
	{
		if ( m_Win32Fonts[i]->IsEqualTo( windowsFontName, tall, weight, blur, scanlines, flags ) )
		{
			winFont = m_Win32Fonts[i];
			break;
		}
	}
	if ( !winFont )
	{
		i = m_Win32Fonts.AddToTail();
		m_Win32Fonts[i] = new CLinuxFont;
		if ( m_Win32Fonts[i]->Create( windowsFontName, tall, weight, blur, scanlines, flags ) )
		{
			winFont = m_Win32Fonts[i];
		}
		else
		{
			delete m_Win32Fonts[i];
			m_Win32Fonts.Remove( i );
			return NULL;
		}
	}
	return winFont;
}

vgui2::HFont CFontManager::GetFontByName( const char *name )
{
	for ( int i = 1; i < m_FontAmalgams.Count(); ++i )
	{
		if ( !stricmp( name, m_FontAmalgams[i].Name() ) )
			return i;
	}
	return 0;
}

CLinuxFont *CFontManager::GetFontForChar( vgui2::HFont font, wchar_t wch )
{
	return m_FontAmalgams[font].GetFontForChar( wch );
}

void CFontManager::GetCharABCwide( vgui2::HFont font, int ch, int &a, int &b, int &c )
{
	CLinuxFont *winFont = m_FontAmalgams[font].GetFontForChar( ch );
	if ( winFont )
		winFont->GetCharABCWidths( ch, a, b, c );
	else
	{
		a = c = 0;
		b = m_FontAmalgams[font].GetFontMaxWidth();
	}
}

int CFontManager::GetFontTall( vgui2::HFont font )
{
	return m_FontAmalgams[font].GetFontHeight();
}

int CFontManager::GetFontBlur( vgui2::HFont font )
{
	return m_FontAmalgams[font].GetFontBlur();
}

bool CFontManager::IsAdditive( vgui2::HFont font )
{
	return m_FontAmalgams[font].IsAdditive();
}

int CFontManager::GetFontAscent( vgui2::HFont font, wchar_t wch )
{
	CLinuxFont *winFont = m_FontAmalgams[font].GetFontForChar( wch );
	return winFont ? winFont->GetAscent() : 0;
}

int CFontManager::GetCharacterWidth( vgui2::HFont font, int ch )
{
	if ( iswprint( ch ) )
	{
		int a, b, c;
		GetCharABCwide( font, ch, a, b, c );
		return a + b + c;
	}
	return 0;
}

void CFontManager::GetTextSize( vgui2::HFont font, const wchar_t *text, int &wide, int &tall )
{
	wide = 0;
	tall = 0;
	if ( !text )
		return;
	tall = GetFontTall( font );
	int xx = 0;
	for ( int i = 0; text[i]; ++i )
	{
		wchar_t ch = text[i];
		if ( ch == '\n' )
		{
			tall += GetFontTall( font );
			xx = 0;
		}
		else if ( ch != '&' )
		{
			xx += GetCharacterWidth( font, ch );
			if ( xx > wide )
				wide = xx;
		}
	}
}

bool CFontManager::IsFontForeignLanguageCapable( const char *windowsFontName )
{
	for ( int i = 0; g_szValidAsianFonts[i]; ++i )
	{
		if ( !stricmp( g_szValidAsianFonts[i], windowsFontName ) )
			return true;
	}
	return false;
}

const char *GetReplacementFont( const char *windowsFontName )
{
	int i;

	for ( i = 0; g_ForceReplaceFonts[i].font; ++i )
	{
		if ( !stricmp( g_ForceReplaceFonts[i].font, windowsFontName ) )
			return g_ForceReplaceFonts[i].fallbackFont;
	}
	return windowsFontName;
}

const char *CFontManager::GetFallbackFontName( const char *windowsFontName )
{
	int i = 0;
	for ( ; g_FallbackFonts[i].font; ++i )
	{
		if ( !stricmp( g_FallbackFonts[i].font, windowsFontName ) )
			return g_FallbackFonts[i].fallbackFont;
	}
	return g_FallbackFonts[i].fallbackFont;
}

const char *CFontManager::GetForeignFallbackFontName( void )
{
	return "Noto Sans";
}

bool CFontManager::GetFontUnderlined( vgui2::HFont font )
{
	return m_FontAmalgams[font].GetUnderlined();
}
