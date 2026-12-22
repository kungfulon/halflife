#ifndef FONTAMALGAM_H
#define FONTAMALGAM_H

#include "UtlVector.h"
#include "linuxfont.h"

class CFontAmalgam
{
public:
	CFontAmalgam();
	~CFontAmalgam();
	const char *Name();
	void SetName(const char *);
	void AddFont(CLinuxFont *, int, int);
	CLinuxFont *GetFontForChar(int);
	int GetFontHeight();
	int GetFontBlur();
	bool IsAdditive();
	int GetFontMaxWidth();
	int GetFlags(int);
	const char *GetFontName(int);
	int GetCount();
	bool GetUnderlined();
	void RemoveAll();

private:
	struct TFontRange
	{
		int lowRange;
		int highRange;
		CLinuxFont *font;
	};

	CUtlVector<TFontRange> m_Fonts;
	char m_szName[32];
	int m_iMaxWidth;
	int m_iMaxHeight;
};

static_assert( sizeof( CFontAmalgam ) == 60, "CFontAmalgam ABI" );

#endif // FONTAMALGAM_H
