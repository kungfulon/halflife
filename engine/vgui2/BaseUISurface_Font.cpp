#include <string.h>
#include <limits.h>
#include <math.h>
#include "FileSystem.h"
#include "vgui/Dar.h"
#include "vgui/ILocalize.h"
#include "vgui_controls/Controls.h"
#include "vgui_surfacelib/FontManager.h"
#include "BaseUISurface_Font.h"

template<class T>
inline void vgui2::Dar<T>::SetCount( int count )
{
	if ( count >= 0 && count <= _capacity )
		_count = count;
}

static int staticFontId = 100;
static vgui2::Dar<BaseFontPlat*> staticFontPlatDar;
static int s_iFontCount;

void EngineFont::GetTextSize( const char *text, int &wide, int &tall )
{
	wchar_t wtext[2048];
	vgui2::localize()->ConvertANSIToUnicode( text, wtext, sizeof( wtext ) );
	FontManager().GetTextSize( 0, wtext, wide, tall );
}

int EngineFont::getId( void )
{
	return _id;
}

BaseFontPlat *EngineFont::getPlat( void )
{
	return _plat;
}

class FileImageStream
{
public:
	virtual void Read(void *, int) = 0;
	virtual bool ErrorStatus() = 0;
};

static_assert( sizeof( FileImageStream ) == 4, "FileImageStream ABI" );

class FileImage
{
public:
	FileImage() { Clear(); }
	~FileImage() { Term(); }
	void Term() { delete[] m_pData; Clear(); }
	void Clear() { m_Width = m_Height = 0; m_pData = NULL; }
	int m_Width;
	int m_Height;
	unsigned char *m_pData;
};

static_assert( sizeof( FileImage ) == 12, "FileImage ABI" );

class VFontData
{
public:
	VFontData();
	~VFontData();
	int GetLineWidth() { return m_BitmapCharWidth * 256; }
	int m_CharWidths[256];
	int m_BitmapCharWidth;
	int m_BitmapCharHeight;
	unsigned char *m_pBitmap;
};

static_assert( sizeof( VFontData ) == 1036, "VFontData ABI" );

bool Load32BitTGA( FileImageStream *fp, FileImage *pImage );

VFontData::VFontData( void )
{
	m_BitmapCharWidth = m_BitmapCharHeight = 0;
	m_pBitmap = NULL;
}

VFontData::~VFontData( void )
{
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
	for ( i = 0; i < 256; ++i )
	{
		pInLine = fileImage.m_pData + i * pData->m_BitmapCharWidth * 4;
		pOutLine = pData->m_pBitmap + i * pData->m_BitmapCharWidth;
		rightX = 0;
		for ( y = 0; y < pData->m_BitmapCharHeight; ++y )
		{
			for ( x = 0; x < pData->m_BitmapCharWidth; ++x )
			{
				if ( ((long *)pInLine)[x] )
				{
					pOutLine[x] = 1;
					if ( x > rightX )
						rightX = x;
				}
				else
					pOutLine[x] = 0;
			}
			pInLine += pData->m_BitmapCharWidth * 256 * 4;
			pOutLine += pData->GetLineWidth();
		}
		if ( i == ' ' )
			pData->m_CharWidths[i] = pData->m_BitmapCharWidth / 4;
		else
			pData->m_CharWidths[i] = rightX;
	}
	return true;
}

class FileImageStream_Memory : public FileImageStream
{
private:
	unsigned char *m_pData;
	int m_DataLen;
	int m_CurPos;
	bool m_bError;
public:
	FileImageStream_Memory(void *, int);
	virtual void Read(void *, int);
	virtual bool ErrorStatus();
};

static_assert( sizeof( FileImageStream_Memory ) == 20, "FileImageStream_Memory ABI" );

FileImageStream_Memory::FileImageStream_Memory( void *pData, int dataLen )
{
	m_pData = (unsigned char *)pData;
	m_DataLen = dataLen;
	m_CurPos = 0;
	m_bError = false;
}

void FileImageStream_Memory::Read( void *pData, int len )
{
	unsigned char *pOut = (unsigned char *)pData;
	int i;
	for ( i = 0; i < len; ++i )
	{
		if ( m_CurPos < m_DataLen )
		{
			pOut[i] = m_pData[m_CurPos];
			++m_CurPos;
		}
		else
		{
			pOut[i] = 0;
			m_bError = true;
		}
	}
}

bool FileImageStream_Memory::ErrorStatus( void )
{
	bool ret = m_bError;
	m_bError = false;
	return ret;
}

#pragma pack( push, 1 )
class TGAFileHeader
{
public:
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

static_assert( sizeof( TGAFileHeader ) == 18, "TGA header layout" );

static void WriteRun( unsigned char *pColor, FileHandle_t fp, int runLength )
{
	unsigned char runCount = 0x80 | ( runLength - 1 );
	vgui2::filesystem()->Write( &runCount, 1, fp );
	vgui2::filesystem()->Write( pColor, 4, fp );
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

	for ( i = 0; i < hdr.m_IDLength; ++i )
		fp->Read( &dummyChar, 1 );
	pImage->m_Width = hdr.m_Width;
	pImage->m_Height = hdr.m_Height;
	pImage->m_pData = new unsigned char[pImage->m_Width * pImage->m_Height * 4];
	if ( !pImage->m_pData )
		return false;

	for ( y = pImage->m_Height - 1; y >= 0; --y )
	{
		curOut = 0;
		pLine = pImage->m_pData + pImage->m_Width * y * 4;
		while ( curOut < pImage->m_Width )
		{
			fp->Read( &packetHeader, 1 );
			runLength = ( packetHeader & ~0x80 ) + 1;
			curOut += runLength;
			if ( curOut > pImage->m_Width )
				return false;

			if ( packetHeader & 0x80 )
			{
				fp->Read( &color, 4 );
				for ( x = 0; x < runLength; ++x, pLine += 4 )
					*(long *)pLine = color;
			}
			else
			{
				for ( x = 0; x < runLength; ++x, pLine += 4 )
				{
					fp->Read( &color, 4 );
					*(long *)pLine = color;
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
	hdr.m_Width = pImage->m_Width;
	hdr.m_Height = pImage->m_Height;
	hdr.m_PixelDepth = 32;
	hdr.m_ImageType = 10;
	vgui2::filesystem()->Write( &hdr, sizeof( hdr ), fp );

	for ( y = pImage->m_Height - 1; y >= 0; --y )
	{
		pLine = pImage->m_pData + pImage->m_Width * y * 4;
		runStart = 0;
		for ( x = 0; x < pImage->m_Width; ++x )
		{
			if ( x - runStart >= 128 || *(long *)(pLine + runStart * 4) != *(long *)(pLine + x * 4) )
			{
				WriteRun( pLine + 4 * runStart, fp, x - runStart );
				runStart = x;
			}
		}
		if ( x - runStart > 0 )
		{
			WriteRun( pLine + 4 * runStart, fp, x - runStart );
		}
	}
}

class FontPlat_Bitmap : public BaseFontPlat
{
private:
	VFontData m_FontData;
	char *m_pName;
	int _id;
	FontPlat_Bitmap();
public:
	virtual ~FontPlat_Bitmap();
	static FontPlat_Bitmap *Create(const char *, FileImageStream *, int);
	virtual bool equals(const char *, int, int, float, int, bool, bool, bool, bool);
	virtual void getCharRGBA(int, int, int, int, int, uchar *);
	virtual void GetCharABCwide(int, int &, int &, int &);
	virtual int GetTall();
	virtual int getId();
	virtual void DrawSetTextFont(SurfacePlat *);
};

static_assert( sizeof( FontPlat_Bitmap ) == 1048, "FontPlat_Bitmap ABI" );

class FontPlat : public BaseFontPlat
{
public:
	VFontData m_BitmapFont;
	bool m_bBitmapFont;
protected:
	char *_name;
	int _wide;
	int _tall;
	float _rotation;
	int _weight;
	bool _italic;
	bool _underline;
	bool _strikeout;
	bool _symbol;
	int _id;
public:
	FontPlat(const char *, int, int, float, int, bool, bool, bool, bool, int);
	virtual ~FontPlat();
	virtual bool equals(const char *, int, int, float, int, bool, bool, bool, bool);
	virtual void getCharRGBA(int, int, int, int, int, uchar *);
	virtual void GetCharABCwide(int, int &, int &, int &);
	virtual int GetTall();
	virtual int getId();
	virtual void DrawSetTextFont(SurfacePlat *);
};

static_assert( sizeof( FontPlat ) == 1072, "FontPlat ABI" );

FontPlat::FontPlat( const char *name, int tall, int wide, float rotation, int weight, bool italic, bool underline, bool strikeout, bool symbol, int id )
{
	_name = new char[strlen( name ) + 1];
	strcpy( _name, name );
	_tall = tall;
	_wide = wide;
	_rotation = rotation;
	_weight = weight;
	_italic = italic;
	_underline = underline;
	_strikeout = strikeout;
	_symbol = symbol;
	_id = id;

	// The legacy font backend recorded the angle in tenths of a degree.
	// This renderer discards it. Avoid converting an out-of-range float.
	if ( !( fabsf( rotation ) < INT_MAX / 10 ) )
		rotation = 0;
	int rot = (int)( rotation * 10.0f );
	(void)rot;
}

FontPlat::~FontPlat( void )
{
	delete[] _name;
}

bool FontPlat::equals( const char *name, int tall, int wide, float rotation, int weight, bool italic, bool underline, bool strikeout, bool symbol )
{
	if ( stricmp( name, _name ) )
		return false;
	if ( _tall != tall )
		return false;
	if ( _wide != wide )
		return false;
	if ( _rotation != rotation )
		return false;
	if ( _weight != weight )
		return false;
	if ( _italic != italic )
		return false;
	if ( _underline != underline )
		return false;
	if ( _strikeout != strikeout )
		return false;
	if ( _symbol != symbol )
		return false;
	return true;
}

void FontPlat::getCharRGBA( int ch, int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, uchar *rgba )
{
}

void FontPlat::GetCharABCwide( int ch, int &a, int &b, int &c )
{
}

int FontPlat::GetTall( void )
{
	return 0;
}

int FontPlat::getId( void )
{
	return _id;
}

void FontPlat::DrawSetTextFont( SurfacePlat *Plat )
{
}

FontPlat_Bitmap::FontPlat_Bitmap( void )
{
	m_pName = NULL;
}

FontPlat_Bitmap::~FontPlat_Bitmap( void )
{
	if ( m_pName )
		delete[] m_pName;
}

FontPlat_Bitmap *FontPlat_Bitmap::Create( const char *name, FileImageStream *pStream, int id )
{
	FontPlat_Bitmap *pBitmap = new FontPlat_Bitmap;
	if ( !pBitmap )
		return NULL;
	if ( LoadVFontDataFrom32BitTGA( pStream, &pBitmap->m_FontData ) )
	{
		pBitmap->m_pName = new char[strlen( name ) + 1];
		if ( pBitmap->m_pName )
		{
			strcpy( pBitmap->m_pName, name );
			pBitmap->_id = id;
			return pBitmap;
		}
		else
		{
			delete pBitmap;
			return NULL;
		}
	}
	delete pBitmap;
	return NULL;
}

bool FontPlat_Bitmap::equals( const char *name, int tall, int wide, float rotation, int weight, bool italic, bool underline, bool strikeout, bool symbol )
{
	return !stricmp( name, m_pName );
}

void FontPlat_Bitmap::getCharRGBA( int ch, int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, uchar *rgba )
{
	unsigned char *pSrcPos;
	uchar *pOutPos;
	int x, y, outX, outY;

	if ( ch > 255 )
		ch = 256;
	else if ( ch < 0 )
		ch = 0;

	for ( y = 0; y < m_FontData.m_BitmapCharHeight; ++y )
	{
		pSrcPos = m_FontData.m_pBitmap + y * m_FontData.GetLineWidth() + ch * m_FontData.m_BitmapCharWidth;
		for ( x = 0; x < m_FontData.m_BitmapCharWidth; ++x, pSrcPos++ )
		{
			outX = rgbaX + x;
			outY = rgbaY + y;
			if ( outX < rgbaWide && outY < rgbaTall )
			{
				pOutPos = rgba + ( outY * rgbaWide + outX ) * 4;
				if ( *pSrcPos )
					pOutPos[0] = pOutPos[1] = pOutPos[2] = pOutPos[3] = 255;
				else
					pOutPos[0] = pOutPos[1] = pOutPos[2] = pOutPos[3] = 0;
			}
		}
	}
}

void FontPlat_Bitmap::GetCharABCwide( int ch, int &a, int &b, int &c )
{
	ch = ch < 0 ? 0 : ch;
	ch = ch > 255 ? 255 : ch;
	a = c = 0;
	b = m_FontData.m_CharWidths[ch] + 1;
}

int FontPlat_Bitmap::GetTall( void )
{
	return m_FontData.m_BitmapCharHeight;
}

int FontPlat_Bitmap::getId( void )
{
	return _id;
}

void FontPlat_Bitmap::DrawSetTextFont( SurfacePlat *Plat )
{
}

EngineFont::EngineFont( const char *name, void *pFileData, int fileDataLen, int tall, int wide, float rotation, int weight, bool italic, bool underline, bool strikeout, bool symbol )
{
	Init( name, pFileData, fileDataLen, tall, wide, rotation, weight, italic, underline, strikeout, symbol );
	++s_iFontCount;
}

EngineFont::~EngineFont( void )
{
	delete[] _name;
	if ( --s_iFontCount == 0 )
		Font_Reset();
}

void EngineFont::Init( const char *name, void *pFileData, int fileDataLen, int tall, int wide, float rotation, int weight, bool italic, bool underline, bool strikeout, bool symbol )
{
	_name = new char[strlen( name ) + 1];
	strcpy( _name, name );
	_id = -1;
	FontPlat_Bitmap *pBitmapFont;
	if ( pFileData )
	{
		FileImageStream_Memory memStream( pFileData, fileDataLen );
		_id = staticFontId;
		pBitmapFont = FontPlat_Bitmap::Create( name, &memStream, _id );
		if ( pBitmapFont )
		{
			_plat = pBitmapFont;
			staticFontPlatDar.AddElement( _plat );
			++staticFontId;
		}
		return;
	}
	_plat = NULL;
	for ( int i = 0; i < staticFontPlatDar.GetCount(); ++i )
	{
		if ( staticFontPlatDar[i]->equals( name, tall, wide, rotation, weight, italic, underline, strikeout, symbol ) )
		{
			_plat = staticFontPlatDar[i];
			_id = _plat->getId();
			break;
		}
	}
	if ( !_plat )
	{
		_id = staticFontId++;
		_plat = new FontPlat( name, tall, wide, rotation, weight, italic, underline, strikeout, symbol, _id );
		staticFontPlatDar.AddElement( _plat );
	}
}

void EngineFont::getCharRGBA( int ch, int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, uchar *rgba )
{
	_plat->getCharRGBA( ch, rgbaX, rgbaY, rgbaWide, rgbaTall, rgba );
}

void EngineFont::GetCharABCwide( int ch, int &a, int &b, int &c )
{
	_plat->GetCharABCwide( ch, a, b, c );
}

int EngineFont::GetTall( void )
{
	return _plat->GetTall();
}

void Font_Reset( void )
{
	for ( int i = 0; i < staticFontPlatDar.GetCount(); ++i )
		delete staticFontPlatDar[i];
	staticFontPlatDar.SetCount( 0 );
}
