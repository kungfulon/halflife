#ifndef LINUXFONT_H
#define LINUXFONT_H

#include <ft2build.h>
#include FT_FREETYPE_H
#include <string.h>
#include "utlrbtree.h"

typedef struct __GLXcontextRec *GLXContext;

class CLinuxFont
{
public:
	CLinuxFont();
	~CLinuxFont();
	bool Create(const char *, int, int, int, int, int);
	void GetCharRGBA(int, int, int, int, int, unsigned char *);
	bool IsEqualTo(const char *, int, int, int, int, int);
	bool IsValid();
	void GetCharABCWidths(int, int &, int &, int &);
	void *SetAsActiveFont(GLXContext);
	int GetHeight();
	int GetAscent();
	int GetMaxCharWidth();
	int GetFlags();
	int GetBlur() { return m_iBlur; }
	bool GetUnderlined() { return m_bUnderlined; }
	bool IsAdditive() { return m_bAdditive; }
	const char *GetName() { return m_szName; }
	int GetWeight() { return m_iWeight; }
	bool HasChar(wchar_t);

private:
	struct abc_t
	{
		short int b;
		char a;
		char c;
	};

	struct abc_cache_t
	{
		wchar_t wch;
		abc_t abc;
	};

	struct font_name_entry
	{
		char *m_pchFile;
		char *m_pchFriendlyName;
		font_name_entry() : m_pchFile( NULL ), m_pchFriendlyName( NULL ) {}
		bool operator<( const font_name_entry &rhs ) const
		{
			return stricmp( rhs.m_pchFriendlyName, m_pchFriendlyName ) > 0;
		}
	};

	void ApplyScanlineEffectToTexture(int, int, int, int, unsigned char *);
	void ApplyGaussianBlurToTexture(int, int, int, int, unsigned char *);
	void ApplyDropShadowToTexture(int, int, int, int, int, int, unsigned char *);
	void ApplyOutlineToTexture(int, int, int, int, int, int, unsigned char *);
	void ApplyRotaryEffectToTexture(int, int, int, int, unsigned char *);
	static void GetBlurValueForPixel(unsigned char *, int, float *, int, int, int, int, unsigned char *);
	bool FindFontDataFile(const char *, int, int, int, int, int, char *, int);
	static bool ExtendedABCWidthsCacheLessFunc(const abc_cache_t &, const abc_cache_t &);
	static bool FontEntryLess(const font_name_entry &, const font_name_entry &);

	char m_szName[32];
	int m_iTall;
	int m_iWeight;
	int m_iFlags;
	bool m_bAntiAliased;
	bool m_bRotary;
	bool m_bAdditive;
	int m_iDropShadowOffset;
	bool m_bUnderlined;
	int m_iOutlineSize;
	int m_iHeight;
	int m_iMaxCharWidth;
	int m_iAscent;
	CUtlRBTree<abc_cache_t, unsigned short> m_ExtendedABCWidthsCache;
	int m_rgiBitmapSize[2];
	unsigned char *m_pBuf;
	int m_iScanLines;
	int m_iBlur;
	float *m_pGaussianDistribution;
	FT_Face face;
	int m_iFxpHeight;
	static CUtlRBTree<font_name_entry> m_FriendlyNameCache;
	static bool ms_bSetFriendlyNameCacheLessFunc;
};

static_assert( sizeof( CLinuxFont ) == 128, "CLinuxFont ABI" );

#endif // LINUXFONT_H
