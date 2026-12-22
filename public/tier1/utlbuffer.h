#ifndef TIER1_UTLBUFFER_H
#define TIER1_UTLBUFFER_H
#ifdef _WIN32
#pragma once
#endif

#include "utlmemory.h"
#include "tier0/platform.h"
#include <stdarg.h>
typedef short int16;
class CUtlCharConversion
{
public:
	struct ConversionArray_t
	{
		char m_nActualChar;
		char *m_pReplacementString;
	};

	CUtlCharConversion( char nEscapeChar, const char *pDelimiter, int nCount, ConversionArray_t *pArray );
	char GetEscapeChar() const;
	const char *GetDelimiter() const;
	int GetDelimiterLength() const;
	const char *GetConversionString( char c ) const;
	int GetConversionLength( char c ) const;
	int MaxConversionLength() const;
	virtual char FindConversion( const char *pString, int *pLength );

private:
	struct ConversionInfo_t
	{
		int m_nLength;
		char *m_pReplacementString;
	};
	char m_nEscapeChar;
	const char *m_pDelimiter;
	int m_nDelimiterLength;
	int m_nCount;
	int m_nMaxConversionLength;
	char m_pList[255];
	ConversionInfo_t m_pReplacements[255];
};

CUtlCharConversion *GetCStringCharConversion();
CUtlCharConversion *GetNoEscCharConversion();

// This tier1 layout is only declared in libvstdlib. Its separate legacy
// UtlBuffer.cpp object uses the older public/UtlBuffer.h interface.
class CUtlBuffer
{
public:
	enum SeekType_t
	{
		SEEK_HEAD,
		SEEK_CURRENT,
		SEEK_TAIL
	};
	enum BufferFlags_t
	{
		TEXT_BUFFER = 1,
		EXTERNAL_GROWABLE = 2,
		CONTAINS_CRLF = 4,
		READ_ONLY = 8,
		AUTO_TABS_DISABLED = 16
	};
	typedef bool ( CUtlBuffer::*UtlBufferOverflowFunc_t )( int );

protected:
	enum
	{
		PUT_OVERFLOW = 1,
		GET_OVERFLOW = 2,
		MAX_ERROR_FLAG = 2
	};
	CUtlMemory<unsigned char> m_Memory;
	int m_Get;
	int m_Put;
	bool m_bLittleEndian;
	unsigned char m_Reserved;
	int m_nTab;
	int m_nMaxPut;
	uint8 m_Error;
	uint8 m_Flags;
	UtlBufferOverflowFunc_t m_GetOverflowFunc;
	UtlBufferOverflowFunc_t m_PutOverflowFunc;

public:
	CUtlBuffer( int growSize = 0, int initSize = 0, int nFlags = 0 );
	CUtlBuffer( const void *, int, int = 0 );
	unsigned char GetFlags( void ) const;
	void SetBufferType( bool, bool );
	void EnsureCapacity( int );
	void SetExternalBuffer( void *, int, int, int );
	void Clear( void );
	void Purge( void );
	void Swap( CUtlBuffer & );
	void SetLittleEndian( bool );
	char GetChar( void );
	uint8 GetUint8( void );
	short GetShort( void );
	unsigned short GetUnsignedShort( void );
	int GetInt( void );
	int GetIntHex( void );
	unsigned int GetUnsignedInt( void );
	int16 GetInt16( void );
	uint64 GetUint64( void );
	float GetFloat( void );
	double GetDouble( void );
	void GetString( char *, int );
	void Get( void *, int );
	int GetUpTo( void *, int );
	void GetDelimitedString( CUtlCharConversion *, char *, int );
	char GetDelimitedChar( CUtlCharConversion * );
	int PeekStringLength( void );
	int PeekDelimitedStringLength( CUtlCharConversion *, bool );
	int Scanf( const char *, ... );
	int VaScanf( const char *, va_list );
	void EatWhiteSpace( void );
	bool EatCPPComment( void );
	bool ParseToken( const char *, const char *, char *, int );
	bool GetToken( const char * );
	void PutChar( char );
	void PutUint8( uint8 );
	void PutShort( short );
	void PutUnsignedShort( unsigned short );
	void PutInt( int );
	void PutUnsignedInt( unsigned int );
	void PutInt16( int16 );
	void PutUint64( uint64 );
	void PutFloat( float );
	void PutDouble( double );
	void PutString( const char * );
	void Put( const void *, int );
	void PutDelimitedString( CUtlCharConversion *, const char * );
	void PutDelimitedChar( CUtlCharConversion *, char );
	void Printf( const char *, ... );
	void VaPrintf( const char *, va_list );
	void *PeekPut( int = 0 );
	const void *PeekGet( int = 0 ) const;
	const void *PeekGet( int, int );
	int TellMaxPut( void ) const;
	int GetBytesRemaining( void ) const;
	int TellPut( void ) const;
	int TellGet( void ) const;
	void SeekPut( SeekType_t, int );
	void SeekGet( SeekType_t, int );
	const void *Base( void ) const;
	void *Base( void );
	int Size( void ) const;
	bool IsText( void ) const;
	bool IsGrowable( void ) const;
	bool IsValid( void ) const;
	bool ContainsCRLF( void ) const;
	bool IsReadOnly( void ) const;
	bool ConvertCRLF( CUtlBuffer & );
	void PushTab( void );
	void PopTab( void );
	void EnableTabs( bool );

protected:
	void SetOverflowFuncs( UtlBufferOverflowFunc_t, UtlBufferOverflowFunc_t );
	bool OnPutOverflow( int );
	bool OnGetOverflow( int );
	bool CheckPut( int );
	bool CheckGet( int );
	void AddNullTermination( void );
	void PutLittleEndianData( int, void * );
	bool WasLastCharacterCR( void );
	void PutTabs( void );
	char GetDelimitedCharInternal( CUtlCharConversion * );
	void PutDelimitedCharInternal( CUtlCharConversion *, char );
	bool PutOverflow( int );
	bool GetOverflow( int );
	bool PeekStringMatch( int, const char *, int );
	int PeekWhiteSpace( int = 0 );
	bool CheckPeekGet( int, int );
	bool CheckArbitraryPeekGet( int, int & );
};

inline int CUtlBuffer::TellGet() const { return m_Get; }

inline int CUtlBuffer::GetBytesRemaining() const { return m_nMaxPut - m_Get; }

inline const void *CUtlBuffer::PeekGet( int offset ) const { return &m_Memory[m_Get + offset]; }

inline char CUtlBuffer::GetChar()
{
	char c;
	if ( !IsText() )
	{
		if ( CheckGet( sizeof( char ) ) )
		{
			c = *(const char *)PeekGet();
			m_Get += sizeof( char );
		}
		else
		{
			c = 0;
		}
	}
	else
	{
		c = 0;
		Scanf( "%c", &c );
	}
	return c;
}

inline unsigned int CUtlBuffer::GetUnsignedInt()
{
	unsigned int u;
	if ( !IsText() )
	{
		if ( CheckGet( sizeof( unsigned int ) ) )
		{
			u = *(const unsigned int *)PeekGet();
			m_Get += sizeof( unsigned int );
		}
		else
		{
			u = 0;
		}
	}
	else
	{
		u = 0;
		Scanf( "%u", &u );
	}
	return u;
}

inline int CUtlBuffer::TellPut() const { return m_Put; }

inline int CUtlBuffer::TellMaxPut() const { return m_nMaxPut; }

inline void *CUtlBuffer::PeekPut( int offset ) { return m_Memory.Base() + m_Put + offset; }

inline void CUtlBuffer::PutLittleEndianData( int nSize, void *pData )
{
	unsigned char *pOut = (unsigned char *)PeekPut();
	unsigned char *pIn = (unsigned char *)pData;
	for ( int i = 0; i < nSize; ++i )
		pOut[i] = pIn[nSize - 1 - i];
	m_Put += nSize;
	AddNullTermination();
}

inline bool CUtlBuffer::WasLastCharacterCR()
{
	if ( !IsText() || !m_Put )
		return false;
	return m_Memory[m_Put - 1] == '\n';
}

inline void CUtlBuffer::PutTabs()
{
	int nTabCount = ( m_Flags & AUTO_TABS_DISABLED ) ? 0 : m_nTab;
	for ( int i = nTabCount; --i >= 0; )
	{
		if ( CheckPut( 1 ) )
		{
			m_Memory[m_Put] = '\t';
			m_Put += sizeof( char );
			AddNullTermination();
		}
	}
}

inline void CUtlBuffer::PutChar( char c )
{
	if ( WasLastCharacterCR() )
		PutTabs();
	if ( CheckPut( 1 ) )
	{
		m_Memory[m_Put] = c;
		m_Put += sizeof( char );
		AddNullTermination();
	}
}

inline void CUtlBuffer::PutUnsignedInt( unsigned int u )
{
	if ( !IsText() )
	{
		if ( CheckPut( sizeof( unsigned int ) ) )
		{
			if ( !m_bLittleEndian )
			{
				*(unsigned int *)PeekPut() = u;
				m_Put += sizeof( unsigned int );
				AddNullTermination();
			}
			else
			{
				unsigned int data = u;
				PutLittleEndianData( sizeof( unsigned int ), &data );
			}
		}
	}
	else
	{
		Printf( "%u", u );
	}
}

inline bool CUtlBuffer::IsText() const { return ( m_Flags & TEXT_BUFFER ) != 0; }

inline bool CUtlBuffer::IsGrowable() const { return ( m_Flags & EXTERNAL_GROWABLE ); }

inline bool CUtlBuffer::IsValid() const { return !m_Error; }

inline bool CUtlBuffer::ContainsCRLF() const { return IsText() && ( m_Flags & CONTAINS_CRLF ); }

inline bool CUtlBuffer::IsReadOnly() const { return ( m_Flags & READ_ONLY ) != 0; }

inline void *CUtlBuffer::Base() { return m_Memory.Base(); }

inline const void *CUtlBuffer::Base() const { return m_Memory.Base(); }

inline int CUtlBuffer::Size() const { return m_Memory.NumAllocated(); }

inline unsigned char CUtlBuffer::GetFlags() const { return m_Flags; }

inline void CUtlBuffer::Clear()
{
	m_Get = 0;
	m_Put = 0;
	m_Error = 0;
	m_nMaxPut = -1;
	AddNullTermination();
}

inline void CUtlBuffer::Purge()
{
	m_Get = 0;
	m_Put = 0;
	m_nMaxPut = 0;
	m_Error = 0;
	m_Memory.Purge();
}

// Keep the i386 callback representation and buffer layout visible in the
// ABI checks even when a translation unit only includes this declaration.
#if defined( __i386__ )
static constexpr CUtlBuffer::UtlBufferOverflowFunc_t kUtlBufferNullOverflow = nullptr;
static_assert( sizeof( kUtlBufferNullOverflow ) == 8 && sizeof( CUtlBuffer ) == 52, "tier1 CUtlBuffer ABI" );
#endif

#endif // TIER1_UTLBUFFER_H
