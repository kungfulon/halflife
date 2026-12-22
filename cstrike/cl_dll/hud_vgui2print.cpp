#include "hud.h"
#include "cl_util.h"

#include <wchar.h>
#include <wctype.h>
#include "vgui/ILocalize.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui_controls/Controls.h"

int CHudVGUI2Print::Init(void)
{
	gHUD.AddHudElem(this);
	m_iFlags |= HUD_ACTIVE;
	m_hudfont = 0;
	return 1;
}

int CHudVGUI2Print::VidInit(void)
{
	m_flVGUI2StringTime = 0;
	vgui2::IScheme *pScheme = vgui2::scheme()->GetIScheme(vgui2::scheme()->GetDefaultScheme());
	m_hudfont = pScheme->GetFont("EngineFont", true);
	return 1;
}

int CHudVGUI2Print::DrawVGUI2String(char *charMsg, int x, int y, float r, float g, float b)
{
	wchar_t *msg = vgui2::localize()->Find(charMsg);
	if (!msg)
	{
		wchar_t buf[512];
		vgui2::localize()->ConvertANSIToUnicode(charMsg, buf, sizeof buf);
		return DrawVGUI2String(buf, x, y, r, g, b);
	}

	return DrawVGUI2String(msg, x, y, r, g, b);
}

int CHudVGUI2Print::DrawVGUI2String(wchar_t *msg, int x, int y, float r, float g, float b)
{
	if (!m_hudfont)
		return 0;

	int i = 0;
	int iOriginalX = x;
	int iTotalLines = 1;
	int iCurrentLine = 0;
	int w1, w2, w3;
	bool bHorzCenter = false;
	if (x == -1)
		bHorzCenter = true;
	int len;
	wchar_t *strTemp = msg;

	while (*strTemp)
	{
		if (*strTemp == L'\r')
			++iTotalLines;
		++strTemp;
	}

	if (y == -1)
	{
		int fontheight = vgui2::surface()->GetFontTall(m_hudfont);
		y = (ScreenHeight - fontheight) / 2;
	}

	while (iCurrentLine < iTotalLines)
	{
		wchar_t line[1024];
		int iWidth = 0;
		int iHeight = 0;
		int iTempCount = 0;
		int j;

		while (msg[i] && msg[i] != L'\r')
		{
			if (msg[i] != L'\n')
				line[iTempCount++] = msg[i];
			++i;
		}
		line[iTempCount] = 0;

		GetStringSize(line, &iWidth, &iHeight);
		if (bHorzCenter)
			x = ScreenWidth * 0.5f - iWidth * 0.5f;
		else
			x = iOriginalX;

		len = iTempCount;
		gEngfuncs.pfnDrawSetTextColor(0, 0, 0);
		int shadow_x = x;
		for (j = 0; j < len; ++j)
		{
			gEngfuncs.pfnVGUI2DrawCharacter(shadow_x + 0.1, y + 0.1, line[j], m_hudfont);
			vgui2::surface()->GetCharABCwide(m_hudfont, line[j], w1, w2, w3);
			shadow_x += w1 + w2 + w3;
		}

		gEngfuncs.pfnDrawSetTextColor(r, g, b);
		for (j = 0; j < len; ++j)
		{
			gEngfuncs.pfnVGUI2DrawCharacter(x, y, line[j], m_hudfont);
			vgui2::surface()->GetCharABCwide(m_hudfont, line[j], w1, w2, w3);
			x += w1 + w2 + w3;
		}

		++iCurrentLine;
		y += iHeight;
		++i;
	}

	return x;
}

int CHudVGUI2Print::DrawVGUI2StringReverse(char *charMsg, int x, int y, float r, float g, float b)
{
	wchar_t *msg = vgui2::localize()->Find(charMsg);
	if (!msg)
	{
		wchar_t buf[512];
		vgui2::localize()->ConvertANSIToUnicode(charMsg, buf, sizeof buf);
		return DrawVGUI2StringReverse(buf, x, y, r, g, b);
	}

	return DrawVGUI2StringReverse(msg, x, y, r, g, b);
}

int CHudVGUI2Print::DrawVGUI2StringReverse(wchar_t *msg, int x, int y, float r, float g, float b)
{
	if (!m_hudfont)
		return 0;

	int len = wcslen(msg);
	if (y == -1)
	{
		int fontheight = vgui2::surface()->GetFontTall(m_hudfont);
		y = (ScreenHeight - fontheight) / 2;
	}

	gEngfuncs.pfnDrawSetTextColor(r, g, b);
	int w1, w2, w3;
	for (int i = len - 1; i >= 0; --i)
	{
		vgui2::surface()->GetCharABCwide(m_hudfont, msg[i], w1, w2, w3);
		x -= w1 + w2 + w3;
		gEngfuncs.pfnVGUI2DrawCharacter(x, y, msg[i], m_hudfont);
	}
	return x;
}

void CHudVGUI2Print::VGUI2LocalizeArg(char *pSrc, wchar_t *pDest, int unicodeBufferSizeInBytes)
{
	wchar_t *temp;
	if (!pSrc || !pDest)
		return;

	if (pSrc[0] == '#')
	{
		temp = vgui2::localize()->Find(pSrc);
		if (temp)
		{
			int iCount = unicodeBufferSizeInBytes / sizeof(wchar_t) - 1;
			wcsncpy(pDest, temp, iCount);
			pDest[iCount] = 0;
		}
		else
			vgui2::localize()->ConvertANSIToUnicode(pSrc, pDest, unicodeBufferSizeInBytes);
	}
	else
		vgui2::localize()->ConvertANSIToUnicode(pSrc, pDest, unicodeBufferSizeInBytes);
}

void CHudVGUI2Print::VGUI2HudPrintArgs(char *charMsg, char *sstr1, char *sstr2, char *sstr3, char *sstr4,
	int x, int y, float r, float g, float b)
{
	wchar_t *msg = vgui2::localize()->Find(charMsg);
	wchar_t wstr1[64], wstr2[64], wstr3[64], wstr4[64];

	VGUI2LocalizeArg(sstr1, wstr1, sizeof wstr1);
	VGUI2LocalizeArg(sstr2, wstr2, sizeof wstr2);
	VGUI2LocalizeArg(sstr3, wstr3, sizeof wstr3);
	VGUI2LocalizeArg(sstr4, wstr4, sizeof wstr4);

	m_iX = x;
	m_iY = y;
	m_fR = r;
	m_fG = g;
	m_fB = b;

	float flCenterTime = CVAR_GET_FLOAT("scr_centertime");
	if (flCenterTime < 0)
		flCenterTime = 2;
	m_flVGUI2StringTime = gEngfuncs.GetClientTime() + flCenterTime;

	if (msg)
	{
		vgui2::localize()->ConstructString(m_wCharBuf, sizeof m_wCharBuf, msg, 4, wstr1, wstr2, wstr3, wstr4);
	}
	else
	{
		wchar_t out[2048];
		vgui2::localize()->ConvertANSIToUnicode(charMsg, out, sizeof out);

		for (wchar_t *wsz = out; *wsz; ++wsz)
		{
			if (*wsz == L'%')
			{
				if (towlower(wsz[1]) == L's')
				{
					wsz[1] = L'S';
				}
				// The single-digit path passes the comparison result to towlower.
				else if (wsz[1] == L'.' && (wsz[2] >= L'0' && wsz[2] <= L'9') &&
					towlower(wsz[3] == L's'))
				{
					wsz[3] = L'S';
				}
				else if (wsz[1] == L'.' && (wsz[2] >= L'0' && wsz[2] <= L'9') &&
					(wsz[3] >= L'0' && wsz[3] <= L'9') &&
					towlower(wsz[4]) == L's')
				{
					wsz[4] = L'S';
				}
			}
		}

		swprintf(m_wCharBuf, sizeof m_wCharBuf / sizeof(wchar_t), out, wstr1, wstr2, wstr3, wstr4);
	}
}

void CHudVGUI2Print::VGUI2HudPrint(char *charMsg, int x, int y, float r, float g, float b)
{
	wchar_t *msg = vgui2::localize()->Find(charMsg);
	if (msg)
	{
		int iCount = sizeof m_wCharBuf / sizeof(wchar_t) - 1;
		wcsncpy(m_wCharBuf, msg, iCount);
		m_wCharBuf[iCount] = 0;
		m_iX = x;
		m_iY = y;
		m_fR = r;
		m_fG = g;
		m_fB = b;
		m_flVGUI2StringTime = gEngfuncs.GetClientTime() + 4;
	}
}

int CHudVGUI2Print::Draw(float flTime)
{
	if (m_flVGUI2StringTime > gEngfuncs.GetClientTime())
		DrawVGUI2String(m_wCharBuf, m_iX, m_iY, m_fR, m_fG, m_fB);
	return 1;
}

int CHudVGUI2Print::GetHudFontHeight(void)
{
	if (!m_hudfont)
		return 0;
	return vgui2::surface()->GetFontTall(m_hudfont);
}

void CHudVGUI2Print::GetStringSize(const wchar_t *string, int *width, int *height)
{
	if (width)
		*width = 0;
	if (height)
		*height = 0;
	if (!m_hudfont)
		return;

	int len = wcslen(string);
	int a, b, c;
	for (int i = 0; i < len && width; ++i)
	{
		vgui2::surface()->GetCharABCwide(m_hudfont, string[i], a, b, c);
		*width += a + b + c;
	}
	if (height)
		*height = vgui2::surface()->GetFontTall(m_hudfont);
}
