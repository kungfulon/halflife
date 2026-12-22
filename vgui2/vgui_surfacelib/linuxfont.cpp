#include <alloca.h>
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <fontconfig/fontconfig.h>
#include "minmax.h"
#include "vgui_surfacelib/FontManager.h"

enum
{
	FONTFLAG_ITALIC = 0x001,
	FONTFLAG_UNDERLINE = 0x002,
	FONTFLAG_ANTIALIAS = 0x010,
	FONTFLAG_ROTARY = 0x040,
	FONTFLAG_DROPSHADOW = 0x080,
	FONTFLAG_ADDITIVE = 0x100
};

bool s_bSupportsUnicode = true;
bool CLinuxFont::ms_bSetFriendlyNameCacheLessFunc;
CUtlRBTree<CLinuxFont::font_name_entry> CLinuxFont::m_FriendlyNameCache;

inline int32_t FIXED6_2INT( int32_t x )
{
	return ( x >> 6 ) + ( ( x & 32 ) ? ( x < 0 ? -1 : 1 ) : 0 );
}

inline int32_t INT_2FIXED6( int32_t x )
{
	return x << 6;
}

bool CLinuxFont::FontEntryLess( const CLinuxFont::font_name_entry &a, const CLinuxFont::font_name_entry &b )
{
	return a < b;
}

CLinuxFont::CLinuxFont( void )
	: m_ExtendedABCWidthsCache( 256, 0, ExtendedABCWidthsCacheLessFunc )
{
	m_szName[0] = 0;
	m_iTall = 0;
	m_iWeight = 0;
	m_iFlags = 0;
	m_iMaxCharWidth = 0;
	m_bAntiAliased = false;
	m_bUnderlined = false;
	m_iBlur = 0;
	m_pGaussianDistribution = NULL;
	m_iScanLines = 0;
	m_bRotary = false;
	m_bAdditive = false;
	if ( !ms_bSetFriendlyNameCacheLessFunc )
	{
		ms_bSetFriendlyNameCacheLessFunc = true;
		m_FriendlyNameCache.SetLessFunc( FontEntryLess );
	}
}

CLinuxFont::~CLinuxFont( void )
{
}

static FcPattern *FontMatch( const char *type, FcType vtype, const void *value, ... )
{
	va_list ap;
	va_start( ap, value );
	FcPattern *pattern = FcPatternCreate();
	for ( ;; )
	{
		FcValue fcvalue;
		fcvalue.type = vtype;
		switch ( vtype )
		{
		case FcTypeString:
			fcvalue.u.s = (const FcChar8 *)value;
			break;
		case FcTypeInteger:
			fcvalue.u.i = (int)(intptr_t)value;
			break;
		default:
			break;
		}
		FcPatternAdd( pattern, type, fcvalue, FcFalse );
		type = va_arg( ap, const char * );
		if ( !type )
			break;
		vtype = (FcType)va_arg( ap, int );
		// Only the family is a string. The remaining arguments are font weight and slant.
		value = (const void *)(intptr_t)va_arg( ap, int );
	}
	va_end( ap );

	FcConfigSubstitute( NULL, pattern, FcMatchPattern );
	FcDefaultSubstitute( pattern );
	FcResult result;
	FcPattern *match = FcFontMatch( NULL, pattern, &result );
	FcPatternDestroy( pattern );
	return match;
}

bool CLinuxFont::FindFontDataFile( const char *windowsFontName, int tall, int weight, int blur, int scanlines, int flags, char *dataFile, int dataFileChars )
{
	if ( !FcInit() )
		return false;
	const int nFcWeight = weight >= 700 ? FC_WEIGHT_BOLD : FC_WEIGHT_REGULAR;
	const char *pchFontName = windowsFontName;
	if ( !stricmp( windowsFontName, "Tahoma" ) )
		pchFontName = "Bitstream Vera Sans";
	const int italic = flags & FONTFLAG_ITALIC ? FC_SLANT_ITALIC : FC_SLANT_ROMAN;
	FcPattern *match = FontMatch( FC_FAMILY, FcTypeString, pchFontName,
		FC_WEIGHT, FcTypeInteger, nFcWeight,
		FC_SLANT, FcTypeInteger, italic, (const char *)NULL );
	if ( !match )
		return false;

	FcChar8 *filename;
	if ( FcPatternGetString( match, FC_FILE, 0, &filename ) != FcResultMatch )
	{
		FcPatternDestroy( match );
		return false;
	}

	strncpy( dataFile, (const char *)filename, dataFileChars );
	FcPatternDestroy( match );
	return true;
}

struct FontScale_t
{
	const char *font;
	const float scale;
};

FontScale_t g_FontScales[] =
{
	{ "DejaVu Sans", 0.875f },
	{ "Liberation Sans", 0.9375f },
	{ "Fira Sans", 0.875f }
};

bool CLinuxFont::Create( const char *windowsFontName, int tall, int weight, int blur, int scanlines, int flags )
{
	float scale = 1.0f;
	for ( int i = 0; i < sizeof( g_FontScales ) / sizeof( g_FontScales[0] ); ++i )
	{
		if ( !stricmp( g_FontScales[i].font, windowsFontName ) )
			scale = g_FontScales[i].scale;
	}
	strncpy( m_szName, windowsFontName, sizeof( m_szName ) );
	m_iTall = tall;
	m_iWeight = weight;
	m_iFlags = flags;
	m_bAntiAliased = ( flags & FONTFLAG_ANTIALIAS ) != 0;
	m_bUnderlined = ( flags & FONTFLAG_UNDERLINE ) != 0;
	m_iDropShadowOffset = ( flags & FONTFLAG_DROPSHADOW ) ? 1 : 0;
	m_iBlur = blur;
	m_iScanLines = scanlines;
	m_bRotary = ( flags & FONTFLAG_ROTARY ) != 0;
	m_iHeight = (int)( tall * scale );
	m_iOutlineSize = 0;
	m_iFxpHeight = 0;
	m_bAdditive = ( flags & FONTFLAG_ADDITIVE ) != 0;

	FT_Error error;
	char fontFile[4096];
	if ( !FindFontDataFile( windowsFontName, tall, weight, blur, scanlines, flags, fontFile, sizeof( fontFile ) ) )
	{
		printf( "Unable to find font named %s\n", windowsFontName );
		m_szName[0] = 0;
		return false;
	}
	error = FT_New_Face( FontManager().GetFontLibraryHandle(), fontFile, 0, &face );
	if ( error == FT_Err_Unknown_File_Format )
		return false;
	else if ( error )
		return false;
	FT_Set_Pixel_Sizes( face, 0, m_iHeight - 1 );
	m_iAscent = FIXED6_2INT( face->size->metrics.ascender );
	m_iHeight = FIXED6_2INT( face->size->metrics.height ) + m_iDropShadowOffset + 2 * m_iOutlineSize;
	m_iMaxCharWidth = FIXED6_2INT( face->size->metrics.max_advance );
	m_iFxpHeight = face->size->metrics.height + INT_2FIXED6( m_iDropShadowOffset + 2 * m_iOutlineSize );

	if ( m_iBlur > 1 )
	{
		m_pGaussianDistribution = new float[m_iBlur * 2 + 1];
		double sigma = m_iBlur * 0.683;
		for ( int x = 0; x <= 2 * m_iBlur; ++x )
		{
			int val = x - m_iBlur;
			m_pGaussianDistribution[x] = (float)( 1.0 / sqrt( 2 * 3.14 * sigma * sigma ) ) *
				pow( 2.7, (double)-( val * val ) / ( 2 * sigma * sigma ) );
		}
	}
	return true;
}

void CLinuxFont::GetCharRGBA( int ch, int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, unsigned char *prgba )
{
	FT_UInt glyph_index;
	// DWARF retains the unused pen and underline locals.
	FT_Bool use_kerning;
	FT_UInt previous = 0;
	int n;
	int32_t iFxpPenX = 0;
	int32_t iFxpPenY = 0;
	int begin_underline_x = INT_MIN;
	int end_underline_x = INT_MIN;

	// For a single glyph the previous index stays zero, so the kerning
	// path recorded by the types and pen locals is inactive. Its body
	// is inferred from the FreeType parameters and the 26.6 pen.
	use_kerning = FT_HAS_KERNING( face );
	glyph_index = FT_Get_Char_Index( face, ch );
	if ( use_kerning && previous && glyph_index )
	{
		FT_Vector delta;
		if ( !FT_Get_Kerning( face, previous, glyph_index, FT_KERNING_DEFAULT, &delta ) )
		{
			iFxpPenX += delta.x;
			iFxpPenY += delta.y;
		}
	}
	int error = FT_Load_Glyph( face, glyph_index, FT_LOAD_RENDER | FT_LOAD_TARGET_LIGHT );
	if ( error )
	{
		fprintf( stderr, "Error in FL_Load_Glyph: %x\n", error );
		return;
	}

	FT_GlyphSlot slot = face->glyph;
	int nSkipRows = m_iAscent - slot->bitmap_top;
	FT_Bitmap bitmap = slot->bitmap;
	int nClipMinY = 0;
	int nClipMaxY = bitmap.rows;

	if ( nSkipRows < 0 )
		nClipMinY = -nSkipRows;
	if ( nClipMaxY + nSkipRows > rgbaTall )
		nClipMaxY -= ( nClipMaxY + nSkipRows ) - rgbaTall;
	unsigned char *rgba = prgba + ( nSkipRows + nClipMinY ) * rgbaWide * 4;
	for ( int y = nClipMinY; y < nClipMaxY; ++y )
	{
		int nClipMinX = 0;
		int nClipMaxX = bitmap.width;

		if ( slot->bitmap_left < 0 )
			nClipMinX = -slot->bitmap_left;
		if ( nClipMaxX + slot->bitmap_left > rgbaWide )
			nClipMaxX -= ( nClipMaxX + slot->bitmap_left ) - rgbaWide;
		int rgbaOffset = ( nClipMinX + slot->bitmap_left ) * 4;
		for ( int x = nClipMinX; x < nClipMaxX; ++x )
		{
			rgba[rgbaOffset + 0] = 255;
			rgba[rgbaOffset + 1] = 255;
			rgba[rgbaOffset + 2] = 255;
			rgba[rgbaOffset + 3] = bitmap.buffer[y * bitmap.width + x];
			rgbaOffset += 4;
		}
		rgba += rgbaWide * 4;
	}

	ApplyDropShadowToTexture( rgbaX, rgbaY, rgbaWide, rgbaTall, bitmap.width, bitmap.rows, prgba );
	ApplyGaussianBlurToTexture( rgbaX, rgbaY, rgbaWide, rgbaTall, prgba );
	ApplyScanlineEffectToTexture( rgbaX, rgbaY, rgbaWide, rgbaTall, prgba );
	ApplyRotaryEffectToTexture( rgbaX, rgbaY, rgbaWide, rgbaTall, prgba );
}

void CLinuxFont::GetCharABCWidths( int ch, int &a, int &b, int &c )
{
	abc_cache_t finder = { (wchar_t)ch };
	unsigned short i = m_ExtendedABCWidthsCache.Find( finder );
	if ( m_ExtendedABCWidthsCache.IsValidIndex( i ) )
	{
		a = m_ExtendedABCWidthsCache[i].abc.a;
		b = m_ExtendedABCWidthsCache[i].abc.b;
		c = m_ExtendedABCWidthsCache[i].abc.c;
		return;
	}

	a = b = c = 0;
	const int nBlur = m_iBlur;
	FT_Error error = FT_Load_Char( face, ch, FT_LOAD_DEFAULT );
	if ( error )
	{
		finder.abc.a = 0;
		finder.abc.b = FIXED6_2INT( face->bbox.xMax / 2 ) + 2 * ( nBlur + m_iOutlineSize ) + m_iDropShadowOffset;
		finder.abc.c = 0;
	}
	else
	{
		FT_Glyph_Metrics metrics = face->glyph->metrics;
		finder.abc.a = FIXED6_2INT( metrics.horiBearingX ) - nBlur - m_iOutlineSize;
		finder.abc.b = FIXED6_2INT( metrics.width ) + 2 * ( nBlur + m_iOutlineSize ) + m_iDropShadowOffset;
		finder.abc.c = FIXED6_2INT( metrics.horiAdvance - metrics.horiBearingX - metrics.width )
			- nBlur - m_iDropShadowOffset - m_iOutlineSize;
		finder.abc.b += finder.abc.a + finder.abc.c;
		finder.abc.a = finder.abc.c = 0;
	}
	m_ExtendedABCWidthsCache.Insert( finder );
	a = finder.abc.a;
	b = finder.abc.b;
	c = finder.abc.c;
}

void CLinuxFont::ApplyRotaryEffectToTexture( int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, unsigned char *rgba )
{
	if ( !m_bRotary )
		return;
	int y = (int)( rgbaTall * 0.5 );
	unsigned char *line = rgba + ( ( rgbaY + y ) * rgbaWide + rgbaX ) * 4;
	for ( int x = 0; x < rgbaWide; ++x, line += 4 )
	{
		line[0] = 127;
		line[1] = 127;
		line[2] = 127;
		line[3] = 255;
	}
}

void CLinuxFont::ApplyScanlineEffectToTexture( int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, unsigned char *rgba )
{
	if ( m_iScanLines <= 1 )
		return;
	float scale = 0.7f;
	for ( int y = 0; y < rgbaTall; ++y )
	{
		if ( y % m_iScanLines == 0 )
			continue;
		unsigned char *pBits = rgba + ( rgbaWide * ( y + rgbaY ) + rgbaX ) * 4;
		for ( int x = 0; x < rgbaWide; ++x, pBits += 4 )
		{
			pBits[0] *= scale;
			pBits[1] *= scale;
			pBits[2] *= scale;
		}
	}
}

void CLinuxFont::ApplyDropShadowToTexture( int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, int charWide, int charTall, unsigned char *rgba )
{
	if ( !m_iDropShadowOffset )
		return;
	for ( int y = rgbaTall - 1; y >= m_iDropShadowOffset; --y )
	{
		for ( int x = rgbaWide - 1; x >= m_iDropShadowOffset; --x )
		{
			unsigned char *dest = rgba + ( rgbaX + x + ( rgbaY + y ) * rgbaWide ) * 4;
			if ( !dest[3] )
			{
				unsigned char *src = rgba + ( ( rgbaY + y - m_iDropShadowOffset ) * rgbaWide + ( rgbaX + x - m_iDropShadowOffset ) ) * 4;
				dest[0] = 0;
				dest[1] = 0;
				dest[2] = 0;
				dest[3] = src[3];
			}
		}
	}
}

void CLinuxFont::ApplyOutlineToTexture( int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, int charWide, int charTall, unsigned char *rgba )
{
	if ( !m_iOutlineSize )
		return;
	int x, y;
	for ( y = 0; y < charTall; ++y )
	{
		for ( x = 0; x < charWide; ++x )
		{
			unsigned char *src = rgba + ( ( rgbaY + y ) * rgbaWide + ( rgbaX + x ) ) * 4;
			if ( !src[3] )
			{
				int shadowX, shadowY;
				for ( shadowX = -m_iOutlineSize; shadowX <= m_iOutlineSize; ++shadowX )
				{
					for ( shadowY = -m_iOutlineSize; shadowY <= m_iOutlineSize; ++shadowY )
					{
						if ( !shadowX && !shadowY )
							continue;
						int testX = x + shadowX;
						int testY = y + shadowY;
						if ( testX < 0 || testX >= charWide || testY < 0 || testY >= charTall )
							continue;
						unsigned char *test = rgba + ( ( rgbaY + testY ) * rgbaWide + ( rgbaX + testX ) ) * 4;
						if ( test[0] && test[1] && test[2] && test[3] )
						{
							src[0] = 0;
							src[1] = 0;
							src[2] = 0;
							src[3] = 255;
						}
					}
				}
			}
		}
	}
}

void CLinuxFont::ApplyGaussianBlurToTexture( int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, unsigned char *rgba )
{
	if ( !m_pGaussianDistribution )
		return;
	unsigned char *src = (unsigned char *)alloca( rgbaWide * rgbaTall * 4 );
	memcpy( src, rgba, rgbaWide * rgbaTall * 4 );
	unsigned char *dest = rgba;
	for ( int y = 0; y < rgbaTall; ++y )
	{
		for ( int x = 0; x < rgbaWide; ++x, dest += 4 )
			GetBlurValueForPixel( src, m_iBlur, m_pGaussianDistribution, x, y, rgbaWide, rgbaTall, dest );
	}
}

inline void CLinuxFont::GetBlurValueForPixel( unsigned char *src, int blur, float *gaussianDistribution,
	int srcX, int srcY, int srcWide, int srcTall, unsigned char *dest )
{
	float accum = 0;
	int maxX = min( srcX + blur, srcWide - 1 );
	int minX = max( srcX - blur, 0 );
	for ( int x = minX; x <= maxX; ++x )
	{
		int maxY = min( srcY + blur, srcTall - 1 );
		int minY = max( srcY - blur, 0 );
		for ( int y = minY; y <= maxY; ++y )
		{
			unsigned char *srcPos = src + ( y * srcWide + x ) * 4;
			float weight = gaussianDistribution[x + blur - srcX];
			float weight2 = gaussianDistribution[y - srcY + blur];
			accum += srcPos[0] * ( weight * weight2 );
		}
	}
	dest[0] = dest[1] = dest[2] = 255;
	dest[3] = min( (int)accum, 255 );
}

bool CLinuxFont::IsEqualTo( const char *windowsFontName, int tall, int weight, int blur, int scanlines, int flags )
{
	return !stricmp( windowsFontName, m_szName ) && m_iTall == tall &&
		m_iWeight == weight && m_iBlur == blur && m_iFlags == flags;
}

bool CLinuxFont::IsValid( void )
{
	return m_szName[0] != 0;
}

int CLinuxFont::GetHeight( void )
{
	return m_iHeight;
}

int CLinuxFont::GetAscent( void )
{
	return m_iAscent;
}

int CLinuxFont::GetMaxCharWidth( void )
{
	return m_iMaxCharWidth;
}

int CLinuxFont::GetFlags( void )
{
	return m_iFlags;
}

bool CLinuxFont::ExtendedABCWidthsCacheLessFunc( const CLinuxFont::abc_cache_t &lhs, const CLinuxFont::abc_cache_t &rhs )
{
	return lhs.wch < rhs.wch;
}

void *CLinuxFont::SetAsActiveFont( GLXContext cglContext )
{
	return NULL;
}

bool CLinuxFont::HasChar( wchar_t wch )
{
	return FT_Get_Char_Index( face, wch ) != 0;
}
