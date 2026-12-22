#ifndef HLTV_COMMON_H
#define HLTV_COMMON_H
#ifdef _WIN32
#pragma once
#endif

#include "archtypes.h"
#include "mem.h"

extern char com_token[1024];
int COM_BuildNumber();
char *COM_TimeString();
char *COM_SkipPath( char *pathname );
void COM_FileBase( char *in, char *out );
void COM_UngetToken();
char *COM_Parse( char *data );
char *COM_VarArgs( char *format, ... );
unsigned char COM_Nibble( char c );
void COM_HexConvert( const char *pszInput, int nInputLength, unsigned char *pOutput );
char *COM_BinPrintf( unsigned char *buf, int nLen );
char *COM_FormatTime( float seconds );
void COM_RemoveEvilChars( char *string );
int COM_FileNameCmp( const char *file1, const char *file2 );
bool COM_IsWhiteSpace( char space );
void COM_TrimSpace( const char *source, char *dest );
void COM_UnpackRGB( int &r, int &g, int &b, uint32 ulRGB );
unsigned int COM_PackRGB( int r, int g, int b );
char *COM_FileExtension( char *in );
char *COM_LastFileExtension( char *in );
void COM_DefaultExtension( char *path, char *extension );

#endif // HLTV_COMMON_H
