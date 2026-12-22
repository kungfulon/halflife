#ifndef FONTTEXTURECACHE_H
#define FONTTEXTURECACHE_H

#include "vgui/VGUI.h"
#include "utlrbtree.h"
#include "UtlVector.h"

class CFontTextureCache
{
public:
	CFontTextureCache();
	~CFontTextureCache();
	bool GetTextureForChar(vgui2::HFont, wchar_t, int *, float *);

private:
	typedef unsigned short HCacheEntry;

	struct cacheentry_t
	{
		vgui2::HFont font;
		wchar_t wch;
		short int page;
		float texCoords[4];
		HCacheEntry nextEntry;
		HCacheEntry prevEntry;
	};

	struct page_t
	{
		short int textureID;
		short int fontHeight;
		short int wide;
		short int tall;
		short int nextX;
		short int nextY;
	};

	bool AllocatePageForChar(int, int, int &, int &, int &, int &, int &);
	static bool CacheEntryLessFunc(const cacheentry_t &, const cacheentry_t &);

	CUtlRBTree<cacheentry_t, unsigned short> m_CharCache;
	CUtlVector<page_t> m_PageList;
	HCacheEntry m_LRUListHeadIndex;
};

static_assert( sizeof( CFontTextureCache ) == 48, "CFontTextureCache ABI" );

#endif // FONTTEXTURECACHE_H
