#include <VGUI_Font.h>
#include <VGUI_Dar.h>
#include <vgui_linux.h>
#include <fileimage.h>

using namespace vgui;

static int staticFontId = 100;
static Dar<BaseFontPlat *> staticFontPlatDar;
bool FontPlat::ms_bSetFriendlyNameCacheLessFunc = false;
CUtlRBTree<FontPlat::font_name_entry> FontPlat::m_FriendlyNameCache;

bool FontPlat::FontLessFunc( FontPlat::font_name_entry &lhs, FontPlat::font_name_entry &rhs )
{
	return lhs < rhs;
}

int Font::getWide()
{
	return _plat->getWide();
}

FontPlat::FontPlat( const char *name, int tall, int wide, float rotation, int weight, bool italic, bool underline,
    bool strikeout, bool symbol )
    : m_ExtendedABCWidthsCache( 256, 0, ExtendedABCWidthsCacheLessFunc )
{

	m_bBitmapFont = false;
	strncpy( m_szName, name, sizeof( m_szName ) );
	m_iTall = tall;
	m_iWeight = weight;
	m_iFlags = 0;
	m_bAntiAliased = false;
	m_bUnderlined = underline;
	m_iDropShadowOffset = 0;
	m_iOutlineSize = 0;
	m_iBlur = 0;
	m_iScanLines = 0;
	m_bRotary = false;
	m_bAdditive = false;
	// The original Linux stub leaves height and maximum width uninitialized.
}

FontPlat::~FontPlat() {}

bool FontPlat::ExtendedABCWidthsCacheLessFunc( const FontPlat::abc_cache_t &lhs, const FontPlat::abc_cache_t &rhs )
{
	return lhs.wch < rhs.wch;
}

bool FontPlat::equals( const char *name, int tall, int wide, float rotation, int weight, bool italic, bool underline,
    bool strikeout, bool symbol )
{
	if ( stricmp( name, m_szName ) != 0 )
		return false;
	if ( m_iTall != tall )
		return false;
	if ( m_iWeight != weight )
		return false;
	if ( m_bUnderlined != underline )
		return false;
	return true;
}

void FontPlat::CreateFontList() {}

void FontPlat::getCharRGBA( int ch, int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, uchar *rgba )
{
	bool bShouldAntialias = m_bAntiAliased;
}

void FontPlat::getCharABCwide( int ch, int &a, int &b, int &c )
{
	abc_cache_t finder = {};
	finder.wch = ch;
	unsigned short i = m_ExtendedABCWidthsCache.Find( finder );
	if ( m_ExtendedABCWidthsCache.IsValidIndex( i ) )
	{
		a = m_ExtendedABCWidthsCache[i].abc.a;
		b = m_ExtendedABCWidthsCache[i].abc.b;
		c = m_ExtendedABCWidthsCache[i].abc.c;
	}
}

int FontPlat::getTall()
{
	return m_iHeight;
}

void FontPlat::drawSetTextFont( SurfacePlat *plat ) {}

FontPlat_Bitmap::FontPlat_Bitmap()
{
	m_pName = null;
}

FontPlat_Bitmap::~FontPlat_Bitmap()
{
	if ( m_pName )
		delete[] m_pName;
}

FontPlat_Bitmap *FontPlat_Bitmap::Create( const char *name, FileImageStream *pStream )
{
	FontPlat_Bitmap *pBitmap;
	if ( ( pBitmap = new FontPlat_Bitmap ) != null )
	{
		if ( LoadVFontDataFrom32BitTGA( pStream, &pBitmap->m_FontData ) )
		{
			pBitmap->m_pName = new char[strlen( name ) + 1];
			if ( pBitmap->m_pName )
			{
				strcpy( pBitmap->m_pName, name );
				return pBitmap;
			}
			else
			{
				delete pBitmap;
			}
		}
		else
		{
			delete pBitmap;
		}
	}
	return null;
}

bool FontPlat_Bitmap::equals( const char *name, int tall, int wide, float rotation, int weight, bool italic,
    bool underline, bool strikeout, bool symbol )
{
	return false;
}

void FontPlat_Bitmap::getCharRGBA( int ch, int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, uchar *rgba )
{
	unsigned char *pSrcPos;
	uchar *pOutPos;
	int x, y, outX, outY;
	// The Linux renderer only accepts byte character codes. The high clamp is 256 here.
	if ( ch > 255 )
		ch = 256;
	else if ( ch < 0 )
		ch = 0;
	for ( y = 0; y < m_FontData.m_BitmapCharHeight; y++ )
	{
		pSrcPos = m_FontData.m_pBitmap + y * m_FontData.GetLineWidth() + ch * m_FontData.m_BitmapCharWidth;
		for ( x = 0; x < m_FontData.m_BitmapCharWidth; x++, pSrcPos++ )
		{
			outX = rgbaX + x;
			outY = rgbaY + y;
			if ( outX < rgbaWide && outY < rgbaTall )
			{
				pOutPos = &rgba[( outY * rgbaWide + outX ) * 4];
				if ( *pSrcPos )
					pOutPos[0] = pOutPos[1] = pOutPos[2] = pOutPos[3] = 255;
				else
					pOutPos[0] = pOutPos[1] = pOutPos[2] = pOutPos[3] = 0;
			}
		}
	}
}

void FontPlat_Bitmap::getCharABCwide( int ch, int &a, int &b, int &c )
{
	if ( ch > 255 )
		ch = 255;
	else if ( ch < 0 )
		ch = 0;
	a = c = 0;
	b = m_FontData.m_CharWidths[ch] + 1;
}

int FontPlat_Bitmap::getTall()
{
	return m_FontData.m_BitmapCharHeight;
}

void FontPlat_Bitmap::drawSetTextFont( SurfacePlat *plat ) {}

Font::Font( const char *name, int tall, int wide, float rotation, int weight, bool italic, bool underline,
    bool strikeout, bool symbol )
{
	init( name, null, 0, tall, wide, rotation, weight, italic, underline, strikeout, symbol );
}

Font::Font( const char *name, void *pFileData, int fileDataLen, int tall, int wide, float rotation, int weight,
    bool italic, bool underline, bool strikeout, bool symbol )
{
	init( name, pFileData, fileDataLen, tall, wide, rotation, weight, italic, underline, strikeout, symbol );
}

void Font::init( const char *name, void *pFileData, int fileDataLen, int tall, int wide, float rotation, int weight,
    bool italic, bool underline, bool strikeout, bool symbol )
{
	FontPlat_Bitmap *pBitmapFont;
	_name = strdup( name );
	_id = -1;

	// Bitmap failures and cache hits leave the ID at -1. A failed load
	// also leaves _plat untouched, so the caller must check the ID first.
	if ( pFileData )
	{
		FileImageStream_Memory memStream( pFileData, fileDataLen );
		if ( ( pBitmapFont = FontPlat_Bitmap::Create( name, &memStream ) ) != null )
		{
			_plat = pBitmapFont;
			staticFontPlatDar.addElement( _plat );
			_id = staticFontId++;
		}
		return;
	}
	_plat = null;
	for ( int i = 0; i < staticFontPlatDar.getCount(); i++ )
	{
		if ( staticFontPlatDar[i]->equals( name, tall, wide, rotation, weight, italic, underline, strikeout, symbol ) )
		{
			_plat = staticFontPlatDar[i];
			break;
		}
	}
	if ( !_plat )
	{
		_plat = new FontPlat( name, tall, wide, rotation, weight, italic, underline, strikeout, symbol );
		staticFontPlatDar.addElement( _plat );
		_id = staticFontId++;
	}
}

void Font::getCharRGBA( int ch, int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, uchar *rgba )
{
	_plat->getCharRGBA( ch, rgbaX, rgbaY, rgbaWide, rgbaTall, rgba );
}

void Font::getCharABCwide( int ch, int &a, int &b, int &c )
{
	_plat->getCharABCwide( ch, a, b, c );
}

int Font::getTall()
{
	return _plat->getTall();
}

void vgui::Font_Reset()
{
	staticFontPlatDar.setCount( 0 );
}
