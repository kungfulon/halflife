#include "../common/compiler.h"
#include "LogoFile.h"
#include "UtlBuffer.h"
#include "FileSystem.h"
#include "vgui_controls/Controls.h"
#include <stdlib.h>
#include <string.h>
#include HLSDK_ALLOCA_HEADER
#include <stdio.h>

using namespace vgui2;

typedef struct
{
	char identification[4];
	int numlumps;
	int infotableofs;
} wadinfo_t;

typedef struct
{
	int filepos, disksize, size;
	char type, compression, pad1, pad2;
	char name[16];
} lumpinfo_t;

typedef struct
{
	char name[16];
	unsigned int width, height, offsets[4];
} miptex_t;

typedef struct _TargaHeader
{
	unsigned char id_length, colormap_type, image_type;
	unsigned short colormap_index, colormap_length;
	unsigned char colormap_size;
	unsigned short x_origin, y_origin, width, height;
	unsigned char pixel_size, attributes;
} TargaHeader;

unsigned char pixdata[256];
float linearpalette[256][3];
float d_red, d_green, d_blue;
int colors_used;
int color_used[256];
float maxdistortion;
unsigned char palLogo[768];
TargaHeader targa_header;

int fgetLittleShort( unsigned char **p )
{
	byte b1 = *(*p)++;
	byte b2 = *(*p)++;
	return (short)( b1 + ( b2 << 8 ) );
}

int fgetLittleLong( unsigned char **p )
{
	byte b1 = *(*p)++;
	byte b2 = *(*p)++;
	byte b3 = *(*p)++;
	byte b4 = *(*p)++;
	return b1 + ( b2 << 8 ) + ( b3 << 16 ) + ( b4 << 24 );
}

unsigned char AveragePixels( int count ) { return pixdata[0]; }

int GrabMip( LPBITMAPINFO lpbmi, unsigned char *lump_p, char *lumpname, COLORREF crf, int *width, int *height )
{
	int x, y, xl, yl, xh, yh, w, h;
	unsigned char *screen_p, *source;
	miptex_t *qtex;
	int miplevel, mipstep;
	int xx, yy;
	int count;
	int byteimagewidth, byteimageheight;
	unsigned char *byteimage;
	unsigned char *lump_start = lump_p;
	byteimagewidth = lpbmi->bmiHeader.biWidth;
	byteimageheight = lpbmi->bmiHeader.biHeight;
	*width = byteimagewidth;
	*height = byteimageheight;
	xl = yl = 0;
	xh = byteimagewidth;
	yh = byteimageheight;
	w = xh - xl;
	h = yh - yl;
	if ( ( w & 15 ) || ( h & 15 ) ) return 0;
	qtex = (miptex_t *)lump_p;
	qtex->width = w;
	qtex->height = h;
	strcpy( qtex->name, lumpname );
	lump_p = (unsigned char *)&qtex->offsets[4];
	source = lump_p;
	qtex->offsets[0] = lump_p - lump_start;
	byteimage = (unsigned char *)&lpbmi->bmiColors[256];
	screen_p = byteimage + ( byteimageheight - 1 - yl ) * byteimagewidth + xl;
	for ( y = 0; y < h; ++y )
	{
		for ( x = 0; x < w; ++x ) *lump_p++ = *screen_p++;
		screen_p -= byteimagewidth + w;
	}

	int i;
	for ( i = 0; i < 256; ++i )
	{
		for ( int j = 0; j < 3; ++j )
		{
			float f = palLogo[i * 3 + j] / 255.0;
			linearpalette[i][j] = f;
		}
	}
	maxdistortion = 0.0f;
	colors_used = 256;
	for ( i = 0; i < 256; ++i ) color_used[i] = 1;
	for ( miplevel = 1; miplevel < 4; ++miplevel )
	{
		d_red = d_green = d_blue = 0.0f;
		qtex->offsets[miplevel] = lump_p - lump_start;
		mipstep = 1 << miplevel;
		for ( y = 0; y < h; y += mipstep )
		{
			for ( x = 0; x < w; x += mipstep )
			{
				count = 0;
				for ( yy = 0; yy < mipstep; ++yy )
					for ( xx = 0; xx < mipstep; ++xx )
					{
						pixdata[count++] = source[( y + yy ) * w + x + xx];
					}
				*lump_p++ = AveragePixels( count );
			}
		}
	}
	*(unsigned short *)lump_p = 256;
	lump_p += 2;
	memcpy( lump_p, palLogo, 765 );
	lump_p += 765;
	*lump_p++ = crf;
	*lump_p++ = crf >> 8;
	*lump_p++ = crf >> 16;
	return lump_p - lump_start;
}

bool UpdateLogoWAD( void *phdib, int r, int g, int b )
{
	char logoname[32];
	char *pszName;
	sprintf( logoname, "LOGO" );
	pszName = logoname;
	// Pack the three palette bytes in WAD order.
	COLORREF crf = (byte)r | ( (byte)g << 8 ) | ( (byte)b << 16 );
	// The inferred name check folds away for the fixed name above.
	if ( !pszName[0] || !phdib )
		return false;

	// GrabMip writes to a separate, zero-filled buffer.
	unsigned char *buf = (unsigned char *)calloc( 20480, 1 );
	if ( !buf )
		return false;

	// Assemble the WAD in memory.
	CUtlBuffer buffer( 0, 20480, false );

	int width, height;

	int length = GrabMip( (LPBITMAPINFO)phdib, buf, pszName, crf, &width, &height );
	if ( !length )
	{
		return false; // The original leaves buf allocated on this path.
	}

	bool sizevalid = false;

	if ( width == height )
	{
		if ( width == 16 ||
			 width == 32 ||
			 width == 64 )
		{
			sizevalid = true;
		}
	}

	if ( !sizevalid )
	{
		free( buf );
		return false;
	}

	while ( length & 3 )
		++length;

	// Fill in the directory offset after writing the lump.
	wadinfo_t header;
	header.identification[0] = 'W';
	header.identification[1] = 'A';
	header.identification[2] = 'D';
	header.identification[3] = '3';
	header.numlumps = 1;
	header.infotableofs = 0;

	buffer.Put( &header, sizeof( header ) );

	// The only lump starts immediately after the header.
	lumpinfo_t info;
	memset( &info, 0, sizeof( info ) );
	strcpy( info.name, logoname );
	info.filepos = sizeof( header );
	info.size = info.disksize = length;
	info.type = 64;

	// Include the alignment padding in both sizes.
	// The zero-filled buffer supplies the extra bytes.
	buffer.Put( buf, length );

	// The directory follows the aligned lump.
	buffer.Put( &info, sizeof( info ) );

	int savepos = buffer.TellPut();

	buffer.SeekPut( CUtlBuffer::SEEK_HEAD, 0 );

	header.infotableofs = length + sizeof( header );

	buffer.Put( &header, sizeof( header ) );

	buffer.SeekPut( CUtlBuffer::SEEK_HEAD, savepos );

	// A failed open still returns success in the original.
	FileHandle_t file;
	file = filesystem()->Open( "tempdecal.wad", "wb", "GAMECONFIG" );
	if ( file )
	{
		filesystem()->Write( buffer.Base(), buffer.TellPut(), file );
		filesystem()->Close( file );
	}

	free( buf );
	return true;
}

int GrabMipFromTGA( unsigned char *byteimage, unsigned char *lump_p, char *lumpname, COLORREF crf, int width, int height )
{
	int x, y, xl, yl, xh, yh, w, h;
	unsigned char *source;
	miptex_t *qtex;
	int miplevel, mipstep;
	int xx, yy;
	int count;
	int byteimagewidth, byteimageheight;
	unsigned char *lump_start = lump_p;
	byteimagewidth = width;
	byteimageheight = height;
	xl = yl = 0;
	xh = byteimagewidth;
	yh = byteimageheight;
	w = xh - xl;
	h = yh - yl;
	if ( ( w & 15 ) || ( h & 15 ) ) return 0;
	qtex = (miptex_t *)lump_p;
	qtex->width = w;
	qtex->height = h;
	strcpy( qtex->name, lumpname );
	lump_p = (unsigned char *)&qtex->offsets[4];
	source = lump_p;
	qtex->offsets[0] = lump_p - lump_start;
	unsigned char *screen_p = byteimage;
	for ( y = yl; y < yh; ++y )
	{
		for ( x = 0; x < w; ++x )
		{
			if ( (byte)crf )
				*lump_p = (int)( screen_p[0] * ( 255.0f / screen_p[3] ) );
			else if ( (byte)( (short)crf >> 8 ) )
				*lump_p = (int)( screen_p[1] * ( 255.0f / screen_p[3] ) );
			else if ( (byte)( crf >> 16 ) )
				*lump_p = (int)( screen_p[2] * ( 255.0f / screen_p[3] ) );
			++lump_p;
			screen_p += 4;
		}
	}

	int i;
	for ( i = 0; i < 256; ++i )
	{
		for ( int j = 0; j < 3; ++j )
		{
			float f = palLogo[i * 3 + j] / 255.0;
			linearpalette[i][j] = f;
		}
	}
	maxdistortion = 0.0f;
	colors_used = 256;
	for ( i = 0; i < 256; ++i ) color_used[i] = 1;
	for ( miplevel = 1; miplevel < 4; ++miplevel )
	{
		d_red = d_green = d_blue = 0.0f;
		qtex->offsets[miplevel] = lump_p - lump_start;
		mipstep = 1 << miplevel;
		for ( y = 0; y < h; y += mipstep )
		{
			for ( x = 0; x < w; x += mipstep )
			{
				count = 0;
				for ( yy = 0; yy < mipstep; ++yy )
					for ( xx = 0; xx < mipstep; ++xx )
					{
						pixdata[count++] = source[( y + yy ) * w + x + xx];
					}
				*lump_p++ = AveragePixels( count );
			}
		}
	}
	*(unsigned short *)lump_p = 256;
	lump_p += 2;
	memcpy( lump_p, palLogo, 765 );
	lump_p += 765;
	*lump_p++ = crf;
	*lump_p++ = crf >> 8;
	*lump_p++ = crf >> 16;
	return lump_p - lump_start;
}

bool LoadTGA( const char *szFilename, byte *buffer, int bufferSize, int *width, int *height, int errFail )
{
	int columns;
	int rows;
	int numPixels;
	byte *pixbuf;
	byte *targa_rgba = buffer;
	int row;
	int column;
	unsigned char *tgafile_mem_buffer;
	unsigned char *p;
	FileHandle_t f;
	int fileLen;
	f = filesystem()->Open( szFilename, "rb", NULL );
	fileLen = filesystem()->Size( f );
	tgafile_mem_buffer = (unsigned char *)HLSDK_ALLOCA( fileLen );
	filesystem()->Read( tgafile_mem_buffer, fileLen, f );
	filesystem()->Close( f );
	if ( width ) *width = 0;
	if ( height ) *height = 0;
	p = tgafile_mem_buffer;
	targa_header.id_length = *p++;
	targa_header.colormap_type = *p++;
	targa_header.image_type = *p++;
	targa_header.colormap_index = fgetLittleShort( &p );
	targa_header.colormap_length = fgetLittleShort( &p );
	targa_header.colormap_size = *p++;
	targa_header.x_origin = fgetLittleShort( &p );
	targa_header.y_origin = fgetLittleShort( &p );
	targa_header.width = fgetLittleShort( &p );
	targa_header.height = fgetLittleShort( &p );
	targa_header.pixel_size = *p++;
	targa_header.attributes = *p++;
	if ( targa_header.image_type != 2 && targa_header.image_type != 10 ) return false;
	if ( targa_header.colormap_type || ( targa_header.pixel_size != 24 && targa_header.pixel_size != 32 ) ) return false;
	columns = targa_header.width;
	rows = targa_header.height;
	numPixels = columns * rows;
	if ( width ) *width = columns;
	if ( height ) *height = targa_header.height;
	// The original conditional tests the product and checks only three or four bytes.
	if ( ( numPixels * ( targa_header.pixel_size == 24 ) ? 3 : 4 ) > bufferSize ) return false;
	if ( targa_header.id_length != 0 )
		p += targa_header.id_length;
	if ( targa_header.image_type == 2 )
	{
		unsigned char red, green, blue, alphabyte;
		for ( row = rows - 1; row >= 0; --row )
		{
			pixbuf = targa_rgba + row * columns * 4;
			for ( column = 0; column < columns; ++column )
			{
				switch ( targa_header.pixel_size )
				{
				case 24:
					blue = *p++;
					green = *p++;
					red = *p++;
					*pixbuf++ = red;
					*pixbuf++ = green;
					*pixbuf++ = blue;
					*pixbuf++ = 255;
					break;
				case 32:
					blue = *p++;
					green = *p++;
					red = *p++;
					alphabyte = *p++;
					*pixbuf++ = red;
					*pixbuf++ = green;
					*pixbuf++ = blue;
					*pixbuf++ = alphabyte;
					break;
				}
			}
		}
	}
	else if ( targa_header.image_type == 10 )
	{
		unsigned char red, green, blue, alphabyte, packetHeader, packetSize, j;
		for ( row = rows - 1; row >= 0; --row )
		{
			pixbuf = targa_rgba + row * columns * 4;
			for ( column = 0; column < columns; )
			{
				packetHeader = *p++;
				packetSize = 1 + ( packetHeader & 0x7f );
				if ( packetHeader & 0x80 )
				{
					switch ( targa_header.pixel_size )
					{
					case 24:
						blue = *p++;
						green = *p++;
						red = *p++;
						alphabyte = 255;
						break;
					case 32:
						blue = *p++;
						green = *p++;
						red = *p++;
						alphabyte = *p++;
						break;
					}
					for ( j = 0; j < packetSize; ++j )
					{
						*pixbuf++ = red;
						*pixbuf++ = green;
						*pixbuf++ = blue;
						*pixbuf++ = alphabyte;
						++column;
						if ( column == columns )
						{
							column = 0;
							if ( row > 0 ) --row;
							else goto breakOut;
							pixbuf = targa_rgba + row * columns * 4;
						}
					}
				}
				else
				{
					for ( j = 0; j < packetSize; ++j )
					{
						switch ( targa_header.pixel_size )
						{
						case 24:
							blue = *p++;
							green = *p++;
							red = *p++;
							*pixbuf++ = red;
							*pixbuf++ = green;
							*pixbuf++ = blue;
							*pixbuf++ = 255;
							break;
						case 32:
							blue = *p++;
							green = *p++;
							red = *p++;
							alphabyte = *p++;
							*pixbuf++ = red;
							*pixbuf++ = green;
							*pixbuf++ = blue;
							*pixbuf++ = alphabyte;
							break;
						}
						++column;
						if ( column == columns )
						{
							column = 0;
							if ( row > 0 ) --row;
							else goto breakOut;
							pixbuf = targa_rgba + row * columns * 4;
						}
					}
				}
			}
		breakOut:;
		}
	}
	if ( width ) *width = targa_header.width;
	if ( height ) *height = targa_header.height;
	return true;
}

bool UpdateLogoWADFromTGA( const char *tga )
{
	char logoname[32];
	strcpy( logoname, "LOGO" );
	COLORREF r = 0xFF;
	COLORREF g = 0xFF00;
	COLORREF b = 0xFF0000;
	CUtlBuffer sourceBuffer( 0, 20480, false );
	int width, height;
	if ( !LoadTGA( tga, (byte *)sourceBuffer.Base(), sourceBuffer.Size(), &width, &height, 0 ) ) return false;
	CUtlBuffer rBuffer( 0, 20480, false ), gBuffer( 0, 20480, false ), bBuffer( 0, 20480, false );
	memset( rBuffer.Base(), 0, rBuffer.Size() );
	memset( gBuffer.Base(), 0, gBuffer.Size() );
	memset( bBuffer.Base(), 0, bBuffer.Size() );
	int length_r = GrabMipFromTGA( (byte *)sourceBuffer.Base(), (byte *)rBuffer.Base(), logoname, r, width, height );
	while ( length_r & 3 ) ++length_r;
	int length_g = GrabMipFromTGA( (byte *)sourceBuffer.Base(), (byte *)gBuffer.Base(), logoname, g, width, height );
	while ( length_g & 3 ) ++length_g;
	int length_b = GrabMipFromTGA( (byte *)sourceBuffer.Base(), (byte *)bBuffer.Base(), logoname, b, width, height );
	while ( length_b & 3 ) ++length_b;
	if ( !length_r || !length_g || !length_b ) return false;
	if ( width != height ) return false;
	if ( width != 16 && width != 32 && width != 64 ) return false;
	wadinfo_t header;
	header.identification[0] = 'W';
	header.identification[1] = 'A';
	header.identification[2] = 'D';
	header.identification[3] = '3';
	header.numlumps = 1;
	header.infotableofs = length_r + length_g + length_b + sizeof( header );
	CUtlBuffer buffer( 0, 20480, false );
	buffer.Put( &header, sizeof( header ) );
	buffer.Put( rBuffer.Base(), length_r );
	// The original writes the red mip buffer for all three channels.
	buffer.Put( rBuffer.Base(), length_g );
	buffer.Put( rBuffer.Base(), length_b );
	lumpinfo_t info;
	memset( &info, 0, sizeof( info ) );
	strcpy( info.name, logoname );
	info.filepos = sizeof( header );
	info.size = info.disksize = length_r;
	info.type = 64;
	buffer.Put( &info, sizeof( info ) );
	info.size = info.disksize = length_b;
	info.filepos = sizeof( header ) + length_g + length_r;
	FileHandle_t file = filesystem()->Open( "tempdecal.wad", "wb", "GAMECONFIG" );
	if ( file )
	{
		filesystem()->Write( buffer.Base(), buffer.TellPut(), file );
		filesystem()->Close( file );
	}
	return true;
}
