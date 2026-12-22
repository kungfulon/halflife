#include <wctype.h>
#include "UnicodeFileHelpers.h"
#include "UtlBuffer.h"

ucs2 *AdvanceOverWhitespace( ucs2 *Start )
{
	while ( *Start && iswspace( *Start ) )
	{
		Start++;
	}
	return Start;
}

ucs2 *ReadUnicodeToken( ucs2 *start, ucs2 *token, int tokenBufferSize, bool &quoted )
{
	start = AdvanceOverWhitespace( start );
	quoted = false;
	*token = 0;

	if ( !*start )
		return start;

	if ( *start == '"' )
	{
		quoted = true;
		start++;
		int count = 0;
		while ( *start && *start != '"' && count < tokenBufferSize )
		{
			if ( *start == '\\' && *( start + 1 ) == 'n' )
			{
				start++;
				*token = '\n';
			}
			else if ( *start == '\\' && *( start + 1 ) == '"' )
			{
				start++;
				*token = '"';
			}
			else
			{
				*token = *start;
			}
			start++;
			token++;
			count++;
		}

		if ( *start == '"' )
			start++;
	}
	else
	{
		int count = 0;
		while ( *start && !iswspace( *start ) && count < tokenBufferSize )
		{
			*token = *start;
			start++;
			token++;
			count++;
		}
	}

	*token = 0;
	return start;
}

ucs2 *ReadToEndOfLine( ucs2 *start )
{
	if ( !*start )
		return start;

	while ( *start )
	{
		if ( *start == '\r' || *start == '\n' )
			break;
		start++;
	}

	while ( *start == '\r' || *start == '\n' )
		start++;

	return start;
}

void WriteUnicodeString( CUtlBuffer &buf, const wchar_t *string, bool addQuotes )
{
	if ( addQuotes )
		buf.PutUnsignedShort( '"' );

	for ( const wchar_t *ws = string; *ws; ws++ )
	{
		if ( addQuotes && *ws == '"' )
			buf.PutUnsignedShort( '\\' );
		buf.PutUnsignedShort( *ws );
	}

	if ( addQuotes )
		buf.PutUnsignedShort( '"' );
}

void WriteAsciiStringAsUnicode( CUtlBuffer &buf, const char *string, bool addQuotes )
{
	if ( addQuotes )
		buf.PutUnsignedShort( '"' );

	for ( const char *sz = string; *sz; sz++ )
	{
		if ( addQuotes && *sz == '"' )
			buf.PutUnsignedShort( '\\' );
		buf.PutUnsignedShort( *sz );
	}

	if ( addQuotes )
		buf.PutUnsignedShort( '"' );
}
