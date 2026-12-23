#include "../../common/compiler.h"
#include HLSDK_ALLOCA_HEADER
#include <string.h>
#include "BaseUISurface.h"
#include "FontTextureCache.h"
#include "vgui_surfacelib/FontManager.h"

extern BaseUISurface *staticSurface;

CFontTextureCache::CFontTextureCache( void )
	: m_CharCache( 0, 256, CacheEntryLessFunc )
{
	cacheentry_t listHead = { 0 };
	m_LRUListHeadIndex = m_CharCache.Insert( listHead );
	m_CharCache[m_LRUListHeadIndex].nextEntry = m_LRUListHeadIndex;
	m_CharCache[m_LRUListHeadIndex].prevEntry = m_LRUListHeadIndex;
}

CFontTextureCache::~CFontTextureCache( void )
{
}

bool CFontTextureCache::CacheEntryLessFunc( const CFontTextureCache::cacheentry_t &lhs, const CFontTextureCache::cacheentry_t &rhs )
{
	if ( lhs.font < rhs.font )
		return true;
	if ( lhs.font > rhs.font )
		return false;
	return lhs.wch < rhs.wch;
}

bool CFontTextureCache::GetTextureForChar( vgui2::HFont font, wchar_t wch, int *textureID, float *texCoords )
{
	cacheentry_t cacheitem = { font, wch };
	HCacheEntry cacheHandle = m_CharCache.Find( cacheitem );
	if ( m_CharCache.IsValidIndex( cacheHandle ) )
	{
		int page = m_CharCache[cacheHandle].page;
		*textureID = m_PageList[page].textureID;
		memcpy( texCoords, m_CharCache[cacheHandle].texCoords, sizeof( cacheitem.texCoords ) );
		return true;
	}

	CLinuxFont *winFont = FontManager().GetFontForChar( font, wch );
	if ( !winFont )
		return false;

	int fontTall = winFont->GetHeight();
	int a, b, c;
	winFont->GetCharABCWidths( wch, a, b, c );
	int fontWide = b;
	if ( winFont->GetUnderlined() )
		fontWide += a + c;

	int page, drawX, drawY, twide, ttall;
	if ( !AllocatePageForChar( fontWide, fontTall, page, drawX, drawY, twide, ttall ) )
		return false;
	char *rgba = (char *)HLSDK_ALLOCA( 4 * fontTall * fontWide );
	memset( rgba, 0, 4 * fontTall * fontWide );
	winFont->GetCharRGBA( wch, 0, 0, fontWide, fontTall, (unsigned char *)rgba );

	staticSurface->DrawSetTexture( m_PageList[page].textureID );
	staticSurface->DrawSetSubTextureRGBA( m_PageList[page].textureID, drawX, drawY,
		(const unsigned char *)rgba, fontWide, fontTall );

	cacheitem.page = page;
	cacheitem.texCoords[0] = (float)drawX / twide;
	cacheitem.texCoords[1] = (float)drawY / ttall;
	cacheitem.texCoords[2] = (float)( drawX + fontWide ) / twide;
	cacheitem.texCoords[3] = (float)( drawY + fontTall ) / ttall;
	m_CharCache.Insert( cacheitem );
	*textureID = m_PageList[page].textureID;
	memcpy( texCoords, cacheitem.texCoords, sizeof( cacheitem.texCoords ) );
	return true;
}

bool CFontTextureCache::AllocatePageForChar( int charWide, int charTall, int &pageIndex, int &drawX, int &drawY, int &twide, int &ttall )
{
	pageIndex = m_PageList.Count() - 1;
	int powerOfTwoFontHeight = 16;
	int i;
	for ( i = 4; powerOfTwoFontHeight < charTall && i < 32; ++i )
		powerOfTwoFontHeight = 1 << i;

	if ( powerOfTwoFontHeight > 256 )
		return false;

	if ( pageIndex >= 0 && m_PageList[pageIndex].fontHeight == powerOfTwoFontHeight &&
		( m_PageList[pageIndex].nextY + powerOfTwoFontHeight < m_PageList[pageIndex].tall ||
		m_PageList[pageIndex].nextX + charWide < m_PageList[pageIndex].wide ) )
	{
		// The current page has room in this row or the next.
	}
	else
	{
		pageIndex = m_PageList.AddToTail();
		m_PageList[pageIndex].textureID = staticSurface->CreateNewTextureID( false );
		m_PageList[pageIndex].fontHeight = powerOfTwoFontHeight;
		m_PageList[pageIndex].wide = 256;
		m_PageList[pageIndex].tall = 256;
		m_PageList[pageIndex].nextX = 0;
		m_PageList[pageIndex].nextY = 0;
		unsigned char rgba[256 * 256 * 4];
		memset( rgba, 0, sizeof( rgba ) );
		staticSurface->DrawSetTextureRGBAWithAlphaChannel( m_PageList[pageIndex].textureID, rgba,
			m_PageList[pageIndex].wide, m_PageList[pageIndex].tall, 0, true );
	}
	if ( m_PageList[pageIndex].nextX + charWide >= m_PageList[pageIndex].tall )
	{
		m_PageList[pageIndex].nextX = 0;
		m_PageList[pageIndex].nextY += m_PageList[pageIndex].fontHeight;
	}
	drawX = m_PageList[pageIndex].nextX;
	drawY = m_PageList[pageIndex].nextY;
	twide = m_PageList[pageIndex].wide;
	ttall = m_PageList[pageIndex].tall;
	m_PageList[pageIndex].nextX += charWide;
	return true;
}
