
#ifndef VGUI_LINUX_H
#define VGUI_LINUX_H

#include <VGUI.h>
#include <string.h>
#include <utlrbtree.h>
#include "vfontdata.h"

namespace vgui
{

class SurfacePlat
{
public:
	int bitmapSize[2];
	int restoreInfo[4];
	bool isFullscreen;
	int fullscreenInfo[3];
};

class BaseFontPlat
{
public:
	virtual ~BaseFontPlat() {}
	virtual bool equals( const char *name, int tall, int wide, float rotation, int weight, bool italic, bool underline,
	    bool strikeout, bool symbol ) = 0;
	virtual void getCharRGBA( int ch, int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, uchar *rgba ) = 0;
	virtual void getCharABCwide( int ch, int &a, int &b, int &c ) = 0;
	virtual int getTall() = 0;
	virtual int getWide() = 0;
	virtual void drawSetTextFont( SurfacePlat *plat ) = 0;
};

class FontPlat : public BaseFontPlat
{
public:
	FontPlat( const char *name, int tall, int wide, float rotation, int weight, bool italic, bool underline,
	    bool strikeout, bool symbol );
	virtual ~FontPlat();
	virtual bool equals( const char *name, int tall, int wide, float rotation, int weight, bool italic, bool underline,
	    bool strikeout, bool symbol );
	virtual void getCharRGBA( int ch, int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, uchar *rgba );
	virtual void getCharABCwide( int ch, int &a, int &b, int &c );
	virtual int getTall();
	virtual int getWide()
	{
		return m_iMaxCharWidth;
	}
	virtual void drawSetTextFont( SurfacePlat *plat );

	int bufSize[2];
	uchar *buf;

	VFontData m_BitmapFont;
	bool m_bBitmapFont;

protected:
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

	struct abc_t
	{
		short b;
		char a;
		char c;
	};
	struct abc_cache_t
	{
		wchar_t wch;
		abc_t abc;
	};
	CUtlRBTree<abc_cache_t, unsigned short> m_ExtendedABCWidthsCache;

	int m_iScanLines;
	int m_iBlur;
	float *m_pGaussianDistribution;

	struct font_name_entry
	{
		font_name_entry() : m_OSSpecificName( null ), m_cbOSSpecificName( 0 ), m_pchFriendlyName( null ) {}
		char *m_OSSpecificName;
		uint8 m_cbOSSpecificName;
		char *m_pchFriendlyName;
		bool operator<( const font_name_entry &rhs ) const
		{
			return stricmp( rhs.m_pchFriendlyName, m_pchFriendlyName ) > 0;
		}
	};

	static CUtlRBTree<font_name_entry> m_FriendlyNameCache;
	static bool ms_bSetFriendlyNameCacheLessFunc;
	static void CreateFontList();
	static bool ExtendedABCWidthsCacheLessFunc( const abc_cache_t &lhs, const abc_cache_t &rhs );
	static bool FontLessFunc( font_name_entry &lhs, font_name_entry &rhs );
};

class FontPlat_Bitmap : public BaseFontPlat
{
public:
	static FontPlat_Bitmap *Create( const char *name, FileImageStream *pStream );
	virtual ~FontPlat_Bitmap();
	virtual bool equals( const char *name, int tall, int wide, float rotation, int weight, bool italic, bool underline,
	    bool strikeout, bool symbol );
	virtual void getCharRGBA( int ch, int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, uchar *rgba );
	virtual void getCharABCwide( int ch, int &a, int &b, int &c );
	virtual int getTall();
	virtual int getWide()
	{
		return m_FontData.m_BitmapCharWidth;
	}
	virtual void drawSetTextFont( SurfacePlat *plat );

private:
	FontPlat_Bitmap();
	VFontData m_FontData;
	char *m_pName;
};
} // namespace vgui

#endif
