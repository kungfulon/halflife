#include <ctype.h>
#include "tier1/utlbuffer.h"
#include "vstdlib/strtools.h"
#include <stdio.h>
#include <limits.h>

class CUtlCStringConversion : public CUtlCharConversion
{
public:
	CUtlCStringConversion( const char nEscapeChar, const char *pDelimiter, int nCount, ConversionArray_t *pArray );
	virtual char FindConversion( const char *pString, int *pLength );

private:
	char m_pConversion[255];
};

class CUtlNoEscConversion : public CUtlCharConversion
{
public:
	CUtlNoEscConversion( char nEscapeChar, const char *pDelimiter, int nCount, ConversionArray_t *pArray )
		: CUtlCharConversion( nEscapeChar, pDelimiter, nCount, pArray )
	{
	}
	virtual char FindConversion( const char *pString, int *pLength )
	{
		*pLength = 0;
		return 0;
	}
};

static CUtlCharConversion::ConversionArray_t s_pConversionArrays_StringCharConversion[] =
{
	{ '\n', const_cast<char *>( "n" ) },
	{ '\t', const_cast<char *>( "t" ) },
	{ '\v', const_cast<char *>( "v" ) },
	{ '\b', const_cast<char *>( "b" ) },
	{ '\r', const_cast<char *>( "r" ) },
	{ '\f', const_cast<char *>( "f" ) },
	{ '\a', const_cast<char *>( "a" ) },
	{ '\\', const_cast<char *>( "\\" ) },
	{ '\?', const_cast<char *>( "?" ) },
	{ '\'', const_cast<char *>( "'" ) },
	{ '\"', const_cast<char *>( "\"" ) }
};
CUtlCStringConversion s_StringCharConversion( '\\', "\"", 11, s_pConversionArrays_StringCharConversion );

CUtlCharConversion *GetCStringCharConversion()
{
	return &s_StringCharConversion;
}

static CUtlCharConversion::ConversionArray_t s_pConversionArrays_NoEscConversion[] =
{
	{ 0x7f, const_cast<char *>( "" ) }
};
CUtlNoEscConversion s_NoEscConversion( 0x7f, "\"", 1, s_pConversionArrays_NoEscConversion );

CUtlCharConversion *GetNoEscCharConversion()
{
	return &s_NoEscConversion;
}

CUtlCStringConversion::CUtlCStringConversion( const char nEscapeChar, const char *pDelimiter, int nCount,
	ConversionArray_t *pArray )
	: CUtlCharConversion( nEscapeChar, pDelimiter, nCount, pArray )
{
	memset( m_pConversion, 0, sizeof( m_pConversion ) );
	for ( int i = 0; i < nCount; ++i )
	{
		m_pConversion[pArray[i].m_pReplacementString[0]] = pArray[i].m_nActualChar;
	}
}

char CUtlCStringConversion::FindConversion( const char *pString, int *pLength )
{
	char c = m_pConversion[*pString];
	*pLength = c ? 1 : 0;
	return c;
}

CUtlCharConversion::CUtlCharConversion( char nEscapeChar, const char *pDelimiter, int nCount, ConversionArray_t *pArray )
{
	m_nEscapeChar = nEscapeChar;
	m_pDelimiter = pDelimiter;
	m_nCount = nCount;
	m_nDelimiterLength = Q_strlen( pDelimiter );
	m_nMaxConversionLength = 0;

	memset( m_pReplacements, 0, sizeof( m_pReplacements ) );

	for ( int i = 0; i < nCount; ++i )
	{
		m_pList[i] = pArray[i].m_nActualChar;
		ConversionInfo_t &info = m_pReplacements[m_pList[i]];
		info.m_pReplacementString = pArray[i].m_pReplacementString;
		info.m_nLength = Q_strlen( info.m_pReplacementString );
		if ( info.m_nLength > m_nMaxConversionLength )
		{
			m_nMaxConversionLength = info.m_nLength;
		}
	}
}

char CUtlCharConversion::GetEscapeChar() const { return m_nEscapeChar; }
const char *CUtlCharConversion::GetDelimiter() const { return m_pDelimiter; }
int CUtlCharConversion::GetDelimiterLength() const { return m_nDelimiterLength; }
const char *CUtlCharConversion::GetConversionString( char c ) const { return m_pReplacements[c].m_pReplacementString; }
int CUtlCharConversion::GetConversionLength( char c ) const { return m_pReplacements[c].m_nLength; }
int CUtlCharConversion::MaxConversionLength() const { return m_nMaxConversionLength; }

char CUtlCharConversion::FindConversion( const char *pString, int *pLength )
{
	for ( int i = 0; i < m_nCount; ++i )
	{
		if ( !Q_strcmp( pString, m_pReplacements[m_pList[i]].m_pReplacementString ) )
		{
			*pLength = m_pReplacements[m_pList[i]].m_nLength;
			return m_pList[i];
		}
	}

	*pLength = 0;
	return 0;
}

CUtlBuffer::CUtlBuffer( int growSize, int initSize, int nFlags )
	: m_Memory( growSize, initSize )
{
	m_Error = 0;
	m_bLittleEndian = false;
	m_Get = 0;
	m_Put = 0;
	m_nTab = 0;
	m_Flags = nFlags;
	if ( initSize && !IsReadOnly() )
	{
		m_nMaxPut = -1;
		AddNullTermination();
	}
	else
	{
		m_nMaxPut = 0;
	}
	SetOverflowFuncs( &CUtlBuffer::GetOverflow, &CUtlBuffer::PutOverflow );
}

CUtlBuffer::CUtlBuffer( const void *pBuffer, int nSize, int nFlags )
	: m_Memory( (unsigned char *)pBuffer, nSize )
{
	m_Error = 0;
	m_bLittleEndian = false;
	m_Get = 0;
	m_Put = 0;
	m_nTab = 0;
	m_Flags = nFlags;
	if ( IsReadOnly() )
	{
		m_nMaxPut = nSize;
	}
	else
	{
		m_nMaxPut = -1;
		AddNullTermination();
	}
	SetOverflowFuncs( &CUtlBuffer::GetOverflow, &CUtlBuffer::PutOverflow );
}

void CUtlBuffer::SetBufferType( bool bIsText, bool bContainsCRLF )
{
	if ( bIsText )
		m_Flags |= TEXT_BUFFER;
	else
		m_Flags &= ~TEXT_BUFFER;
	if ( bContainsCRLF )
		m_Flags |= CONTAINS_CRLF;
	else
		m_Flags &= ~CONTAINS_CRLF;
}

void CUtlBuffer::SetExternalBuffer( void *pMemory, int nSize, int nInitialPut, int nFlags )
{
	m_Memory.SetExternalBuffer( (unsigned char *)pMemory, nSize );
	m_Get = 0;
	m_Put = nInitialPut;
	m_nTab = 0;
	m_Error = 0;
	m_Flags = nFlags;
	m_nMaxPut = -1;
	AddNullTermination();
}

void CUtlBuffer::EnsureCapacity( int num )
{
	++num;
	if ( m_Memory.IsExternallyAllocated() )
	{
		if ( IsGrowable() && num > m_Memory.NumAllocated() )
		{
			m_Memory.ConvertToGrowableMemory( 0 );
		}
	}

	m_Memory.EnsureCapacity( num );
}

void CUtlBuffer::Get( void *pMem, int size )
{
	if ( CheckGet( size ) )
	{
		memcpy( pMem, PeekGet(), size );
		m_Get += size;
	}
}

int CUtlBuffer::GetUpTo( void *pMem, int nSize )
{
	if ( !CheckArbitraryPeekGet( 0, nSize ) )
		return 0;

	memcpy( pMem, PeekGet(), nSize );
	m_Get += nSize;
	return nSize;
}

void CUtlBuffer::EatWhiteSpace()
{
	if ( IsText() && IsValid() )
	{
		while ( CheckGet( 1 ) )
		{
			if ( !isspace( (char)m_Memory[m_Get] ) )
				break;
			m_Get += sizeof( char );
		}
	}
}

bool CUtlBuffer::EatCPPComment()
{
	if ( IsText() && IsValid() )
	{
		const char *pPeek = (const char *)PeekGet( 2, 0 );
		if ( !pPeek || pPeek[0] != '/' || pPeek[1] != '/' )
			return false;

		m_Get += 2;

		for ( char c = GetChar(); IsValid(); c = GetChar() )
		{
			if ( c == '\n' )
				break;
		}
		return true;
	}
	return false;
}

int CUtlBuffer::PeekWhiteSpace( int nOffset )
{
	if ( !IsText() || !IsValid() )
		return 0;
	while ( CheckPeekGet( nOffset, 1 ) )
	{
		if ( !isspace( (char)m_Memory[m_Get + nOffset] ) )
			break;
		++nOffset;
	}
	return nOffset;
}

int CUtlBuffer::PeekStringLength()
{
	if ( !IsValid() || !CheckPeekGet( 0, 1 ) )
		return 0;

	int nOffset = 0;
	if ( IsText() )
		nOffset = PeekWhiteSpace();

	int nStartingOffset = nOffset;
	for ( ;; )
	{
		int nPeekAmount = 128;
		if ( !CheckArbitraryPeekGet( nOffset, nPeekAmount ) )
			return nOffset - nStartingOffset + 1;

		const char *pTest = (const char *)PeekGet( nOffset );
		if ( !IsText() )
		{
			for ( int i = 0; i < nPeekAmount; ++i )
			{
				if ( !pTest[i] )
					return nOffset + i - nStartingOffset + 1;
			}
		}
		else
		{
			for ( int i = 0; i < nPeekAmount; ++i )
			{
				if ( isspace( pTest[i] ) || !pTest[i] )
					return nOffset + i - nStartingOffset + 1;
			}
		}
		nOffset += nPeekAmount;
	}
}

bool CUtlBuffer::PeekStringMatch( int nOffset, const char *pString, int nLen )
{
	if ( !CheckPeekGet( nOffset, nLen ) )
		return false;
	return !Q_strncmp( (const char *)PeekGet( nOffset ), pString, nLen );
}

int CUtlBuffer::PeekDelimitedStringLength( CUtlCharConversion *pConv, bool bActualSize )
{
	if ( !IsText() || !pConv )
		return PeekStringLength();

	// The original line records and branch layout fit the same text
	// check used by PeekStringLength. Scout folds this second test.
	int nOffset = 0;
	if ( IsText() )
	{
		nOffset = PeekWhiteSpace();
	}
	if ( !PeekStringMatch( nOffset, pConv->GetDelimiter(), pConv->GetDelimiterLength() ) )
		return 0;

	int nActualStart = nOffset;
	nOffset += pConv->GetDelimiterLength();
	int nLen = 1;
	for ( ;; )
	{
		if ( PeekStringMatch( nOffset, pConv->GetDelimiter(), pConv->GetDelimiterLength() ) )
			break;
		if ( !CheckPeekGet( nOffset, 1 ) )
			break;

		char c = *(const char *)PeekGet( nOffset++ );
		++nLen;
		if ( c == pConv->GetEscapeChar() )
		{
			int nLength = pConv->MaxConversionLength();
			if ( !CheckArbitraryPeekGet( nOffset, nLength ) )
				break;
			pConv->FindConversion( (const char *)PeekGet( nOffset ), &nLength );
			nOffset += nLength;
		}
	}
	return bActualSize ? nLen : nOffset - nActualStart + pConv->GetDelimiterLength() + 1;
}

void CUtlBuffer::GetString( char *pString, int nMaxChars )
{
	if ( !IsValid() )
	{
		*pString = 0;
		return;
	}

	if ( nMaxChars <= 0 )
		return;

	int nLen = PeekStringLength();
	if ( IsText() )
		EatWhiteSpace();

	if ( !nLen )
	{
		*pString = 0;
		m_Error |= GET_OVERFLOW;
		return;
	}

	if ( nLen <= nMaxChars )
	{
		Get( pString, nLen - 1 );
		pString[nLen - 1] = 0;
	}
	else
	{
		Get( pString, nMaxChars - 1 );
		pString[nMaxChars - 1] = 0;
		SeekGet( SEEK_CURRENT, nLen - 1 - nMaxChars );
		return;
	}

	if ( !IsText() )
	{
		char c = GetChar();
		(void)c;
	}
}

char CUtlBuffer::GetDelimitedCharInternal( CUtlCharConversion *pConv )
{
	char c = GetChar();
	if ( c == pConv->GetEscapeChar() )
	{
		int nLength = pConv->MaxConversionLength();
		if ( !CheckArbitraryPeekGet( 0, nLength ) )
			return 0;

		c = pConv->FindConversion( (const char *)PeekGet(), &nLength );
		SeekGet( SEEK_CURRENT, nLength );
	}

	return c;
}

char CUtlBuffer::GetDelimitedChar( CUtlCharConversion *pConv )
{
	if ( !IsText() || !pConv )
		return GetChar();
	return GetDelimitedCharInternal( pConv );
}

void CUtlBuffer::GetDelimitedString( CUtlCharConversion *pConv, char *pString, int nMaxChars )
{
	if ( !IsText() || !pConv )
	{
		GetString( pString, nMaxChars );
		return;
	}

	if ( !IsValid() )
	{
		*pString = 0;
		return;
	}

	if ( !nMaxChars )
		nMaxChars = INT_MAX;

	EatWhiteSpace();
	if ( !PeekStringMatch( 0, pConv->GetDelimiter(), pConv->GetDelimiterLength() ) )
		return;

	SeekGet( SEEK_CURRENT, pConv->GetDelimiterLength() );

	int nRead = 0;
	while ( IsValid() )
	{
		if ( PeekStringMatch( 0, pConv->GetDelimiter(), pConv->GetDelimiterLength() ) )
		{
			SeekGet( SEEK_CURRENT, pConv->GetDelimiterLength() );
			break;
		}

		char c = GetDelimitedCharInternal( pConv );
		if ( nRead < nMaxChars )
		{
			pString[nRead] = c;
			++nRead;
		}
	}

	if ( nRead >= nMaxChars )
		nRead = nMaxChars - 1;
	pString[nRead] = 0;
}

bool CUtlBuffer::CheckGet( int nSize )
{
	if ( m_Error & GET_OVERFLOW )
		return false;

	if ( TellMaxPut() < m_Get + nSize )
	{
		m_Error |= GET_OVERFLOW;
		return false;
	}

	if ( TellGet() < 0 || TellGet() + nSize > Size() )
	{
		if ( !OnGetOverflow( nSize ) )
		{
			m_Error |= GET_OVERFLOW;
			return false;
		}
	}
	return true;
}

bool CUtlBuffer::CheckPeekGet( int nOffset, int nSize )
{
	if ( m_Error & GET_OVERFLOW )
		return false;

	bool bOk = CheckGet( nOffset + nSize );
	m_Error &= ~GET_OVERFLOW;
	return bOk;
}

bool CUtlBuffer::CheckArbitraryPeekGet( int nOffset, int &nIncrement )
{
	if ( TellGet() + nOffset >= TellMaxPut() )
	{
		nIncrement = 0;
		return false;
	}

	if ( m_nMaxPut < m_Get + nOffset + nIncrement )
		nIncrement = m_nMaxPut - m_Get - nOffset;
	CheckPeekGet( nOffset, nIncrement );

	int nMaxGet = TellMaxPut() - TellGet();
	if ( nIncrement > nMaxGet )
		nIncrement = nMaxGet;
	return nIncrement != 0;
}

const void *CUtlBuffer::PeekGet( int nMaxSize, int nOffset )
{
	if ( !CheckPeekGet( nOffset, nMaxSize ) )
		return NULL;
	return &m_Memory[m_Get + nOffset];
}

void CUtlBuffer::SeekGet( SeekType_t type, int offset )
{
	switch ( type )
	{
	case SEEK_HEAD:
		m_Get = offset;
		break;
	case SEEK_CURRENT:
		m_Get += offset;
		break;
	case SEEK_TAIL:
		m_Get = m_nMaxPut - offset;
		break;
	}
	if ( m_Get > m_nMaxPut )
		m_Error |= GET_OVERFLOW;
	else
		m_Error &= ~GET_OVERFLOW;
}

int CUtlBuffer::VaScanf( const char *pFmt, va_list list )
{
	if ( !IsValid() || !IsText() )
		return 0;

	int numScanned = 0;
	int nLength;
	char c;
	char *pEnd;
	while ( ( c = *pFmt++ ) != 0 )
	{
		if ( m_Get >= m_nMaxPut )
		{
			m_Error |= GET_OVERFLOW;
			break;
		}

		switch ( c )
		{
		case ' ':
			EatWhiteSpace();
			break;
		case '%':
		{
			char type = *pFmt++;
			if ( !type )
				return numScanned;

			switch ( type )
			{
			case 'c':
			{
				char *ch = va_arg( list, char * );
				if ( !CheckPeekGet( 0, 1 ) )
				{
					*ch = 0;
					return numScanned;
				}
				*ch = (char)m_Memory[m_Get];
				m_Get += sizeof( char );
				break;
			}

			case 'x':
			{
				int *i = va_arg( list, int * );

				nLength = 128;
				if ( !CheckArbitraryPeekGet( 0, nLength ) )
				{
					*i = 0;
					return numScanned;
				}

				*i = strtol( (const char *)PeekGet(), &pEnd, 16 );
				int nBytesRead = pEnd - (const char *)PeekGet();
				if ( nBytesRead == 0 )
					return numScanned;
				m_Get += nBytesRead;
				break;
			}
			case 'd':
			case 'i':
			{
				int *i = va_arg( list, int * );

				nLength = 128;
				if ( !CheckArbitraryPeekGet( 0, nLength ) )
				{
					*i = 0;
					return numScanned;
				}

				*i = strtol( (const char *)PeekGet(), &pEnd, 10 );
				int nBytesRead = pEnd - (const char *)PeekGet();
				if ( nBytesRead == 0 )
					return numScanned;
				m_Get += nBytesRead;
				break;
			}
			case 'u':
			{
				unsigned int *u = va_arg( list, unsigned int * );

				nLength = 128;
				if ( !CheckArbitraryPeekGet( 0, nLength ) )
				{
					*u = 0;
					return numScanned;
				}

				*u = strtoul( (const char *)PeekGet(), &pEnd, 10 );
				int nBytesRead = pEnd - (const char *)PeekGet();
				if ( nBytesRead == 0 )
					return numScanned;
				m_Get += nBytesRead;
				break;
			}
			case 'f':
			{
				float *f = va_arg( list, float * );

				nLength = 128;
				if ( !CheckArbitraryPeekGet( 0, nLength ) )
				{
					*f = 0;
					return numScanned;
				}

				*f = strtod( (const char *)PeekGet(), &pEnd );
				int nBytesRead = pEnd - (const char *)PeekGet();
				if ( nBytesRead == 0 )
					return numScanned;
				m_Get += nBytesRead;
				break;
			}
			case 's':
			{
				char *s = va_arg( list, char * );
				GetString( s, 0x7fffffff );
				break;
			}

			default:
				return numScanned;
			}
			++numScanned;
			break;
		}
		default:
			if ( !CheckPeekGet( 0, 1 ) )
				return numScanned;
			if ( c != (char)m_Memory[m_Get] )
				return numScanned;
			m_Get += sizeof( char );
		}
	}
	return numScanned;
}

int CUtlBuffer::Scanf( const char *pFmt, ... )
{
	va_list args;
	va_start( args, pFmt );
	int count = VaScanf( pFmt, args );
	va_end( args );
	return count;
}

bool CUtlBuffer::GetToken( const char *pToken )
{
	int nLen = Q_strlen( pToken );
	int nSizeToCheck = Size() - TellGet();
	int nGet = TellGet();
	for ( ;; )
	{
		int nMaxSize = TellMaxPut() - TellGet();
		if ( nMaxSize > nSizeToCheck )
			nMaxSize = nSizeToCheck;
		if ( nMaxSize < nLen )
			break;
		if ( !CheckPeekGet( 0, nMaxSize ) )
			break;
		const char *pBufStart = (const char *)PeekGet();
		const char *pFoundEnd = Q_strnistr( pBufStart, pToken, nMaxSize );
		if ( pFoundEnd )
		{
			size_t nOffset = pFoundEnd + nLen - pBufStart;
			SeekGet( SEEK_CURRENT, nOffset );
			return true;
		}

		SeekGet( SEEK_CURRENT, nMaxSize - nLen - 1 );
		nSizeToCheck = Size() - ( nLen - 1 );
	}

	SeekGet( SEEK_HEAD, nGet );
	return false;
}

bool CUtlBuffer::ParseToken( const char *pStartingDelim, const char *pEndingDelim, char *pString, int nMaxLen )
{
	int nCharsToCopy;
	int nCurrentGet;
	int nTokenStart;

	size_t nEndingDelimLen;

	char emptyBuf = 0;
	if ( !pStartingDelim )
		pStartingDelim = &emptyBuf;

	nEndingDelimLen = Q_strlen( pEndingDelim );
	int nStartGet = TellGet();
	EatWhiteSpace();
	while ( *pStartingDelim )
	{
		char nCurrChar = *pStartingDelim++;
		if ( !isspace( nCurrChar ) )
		{
			if ( tolower( GetChar() ) != tolower( nCurrChar ) )
				goto parseFailed;
		}
		else
		{
			EatWhiteSpace();
		}
	}

	EatWhiteSpace();
	nTokenStart = TellGet();
	if ( !GetToken( pEndingDelim ) )
		goto parseFailed;

	nCurrentGet = TellGet();
	nCharsToCopy = nCurrentGet - nEndingDelimLen - nTokenStart;
	if ( nCharsToCopy >= nMaxLen )
		nCharsToCopy = nMaxLen - 1;
	if ( nCharsToCopy > 0 )
	{
		SeekGet( SEEK_HEAD, nTokenStart );
		Get( pString, nCharsToCopy );
		if ( !IsValid() )
			goto parseFailed;
		while ( nCharsToCopy && isspace( pString[nCharsToCopy - 1] ) )
			--nCharsToCopy;
	}
	pString[nCharsToCopy] = 0;
	SeekGet( SEEK_HEAD, nCurrentGet );
	return true;

parseFailed:
	SeekGet( SEEK_HEAD, nStartGet );
	*pString = 0;
	return false;
}

void CUtlBuffer::Put( const void *pMem, int size )
{
	if ( size > 0 && CheckPut( size ) )
	{
		memcpy( PeekPut(), pMem, size );
		m_Put += size;
		AddNullTermination();
	}
}

void CUtlBuffer::PutString( const char *pString )
{
	if ( !IsText() )
	{
		if ( pString )
		{
			int nLen = Q_strlen( pString );
			Put( pString, nLen + 1 );
		}
		else
		{
			if ( CheckPut( 1 ) )
			{
				m_Memory[m_Put] = 0;
				m_Put += sizeof( char );
				AddNullTermination();
			}
		}
	}
	else if ( pString )
	{
		int nTabCount = ( m_Flags & AUTO_TABS_DISABLED ) ? 0 : m_nTab;
		if ( nTabCount > 0 )
		{
			if ( WasLastCharacterCR() )
				PutTabs();

			const char *pEndl = strchr( pString, '\n' );
			while ( pEndl )
			{
				// Keep the original unsigned i386 address arithmetic.
				size_t nSize = (size_t)pEndl - (size_t)pString + 1;
				Put( pString, nSize );
				pString = pEndl + 1;
				if ( *pString )
				{
					PutTabs();
					pEndl = strchr( pString, '\n' );
				}
				else
				{
					pEndl = NULL;
				}
			}
		}
		size_t nLen = Q_strlen( pString );
		if ( nLen )
			Put( pString, nLen );
	}
}

inline void CUtlBuffer::PutDelimitedCharInternal( CUtlCharConversion *pConv, char c )
{
	int l = pConv->GetConversionLength( c );
	if ( !l )
	{
		PutChar( c );
	}
	else
	{
		PutChar( pConv->GetEscapeChar() );
		Put( pConv->GetConversionString( c ), l );
	}
}

void CUtlBuffer::PutDelimitedChar( CUtlCharConversion *pConv, char c )
{
	if ( !IsText() || !pConv )
	{
		PutChar( c );
		return;
	}
	PutDelimitedCharInternal( pConv, c );
}

void CUtlBuffer::PutDelimitedString( CUtlCharConversion *pConv, const char *pString )
{
	if ( !IsText() || !pConv )
	{
		PutString( pString );
		return;
	}

	if ( WasLastCharacterCR() )
		PutTabs();
	Put( pConv->GetDelimiter(), pConv->GetDelimiterLength() );
	int nLen = pString ? Q_strlen( pString ) : 0;
	for ( int i = 0; i < nLen; ++i )
	{
		PutDelimitedCharInternal( pConv, pString[i] );
	}

	if ( WasLastCharacterCR() )
		PutTabs();
	Put( pConv->GetDelimiter(), pConv->GetDelimiterLength() );
}

void CUtlBuffer::VaPrintf( const char *pFmt, va_list list )
{
	char temp[2048];
	Q_vsnprintf( temp, sizeof( temp ), pFmt, list );
	PutString( temp );
}

void CUtlBuffer::Printf( const char *pFmt, ... )
{
	va_list args;
	va_start( args, pFmt );
	VaPrintf( pFmt, args );
	va_end( args );
}

void CUtlBuffer::SetOverflowFuncs( UtlBufferOverflowFunc_t getFunc, UtlBufferOverflowFunc_t putFunc )
{
	m_GetOverflowFunc = getFunc;
	m_PutOverflowFunc = putFunc;
}

bool CUtlBuffer::OnPutOverflow( int nSize )
{
	return ( this->*m_PutOverflowFunc )( nSize );
}

bool CUtlBuffer::OnGetOverflow( int nSize )
{
	return ( this->*m_GetOverflowFunc )( nSize );
}

bool CUtlBuffer::PutOverflow( int nSize )
{
	if ( m_Memory.IsExternallyAllocated() )
	{
		if ( !IsGrowable() )
			return false;
		m_Memory.ConvertToGrowableMemory( 0 );
	}

	int nGrowDelta = m_Put + nSize - Size();
	if ( nGrowDelta > 0 )
		m_Memory.Grow( nGrowDelta );

	return true;
}

bool CUtlBuffer::GetOverflow( int nSize )
{
	return false;
}

bool CUtlBuffer::CheckPut( int nSize )
{
	if ( ( m_Error & PUT_OVERFLOW ) || IsReadOnly() )
		return false;

	if ( m_Put < 0 || Size() < m_Put + nSize )
	{
		if ( !OnPutOverflow( nSize ) )
		{
			m_Error |= PUT_OVERFLOW;
			return false;
		}
	}
	return true;
}

void CUtlBuffer::SeekPut( SeekType_t type, int offset )
{
	switch ( type )
	{
	case SEEK_HEAD:
		m_Put = offset;
		break;
	case SEEK_CURRENT:
		m_Put += offset;
		break;
	case SEEK_TAIL:
		m_Put = m_nMaxPut - offset;
		break;
	}

	AddNullTermination();
}

void CUtlBuffer::SetLittleEndian( bool littleendian )
{
	m_bLittleEndian = littleendian;
}

void CUtlBuffer::AddNullTermination()
{
	if ( m_Put > m_nMaxPut )
	{
		if ( !IsReadOnly() && !( m_Error & PUT_OVERFLOW ) && IsText() )
		{
			if ( CheckPut( 1 ) )
				m_Memory[m_Put] = 0;
			else
				m_Error &= ~PUT_OVERFLOW;
		}
		m_nMaxPut = m_Put;
	}
}

bool CUtlBuffer::ConvertCRLF( CUtlBuffer &outBuf )
{
	if ( !IsText() || !outBuf.IsText() )
		return false;
	if ( ContainsCRLF() == outBuf.ContainsCRLF() )
		return false;

	int nInCount = TellMaxPut();
	outBuf.Purge();
	outBuf.EnsureCapacity( nInCount );

	bool bFromCRLF = ContainsCRLF();
	int nGet = TellGet();
	int nPut = TellPut();
	int nGetDelta = 0;
	int nPutDelta = 0;

	const char *pBase = (const char *)Base();
	int nCurrGet = 0;
	while ( nCurrGet < nInCount )
	{
		const char *pCurr = pBase + nCurrGet;
		if ( bFromCRLF )
		{
			const char *pNext = Q_strnistr( pCurr, "\r\n", nInCount - nCurrGet );
			if ( !pNext )
			{
				outBuf.Put( pCurr, nInCount - nCurrGet );
				break;
			}
			int nBytes = pNext - pCurr;
			outBuf.Put( pCurr, nBytes );
			outBuf.PutChar( '\n' );
			nCurrGet += nBytes + 2;
			if ( nCurrGet - 1 <= nGet )
				--nGetDelta;
			if ( nCurrGet - 1 <= nPut )
				--nPutDelta;
		}
		else
		{
			const char *pNext = Q_strnchr( pCurr, '\n', nInCount - nCurrGet );
			if ( !pNext )
			{
				outBuf.Put( pCurr, nInCount - nCurrGet );
				break;
			}
			int nBytes = pNext - pCurr;
			outBuf.Put( pCurr, nBytes );
			outBuf.PutChar( '\r' );
			outBuf.PutChar( '\n' );
			nCurrGet += nBytes + 1;
			if ( nCurrGet <= nGet )
				++nGetDelta;
			if ( nCurrGet <= nPut )
				++nPutDelta;
		}
	}

	outBuf.SeekGet( SEEK_HEAD, nGet + nGetDelta );
	outBuf.SeekPut( SEEK_HEAD, nPut + nPutDelta );
	return true;
}

void CUtlBuffer::Swap( CUtlBuffer &buf )
{
	::swap( m_Get, buf.m_Get );
	::swap( m_Put, buf.m_Put );
	::swap( m_nMaxPut, buf.m_nMaxPut );
	::swap( m_Error, buf.m_Error );
	m_Memory.Swap( buf.m_Memory );
}
