#include "../common/compiler.h"
#include <vstdlib/strtools.h>
#include <tier1/utlvector.h>
#include <vstdlib/stringnormalize.h>
#include <tier0/dbg.h>
#include <tier0/basetypes.h>
#include <algorithm>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <wctype.h>
#include <unistd.h>
#include HLSDK_ALLOCA_HEADER
#include "../common/stricmp.h"

void _Q_memset( const char *file, int line, void *dest, int fill, int count )
{
	_AssertValidWritePtr( dest, count );
	memset( dest, fill, count );
}

void _Q_memcpy( const char *file, int line, void *dest, const void *src, int count )
{
	_AssertValidReadPtr( src, count );
	_AssertValidWritePtr( dest, count );
	memcpy( dest, src, count );
}

void _Q_memmove( const char *file, int line, void *dest, const void *src, int count )
{
	_AssertValidReadPtr( src, count );
	_AssertValidWritePtr( dest, count );
	memmove( dest, src, count );
}

int _Q_memcmp( const char *file, int line, const void *m1, const void *m2, int count )
{
	_AssertValidReadPtr( m1, count );
	_AssertValidReadPtr( m2, count );
	return memcmp( m1, m2, count );
}

int _Q_strlen( const char *file, int line, const char *str )
{
	AssertValidStringPtr( str );
	return strlen( str );
}

int _Q_wcslen( const char *file, int line, const wchar_t *pwch )
{
	return wcslen( pwch );
}

char *_Q_strrchr( const char *file, int line, const char *s, char c )
{
	AssertValidStringPtr( s );
	int len = strlen( s );
	s += len;
	while ( len-- )
		if ( *--s == c )
			return (char *)s;
	return NULL;
}

int _Q_strcmp( const char *file, int line, const char *s1, const char *s2 )
{
	AssertValidStringPtr( s1 );
	AssertValidStringPtr( s2 );
	return strcmp( s1, s2 );
}

int _Q_wcscmp( const char *file, int line, const wchar_t *s1, const wchar_t *s2 )
{
	while ( *s1 == *s2 )
	{
		if ( !*s1 )
			return 0;
		s1++;
		s2++;
	}
	return -1;
}

int _Q_stricmp( const char *file, int line, const char *s1, const char *s2 )
{
	AssertValidStringPtr( s1 );
	AssertValidStringPtr( s2 );
	return stricmp( s1, s2 );
}

char *_Q_strstr( const char *file, int line, const char *s1, const char *search )
{
	AssertValidStringPtr( s1 );
	AssertValidStringPtr( search );
	return (char *)strstr( s1, search );
}

char *_Q_strupr( const char *file, int line, char *start )
{
	AssertValidStringPtr( start );
	return _strupr( start );
}

char *_Q_strlower( const char *file, int line, char *start )
{
	AssertValidStringPtr( start );
	return _strlwr( start );
}

void Q_strcat( char *dest, const char *src, int cchDest )
{
	AssertValidStringPtr( dest );
	AssertValidStringPtr( src );
	Q_strncpy( dest + strlen( dest ), src, cchDest - strlen( dest ) );
}

void Q_wcscat( wchar_t *dest, const wchar_t *src, int cchDest )
{
	Q_wcsncpy( dest + Q_wcslen( dest ), src, cchDest - Q_wcslen( dest ) );
}

int Q_strncmp( const char *s1, const char *s2, int count )
{
	AssertValidStringPtr( s1, count );
	AssertValidStringPtr( s2, count );
	while ( count-- > 0 )
	{
		if ( *s1 != *s2 )
			return *s1 < *s2 ? -1 : 1;
		if ( !*s1 )
			return 0;
		++s1;
		++s2;
	}
	return 0;
}

char *Q_strnlwr( char *s, int count )
{
	AssertValidStringPtr( s, count );
	char *pRet = s;
	if ( !s )
		return pRet;
	while ( count > 0 )
	{
		if ( !*s )
			break;
		*s = tolower( *s );
		++s;
		--count;
	}
	return pRet;
}

int Q_strncasecmp( const char *s1, const char *s2, int n )
{
	AssertValidStringPtr( s1 );
	AssertValidStringPtr( s2 );
	while ( n-- > 0 )
	{
		int c1 = *s1++;
		int c2 = *s2++;
		if ( c1 != c2 )
		{
			if ( c1 >= 'a' && c1 <= 'z' )
				c1 -= 'a' - 'A';
			if ( c2 >= 'a' && c2 <= 'z' )
				c2 -= 'a' - 'A';
			if ( c1 != c2 )
				return c1 < c2 ? -1 : 1;
		}
		if ( !c1 )
			return 0;
	}
	return 0;
}

int Q_strcasecmp( const char *s1, const char *s2 )
{
	AssertValidStringPtr( s1 );
	AssertValidStringPtr( s2 );
	return Q_strncasecmp( s1, s2, 99999 );
}

int Q_strnicmp( const char *s1, const char *s2, int n )
{
	AssertValidStringPtr( s1 );
	AssertValidStringPtr( s2 );
	return Q_strncasecmp( s1, s2, n );
}

int Q_atoi( const char *str )
{
	AssertValidStringPtr( str );
	int val = 0, sign = 1, c;

	if ( *str == '-' )
	{
		sign = -1;
		str++;
	}

	if ( str[0] == '0' && ( str[1] == 'x' || str[1] == 'X' ) )
	{
		str += 2;
		while ( 1 )
		{
			c = *str++;
			if ( c >= '0' && c <= '9' )
				val = ( val << 4 ) + c - '0';
			else if ( c >= 'a' && c <= 'f' )
				val = ( val << 4 ) + c - 'a' + 10;
			else if ( c >= 'A' && c <= 'F' )
				val = ( val << 4 ) + c - 'A' + 10;
			else
				return val * sign;
		}
	}

	if ( *str == '\'' )
		return sign * str[1];

	while ( 1 )
	{
		c = *str++;
		if ( c < '0' || c > '9' )
			return val * sign;
		val = val * 10 + c - '0';
	}
}

float Q_atof( const char *str, char **end )
{
	AssertValidStringPtr( str );
	double val;
	int sign;
	int c;
	int decimal, total;

	if ( *str == '-' )
	{
		sign = -1;
		str++;
	}
	else
		sign = 1;

	val = 0;
	if ( str[0] == '0' && ( str[1] == 'x' || str[1] == 'X' ) )
	{
		str += 2;
		while ( 1 )
		{
			c = *str++;
			if ( c >= '0' && c <= '9' )
				val = val * 16 + c - '0';
			else if ( c >= 'a' && c <= 'f' )
				val = val * 16 + c - 'a' + 10;
			else if ( c >= 'A' && c <= 'F' )
				val = val * 16 + c - 'A' + 10;
			else
				return val * sign;
		}
	}

	if ( *str == '\'' )
		return sign * str[1];

	decimal = -1;
	total = 0;
	while ( 1 )
	{
		c = *str++;
		if ( c == '.' || c == ',' )
		{
			decimal = total;
			continue;
		}
		if ( c < '0' || c > '9' )
			break;
		val = val * 10 + c - '0';
		total++;
	}

	if ( decimal == -1 )
		return val * sign;

	while ( total > decimal )
	{
		val /= 10;
		total--;
	}
	return val * sign;
}

const char *Q_stristr( const char *pStr, const char *pSearch )
{
	AssertValidStringPtr( pStr );
	AssertValidStringPtr( pSearch );
	if ( !pStr || !pSearch )
		return NULL;
	const char *pLetter = pStr;
	while ( *pLetter )
	{
		if ( tolower( (unsigned char)*pLetter ) == tolower( (unsigned char)*pSearch ) )
		{

			const char *pMatch = pLetter + 1;
			const char *pTest = pSearch + 1;
			while ( *pTest )
			{

				if ( !*pMatch )
					return NULL;
				if ( tolower( (unsigned char)*pMatch ) != tolower( (unsigned char)*pTest ) )
					break;
				++pMatch;
				++pTest;
			}
			if ( !*pTest )
				return pLetter;
		}
		++pLetter;
	}
	return NULL;
}

char *Q_stristr( char *pStr, const char *pSearch )
{
	AssertValidStringPtr( pStr );
	AssertValidStringPtr( pSearch );
	return (char *)Q_stristr( (const char *)pStr, pSearch );
}

const char *Q_strnistr( const char *pStr, const char *pSearch, int n )
{
	AssertValidStringPtr( pStr );
	AssertValidStringPtr( pSearch );
	if ( !pStr || !pSearch )
		return NULL;
	const char *pLetter = pStr;
	while ( *pLetter && n > 0 )
	{
		if ( tolower( *pLetter ) == tolower( *pSearch ) )
		{
			int n1 = n - 1;
			const char *pMatch = pLetter + 1;
			const char *pTest = pSearch + 1;
			while ( *pTest )
			{
				if ( n1 == 0 )
					return NULL;
				--n1;
				if ( !*pMatch )
					return NULL;
				if ( tolower( *pMatch ) != tolower( *pTest ) )
					break;
				++pMatch;
				++pTest;
			}
			if ( !*pTest )
				return pLetter;
		}
		++pLetter;
		--n;
	}
	return NULL;
}

const char *Q_strnchr( const char *pStr, char c, int n )
{
	const char *pLetter = pStr;
	const char *pLast = pStr + n;
	for ( ; pLetter < pLast && *pLetter; pLetter++ )
		if ( *pLetter == c )
			return pLetter;
	return NULL;
}

int Q_strnlen( const char *str, int count )
{
	if ( !str || count < 0 )
		return -1;
	const char *pch = str;
	for ( ; pch < str + count; pch++ )
		if ( !*pch )
			return pch - str;
	return -1;
}

void Q_strncpy( char *pDest, const char *pSrc, int maxLen )
{
	AssertValidWritePtr( pDest, maxLen );
	AssertValidStringPtr( pSrc );
	strncpy( pDest, pSrc, maxLen );
	if ( maxLen )
		pDest[maxLen - 1] = 0;
}

void Q_wcsncpy( wchar_t *pDest, const wchar_t *pSrc, int maxLenInBytes )
{
	AssertValidWritePtr( pDest, maxLenInBytes );
	AssertValidReadPtr( pSrc );
	int maxLen = maxLenInBytes / sizeof( wchar_t );
	wcsncpy( pDest, pSrc, maxLen );
	if ( maxLen )
		pDest[maxLen - 1] = 0;
}

int Q_snprintf( char *pDest, int maxLen, const char *pFormat, ... )
{
	_AssertValidWritePtr( pDest, maxLen );
	AssertValidStringPtr( pFormat );
	va_list marker;
	va_start( marker, pFormat );
	int len = vsnprintf( pDest, maxLen, pFormat, marker );
	va_end( marker );
	if ( len < 0 )
	{
		len = maxLen;
		pDest[maxLen - 1] = 0;
	}
	return len;
}

int Q_vsnprintf( char *pDest, int maxLen, const char *pFormat, va_list params )
{
	_AssertValidWritePtr( pDest, maxLen );
	AssertValidStringPtr( pFormat );
	int len = vsnprintf( pDest, maxLen, pFormat, params );
	if ( len < 0 )
	{
		len = maxLen;
		pDest[maxLen - 1] = 0;
	}
	return len;
}

int Q_vsnprintfRet( char *pDest, int maxLen, const char *pFormat, va_list params, bool *pbTruncated )
{
	_AssertValidWritePtr( pDest, maxLen );
	AssertValidStringPtr( pFormat );
	int len = vsnprintf( pDest, maxLen, pFormat, params );
	if ( pbTruncated )
		*pbTruncated = ( len < 0 );
	if ( len < 0 )
	{
		len = maxLen;
		pDest[maxLen - 1] = 0;
	}
	return len;
}

char *Q_strncat( char *pDest, const char *pSrc, size_t destBufferSize, int max_chars_to_copy )
{
	size_t charstocopy;
	AssertValidStringPtr( pDest );
	AssertValidStringPtr( pSrc );
	size_t len = strlen( pDest );
	size_t srclen = strlen( pSrc );
	if ( max_chars_to_copy < 0 )
		charstocopy = srclen;
	else
		charstocopy = std::min( (int)srclen, max_chars_to_copy );
	if ( len + charstocopy >= destBufferSize )
		charstocopy = destBufferSize - 1 - len;
	if ( !charstocopy )
		return pDest;
	char *pOut = strncat( pDest, pSrc, charstocopy );
	pOut[destBufferSize - 1] = 0;
	return pOut;
}

char *Q_strnappend( char *pString, char *pDest, const char *pSrc, size_t destBufferSize )
{
	AssertValidStringPtr( pDest );
	AssertValidStringPtr( pSrc );
	AssertValidStringPtr( pString );
	char *pDestination = pDest;
	while ( *pSrc && pDestination - pString + 1 < (int)destBufferSize )
	{
		*pDestination = *pSrc;
		++pSrc;
		++pDestination;
	}
	*pDestination = 0;
	return pDestination;
}

char *Q_pretifymem( float value, int digitsafterdecimal, bool usebinaryonek )
{
	static char output[8][32];
	static int current;
	float onekb = usebinaryonek ? 1024.f : 1000.f;
	float onemb = onekb * onekb;
	char *out = output[current];
	current = ( current + 1 ) & 7;
	char suffix[8];
	if ( value > onemb )
	{
		value /= onemb;
		Q_snprintf( suffix, sizeof( suffix ), " MB" );
	}
	else if ( value > onekb )
	{
		value /= onekb;
		Q_snprintf( suffix, sizeof( suffix ), " KB" );
	}
	else
		Q_snprintf( suffix, sizeof( suffix ), " bytes" );

	char val[32];
	if ( FloatMakePositive( value - (int)value ) < 0.00001 )
	{
		Q_snprintf( val, sizeof( val ), "%i%s", (int)value, suffix );
	}
	else
	{
		char fmt[32];
		Q_snprintf( fmt, sizeof( fmt ), "%%.%if%s", digitsafterdecimal < 0 ? 0 : digitsafterdecimal, suffix );
		Q_snprintf( val, sizeof( val ), fmt, value );
	}
	char *i = val;
	char *o = out;
	char *dot = strstr( i, "." );
	if ( !dot )
		dot = strstr( i, " " );
	int pos = dot - i;
	pos -= 3;
	while ( *i )
	{
		if ( pos >= 0 )
		{
			if ( !( pos % 3 ) && o != out )
				*o++ = ',';
		}
		--pos;
		*o++ = *i++;
	}
	*o = 0;
	return out;
}

char *Q_pretifynum( int64 value )
{
	const int k_cchEachBuf = 32;
	static char output[8][k_cchEachBuf];
	static int current;
	char *out = output[current];
	current = ( current + 1 ) & 7;
	char szTemp[k_cchEachBuf];
	// The original Linux code uses the Windows conversion verb and trusts its returned length.
	int nLength = Q_snprintf( out, k_cchEachBuf, "%I64d", value );
	int nThree = 0;
	char *pstrDest = szTemp;
	for ( int n = nLength - 1; n >= 0; --n )
	{
		*pstrDest = out[n];
		pstrDest++;
		if ( out[n] != '-' )
		{
			++nThree;
			if ( nThree == 3 && n )
			{
				nThree = 0;
				*pstrDest = ',';
				pstrDest++;
			}
		}
	}
	*pstrDest = 0;
	char *pstrRevDest = out + ( pstrDest - szTemp ) - 1;
	char *pstrRevSource = szTemp;
	pstrRevDest[1] = 0;
	while ( *pstrRevSource )
	{
		*pstrRevDest = *pstrRevSource;
		pstrRevDest--;
		pstrRevSource++;
	}
	return out;
}

int Q_UTF8ToUnicode( const char *pUTF8, wchar_t *pwchDest, int cubDestSizeInBytes )
{
	AssertValidStringPtr( pUTF8 );
	AssertValidWritePtr( pwchDest );
	*pwchDest = 0;
	int cchResult = mbstowcs( pwchDest, pUTF8, cubDestSizeInBytes / sizeof( wchar_t ) );
	pwchDest[cubDestSizeInBytes / sizeof( wchar_t ) - 1] = 0;
	return cchResult;
}

int Q_UnicodeToUTF8( const wchar_t *pUnicode, char *pUTF8, int cubDestSizeInBytes )
{
	AssertValidStringPtr( pUTF8, cubDestSizeInBytes );
	AssertValidReadPtr( pUnicode );
	*pUTF8 = 0;
	int cchResult = wcstombs( pUTF8, pUnicode, cubDestSizeInBytes );
	pUTF8[cubDestSizeInBytes - 1] = 0;
	return cchResult;
}

int Q_NormalizeUTF8Old( const char *pchSrc, char *pchDest, int cchDest )
{
	int cchWritten = 0;
	char *pchDestEnd = pchDest + cchDest - 1;
	while ( *pchSrc && pchDest < pchDestEnd )
	{
		if ( pchSrc[0] == '\xd0' && pchSrc[1] == '\xb5' )
		{
			*pchDest = 'e';
			++pchSrc;
		}
		else if ( pchSrc[0] == '\xd0' && pchSrc[1] == '\xbe' )
		{
			*pchDest = 'o';
			++pchSrc;
		}
		else if ( pchSrc[0] == '\xd0' && pchSrc[1] == '\xb0' )
		{
			*pchDest = 'a';
			++pchSrc;
		}
		else if ( pchSrc[0] == '\xd0' && pchSrc[1] == '\x85' )
		{
			*pchDest = 'S';
			++pchSrc;
		}
		else if ( pchSrc[0] == '\xce' && pchSrc[1] == '\xbf' )
		{
			*pchDest = 'o';
			++pchSrc;
		}
		else
			*pchDest = *pchSrc;
		pchDest++;
		pchSrc++;
		++cchWritten;
	}
	*pchDest = 0;
	return cchWritten;
}

int Q_NormalizeUTF8( const char *pchSrc, char *pchDest, int cchDest )
{
	return CStringNormalization::Normalize( false, pchSrc, pchDest, cchDest );
}

bool Q_StripPrecedingAndTrailingWhitespace( char *pch )
{
	int cch = Q_strlen( pch );
	int cubDest = ( cch + 1 ) * sizeof( wchar_t );
	wchar_t *pwch = (wchar_t *)HLSDK_ALLOCA( cubDest );
	Q_UTF8ToUnicode( pch, pwch, cubDest );
	bool bStrippedWhitespace = false;
	wchar_t *pwchEnd = pwch + Q_wcslen( pwch ) - 1;
	for ( ; pwchEnd >= pwch; --pwchEnd )
	{
		if ( iswprint( *pwchEnd ) && !isspace( *pwchEnd ) )
			break;
		*pwchEnd = 0;
		bStrippedWhitespace = true;
	}
	while ( pwch < pwchEnd )
	{
		if ( iswprint( *pwch ) && !isspace( *pwch ) )
			break;
		++pwch;
		bStrippedWhitespace = true;
	}
	if ( bStrippedWhitespace )
		Q_UnicodeToUTF8( pwch, pch, cch );
	return bStrippedWhitespace;
}

static inline unsigned char Q_nibble( char c )
{
	if ( c >= '0' && c <= '9' )
		return c - '0';
	if ( c >= 'A' && c <= 'F' )
		return c - 'A' + 10;
	if ( c >= 'a' && c <= 'f' )
		return c - 'a' + 10;
	return '0';
}
void Q_hextobinary( const char *in, int numchars, byte *out, int maxoutputbytes )
{
	int len = strlen( in );
	if ( numchars < len )
		len = numchars;
	len &= ~1;
	memset( out, 0, maxoutputbytes );
	byte *p = out;
	for ( int i = 0; i < len; i += 2 )
	{
		if ( p - out >= maxoutputbytes )
			break;
		*p = ( Q_nibble( in[i] ) << 4 ) | Q_nibble( in[i + 1] );
		++p;
	}
}

void Q_binarytohex( const byte *in, int inputbytes, char *out, int outsize )
{
	*out = 0;
	char *pstrDest = out;
	static const char k_rgchHexToASCII[] = "0123456789abcdef";
	for ( int i = 0; outsize > 2 && i < inputbytes; ++i )
	{
		unsigned char c = in[i];
		*pstrDest++ = k_rgchHexToASCII[c >> 4];
		*pstrDest++ = k_rgchHexToASCII[c & 15];
		outsize -= 2;
	}
	*pstrDest = 0;
}

void Q_FileBase( const char *in, char *out, int maxlen )
{
	if ( !in || !*in )
	{
		*out = 0;
		return;
	}
	int len, start, end;
	len = strlen( in );
	end = len - 1;
	while ( end && in[end] != '.' && in[end] != '/' )
		--end;
	if ( in[end] == '.' )
		end--;
	else
		end = len - 1;
	start = len - 1;
	while ( start >= 0 && in[start] != '/' )
		--start;
	if ( start < 0 )
		start = 0;
	else
		start++;
	int maxcopy = std::min( maxlen, end - start + 2 );
	Q_strncpy( out, in + start, maxcopy );
}

void Q_StripTrailingSlash( char *ppath )
{
	int len = strlen( ppath );
	if ( len > 0 && ppath[len - 1] == '/' )
		ppath[len - 1] = 0;
}

void Q_StripExtension( const char *in, char *out, int outSize )
{
	const char *pLastExt = NULL;
	const char *pTest = strrchr( in, '.' );
	if ( pTest )
	{
		if ( pTest > strrchr( in, '\\' ) && pTest > strrchr( in, '/' ) )
			pLastExt = pTest + 1;
	}
	if ( pLastExt > in )
	{
		int nChars = pLastExt - in - 1;
		nChars = std::min( outSize - 1, nChars );
		memcpy( out, in, nChars );
		out[nChars] = 0;
	}
	else if ( in != out )
		Q_strncpy( out, in, outSize );
}

void Q_DefaultExtension( char *path, const char *extension, int pathStringLength )
{
	char *src = path + strlen( path ) - 1;
	while ( *src != '/' && src > path )
	{
		if ( *src == '.' )
			return;
		src--;
	}
	Q_strncat( path, extension, pathStringLength );
}

void Q_SetExtension( char *path, const char *extension, int pathStringLength )
{
	Q_StripExtension( path, path, pathStringLength );
	Q_DefaultExtension( path, extension, pathStringLength );
}

void Q_StripFilename( char *path )
{
	int length = strlen( path ) - 1;
	if ( length <= 0 )
		return;
	while ( length > 0 && path[length] != '/' )
		--length;
	path[length] = 0;
}

void Q_FixSlashes( char *pname, char separator )
{
	while ( *pname )
	{
		if ( *pname == '\\' || *pname == '/' )
			*pname = separator;
		++pname;
	}
}

void Q_CopyAndFixSlashes( const char *psrc, char *pdst, uint uOutSize, char separator )
{
	uint ndst = 0;
	while ( *psrc && ndst < uOutSize )
	{
		if ( *psrc == '\\' || *psrc == '/' )
			*pdst = separator;
		else
			*pdst = *psrc;
		++psrc;
		++pdst;
		++ndst;
	}
	*pdst = 0;
}

bool Q_StripLastDir( char *dirName, int maxlen )
{
	if ( !dirName[0] || !Q_stricmp( dirName, "./" ) || !Q_stricmp( dirName, ".\\" ) )
		return false;
	int len = strlen( dirName );
	if ( dirName[len - 1] == '/' )
		--len;
	while ( len > 0 )
	{
		if ( dirName[len - 1] == '/' )
		{
			dirName[len] = 0;
			Q_FixSlashes( dirName, '/' );
			break;
		}
		--len;
	}
	if ( !len )
		Q_snprintf( dirName, maxlen, ".%c", '/' );
	return true;
}

const char *Q_UnqualifiedFileName( const char *in )
{
	const char *out = in + strlen( in ) - 1;
	while ( out > in && out[-1] != '/' )
		--out;
	return out;
}

void Q_ComposeFileName( const char *path, const char *filename, char *dest, int destSize )
{
	Q_strncpy( dest, path, destSize );
	Q_AppendSlash( dest, destSize );
	Q_strncat( dest, filename, destSize );
	Q_FixSlashes( dest, '/' );
}

bool Q_ExtractFilePath( const char *path, char *dest, int destSize )
{
	if ( destSize <= 0 )
		return false;
	const char *src = path + strlen( path ) - 1;
	while ( src != path && src[-1] != '/' )
		--src;
	int copysize = std::min( (int)( src - path ), destSize - 1 );
	memcpy( dest, path, copysize );
	dest[copysize] = 0;
	return copysize != 0;
}

void Q_ExtractFileExtension( const char *path, char *dest, int destSize )
{
	*dest = 0;
	const char *extension = Q_GetFileExtension( path );
	if ( extension )
		Q_strncpy( dest, extension, destSize );
}

const char *Q_GetFileExtension( const char *path )
{
	const char *src = path + strlen( path ) - 1;
	while ( path != src && src[-1] != '.' )
		--src;
	if ( src == path || *src == '/' )
		return NULL;
	return src;
}

bool Q_RemoveDotSlashes( char *pFilename )
{
	char *pIn = pFilename;
	char *pOut = pFilename;
	while ( *pIn )
	{
		if ( pIn[0] == '.' && pIn[1] == '/' && ( pIn == pFilename || pIn[-1] != '.' ) )
		{
			pIn += 2;
		}
		else
		{
			*pOut = *pIn;
			pIn++;
			pOut++;
		}
	}
	*pOut = 0;
	int len = strlen( pFilename );
	if ( len > 2 && pFilename[len - 1] == '.' && pFilename[len - 2] == '/' )
		pFilename[len - 2] = 0;

	pIn = pFilename;
	while ( *pIn )
	{
		if ( pIn[0] == '.' && pIn[1] == '.' && ( pIn == pFilename || pIn[-1] == '/' ) && ( !pIn[2] || pIn[2] == '/' ) )
		{
			char *pEndOfDots = pIn + 2;
			char *pStart = pIn - 2;
			for ( ;; )
			{
				if ( pStart < pFilename )
					return false;
				if ( *pStart == '/' )
					break;
				--pStart;
			}
			memmove( pStart, pEndOfDots, strlen( pEndOfDots ) + 1 );
			pIn = pFilename;
		}
		else
			++pIn;
	}
	Q_FixSlashes( pFilename, '/' );
	return true;
}

void Q_ReplaceBadFilenameCharacters( const char *pchFileName, char cReplacementCharacter, char *pchOut, int ccMax )
{
	Q_strncpy( pchOut, pchFileName, ccMax );
	const char *pchBad = "\\/:*?\"<>|";
	int cLen = strlen( pchOut );
	int cBadLen = strlen( pchBad );
	for ( int i = 0; i < cLen; ++i )
		for ( int j = 0; j < cBadLen; ++j )
			if ( pchOut[i] == pchBad[j] )
				pchOut[i] = cReplacementCharacter;
}

void Q_AppendSlash( char *pStr, int strSize )
{
	int len = strlen( pStr );
	if ( len > 0 && pStr[len - 1] != '/' )
	{
		if ( len + 1 >= strSize )
			Error( "Q_AppendSlash: ran out of space on %s.", pStr );
		pStr[len] = '/';
		pStr[len + 1] = 0;
	}
}

void Q_MakeAbsolutePath( char *pOut, int outLen, const char *pPath, const char *pStartingDir )
{
	if ( Q_IsAbsolutePath( pPath ) )
		Q_strncpy( pOut, pPath, outLen );
	else
	{
		if ( pStartingDir && Q_IsAbsolutePath( pStartingDir ) )
			Q_strncpy( pOut, pStartingDir, outLen );
		else
		{
			if ( !getcwd( pOut, outLen ) )
				Error( "Q_MakeAbsolutePath: _getcwd failed." );
			if ( pStartingDir )
			{
				Q_AppendSlash( pOut, outLen );
				Q_strncat( pOut, pStartingDir, outLen );
			}
		}
		Q_AppendSlash( pOut, outLen );
		Q_strncat( pOut, pPath, outLen );
	}
	if ( !Q_RemoveDotSlashes( pOut ) )
		Error( "Q_MakeAbsolutePath: tried to \"..\" past the root." );
	Q_FixSlashes( pOut, '/' );
}

bool Q_IsAbsolutePath( const char *pStr )
{
	return strchr( pStr, ':' ) || pStr[0] == '/' || pStr[0] == '\\';
}

static bool CopyToMaxChars( char *pOut, int outSize, const char *pIn, int nCharsToCopy )
{
	if ( !outSize )
		return false;
	int iOut = 0;
	while ( *pIn && nCharsToCopy > 0 )
	{
		if ( iOut == outSize - 1 )
		{
			pOut[iOut] = 0;
			return false;
		}
		pOut[iOut] = *pIn++;
		++iOut;
		--nCharsToCopy;
	}
	pOut[iOut] = 0;
	return true;
}
bool Q_StrSubstInPlace(
    char *pchInOut, int cchInOut, const char *pMatch, const char *pReplaceWith, bool bCaseSensitive )
{
	char *pchT = (char *)HLSDK_ALLOCA( cchInOut );
	if ( !Q_StrSubst( pchInOut, pMatch, pReplaceWith, pchT, cchInOut, bCaseSensitive ) )
		return false;
	Q_strncpy( pchInOut, pchT, cchInOut );
	return true;
}

bool Q_StrSubst(
    const char *pIn, const char *pMatch, const char *pReplaceWith, char *pOut, int outLen, bool bCaseSensitive )
{
	int replaceFromLen = strlen( pMatch );
	int replaceToLen = strlen( pReplaceWith );
	const char *pInStart = pIn;
	char *pOutPos = pOut;
	*pOutPos = 0;
	for ( ;; )
	{
		int nRemainingOut = outLen - ( pOutPos - pOut );
		const char *pTestPos = bCaseSensitive ? strstr( pInStart, pMatch ) : Q_stristr( pInStart, pMatch );
		if ( pTestPos )
		{
			int copyLen = pTestPos - pInStart;
			if ( !CopyToMaxChars( pOutPos, nRemainingOut, pInStart, copyLen ) )
				return false;
			if ( copyLen >= nRemainingOut )
				return false;
			pOutPos += strlen( pOutPos );
			nRemainingOut = outLen - ( pOutPos - pOut );

			if ( !CopyToMaxChars( pOutPos, nRemainingOut, pReplaceWith, replaceToLen ) )
				return false;
			pInStart += copyLen + replaceFromLen;
			pOutPos += replaceToLen;
		}
		else
		{
			int copyLen = strlen( pInStart );
			Q_strncpy( pOutPos, pInStart, nRemainingOut );
			return copyLen < nRemainingOut;
		}
	}
}

char *AllocString( const char *pStr, int nMaxChars )
{
	int allocLen;
	if ( nMaxChars == -1 )
		allocLen = (int)strlen( pStr ) + 1;
	else
		allocLen = std::min( nMaxChars, (int)strlen( pStr ) ) + 1;
	char *pOut = new char[allocLen];
	Q_strncpy( pOut, pStr, allocLen );
	return pOut;
}

void Q_SplitString2( const char *pString, const char **pSeparators, int nSeparators,
    CUtlVector<char *, CUtlMemory<char *>> &outStrings )
{
	outStrings.Purge();
	const char *pCurPos = pString;
	for ( ;; )
	{
		int iFirstSeparator = -1;
		const char *pFirstSeparator = NULL;
		for ( int i = 0; i < nSeparators; ++i )
		{
			const char *pTest = Q_stristr( pCurPos, pSeparators[i] );
			if ( pTest && ( !pFirstSeparator || pTest < pFirstSeparator ) )
			{
				iFirstSeparator = i;
				pFirstSeparator = pTest;
			}
		}
		if ( pFirstSeparator )
		{
			int separatorLen = strlen( pSeparators[iFirstSeparator] );
			if ( pFirstSeparator > pCurPos )
				outStrings.AddToTail( AllocString( pCurPos, pFirstSeparator - pCurPos ) );
			pCurPos = pFirstSeparator + separatorLen;
		}
		else
		{
			if ( *pCurPos )
				outStrings.AddToTail( AllocString( pCurPos, -1 ) );
			break;
		}
	}
}

void Q_SplitString( const char *pString, const char *pSeparator, CUtlVector<char *, CUtlMemory<char *>> &outStrings )
{
	Q_SplitString2( pString, &pSeparator, 1, outStrings );
}

void Q_StrSlice( const char *pStr, int firstChar, int lastCharNonInclusive, char *pOut, int outSize )
{
	if ( !outSize )
		return;
	int length = strlen( pStr );
	if ( firstChar < 0 )
		firstChar = length - ( ( -firstChar ) % length );
	else if ( firstChar >= length )
	{
		*pOut = 0;
		return;
	}
	if ( lastCharNonInclusive < 0 )
		lastCharNonInclusive = length - ( ( -lastCharNonInclusive ) % length );
	else if ( lastCharNonInclusive > length )
		lastCharNonInclusive %= length;
	if ( firstChar >= lastCharNonInclusive )
	{
		*pOut = 0;
		return;
	}
	int copyLen = lastCharNonInclusive - firstChar;
	if ( copyLen < outSize )
	{
		memcpy( pOut, pStr + firstChar, copyLen );
		pOut[copyLen] = 0;
	}
	else
	{
		memcpy( pOut, pStr + firstChar, outSize - 1 );
		pOut[outSize - 1] = 0;
	}
}

void Q_StrLeft( const char *pStr, int nChars, char *pOut, int outSize )
{
	if ( nChars == 0 )
	{
		if ( outSize )
			*pOut = 0;
		return;
	}
	Q_StrSlice( pStr, 0, nChars, pOut, outSize );
}

void Q_StrRight( const char *pStr, int nChars, char *pOut, int outSize )
{
	int len = strlen( pStr );
	if ( nChars >= len )
		Q_strncpy( pOut, pStr, outSize );
	else
		Q_StrSlice( pStr, -nChars, len, pOut, outSize );
}

int Q_StrTrim( char *pStr )
{
	char *pSource = pStr;
	char *pDest = pStr;
	while ( *pSource && isspace( *pSource ) )
		++pSource;
	char *pLastWhiteBlock = NULL;
	char *pStart = pDest;
	while ( *pSource )
	{
		*pDest = *pSource++;
		if ( isspace( *pDest ) )
		{
			if ( !pLastWhiteBlock )
				pLastWhiteBlock = pDest;
		}
		else
			pLastWhiteBlock = NULL;
		++pDest;
	}
	*pDest = 0;
	if ( pLastWhiteBlock )
	{
		pDest = pLastWhiteBlock;
		*pDest = 0;
	}
	return pDest - pStart;
}

void Q_strtowcs( const char *pString, int nInSize, wchar_t *pWString, int nOutSize )
{
	if ( !mbstowcs( pWString, pString, nOutSize / sizeof( wchar_t ) ) )
		*pWString = 0;
}

void Q_wcstostr( const wchar_t *pWString, int nInSize, char *pString, int nOutSize )
{
	if ( !wcstombs( pString, pWString, nOutSize ) )
		*pString = 0;
}

int Q_FormatAndAppend( char *pDest, int maxLen, const char *pFormat, ... )
{
	AssertValidWritePtr( pDest, maxLen );
	int iLen = 0;
	while ( *pDest )
	{
		++iLen;
		++pDest;
		if ( iLen >= maxLen )
			return -1;
	}
	va_list marker;
	va_start( marker, pFormat );
	int nRet = Q_vsnprintf( pDest, maxLen - iLen, pFormat, marker );
	va_end( marker );
	return nRet;
}

char *Q_FormatAndAppendTail( char *pString, char *pDest, int maxLen, const char *pFormat, ... )
{
	AssertValidWritePtr( pDest, maxLen );
	int iLen = pDest - pString;
	if ( iLen >= maxLen )
		return pDest;
	va_list marker;
	va_start( marker, pFormat );
	int nRet = Q_vsnprintf( pDest, maxLen - iLen, pFormat, marker );
	va_end( marker );
	return pDest + nRet;
}

static const struct
{
	unsigned short uCharCode;
	char *pchEntity;
	int nEntityLength;
} g_BasicHTMLEntities[] = { { '"', "&quot;", 6 }, { '\'', "&#039;", 6 }, { '<', "&lt;", 4 }, { '>', "&gt;", 4 },
    { '&', "&amp;", 5 }, { 0, NULL, 0 } };
bool Q_BasicHtmlEntityEncode( char *pDest, const int nDestSize, const char *pIn, const int nInSize )
{
	AssertValidWritePtr( pDest, nDestSize );
	int iOutput = 0;
	for ( int iInput = 0; iInput < nInSize; ++iInput )
	{
		bool bReplacementDone = false;
		for ( int i = 0; g_BasicHTMLEntities[i].uCharCode; ++i )
		{
			if ( pIn[iInput] == g_BasicHTMLEntities[i].uCharCode )
			{
				for ( int j = 0; j < g_BasicHTMLEntities[i].nEntityLength; ++j )
				{
					if ( iOutput >= nDestSize - 1 )
					{
						pDest[nDestSize - 1] = 0;
						return false;
					}
					pDest[iOutput++] = g_BasicHTMLEntities[i].pchEntity[j];
				}
				bReplacementDone = true;
			}
		}
		if ( !bReplacementDone )
			pDest[iOutput++] = pIn[iInput];
	}
	pDest[iOutput] = 0;
	return true;
}
