#ifndef GAMEUI_LOGOFILE_H
#define GAMEUI_LOGOFILE_H
#ifdef _WIN32
#pragma once
#endif

#include "common.h"

typedef unsigned int COLORREF;

int fgetLittleShort( unsigned char **p );
int fgetLittleLong( unsigned char **p );
unsigned char AveragePixels( int count );
int GrabMip( LPBITMAPINFO lpbmi, unsigned char *lump_p, char *lumpname, COLORREF crf, int *width, int *height );
bool UpdateLogoWAD( void *phdib, int r, int g, int b );
int GrabMipFromTGA( unsigned char *byteimage, unsigned char *lump_p, char *lumpname, COLORREF crf, int width, int height );
bool LoadTGA( const char *szFilename, byte *buffer, int bufferSize, int *width, int *height, int errFail );
bool UpdateLogoWADFromTGA( const char *tga );

#endif // GAMEUI_LOGOFILE_H
