/***
*
*	Copyright (c) 1996-2001, Valve LLC. All rights reserved.
*
*	This product contains software technology licensed from Id
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/

#include <stdio.h>
#include "minmax.h"
#include "steam/steamtypes.h"
#include "mathlib.h"
#include "unicode_strtools.h"
#include <stdlib.h>
#include <wctype.h>

// Purpose: determine if a uchar32 represents a valid Unicode code point
//-----------------------------------------------------------------------------
bool Q_IsValidUChar32( uchar32 uVal )
{
	// Values > 0x10FFFF are explicitly invalid; ditto for UTF-16 surrogate halves,
	// values ending in FFFE or FFFF, or values in the 0x00FDD0-0x00FDEF reserved range
	return ( uVal < 0x110000u ) && ( (uVal - 0x00D800u) > 0x7FFu ) && ( (uVal & 0xFFFFu) < 0xFFFEu ) && ( ( uVal - 0x00FDD0u ) > 0x1Fu );
}

// Server contract: FAIL and ASSERT_FAIL clear the first output element
// on a decoding error. Supply a writable destination for either policy
// whenever the input can be malformed, including a size-only conversion.
enum EStringConvertErrorPolicy
{
	_STRINGCONVERTFLAG_SKIP = 1,
	_STRINGCONVERTFLAG_FAIL = 2,
	_STRINGCONVERTFLAG_ASSERT = 4,
	STRINGCONVERT_REPLACE = 0,
	STRINGCONVERT_SKIP = 1,
	STRINGCONVERT_FAIL = 2,
	STRINGCONVERT_ASSERT_REPLACE = 4,
	STRINGCONVERT_ASSERT_SKIP = 5,
	STRINGCONVERT_ASSERT_FAIL = 6,
};

int Q_UTF8ToUChar32( const char *pUTF8_, uchar32 &uValueOut, bool &bErrorOut );

namespace
{
	int Q_UTF32ToUChar32( const uchar32 *pUTF32, uchar32 &uVal, bool &bErr )
	{
		bErr = !Q_IsValidUChar32( *pUTF32 );
		uVal = bErr ? '?' : *pUTF32;
		return 1;
	}

	int Q_UChar32ToUTF32Len( uchar32 uVal )
	{
		return 1;
	}

	int Q_UChar32ToUTF32( uchar32 uVal, uchar32 *pUTF32 )
	{
		*pUTF32 = uVal;
		return 1;
	}

	template <typename SrcType, typename DstType, bool bStopAtNull,
		int (&DecodeSrc)( const SrcType *, uchar32 &, bool & ),
		int (&EncodeDstLen)( uchar32 ), int (&EncodeDst)( uchar32, DstType * )>
	int Q_UnicodeConvertT( const SrcType *pIn, int nInChars, DstType *pOut, int nOutBytes, EStringConvertErrorPolicy ePolicy )
	{
		int nOut = 0;

		if ( !pOut )
		{
			while ( bStopAtNull ? *pIn != 0 : nInChars-- > 0 )
			{
				uchar32 uVal;
				bool bErr = false;
				pIn += DecodeSrc( pIn, uVal, bErr );
				nOut += EncodeDstLen( uVal );
				if ( bErr )
				{
					if ( ePolicy & _STRINGCONVERTFLAG_SKIP )
						nOut -= EncodeDstLen( uVal );
					else if ( ePolicy & _STRINGCONVERTFLAG_FAIL )
					{
						// As in the original server, this requires a buffer on error.
						*pOut = 0;
						return 0;
					}
				}
			}
		}
		else
		{
			int nOutElems = nOutBytes / sizeof(DstType);
			if ( nOutElems <= 0 )
				return 0;

			int nMaxOut = nOutElems - 1;
			while ( bStopAtNull ? *pIn != 0 : nInChars-- > 0 )
			{
				uchar32 uVal;
				bool bErr = false;
				pIn += DecodeSrc( pIn, uVal, bErr );
				if ( nOut + EncodeDstLen( uVal ) > nMaxOut )
					break;
				nOut += EncodeDst( uVal, pOut + nOut );
				if ( bErr )
				{
					if ( ePolicy & _STRINGCONVERTFLAG_SKIP )
						nOut -= EncodeDstLen( uVal );
					else if ( ePolicy & _STRINGCONVERTFLAG_FAIL )
					{
						*pOut = 0;
						return 0;
					}
				}
			}
			pOut[nOut] = 0;
		}

		return (nOut + 1) * sizeof(DstType);
	}
}

int Q_UChar32ToUTF8Len( uchar32 uVal )
{
	if ( uVal < 0x80 )
		return 1;
	if ( uVal < 0x800 )
		return 2;
	if ( uVal < 0x10000 )
		return 3;
	return 4;
}

int Q_UChar32ToUTF16Len( uchar32 uVal )
{
	return uVal < 0x10000 ? 1 : 2;
}

int Q_UChar32ToUTF16( uchar32 uVal, uchar16 *pUTF16Out )
{
	if ( uVal < 0x10000 )
	{
		pUTF16Out[0] = (uchar16)uVal;
		return 1;
	}

	uVal -= 0x10000;
	pUTF16Out[0] = (uchar16)(0xD800 | (uVal >> 10));
	pUTF16Out[1] = (uchar16)(0xDC00 | (uVal & 0x3FF));
	return 2;
}

int Q_UChar32ToUTF8( uchar32 uVal, char *pUTF8Out )
{
	if ( uVal < 0x80 )
	{
		pUTF8Out[0] = (char)uVal;
		return 1;
	}
	if ( uVal < 0x800 )
	{
		pUTF8Out[0] = (char)(0xC0 | (uVal >> 6));
		pUTF8Out[1] = (char)(0x80 | (uVal & 0x3F));
		return 2;
	}
	if ( uVal < 0x10000 )
	{
		pUTF8Out[0] = (char)(0xE0 | (uVal >> 12));
		pUTF8Out[1] = (char)(0x80 | ((uVal >> 6) & 0x3F));
		pUTF8Out[2] = (char)(0x80 | (uVal & 0x3F));
		return 3;
	}
	pUTF8Out[0] = (char)(0xF0 | ((uVal >> 18) & 7));
	pUTF8Out[1] = (char)(0x80 | ((uVal >> 12) & 0x3F));
	pUTF8Out[2] = (char)(0x80 | ((uVal >> 6) & 0x3F));
	pUTF8Out[3] = (char)(0x80 | (uVal & 0x3F));
	return 4;
}

int Q_UTF16ToUChar32( const uchar16 *pUTF16, uchar32 &uValueOut, bool &bErrorOut )
{
	if ( Q_IsValidUChar32( pUTF16[0] ) )
	{
		uValueOut = pUTF16[0];
		bErrorOut = false;
		return 1;
	}
	if ( (pUTF16[0] - 0xD800u) < 0x400u && (pUTF16[1] - 0xDC00u) < 0x400u )
	{
		uchar32 uVal = 0x10000 + ((pUTF16[0] - 0xD800u) << 10) + (pUTF16[1] - 0xDC00u);
		if ( Q_IsValidUChar32( uVal ) )
		{
			uValueOut = uVal;
			bErrorOut = false;
			return 2;
		}
		uValueOut = '?';
		bErrorOut = true;
		return 2;
	}

	uValueOut = '?';
	bErrorOut = true;
	return 1;
}

int Q_UTF8ToUTF16( const char *pUTF8, uchar16 *pUTF16, int cubDestSizeInBytes, EStringConvertErrorPolicy ePolicy )
{
	return Q_UnicodeConvertT<char, uchar16, true, Q_UTF8ToUChar32, Q_UChar32ToUTF16Len, Q_UChar32ToUTF16>( pUTF8, 0, pUTF16, cubDestSizeInBytes, ePolicy );
}

int Q_UTF8ToUTF32( const char *pUTF8, uchar32 *pUTF32, int cubDestSizeInBytes, EStringConvertErrorPolicy ePolicy )
{
	return Q_UnicodeConvertT<char, uchar32, true, Q_UTF8ToUChar32, Q_UChar32ToUTF32Len, Q_UChar32ToUTF32>( pUTF8, 0, pUTF32, cubDestSizeInBytes, ePolicy );
}

int Q_UTF16ToUTF8( const uchar16 *pUTF16, char *pUTF8, int cubDestSizeInBytes, EStringConvertErrorPolicy ePolicy )
{
	return Q_UnicodeConvertT<uchar16, char, true, Q_UTF16ToUChar32, Q_UChar32ToUTF8Len, Q_UChar32ToUTF8>( pUTF16, 0, pUTF8, cubDestSizeInBytes, ePolicy );
}

int Q_UTF16ToUTF32( const uchar16 *pUTF16, uchar32 *pUTF32, int cubDestSizeInBytes, EStringConvertErrorPolicy ePolicy )
{
	return Q_UnicodeConvertT<uchar16, uchar32, true, Q_UTF16ToUChar32, Q_UChar32ToUTF32Len, Q_UChar32ToUTF32>( pUTF16, 0, pUTF32, cubDestSizeInBytes, ePolicy );
}

int Q_UTF32ToUTF8( const uchar32 *pUTF32, char *pUTF8, int cubDestSizeInBytes, EStringConvertErrorPolicy ePolicy )
{
	return Q_UnicodeConvertT<uchar32, char, true, Q_UTF32ToUChar32, Q_UChar32ToUTF8Len, Q_UChar32ToUTF8>( pUTF32, 0, pUTF8, cubDestSizeInBytes, ePolicy );
}

int Q_UTF32ToUTF16( const uchar32 *pUTF32, uchar16 *pUTF16, int cubDestSizeInBytes, EStringConvertErrorPolicy ePolicy )
{
	return Q_UnicodeConvertT<uchar32, uchar16, true, Q_UTF32ToUChar32, Q_UChar32ToUTF16Len, Q_UChar32ToUTF16>( pUTF32, 0, pUTF16, cubDestSizeInBytes, ePolicy );
}

// Decode one character from a UTF-8 encoded string. Treats 6-byte CESU-8 sequences
// as a single character, as if they were a correctly-encoded 4-byte UTF-8 sequence.
int Q_UTF8ToUChar32( const char *pUTF8_, uchar32 &uValueOut, bool &bErrorOut )
{
	const uint8 *pUTF8 = (const uint8 *)pUTF8_;

	int nBytes = 1;
	uint32 uValue = pUTF8[0];
	uint32 uMinValue = 0;

	// 0....... single byte
	if ( uValue < 0x80 )
		goto decodeFinishedNoCheck;

	// Expecting at least a two-byte sequence with 0xC0 <= first <= 0xF7 (110...... and 11110...)
	if ( (uValue - 0xC0u) > 0x37u || ( pUTF8[1] & 0xC0 ) != 0x80 )
		goto decodeError;

	uValue = (uValue << 6) - (0xC0 << 6) + pUTF8[1] - 0x80;
	nBytes = 2;
	uMinValue = 0x80;

	// 110..... two-byte lead byte
	if ( !( uValue & (0x20 << 6) ) )
		goto decodeFinished;

	// Expecting at least a three-byte sequence
	if ( ( pUTF8[2] & 0xC0 ) != 0x80 )
		goto decodeError;

	uValue = (uValue << 6) - (0x20 << 12) + pUTF8[2] - 0x80;
	nBytes = 3;
	uMinValue = 0x800;

	// 1110.... three-byte lead byte
	if ( !( uValue & (0x10 << 12) ) )
		goto decodeFinishedMaybeCESU8;

	// Expecting a four-byte sequence, longest permissible in UTF-8
	if ( ( pUTF8[3] & 0xC0 ) != 0x80 )
		goto decodeError;

	uValue = (uValue << 6) - (0x10 << 18) + pUTF8[3] - 0x80;
	nBytes = 4;
	uMinValue = 0x10000;

	// 11110... four-byte lead byte. fall through to finished.

decodeFinished:
	if ( uValue >= uMinValue && Q_IsValidUChar32( uValue ) )
	{
decodeFinishedNoCheck:
	uValueOut = uValue;
	bErrorOut = false;
	return nBytes;
	}
decodeError:
	uValueOut = '?';
	bErrorOut = true;
	return nBytes;

decodeFinishedMaybeCESU8:
	// Do we have a full UTF-16 surrogate pair that's been UTF-8 encoded afterwards?
	// That is, do we have 0xD800-0xDBFF followed by 0xDC00-0xDFFF? If so, decode it all.
	if ( ( uValue - 0xD800u ) < 0x400u && pUTF8[3] == 0xED && (uint8)( pUTF8[4] - 0xB0 ) < 0x10 && ( pUTF8[5] & 0xC0 ) == 0x80 )
	{
		uValue = 0x10000 + ( ( uValue - 0xD800u ) << 10 ) + ( (uint8)( pUTF8[4] - 0xB0 ) << 6 ) + pUTF8[5] - 0x80;
		nBytes = 6;
		uMinValue = 0x10000;
	}
	goto decodeFinished;
}

qboolean Q_UnicodeValidate( const char *pUTF8 )
{
	bool bError = false;
	while ( *pUTF8 )
	{
		uchar32 uVal;
		// Our UTF-8 decoder silently fixes up 6-byte CESU-8 (improperly re-encoded UTF-16) sequences.
		// However, these are technically not valid UTF-8. So if we eat 6 bytes at once, it's an error.
		int nCharSize = Q_UTF8ToUChar32( pUTF8, uVal, bError );
		if ( bError || nCharSize == 6 )
			return false;
		pUTF8 += nCharSize;
	}
	return true;
}

int Q_UnicodeLength( const char *pUTF8 )
{
	int nChars = 0;
	while ( *pUTF8 )
	{
		bool bError;
		uchar32 uVal;
		pUTF8 += Q_UTF8ToUChar32( pUTF8, uVal, bError );
		++nChars;
	}
	return nChars;
}

char *Q_UnicodeAdvance( char *pUTF8, int nChars )
{
	while ( nChars > 0 && *pUTF8 )
	{
		uchar32 uVal;
		bool bError;
		pUTF8 += Q_UTF8ToUChar32( pUTF8, uVal, bError );
		--nChars;
	}
	return pUTF8;
}

qboolean Q_IsMeanSpaceW( wchar_t wch )
{
	qboolean bIsMean = false;
	switch ( wch )
	{
	case 0x0080:
	case 0x0081:
	case 0x0082:
	case 0x0083:
	case 0x0084:
	case 0x0085:
	case 0x0086:
	case 0x0087:
	case 0x0088:
	case 0x0089:
	case 0x008A:
	case 0x008B:
	case 0x008C:
	case 0x008D:
	case 0x008E:
	case 0x008F:
	case 0x0090:
	case 0x0091:
	case 0x0092:
	case 0x0093:
	case 0x0094:
	case 0x0095:
	case 0x0096:
	case 0x0097:
	case 0x0098:
	case 0x0099:
	case 0x009A:
	case 0x009B:
	case 0x009C:
	case 0x009D:
	case 0x009E:
	case 0x009F:
	case 0x00A0:
	case 0x034F:
	case 0x2000:
	case 0x2001:
	case 0x2002:
	case 0x2003:
	case 0x2004:
	case 0x2005:
	case 0x2006:
	case 0x2007:
	case 0x2008:
	case 0x2009:
	case 0x200A:
	case 0x200B:
	case 0x200C:
	case 0x200D:
	case 0x2028:
	case 0x2029:
	case 0x202F:
	case 0x2060:
	case 0xFEFF:
	case 0xFFFC:
		bIsMean = true;
		break;
	}
	return bIsMean;
}

qboolean Q_IsDeprecatedW( wchar_t wch )
{
	qboolean bIsDeprecated = false;
	switch ( wch )
	{
	case 0x202A:
	case 0x202B:
	case 0x202C:
	case 0x202D:
	case 0x202E:
	case 0x206A:
	case 0x206B:
	case 0x206C:
	case 0x206D:
	case 0x206E:
	case 0x206F:
		bIsDeprecated = true;
		break;
	}
	return bIsDeprecated;
}

static wchar_t *StripWhitespaceWorker( wchar_t *pwch, int cchLength, bool *pbStrippedWhitespace )
{
	wchar_t *pwchEnd;
	for ( pwchEnd = pwch + cchLength - 1; pwchEnd >= pwch; --pwchEnd )
	{
		if ( !iswspace( *pwchEnd ) && !Q_IsMeanSpaceW( *pwchEnd ) )
			break;

		*pwchEnd = 0;
		*pbStrippedWhitespace = true;
	}
	while ( pwch < pwchEnd )
	{
		if ( !iswspace( *pwch ) && !Q_IsMeanSpaceW( *pwch ) )
			break;

		*pbStrippedWhitespace = true;
		++pwch;
	}
	return pwch;
}

static wchar_t *StripUnprintableWorker( wchar_t *pwch, bool *pbStrippedAny )
{
	wchar_t *pwchSource = pwch;
	wchar_t *pwchDest = pwch;
	while ( *pwchSource )
	{
		if ( *pwchSource > 0x1F && !Q_IsDeprecatedW( *pwchSource ) && *pwchSource != 0x85 )
		{
			*pwchDest = *pwchSource;
			++pwchDest;
		}
		++pwchSource;
	}
	*pwchDest = 0;

	if ( pwchSource != pwchDest )
		*pbStrippedAny = true;

	return pwch;
}

qboolean Q_StripUnprintableAndSpace( char *pch )
{
	int cch = Q_strlen( pch );
	int cubDest = (cch + 1) * sizeof(wchar_t);
	wchar_t *pwch = (wchar_t *)malloc( cubDest );
	wchar_t *pwch_alloced = pwch;
	bool bStrippedAny = false;
	bool bStrippedWhitespace = false;

#ifdef _WIN32
	int cwch = Q_UTF8ToUTF16( pch, pwch, cubDest, STRINGCONVERT_ASSERT_REPLACE ) / sizeof(wchar_t) - 1;
#else
	int cwch = Q_UTF8ToUTF32( pch, pwch, cubDest, STRINGCONVERT_ASSERT_REPLACE ) / sizeof(wchar_t) - 1;
#endif
	pwch = StripUnprintableWorker( pwch, &bStrippedAny );
	pwch = StripWhitespaceWorker( pwch, cwch, &bStrippedWhitespace );
	if ( bStrippedAny || bStrippedWhitespace )
	{
#ifdef _WIN32
		Q_UTF16ToUTF8( pwch, pch, cch, STRINGCONVERT_ASSERT_REPLACE );
#else
		Q_UTF32ToUTF8( pwch, pch, cch, STRINGCONVERT_ASSERT_REPLACE );
#endif
	}
	free( pwch_alloced );
	return bStrippedAny;
}

qboolean V_UTF8ToUChar32( const char *pUTF8_, uchar32 *uValueOut )
{
	bool bError;
	Q_UTF8ToUChar32( pUTF8_, *uValueOut, bError );
	return bError;
}

int Q_UnicodeRepair( char *pUTF8 )
{
	return Q_UnicodeConvertT<char, char, true, Q_UTF8ToUChar32, Q_UChar32ToUTF8Len, Q_UChar32ToUTF8>( pUTF8, 0, pUTF8, 0xFFFF, STRINGCONVERT_SKIP );
}
