#include "filesystem_helpers.h"
#include <stddef.h>

static characterset_t g_BreakSet;
static characterset_t g_BreakSetIncludingColons;

static void InitializeCharacterSets()
{
	static bool s_CharacterSetInitialized = false;
	if ( !s_CharacterSetInitialized )
	{
		CharacterSetBuild( &g_BreakSet, "{}()'" );
		CharacterSetBuild( &g_BreakSetIncludingColons, "{}()':" );
		s_CharacterSetInitialized = true;
	}
}

const char *ParseFile( const char *pFileBytes, char *pToken, bool *pWasQuoted, characterset_t *charset )
{
	if ( pWasQuoted )
		*pWasQuoted = false;

	if ( !pFileBytes )
		return NULL;

	InitializeCharacterSets();

	// The default character set treats colons as separate tokens.
	const bool com_ignorecolons = false;
	characterset_t &breaks = charset ? *charset : ( com_ignorecolons ? g_BreakSet : g_BreakSetIncludingColons );

	int c;
	int len = 0;
	pToken[0] = 0;

	// Comments are recognized only at the start of a token.
skipwhite:
	// Skip leading whitespace.
	while ( (c = *pFileBytes) <= ' ' )
	{
		if ( !c )
			return NULL;
		++pFileBytes;
	}

	// Skip to the end of the line.
	if ( c == '/' && pFileBytes[1] == '/' )
	{
		while ( *pFileBytes && *pFileBytes != '\n' )
			++pFileBytes;
		goto skipwhite;
	}

	// Skip a block comment, stopping at the first closing delimiter.
	if ( c == '/' && pFileBytes[1] == '*' )
	{
		// Consume the opening delimiter.
		pFileBytes += 2;

		while ( *pFileBytes )
		{
			if ( pFileBytes[0] == '*' &&
				 pFileBytes[1] == '/' )
			{
				pFileBytes += 2;
				break;
			}

			++pFileBytes;
		}
		goto skipwhite;
	}

	// The cursor advances past the closing quote
	// or the terminating NUL.
	if ( c == '"' )
	{
		if ( pWasQuoted )
			*pWasQuoted = true;

		++pFileBytes;
		while ( true )
		{
			c = *pFileBytes++;
			if ( c == '"' || !c )
			{
				pToken[len] = 0;
				return pFileBytes;
			}
			pToken[len] = c;
			++len;
		}
	}

	// Return a single break character.
	if ( breaks.set[c] )
	{
		pToken[0] = c;
		++pFileBytes;
		pToken[1] = 0;
		return pFileBytes;
	}

	// Read an unquoted word.
	do
	{
		pToken[len] = c;
		++pFileBytes;
		++len;
		c = *pFileBytes;
	}
	while ( !breaks.set[c] && c > ' ' );

	// Leave the separator for the next call.
	pToken[len] = 0;
	return pFileBytes;
}

char *ParseFile( char *pFileBytes, char *pToken, bool *pWasQuoted )
{
	return (char *)ParseFile( (const char *)pFileBytes, pToken, pWasQuoted, NULL );
}
