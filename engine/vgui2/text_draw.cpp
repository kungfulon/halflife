#include <algorithm>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "vgui_controls/Controls.h"
#include "BaseUISurface.h"
#include "text_draw.h"

using namespace vgui2;

static HFont _consoleFont;
static HFont _creditsFont;
static Color _col( 255, 255, 255, 255 );

void VGUI2_Draw_Init( void )
{
	IScheme *pScheme = scheme()->GetIScheme( scheme()->GetDefaultScheme() );
	if ( !_consoleFont )
		_consoleFont = pScheme->GetFont( "EngineFont", true );
	if ( !_creditsFont )
	{
		if ( atoi( pScheme->GetResourceString( "UseScaledCreditsFont" ) ) )
			_creditsFont = pScheme->GetFont( "CreditsFont", true );
		else
			_creditsFont = pScheme->GetFont( "Legacy_CreditsFont", true );
	}
}

void VGUI2_ResetCurrentTexture( void )
{
	g_BaseUISurface.ResetCurrentTexture();
}

unsigned int VGUI2_GetConsoleFont( void )
{
	return _consoleFont;
}

unsigned int VGUI2_GetCreditsFont( void )
{
	return _creditsFont;
}

int VGUI2_Draw_Character( int x, int y, int ch, unsigned int font )
{
	g_BaseUISurface.ResetViewPort();
	surface()->DrawSetTextFont( font );
	surface()->DrawSetTextPos( x, y );
	surface()->DrawSetTextColor( _col );
	if ( iswprint( ch ) )
	{
		surface()->DrawUnicodeChar( ch );
		surface()->DrawFlushText();
	}
	int a, b, c;
	surface()->GetCharABCwide( font, ch, a, b, c );
	return a + b + c;
}

int VGUI2_Draw_CharacterAdd( int x, int y, int ch, int r, int g, int b, unsigned int font )
{
	g_BaseUISurface.ResetViewPort();
	VGUI2_Draw_SetTextColor( r, g, b );
	surface()->DrawSetTextFont( font );
	surface()->DrawSetTextPos( x, y );
	surface()->DrawSetTextColor( _col );
	if ( iswprint( ch ) )
		surface()->DrawUnicodeCharAdd( ch );

	int a, z, c;
	int tall = surface()->GetFontTall( font );
	(void)tall;
	surface()->GetCharABCwide( font, ch, a, z, c );
	return a + z + c;
}

int VGUI2_DrawString( int x, int y, const char *str, unsigned int font )
{
	g_BaseUISurface.ResetViewPort();
	surface()->DrawSetTextFont( font );
	surface()->DrawSetTextPos( x, y );
	surface()->DrawSetTextColor( _col );

	const wchar_t *localizedString = VGUI2_Find_String( str );
	wchar_t *fixString = (wchar_t *)localizedString;
	for ( unsigned int i = 0; i < wcslen( localizedString ); ++i )
	{
		if ( !iswprint( fixString[i] ) )
			fixString[i] = L' ';
	}
	surface()->DrawPrintText( localizedString, wcslen( localizedString ) );
	surface()->DrawFlushText();
	return VGUI2_Draw_StringLenW( localizedString, font );
}

int VGUI2_DrawStringClient( int x, int y, const char *str, int r, int g, int b )
{
	g_BaseUISurface.ResetViewPort();
	const wchar_t *localizedString = VGUI2_Find_String( str );
	int xpos = x;
	for ( unsigned int i = 0; i < wcslen( localizedString ); ++i )
	{
		int next = VGUI2_Draw_CharacterAdd( xpos, y, localizedString[i], r, g, b, _creditsFont );
		xpos += next;
	}
	return xpos - x;
}

int VGUI2_DrawStringReverseClient( int x, int y, const char *str, int r, int g, int b )
{
	g_BaseUISurface.ResetViewPort();
	const wchar_t *localizedString = VGUI2_Find_String( str );
	int len = std::min( wcslen( localizedString ), (unsigned int)INT_MAX );
	if ( !len )
		return x;
	const wchar_t *szIt = localizedString + len;
	int a, z, c;
	int safe_index = std::max( len - 2, 0 );
	surface()->GetCharABCwide( _creditsFont, localizedString[safe_index], a, z, c );
	int xpos = x - ( a + z + c );
	// Use the i386 byte address for the stop value. Only convert actual
	// character addresses back to pointers.
	uintptr_t address = (uintptr_t)--szIt;
	while ( address != (uintptr_t)localizedString - sizeof( wchar_t ) )
	{
		szIt = (const wchar_t *)address;
		int next = VGUI2_Draw_CharacterAdd( xpos, y, *szIt, r, g, b, _creditsFont );
		xpos -= next;
		address -= sizeof( wchar_t );
	}
	return x - xpos + ( a + z + c );
}

void VGUI2_Draw_SetTextColor( int r, int g, int b )
{
	_col = Color( r, g, b, 255 );
}

void VGUI2_Draw_SetTextColorAlpha( int r, int g, int b, int a )
{
	_col = Color( r, g, b, a );
}

int VGUI2_Draw_StringLen( const char *psz, unsigned int font )
{
	const wchar_t *localizedString = VGUI2_Find_String( psz );
	int totalWidth = 0;
	for ( unsigned int i = 0; i < wcslen( localizedString ); ++i )
	{
		int a, b, c;
		surface()->GetCharABCwide( font, localizedString[i], a, b, c );
		totalWidth += a + b + c;
	}
	return totalWidth;
}

int VGUI2_Draw_StringLenW( const wchar_t *wsz, unsigned int font )
{
	int totalWidth = 0;
	for ( unsigned int i = 0; i < wcslen( wsz ); ++i )
	{
		int a, b, c;
		surface()->GetCharABCwide( font, wsz[i], a, b, c );
		totalWidth += a + b + c;
	}
	return totalWidth;
}

int VGUI2_GetFontTall( unsigned int font )
{
	// The original keeps a space character here but only queries the font.
	wchar_t ch = L' ';
	return surface()->GetFontTall( font );
}

int VGUI2_GetFontWide( wchar_t ch, unsigned int font )
{
	int a, b, c;
	surface()->GetCharABCwide( font, ch, a, b, c );
	return a + b + c;
}

const wchar_t *VGUI2_Find_String( const char *str )
{
	static wchar_t tmpString[1024];
	const wchar_t *localizedString = NULL;
	if ( str && str[0] == '#' )
		localizedString = localize()->Find( str );
	if ( !localizedString )
	{
		localize()->ConvertANSIToUnicode( str, tmpString, sizeof( tmpString ) );
		localizedString = tmpString;
	}
	return localizedString;
}

int VGUI2_MessageFontInfo( short *pWidth, unsigned int font )
{
	int i;

	surface()->DrawSetTextFont( font );
	if ( pWidth )
	{
		for ( i = 0; i < 256; ++i )
			pWidth[i] = VGUI2_GetFontWide( i, font );
	}
	return VGUI2_GetFontTall( font );
}
