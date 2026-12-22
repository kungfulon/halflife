#include "fileimage.h"
#include "vgui_internal.h"
#include <string.h>

using namespace vgui2;

#pragma pack( push, 1 )
struct TGAFileHeader
{
	unsigned char m_IDLength;
	unsigned char m_ColorMapType;
	unsigned char m_ImageType;
	unsigned short m_CMapStart;
	unsigned short m_CMapLength;
	unsigned char m_CMapDepth;
	unsigned short m_XOffset;
	unsigned short m_YOffset;
	unsigned short m_Width;
	unsigned short m_Height;
	unsigned char m_PixelDepth;
	unsigned char m_ImageDescriptor;
};
#pragma pack( pop )

FileImageStream_Memory::FileImageStream_Memory( void *pData, int dataLen )
{
	m_pData = (unsigned char *)pData;
	m_CurPos = 0;
	m_bError = false;
	m_DataLen = dataLen;
}

void FileImageStream_Memory::Read( void *pData, int len )
{
	unsigned char *pOut = (unsigned char *)pData;
	int i;

	for ( i = 0; i < len; i++ )
	{
		if ( m_CurPos < m_DataLen )
		{
			pOut[i] = m_pData[m_CurPos];
			m_CurPos++;
		}
		else
		{
			pOut[i] = 0;
			m_bError = true;
		}
	}
}

bool FileImageStream_Memory::ErrorStatus()
{
	bool ret = m_bError;
	m_bError = false;
	return ret;
}

static void WriteRun( unsigned char *pColor, FileHandle_t fp, int runLength )
{
	unsigned char runCount;

	runCount = ( runLength - 1 ) | 0x80;
	g_pFileSystem->Write( &runCount, 1, fp );
	g_pFileSystem->Write( pColor, 4, fp );
}

bool Load32BitTGA( FileImageStream *fp, FileImage *pImage )
{
	TGAFileHeader hdr;
	char dummyChar;
	int i, x, y;
	long color;
	int runLength, curOut;
	unsigned char *pLine;
	unsigned char packetHeader;

	pImage->Term();

	fp->Read( &hdr, sizeof( hdr ) );
	if ( hdr.m_PixelDepth != 32 || hdr.m_ImageType != 10 )
		return false;

	for ( i = 0; i < hdr.m_IDLength; i++ )
		fp->Read( &dummyChar, 1 );

	pImage->m_Width = hdr.m_Width;
	pImage->m_Height = hdr.m_Height;
	pImage->m_pData = new unsigned char[pImage->m_Width * pImage->m_Height * 4];
	if ( !pImage->m_pData )
		return false;

	// Runs are stored bottom up and must stay within one scan line.
	for ( y = pImage->m_Height - 1; y >= 0; y-- )
	{
		pLine = pImage->m_pData + y * pImage->m_Width * 4;
		curOut = 0;
		while ( curOut < pImage->m_Width )
		{
			fp->Read( &packetHeader, 1 );

			runLength = ( packetHeader & ~0x80 ) + 1;
			if ( ( curOut += runLength ) > pImage->m_Width )
				return false;

			if ( packetHeader & 0x80 )
			{
				fp->Read( &color, 4 );
				for ( x = 0; x < runLength; x++ )
				{
					*(long *)pLine = color;
					pLine += 4;
				}
			}
			else
			{
				for ( x = 0; x < runLength; x++ )
				{
					fp->Read( &color, 4 );
					*(long *)pLine = color;
					pLine += 4;
				}
			}
		}
	}

	return true;
}

void Save32BitTGA( FileHandle_t fp, FileImage *pImage )
{
	TGAFileHeader hdr;
	int y, runStart, x;
	unsigned char *pLine;

	memset( &hdr, 0, sizeof( hdr ) );
	hdr.m_PixelDepth = 32;
	hdr.m_ImageType = 10;
	hdr.m_Width = pImage->m_Width;
	hdr.m_Height = pImage->m_Height;

	g_pFileSystem->Write( &hdr, sizeof( hdr ), fp );

	for ( y = pImage->m_Height - 1; y >= 0; y-- )
	{
		pLine = pImage->m_pData + y * pImage->m_Width * 4;
		runStart = 0;
		for ( x = 0; x < pImage->m_Width; x++ )
		{
			if ( x - runStart >= 128 || *(long *)&pLine[runStart * 4] != *(long *)&pLine[x * 4] )
			{
				WriteRun( pLine + runStart * 4, fp, x - runStart );
				runStart = x;
			}
		}

		if ( x - runStart > 0 )
			WriteRun( pLine + runStart * 4, fp, x - runStart );
	}
}
