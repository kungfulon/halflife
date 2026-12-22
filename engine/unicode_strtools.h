#ifndef UNICODE_STRTOOLS_H
#define UNICODE_STRTOOLS_H

#include "const.h"

#if defined( _MSC_VER ) || defined( WIN32 )
typedef wchar_t	uchar16;
typedef unsigned int uchar32;
#else
typedef unsigned short uchar16;
typedef wchar_t uchar32;
#endif

extern "C"
{
	int Q_strlen( const char *str );
	qboolean Q_UnicodeValidate( const char *pUTF8 );
	int Q_UnicodeLength( const char *pUTF8 );
	char *Q_UnicodeAdvance( char *pUTF8, int nChars );
	qboolean Q_StripUnprintableAndSpace( char *pch );
	qboolean V_UTF8ToUChar32( const char *pUTF8_, uchar32 *uValueOut );
	int Q_UnicodeRepair( char *pUTF8 );
}

#endif
