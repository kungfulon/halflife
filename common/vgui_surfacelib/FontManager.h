#ifndef FONTMANAGER_H
#define FONTMANAGER_H

#include "vgui/VGUI.h"
#include "FontAmalgam.h"

class CFontManager
{
public:
	CFontManager();
	~CFontManager();
	void SetLanguage(const char *);
	void ClearAllFonts();
	vgui2::HFont CreateFont();
	bool AddGlyphSetToFont(vgui2::HFont, const char *, int, int, int, int, int);
	vgui2::HFont GetFontByName(const char *);
	void GetCharABCwide(vgui2::HFont, int, int &, int &, int &);
	int GetFontTall(vgui2::HFont);
	int GetFontAscent(vgui2::HFont, wchar_t);
	int GetCharacterWidth(vgui2::HFont, int);
	bool GetFontUnderlined(vgui2::HFont);
	void GetTextSize(vgui2::HFont, const wchar_t *, int &, int &);
	int GetFontBlur(vgui2::HFont);
	bool IsAdditive(vgui2::HFont);
	CLinuxFont *GetFontForChar(vgui2::HFont, wchar_t);
	FT_Library GetFontLibraryHandle() { return m_Library; }

private:
	bool IsFontForeignLanguageCapable(const char *);
	CLinuxFont *CreateOrFindWin32Font(const char *, int, int, int, int, int);
	const char *GetFallbackFontName(const char *);
	const char *GetForeignFallbackFontName();

	CUtlVector<CFontAmalgam> m_FontAmalgams;
	CUtlVector<CLinuxFont*> m_Win32Fonts;
	char m_szLanguage[64];
	FT_Library m_Library;
};

static_assert( sizeof( CFontManager ) == 108, "CFontManager ABI" );

CFontManager &FontManager( void );
const char *GetReplacementFont( const char *windowsFontName );

#endif // FONTMANAGER_H
