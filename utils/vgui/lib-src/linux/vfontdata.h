
#ifndef VGUI_VFONTDATA_H
#define VGUI_VFONTDATA_H

class FileImageStream;

class VFontData
{
public:
	VFontData();
	~VFontData();

	int GetLineWidth()
	{
		return m_BitmapCharWidth * 256;
	}

	int m_CharWidths[256];
	int m_BitmapCharWidth;
	int m_BitmapCharHeight;
	unsigned char *m_pBitmap;
};

bool LoadVFontDataFrom32BitTGA( FileImageStream *fp, VFontData *pData );

#endif
