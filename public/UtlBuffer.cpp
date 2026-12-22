#include "UtlBuffer.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

CUtlBuffer::CUtlBuffer( int growSize, int initSize, bool text )
	: m_Memory( growSize, initSize )
{
	m_Error = 0;
	m_Get = 0;
	m_Put = 0;
	m_Flags = 0;
	if ( text )
	{
		m_Flags |= TEXT_BUFFER;
	}
}

CUtlBuffer::CUtlBuffer( const void *pBuffer, int size, bool text )
	: m_Memory( (unsigned char *)pBuffer, size )
{
	m_Error = 0;
	m_Get = 0;
	m_Put = 0;
	m_Flags = 0;
	if ( text )
	{
		m_Flags |= TEXT_BUFFER;
	}
}

void CUtlBuffer::EnsureCapacity( int num )
{
	m_Memory.EnsureCapacity( num );
}

void CUtlBuffer::Get( void *pMem, int size )
{
	memcpy( pMem, PeekGet(), size );
	m_Get += size;
}

void CUtlBuffer::EatWhiteSpace()
{
	if ( IsText() && IsValid() )
	{
		int lastpos = Size();
		while ( m_Get < lastpos )
		{
			if ( !isspace( (char)m_Memory[m_Get] ) )
			{
				break;
			}
			m_Get += sizeof( char );
		}
	}
}

void CUtlBuffer::GetString( char *pString )
{
	if ( !IsValid() )
	{
		*pString = 0;
		return;
	}
	if ( !IsText() )
	{
		int len = strlen( (const char *)&m_Memory[m_Get] ) + 1;
		Get( pString, len );
	}
	else
	{
		EatWhiteSpace();
		int lastpos = Size();
		while ( m_Get < lastpos )
		{
			char c = m_Memory[m_Get];
			if ( isspace( c ) || !c )
			{
				break;
			}
			*pString++ = c;
			m_Get += sizeof( char );
		}
		*pString = 0;
	}
}

bool CUtlBuffer::CheckGet( int size )
{
	if ( !IsValid() )
	{
		return false;
	}
	if ( m_Get + size > Size() )
	{
		m_Error |= GET_OVERFLOW;
		return false;
	}
	return true;
}

void CUtlBuffer::SeekGet( SeekType_t type, int offset )
{
	switch ( type )
	{
	case SEEK_HEAD: m_Get = offset; break;
	case SEEK_CURRENT: m_Get += offset; break;
	case SEEK_TAIL: m_Get = Size() - offset; break;
	}
}

int CUtlBuffer::VaScanf( const char *pFmt, va_list list )
{
	if ( !IsValid() || !IsText() )
	{
		return 0;
	}
	int numScanned = 0;
	char c;
	char *pEnd;
	while ( ( c = *pFmt++ ) != 0 )
	{
		if ( m_Get >= Size() )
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
			if ( !type ) return numScanned;
			switch ( type )
			{
			case 'c':
			{
				char *ch = va_arg( list, char * );
				*ch = m_Memory[m_Get];
				++m_Get;
				break;
			}
			case 'd':
			case 'i':
			{
				int *i = va_arg( list, int * );
				*i = strtol( (const char *)PeekGet(), &pEnd, 10 );
				if ( pEnd == PeekGet() )
				{
					return numScanned;
				}
				m_Get = pEnd - (char *)Base();
				break;
			}
			case 'u':
			{
				unsigned int *u = va_arg( list, unsigned int * );
				*u = strtoul( (const char *)PeekGet(), &pEnd, 10 );
				if ( pEnd == PeekGet() )
				{
					return numScanned;
				}
				m_Get = pEnd - (char *)Base();
				break;
			}
			case 'f':
			{
				float *f = va_arg( list, float * );
				*f = strtod( (const char *)PeekGet(), &pEnd );
				if ( pEnd == PeekGet() )
				{
					return numScanned;
				}
				m_Get = pEnd - (char *)Base();
				break;
			}
			case 's':
			{
				char *s = va_arg( list, char * );
				GetString( s );
				break;
			}
			default:
				return numScanned;
			}
			numScanned++;
			break;
		}
		default:
			if ( (int)c != (int)m_Memory[m_Get] )
			{
				return numScanned;
			}
			m_Get++;
			break;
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

void CUtlBuffer::Put( const void *pMem, int size )
{
	if ( CheckPut( size ) )
	{
		memcpy( &m_Memory[m_Put], pMem, size );
		m_Put += size;
	}
}

void CUtlBuffer::PutString( const char *pString )
{
	int len = strlen( pString );
	if ( !IsText() )
	{
		len++;
	}
	Put( pString, len );
}

void CUtlBuffer::VaPrintf( const char *pFmt, va_list list )
{
	char temp[2048];
	int len = vsprintf( temp, pFmt, list );
	if ( !IsText() )
	{
		len++;
	}
	Put( temp, len );
}

void CUtlBuffer::Printf( const char *pFmt, ... )
{
	va_list args;
	va_start( args, pFmt );
	VaPrintf( pFmt, args );
	va_end( args );
}

bool CUtlBuffer::CheckPut( int size )
{
	if ( !IsValid() )
	{
		return false;
	}
	while ( Size() < m_Put + size )
	{
		if ( m_Memory.IsExternallyAllocated() )
		{
			m_Error |= PUT_OVERFLOW;
			return false;
		}
		m_Memory.Grow();
	}
	return true;
}

void CUtlBuffer::SeekPut( SeekType_t type, int offset )
{
	switch ( type )
	{
	case SEEK_HEAD: m_Put = offset; break;
	case SEEK_CURRENT: m_Put += offset; break;
	case SEEK_TAIL: m_Put = Size() - offset; break;
	}
}
