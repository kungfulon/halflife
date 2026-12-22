#include "TokenLine.h"
#include <string.h>
#include <stdint.h>

TokenLine::~TokenLine()
{
}

bool TokenLine::SetLine( const char *newLine )
{
	m_tokenNumber = 0;
	if ( !newLine || strlen( newLine ) >= sizeof( m_fullLine ) - 1 )
	{
		memset( m_fullLine, 0, sizeof( m_fullLine ) );
		memset( m_tokenBuffer, 0, sizeof( m_tokenBuffer ) );
		return false;
	}

	strncpy( m_fullLine, newLine, sizeof( m_fullLine ) - 1 );
	m_fullLine[sizeof( m_fullLine ) - 1] = 0;
	strncpy( m_tokenBuffer, newLine, sizeof( m_tokenBuffer ) - 1 );
	m_tokenBuffer[sizeof( m_tokenBuffer ) - 1] = 0;

	char *charPointer = m_tokenBuffer;
	while ( *charPointer && m_tokenNumber < 128 )
	{
		while ( ( *charPointer <= ' ' || *charPointer > '~' ) && *charPointer )
			charPointer++;

		if ( *charPointer )
		{
			m_token[m_tokenNumber] = charPointer;
			if ( *charPointer == '"' )
			{
				m_token[m_tokenNumber]++;
				charPointer++;
				while ( *charPointer && *charPointer != '"' )
					charPointer++;
			}
			else
			{
				while ( *charPointer > ' ' && *charPointer <= '~' )
					charPointer++;
			}

			m_tokenNumber++;
			if ( *charPointer )
			{
				*charPointer = 0;
				charPointer++;
			}
		}
	}
	return m_tokenNumber != 128;
}

char *TokenLine::GetLine()
{
	return m_fullLine;
}

char *TokenLine::GetToken( int i )
{
	if ( i >= m_tokenNumber )
		return NULL;
	return m_token[i];
}

char *TokenLine::CheckToken( char *parm )
{
	for ( int i = 0; i < m_tokenNumber; i++ )
	{
		if ( m_token[i] )
		{
			if ( !strcmp( parm, m_token[i] ) )
			{
				// Scout loads the next word even for the last token. Copy its
				// representation without evaluating an unused pointer. If the
				// array is full, that word is the count and is discarded.
				char *ret;
				static_assert( sizeof( m_tokenNumber ) == sizeof( ret ), "i386 TokenLine layout" );
				__builtin_memcpy( &ret, (const unsigned char *)this +
					( (uintptr_t)&m_token[1] - (uintptr_t)this ) + i * sizeof( ret ), sizeof( ret ) );
				if ( i + 1 == m_tokenNumber )
					return (char *)"";
				return ret;
			}
		}
	}
	return NULL;
}

int TokenLine::CountToken()
{
	int c = 0;
	for ( int i = 0; i < m_tokenNumber; i++ )
		if ( m_token[i] )
			c++;
	return c;
}

char *TokenLine::GetRestOfLine( int i )
{
	if ( i >= m_tokenNumber )
		return NULL;
	return m_fullLine + ( m_token[i] - m_tokenBuffer );
}

TokenLine::TokenLine( char *string )
{
	SetLine( string );
}

TokenLine::TokenLine()
{
}
