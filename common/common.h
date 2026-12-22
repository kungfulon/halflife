#ifndef HLREV_COMMON_H
#define HLREV_COMMON_H
#ifdef _WIN32
#pragma once
#endif

#include "archtypes.h"

typedef unsigned char BYTE;
typedef unsigned char byte;
typedef short WORD;
typedef unsigned int DWORD;
typedef int32 LONG;

#pragma pack( push, 2 )
typedef struct tagBITMAPFILEHEADER
{
	WORD bfType;
	DWORD bfSize;
	WORD bfReserved1;
	WORD bfReserved2;
	DWORD bfOffBits;
} BITMAPFILEHEADER;
#pragma pack( pop )

typedef struct tagBITMAPINFOHEADER
{
	DWORD biSize;
	LONG biWidth;
	LONG biHeight;
	WORD biPlanes;
	WORD biBitCount;
	DWORD biCompression;
	DWORD biSizeImage;
	LONG biXPelsPerMeter;
	LONG biYPelsPerMeter;
	DWORD biClrUsed;
	DWORD biClrImportant;
} BITMAPINFOHEADER;

typedef struct tagRGBQUAD
{
	BYTE rgbBlue;
	BYTE rgbGreen;
	BYTE rgbRed;
	BYTE rgbReserved;
} RGBQUAD;

typedef struct
{
	BITMAPINFOHEADER bmiHeader;
	RGBQUAD bmiColors[1];
} BITMAPINFO;

typedef BITMAPINFO *LPBITMAPINFO;

#endif // HLREV_COMMON_H
