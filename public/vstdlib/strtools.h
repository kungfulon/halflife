#ifndef VSTDLIB_STRTOOLS_H
#define VSTDLIB_STRTOOLS_H
#ifdef _WIN32
#pragma once
#endif

#include "vstdlib.h"
#include <stdarg.h>
#include <sys/types.h>
#include <ctype.h>
#include <wchar.h>

#include "../../common/stricmp.h"
#include <string.h>

template <class T> class CUtlMemory;
template <class T, class A = CUtlMemory<T>> class CUtlVector;

inline void Q_memmove( void *dest, const void *src, int count )
{
	memmove( dest, src, count );
}

inline int Q_strlen( const char *str )
{
	return strlen( str );
}

inline int Q_strcmp( const char *s1, const char *s2 )
{
	return strcmp( s1, s2 );
}

inline int Q_stricmp( const char *s1, const char *s2 )
{
	return stricmp( s1, s2 );
}

inline char *_strupr( char *start )
{
	for ( char *p = start; p && *p; ++p )
		*p = toupper( *p );
	return start;
}
inline char *_strlwr( char *start )
{
	for ( char *p = start; p && *p; ++p )
		*p = tolower( *p );
	return start;
}
inline int Q_wcslen( const wchar_t *pwch )
{
	return wcslen( pwch );
}
VSTDLIB_INTERFACE void _Q_memset( const char *file, int line, void *dest, int fill, int count );
VSTDLIB_INTERFACE void _Q_memcpy( const char *file, int line, void *dest, const void *src, int count );
VSTDLIB_INTERFACE void _Q_memmove( const char *file, int line, void *dest, const void *src, int count );
VSTDLIB_INTERFACE int _Q_memcmp( const char *file, int line, const void *m1, const void *m2, int count );
VSTDLIB_INTERFACE int _Q_strlen( const char *file, int line, const char *str );
VSTDLIB_INTERFACE int _Q_wcslen( const char *file, int line, const wchar_t *pwch );
VSTDLIB_INTERFACE char *_Q_strrchr( const char *file, int line, const char *s, char c );
VSTDLIB_INTERFACE int _Q_strcmp( const char *file, int line, const char *s1, const char *s2 );
VSTDLIB_INTERFACE int _Q_wcscmp( const char *file, int line, const wchar_t *s1, const wchar_t *s2 );
VSTDLIB_INTERFACE int _Q_stricmp( const char *file, int line, const char *s1, const char *s2 );
VSTDLIB_INTERFACE char *_Q_strstr( const char *file, int line, const char *s1, const char *search );
VSTDLIB_INTERFACE char *_Q_strupr( const char *file, int line, char *start );
VSTDLIB_INTERFACE char *_Q_strlower( const char *file, int line, char *start );
VSTDLIB_INTERFACE void Q_strcat( char *dest, const char *src, int cchDest );
VSTDLIB_INTERFACE void Q_wcscat( wchar_t *dest, const wchar_t *src, int cchDest );
VSTDLIB_INTERFACE int Q_strncmp( const char *s1, const char *s2, int count );
VSTDLIB_INTERFACE int Q_strncasecmp( const char *s1, const char *s2, int n );
VSTDLIB_INTERFACE int Q_strcasecmp( const char *s1, const char *s2 );
VSTDLIB_INTERFACE int Q_strnicmp( const char *s1, const char *s2, int n );
VSTDLIB_INTERFACE int Q_atoi( const char *str );
VSTDLIB_INTERFACE float Q_atof( const char *str, char **end = NULL );
VSTDLIB_CLASS const char *Q_stristr( const char *pStr, const char *pSearch );
VSTDLIB_INTERFACE char *Q_stristr( char *pStr, const char *pSearch );
VSTDLIB_INTERFACE const char *Q_strnistr( const char *pStr, const char *pSearch, int n );
VSTDLIB_INTERFACE const char *Q_strnchr( const char *pStr, char c, int n );
VSTDLIB_INTERFACE int Q_strnlen( const char *str, int count );
VSTDLIB_INTERFACE void Q_strncpy( char *pDest, const char *pSrc, int maxLen );
VSTDLIB_INTERFACE void Q_wcsncpy( wchar_t *pDest, const wchar_t *pSrc, int maxLenInBytes );
VSTDLIB_INTERFACE int Q_snprintf( char *pDest, int maxLen, const char *pFormat, ... );
VSTDLIB_INTERFACE int Q_vsnprintf( char *pDest, int maxLen, const char *pFormat, va_list params );
VSTDLIB_INTERFACE int Q_vsnprintfRet(
    char *pDest, int maxLen, const char *pFormat, va_list params, bool *pbTruncated );
VSTDLIB_INTERFACE char *Q_strncat( char *pDest, const char *pSrc, size_t destBufferSize, int max_chars_to_copy = -1 );
VSTDLIB_INTERFACE char *Q_strnappend( char *pString, char *pDest, const char *pSrc, size_t destBufferSize );
VSTDLIB_INTERFACE char *Q_pretifymem( float value, int digitsafterdecimal = 2, bool usebinaryonek = true );
VSTDLIB_INTERFACE char *Q_pretifynum( int64 value );
VSTDLIB_INTERFACE int Q_UTF8ToUnicode( const char *pUTF8, wchar_t *pwchDest, int cubDestSizeInBytes );
VSTDLIB_INTERFACE int Q_UnicodeToUTF8( const wchar_t *pUnicode, char *pUTF8, int cubDestSizeInBytes );
VSTDLIB_INTERFACE int Q_NormalizeUTF8Old( const char *pchSrc, char *pchDest, int cchDest );
VSTDLIB_INTERFACE int Q_NormalizeUTF8( const char *pchSrc, char *pchDest, int cchDest );
VSTDLIB_INTERFACE bool Q_StripPrecedingAndTrailingWhitespace( char *pch );
VSTDLIB_INTERFACE void Q_hextobinary( const char *in, int numchars, byte *out, int maxoutputbytes );
VSTDLIB_INTERFACE void Q_binarytohex( const byte *in, int inputbytes, char *out, int outsize );
VSTDLIB_INTERFACE void Q_FileBase( const char *in, char *out, int maxlen );
VSTDLIB_INTERFACE void Q_StripTrailingSlash( char *ppath );
VSTDLIB_INTERFACE void Q_StripExtension( const char *in, char *out, int outSize );
VSTDLIB_INTERFACE void Q_DefaultExtension( char *path, const char *extension, int pathStringLength );
VSTDLIB_INTERFACE void Q_SetExtension( char *path, const char *extension, int pathStringLength );
VSTDLIB_INTERFACE void Q_StripFilename( char *path );
VSTDLIB_INTERFACE void Q_FixSlashes( char *pname, char separator );
VSTDLIB_INTERFACE void Q_CopyAndFixSlashes( const char *psrc, char *pdst, uint uOutSize, char separator );
VSTDLIB_INTERFACE bool Q_StripLastDir( char *dirName, int maxlen );
VSTDLIB_INTERFACE const char *Q_UnqualifiedFileName( const char *in );
VSTDLIB_INTERFACE void Q_ComposeFileName( const char *path, const char *filename, char *dest, int destSize );
VSTDLIB_INTERFACE bool Q_ExtractFilePath( const char *path, char *dest, int destSize );
VSTDLIB_INTERFACE void Q_ExtractFileExtension( const char *path, char *dest, int destSize );
VSTDLIB_INTERFACE const char *Q_GetFileExtension( const char *path );
VSTDLIB_INTERFACE bool Q_RemoveDotSlashes( char *pFilename );
VSTDLIB_INTERFACE void Q_ReplaceBadFilenameCharacters(
    const char *pchFileName, char cReplacementCharacter, char *pchOut, int ccMax );
VSTDLIB_INTERFACE void Q_AppendSlash( char *pStr, int strSize );
VSTDLIB_INTERFACE void Q_MakeAbsolutePath( char *pOut, int outLen, const char *pPath, const char *pStartingDir );
VSTDLIB_INTERFACE bool Q_IsAbsolutePath( const char *pStr );
VSTDLIB_INTERFACE bool Q_StrSubst(
    const char *pIn, const char *pMatch, const char *pReplaceWith, char *pOut, int outLen, bool bCaseSensitive );
VSTDLIB_INTERFACE bool Q_StrSubstInPlace(
    char *pchInOut, int cchInOut, const char *pMatch, const char *pReplaceWith, bool bCaseSensitive );
VSTDLIB_INTERFACE void Q_StrSlice(
    const char *pStr, int firstChar, int lastCharNonInclusive, char *pOut, int outSize );
VSTDLIB_INTERFACE void Q_StrLeft( const char *pStr, int nChars, char *pOut, int outSize );
VSTDLIB_INTERFACE void Q_StrRight( const char *pStr, int nChars, char *pOut, int outSize );
VSTDLIB_INTERFACE int Q_StrTrim( char *pStr );
VSTDLIB_INTERFACE void Q_strtowcs( const char *pString, int nInSize, wchar_t *pWString, int nOutSize );
VSTDLIB_INTERFACE void Q_wcstostr( const wchar_t *pWString, int nInSize, char *pString, int nOutSize );
VSTDLIB_INTERFACE int Q_FormatAndAppend( char *pDest, int maxLen, const char *pFormat, ... );
VSTDLIB_INTERFACE char *Q_FormatAndAppendTail( char *pString, char *pDest, int maxLen, const char *pFormat, ... );
VSTDLIB_INTERFACE bool Q_BasicHtmlEntityEncode( char *pDest, const int nDestSize, const char *pIn, const int nInSize );
VSTDLIB_INTERFACE void Q_SplitString2(
    const char *pString, const char **pSeparators, int nSeparators, CUtlVector<char *> &outStrings );
VSTDLIB_INTERFACE void Q_SplitString( const char *pString, const char *pSeparator, CUtlVector<char *> &outStrings );

#endif // VSTDLIB_STRTOOLS_H
