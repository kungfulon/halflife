#ifndef UTLBUFFER_H
#define UTLBUFFER_H
#ifdef _WIN32
#pragma once
#endif

#include "UtlMemory.h"
#include <stdarg.h>

class CUtlBuffer
{
public:
	enum SeekType_t
	{
		SEEK_HEAD = 0,
		SEEK_CURRENT,
		SEEK_TAIL
	};

	CUtlBuffer( int growSize = 0, int initSize = 0, bool text = false );
	CUtlBuffer( const void *pBuffer, int size, bool text = false );
	void EnsureCapacity( int num );
	char GetChar();
	unsigned char GetUnsignedChar();
	short GetShort();
	unsigned short GetUnsignedShort();
	int GetInt();
	unsigned int GetUnsignedInt();
	float GetFloat();
	double GetDouble();
	void GetString( char *pString );
	void Get( void *pMem, int size );
	int Scanf( const char *pFmt, ... );
	int VaScanf( const char *pFmt, va_list list );
	void EatWhiteSpace();

	void PutChar( char c );
	void PutUnsignedChar( unsigned char c );
	void PutShort( short s );
	void PutUnsignedShort( unsigned short s );
	void PutInt( int i );
	void PutUnsignedInt( unsigned int u );
	void PutFloat( float f );
	void PutDouble( double d );
	void PutString( const char *pString );
	void Put( const void *pMem, int size );
	void Printf( const char *pFmt, ... );
	void VaPrintf( const char *pFmt, va_list list );
	void *PeekPut( int offset = 0 ) { return &m_Memory[m_Put + offset]; }
	const void *PeekGet( int offset = 0 ) const { return &m_Memory[m_Get + offset]; }
	int TellPut() const { return m_Put; }
	int TellGet() const { return m_Get; }
	void SeekPut( SeekType_t type, int offset );
	void SeekGet( SeekType_t type, int offset );
	const void *Base() const { return m_Memory.Base(); }
	void *Base() { return m_Memory.Base(); }
	int Size() const { return m_Memory.NumAllocated(); }
	bool IsText() const { return ( m_Flags & TEXT_BUFFER ) != 0; }
	bool IsValid() const { return m_Error == 0; }
	void Clear();

private:
	enum
	{
		PUT_OVERFLOW = 1,
		GET_OVERFLOW = 2
	};
	enum
	{
		TEXT_BUFFER = 1
	};

	bool CheckPut( int size );
	bool CheckGet( int size );
	CUtlMemory<unsigned char> m_Memory;
	int m_Get;
	int m_Put;
	unsigned char m_Error;
	unsigned char m_Flags;
};

inline int CUtlBuffer::GetInt()
{
	int i;
	if ( !IsText() )
	{
		if ( CheckGet( sizeof( i ) ) )
		{
			i = *(const int *)PeekGet();
			m_Get += sizeof( i );
		}
		else
			i = 0;
	}
	else
		Scanf( "%d", &i );
	return i;
}

inline void CUtlBuffer::PutChar( char c )
{
	if ( !IsText() )
	{
		if ( CheckPut( sizeof( c ) ) )
		{
			*(char *)PeekPut() = c;
			m_Put += sizeof( c );
		}
	}
	else
	{
		Printf( "%c", c );
	}
}

inline void CUtlBuffer::PutUnsignedShort( unsigned short s )
{
	if ( !IsText() )
	{
		if ( CheckPut( sizeof( s ) ) )
		{
			*(unsigned short *)PeekPut() = s;
			m_Put += sizeof( s );
		}
	}
	else
		Printf( "%u", s );
}

inline void CUtlBuffer::PutInt( int i )
{
	if ( !IsText() )
	{
		if ( CheckPut( sizeof( i ) ) )
		{
			*(int *)PeekPut() = i;
			m_Put += sizeof( i );
		}
	}
	else
		Printf( "%d", i );
}

#endif // UTLBUFFER_H
