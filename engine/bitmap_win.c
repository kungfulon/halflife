#include "quakedef.h"
#include "common.h"
#include "port.h"
#include "filesystem_internal.h"
#include <stdint.h>

void *Hunk_AllocName( int size, char *name );

void LoadBMP8( FileHandle_t hFile, byte **pPalette, int *nPalette, byte **pImage, int *nWidth, int *nHeight )
{
	int i, rc;
	BITMAPFILEHEADER bmfh;
	BITMAPINFOHEADER bmih;
	RGBQUAD rgrgbPalette[256];
	ULONG cbBmpBits;
	BYTE *pbBmpBits;
	byte *pb;
	ULONG cbPalBytes, biTrueWidth, biNumPixels;

	*pImage = NULL;
	*pPalette = NULL;
	if ( nWidth )
		*nWidth = 0;
	if ( nHeight )
		*nHeight = 0;

	rc = FS_Read( &bmfh, sizeof( bmfh ), 1, hFile );
	if ( rc != sizeof( bmfh ) )
		goto GetOut;
	if ( bmfh.bfReserved1 || bmfh.bfReserved2 )
		goto GetOut;
	if ( bmfh.bfSize > FS_Size( hFile ) )
		goto GetOut;
	rc = FS_Read( &bmih, sizeof( bmih ), 1, hFile );
	if ( rc != sizeof( bmih ) )
		goto GetOut;
	if ( bmih.biSize != sizeof( bmih ) || bmih.biPlanes != 1 )
		goto GetOut;
	if ( bmih.biBitCount != 8 )
		goto GetOut;
	if ( bmih.biCompression )
		goto GetOut;
	if ( bmih.biWidth <= 0 || bmih.biHeight <= 0 )
		goto GetOut;

	if ( !bmih.biClrUsed )
		bmih.biClrUsed = 256;
	if ( bmih.biClrUsed > 256 )
		goto GetOut;
	cbPalBytes = bmih.biClrUsed * sizeof( RGBQUAD );
	rc = FS_Read( rgrgbPalette, cbPalBytes, 1, hFile );
	if ( rc != cbPalBytes )
		goto GetOut;

	cbBmpBits = bmfh.bfSize - FS_Tell( hFile );
	biTrueWidth = (bmih.biWidth + 3) & ~3;
	biNumPixels = biTrueWidth * bmih.biHeight;
	if ( biNumPixels < biTrueWidth || biNumPixels < bmih.biHeight || cbBmpBits < biNumPixels )
		goto GetOut;

	*pPalette = malloc( 256 * 3 );
	if ( !*pPalette )
		goto GetOut;
	pb = *pPalette;
	Q_memset( pb, 0, 256 * 3 );
	for ( i = 0; i < (int)bmih.biClrUsed; i++ )
	{
		*pb++ = rgrgbPalette[i].rgbRed;
		*pb++ = rgrgbPalette[i].rgbGreen;
		*pb++ = rgrgbPalette[i].rgbBlue;
	}

	pb = Mem_Malloc( cbBmpBits );
	if ( !pb || FS_Read( pb, cbBmpBits, 1, hFile ) != cbBmpBits )
	{
		free( *pPalette );
		*pPalette = NULL;
		if ( pb )
			Mem_Free( pb );
		goto GetOut;
	}

	pbBmpBits = Mem_Malloc( cbBmpBits );
	*pImage = pbBmpBits;
	pb += biTrueWidth * (bmih.biHeight - 1);
	for ( i = 0; i < bmih.biHeight; i++ )
	{
		memmove( pbBmpBits + i * biTrueWidth, pb, biTrueWidth );
		// The last step passes the start of the buffer. Subtract as an integer.
		pb = (byte *)((uintptr_t)pb - biTrueWidth);
	}
	Mem_Free( (void *)((uintptr_t)pb + biTrueWidth) );
	if ( nWidth )
		*nWidth = bmih.biWidth;
	if ( nHeight )
		*nHeight = bmih.biHeight;

	GetOut:
	if ( hFile )
		FS_Close( hFile );
}

byte *LoadBMP16( FileHandle_t fin, qboolean is15bit )
{
	BITMAPFILEHEADER bmfh;
	BITMAPINFOHEADER bmih;
	byte *pImage16 = NULL;

	// The 16-bit loader uses item counts for the two headers. FS_Read returns
	// bytes in this engine, so a normal complete header takes the early exit.
	if ( FS_Read( &bmfh, sizeof( bmfh ), 1, fin ) != 1 )
		goto GetOut;
	if ( bmfh.bfType != 0x4d42 || bmfh.bfReserved1 || bmfh.bfReserved2 )
		goto GetOut;
	if ( FS_Read( &bmih, sizeof( bmih ), 1, fin ) != 1 )
		goto GetOut;
	if ( bmih.biSize < sizeof( bmih ) || bmih.biPlanes != 1 || bmih.biCompression )
		goto GetOut;
	if ( bmih.biBitCount == 16 )
	{
		FS_Seek( fin, 0, (FileSystemSeek_t)bmfh.bfOffBits );
		pImage16 = Hunk_AllocName( bmih.biSizeImage, "SKYBOX" );
		if ( !pImage16 || FS_Read( pImage16, bmih.biSizeImage, 1, fin ) != bmih.biSizeImage )
			pImage16 = NULL;
	}
	else if ( bmih.biBitCount == 8 )
	{
		int nPalette = bmih.biClrUsed ? bmih.biClrUsed : 256;
		RGBQUAD *pPalette = Mem_Malloc( nPalette * sizeof( RGBQUAD ) );
		if ( !pPalette )
			goto GetOut;
		if ( FS_Read( pPalette, nPalette * sizeof( RGBQUAD ), 1, fin ) == (int)(nPalette * sizeof( RGBQUAD )) )
		{
			int nImage8 = bmih.biSizeImage;
			byte *pImage8 = Mem_Malloc( nImage8 );
			FS_Seek( fin, 0, (FileSystemSeek_t)bmfh.bfOffBits );
			if ( !pImage8 )
				goto GetOut;
			if ( FS_Read( pImage8, nImage8, 1, fin ) == nImage8 )
			{
				int SizeOfRow8 = ((bmih.biWidth + 3) / 4) * 4;
				int SizeOfRow16 = (bmih.biWidth * 2 + 3) & ~3;
				int TrueHeight = bmih.biHeight;
				if ( TrueHeight < 0 )
					TrueHeight = -TrueHeight;
				int nImage16 = TrueHeight * SizeOfRow16;
				pImage16 = Hunk_AllocName( nImage16, "SKYBOX" );
				if ( !pImage16 )
					goto GetOut;
				if ( is15bit )
				{
					if ( bmih.biHeight > 0 )
					{
						byte *row16 = pImage16;
						byte *row8 = pImage8 + nImage8 - SizeOfRow8;
						int nRows = TrueHeight;
						while ( nRows-- )
						{
							unsigned short *p16 = (unsigned short *)row16;
							byte *p8 = row8;
							int nPixels = bmih.biWidth;
							while ( nPixels-- )
							{
								short r, g, b;
								r = pPalette[*p8].rgbRed |= pPalette[*p8].rgbRed >> 6;
								g = pPalette[*p8].rgbGreen |= pPalette[*p8].rgbGreen >> 6;
								b = pPalette[*p8].rgbBlue |= pPalette[*p8].rgbBlue >> 6;
								*p16 = ((r << 7) & 0x7c00) | ((g << 2) & 0x3e0) | (b >> 3);
								p16++;
								p8++;
							}
							row16 += SizeOfRow16;
							row8 -= SizeOfRow8;
						}
					}
					else
					{
						byte *row16 = pImage16;
						byte *row8 = pImage8;
						int nRows = TrueHeight;
						while ( nRows-- )
						{
							unsigned short *p16 = (unsigned short *)row16;
							byte *p8 = row8;
							int nPixels = bmih.biWidth;
							while ( nPixels-- )
							{
								short r, g, b;
								r = pPalette[*p8].rgbRed |= pPalette[*p8].rgbRed >> 6;
								g = pPalette[*p8].rgbGreen |= pPalette[*p8].rgbGreen >> 6;
								b = pPalette[*p8].rgbBlue |= pPalette[*p8].rgbBlue >> 6;
								*p16 = ((r << 7) & 0x7c00) | ((g << 2) & 0x3e0) | (b >> 3);
								p16++;
								p8++;
							}
							row16 += SizeOfRow16;
							row8 += SizeOfRow8;
						}
					}
				}
				else
				{
					if ( bmih.biHeight > 0 )
					{
						byte *row16 = pImage16;
						byte *row8 = pImage8 + nImage8 - SizeOfRow8;
						int nRows = TrueHeight;
						while ( nRows-- )
						{
							unsigned short *p16 = (unsigned short *)row16;
							byte *p8 = row8;
							int nPixels = bmih.biWidth;
							while ( nPixels-- )
							{
								short r, g, b;
								r = pPalette[*p8].rgbRed |= pPalette[*p8].rgbRed >> 6;
								g = pPalette[*p8].rgbGreen |= pPalette[*p8].rgbGreen >> 6;
								b = pPalette[*p8].rgbBlue |= pPalette[*p8].rgbBlue >> 6;
								*p16 = ((r << 8) & 0xf800) | ((g << 3) & 0x7e0) | (b >> 3);
								p16++;
								p8++;
							}
							row16 += SizeOfRow16;
							row8 -= SizeOfRow8;
						}
					}
					else
					{
						byte *row16 = pImage16;
						byte *row8 = pImage8;
						int nRows = TrueHeight;
						while ( nRows-- )
						{
							unsigned short *p16 = (unsigned short *)row16;
							byte *p8 = row8;
							int nPixels = bmih.biWidth;
							while ( nPixels-- )
							{
								short r, g, b;
								r = pPalette[*p8].rgbRed |= pPalette[*p8].rgbRed >> 6;
								g = pPalette[*p8].rgbGreen |= pPalette[*p8].rgbGreen >> 6;
								b = pPalette[*p8].rgbBlue |= pPalette[*p8].rgbBlue >> 6;
								*p16 = ((r << 8) & 0xf800) | ((g << 3) & 0x7e0) | (b >> 3);
								p16++;
								p8++;
							}
							row16 += SizeOfRow16;
							row8 += SizeOfRow8;
						}
					}
				}
			}
			else
			{
				Mem_Free( pImage8 );
				Mem_Free( pPalette );
			}
		}
	}
	GetOut:
	FS_Close( fin );
	return pImage16;
}
