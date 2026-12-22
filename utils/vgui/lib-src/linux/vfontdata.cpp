#include "vfontdata.h"
#include "fileimage.h"

VFontData::VFontData()
{
	m_BitmapCharHeight = 0;
	m_BitmapCharWidth = 0;
	m_pBitmap = NULL;
}

VFontData::~VFontData()
{
	if ( m_pBitmap )
		delete[] m_pBitmap;
}

bool LoadVFontDataFrom32BitTGA( FileImageStream *fp, VFontData *pData )
{
	FileImage fileImage;
	unsigned char *pInLine, *pOutLine;
	int i, x, y;
	int rightX;
	if ( !Load32BitTGA( fp, &fileImage ) )
		return false;
	pData->m_pBitmap = new unsigned char[fileImage.m_Width * fileImage.m_Height];
	if ( !pData->m_pBitmap )
		return false;
	pData->m_BitmapCharWidth = fileImage.m_Width / 256;
	pData->m_BitmapCharHeight = fileImage.m_Height;
	for ( i = 0; i < 256; i++ )
	{
		pInLine = fileImage.m_pData + i * pData->m_BitmapCharWidth * 4;
		pOutLine = pData->m_pBitmap + i * pData->m_BitmapCharWidth;
		rightX = 0;
		for ( y = 0; y < pData->m_BitmapCharHeight; y++ )
		{
			for ( x = 0; x < pData->m_BitmapCharWidth; x++ )
			{
				if ( *(int *)&pInLine[4 * x] )
				{
					pOutLine[x] = 1;
					if ( x > rightX )
						rightX = x;
				}
				else
				{
					pOutLine[x] = 0;
				}
			}
			pInLine += pData->m_BitmapCharWidth * 256 * 4;
			pOutLine += pData->m_BitmapCharWidth * 256;
		}
		if ( i == ' ' )
			pData->m_CharWidths[i] = pData->m_BitmapCharWidth / 4;
		else
			pData->m_CharWidths[i] = rightX;
	}
	return true;
}
