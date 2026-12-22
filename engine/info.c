#include <ctype.h>
#include "engine_common.h"
#include "conprint.h"
#include "unicode_strtools_c.h"
#include "info.h"

const char *Info_ValueForKey( const char *s, const char *key )
{
	char pkey[128];
	static char value[4][128];
	static int valueindex;
	char *o;

	valueindex = (valueindex + 1) % 4;
	if ( *s == '\\' )
		s++;
	while ( 1 )
	{
		int nCount;

		o = pkey;
		nCount = 0;
		while ( *s != '\\' && ++nCount < 128 )
		{
			if ( !*s )
				return "";
			*o++ = *s++;
		}
		*o = 0;
		s++;

		o = value[valueindex];
		nCount = 0;
		while ( *s != '\\' && *s && ++nCount < 128 )
		{
			if ( !*s )
				return "";
			*o++ = *s++;
		}
		*o = 0;

		if ( !Q_strcmp( key, pkey ) )
			return value[valueindex];
		if ( !*s )
			return "";
		s++;
	}
}

void Info_RemoveKey( char *s, const char *key )
{
	char *start;
	char pkey[128], value[128];
	char *o;
	int cmpsize;

	cmpsize = strlen( key ) < sizeof( pkey ) - 1 ? strlen( key ) : sizeof( pkey ) - 1;
	if ( Q_strstr( key, "\\" ) )
	{
		Con_Printf( "Can't use a key with a \\\n" );
		return;
	}

	while ( 1 )
	{
		int nCount;

		start = s;
		if ( *s == '\\' )
			s++;
		o = pkey;
		nCount = 0;
		while ( *s != '\\' && ++nCount < 128 )
		{
			if ( !*s )
				return;
			*o++ = *s++;
		}
		*o = 0;
		s++;

		o = value;
		nCount = 0;
		while ( *s != '\\' && *s && ++nCount < 128 )
		{
			if ( !*s )
				return;
			*o++ = *s++;
		}
		*o = 0;

		if ( !Q_strncmp( key, pkey, cmpsize ) )
		{
			memmove( start, s, Q_strlen( s ) + 1 );
			return;
		}
		if ( !*s )
			return;
	}
}

void Info_RemovePrefixedKeys( char *start, char prefix )
{
	char *s = start;
	char pkey[128], value[128];
	char *o;

	while ( 1 )
	{
		int nCount;

		if ( *s == '\\' )
			s++;
		o = pkey;
		nCount = 0;
		while ( *s != '\\' && ++nCount < 128 )
		{
			if ( !*s )
				return;
			*o++ = *s++;
		}
		*o = 0;
		s++;

		o = value;
		nCount = 0;
		while ( *s != '\\' && *s && ++nCount < 128 )
		{
			if ( !*s )
				return;
			*o++ = *s++;
		}
		*o = 0;

		if ( pkey[0] == prefix )
		{
			Info_RemoveKey( start, pkey );
			s = start;
		}
		if ( !*s )
			return;
	}
}

qboolean Info_IsKeyImportant( const char *key )
{
	if ( key[0] == '*' )
		return true;
	if ( !Q_strcmp( key, "name" ) )
		return true;
	if ( !Q_strcmp( key, "model" ) )
		return true;
	if ( !Q_strcmp( key, "rate" ) )
		return true;
	if ( !Q_strcmp( key, "topcolor" ) )
		return true;
	if ( !Q_strcmp( key, "bottomcolor" ) )
		return true;
	if ( !Q_strcmp( key, "cl_updaterate" ) )
		return true;
	if ( !Q_strcmp( key, "cl_lw" ) )
		return true;
	if ( !Q_strcmp( key, "cl_lc" ) )
		return true;
	if ( !Q_strcmp( key, "*hltv" ) )
		return true;
	if ( !Q_strcmp( key, "*sid" ) )
		return true;
	return false;
}

char *Info_FindLargestKey( char *s, int maxsize )
{
	char key[128], value[128], *o;
	static char largest_key[128];
	int largest_size;

	largest_size = 0;
	largest_key[0] = 0;
	if ( *s == '\\' )
		s++;
	while ( *s )
	{
		int size, nCount;
		o = key;
		nCount = 0;
		while ( *s && *s != '\\' && ++nCount < 128 )
		{
			*o++ = *s++;
		}
		*o = 0;
		size = Q_strlen( key );
		if ( !*s )
			break;
		s++;

		o = value;
		nCount = 0;
		while ( *s && *s != '\\' && ++nCount < 128 )
		{
			*o++ = *s++;
		}
		*o = 0;
		if ( *s )
			s++;
		size += Q_strlen( value );
		if ( size > largest_size && !Info_IsKeyImportant( key ) )
		{
			Q_strncpy( largest_key, key, sizeof(largest_key) - 1 );
			largest_key[sizeof(largest_key)-1] = 0;
			largest_size = size;
		}
	}
	return largest_key;
}

void Info_SetValueForStarKey( char *s, const char *key, const char *value, int maxsize )
{
	char newVal[1024], *v;
	int c;

	if ( Q_strstr( key, "\\" ) || Q_strstr( value, "\\" ) )
	{
		Con_Printf( "Can't use keys or values with a \\\n" );
		return;
	}
	if ( Q_strstr( key, ".." ) || Q_strstr( value, ".." ) )
		return;
	if ( Q_strstr( key, "\"" ) || Q_strstr( value, "\"" ) )
	{
		Con_Printf( "Can't use keys or values with a \"\n" );
		return;
	}
	if ( Q_strlen( key ) <= 0 || Q_strlen( key ) >= 128 || Q_strlen( value ) >= 128 )
	{
		Con_Printf( "Keys and values must be < %i characters and > 0.\n", 128 );
		return;
	}
	if ( !Q_UnicodeValidate( value ) )
	{
		Con_Printf( "Values must be valid utf8 text\n" );
		return;
	}

	while ( *Info_ValueForKey( s, key ) )
		Info_RemoveKey( s, key );
	if ( !value || !Q_strlen( value ) )
		return;

	snprintf( newVal, sizeof(newVal), "\\%s\\%s", key, value );
	if ( Q_strlen( newVal ) + Q_strlen( s ) >= maxsize )
	{
		char *largekey;
		if ( Info_IsKeyImportant( key ) )
		{
			do
			{
				largekey = Info_FindLargestKey( s, maxsize );
				Info_RemoveKey( s, largekey );
			} while ( Q_strlen( newVal ) + Q_strlen( s ) >= maxsize && *largekey );

			if ( !*largekey )
			{
				Con_Printf( "Info string length exceeded\n" );
				return;
			}
		}
		else
		{
			Con_Printf( "Info string length exceeded\n" );
			return;
		}
	}

	s += Q_strlen( s );
	v = newVal;
	while ( *v )
	{
		c = (unsigned char)*v++;
		if ( !Q_stricmp( key, "team" ) )
			c = tolower( c );
		*s++ = c;
	}
	*s = 0;
}

void Info_SetValueForKey( char *s, const char *key, const char *value, int maxsize )
{
	if ( key[0] == '*' )
	{
		Con_Printf( "Can't set * keys\n" );
		return;
	}
	Info_SetValueForStarKey( s, key, value, maxsize );
}

void Info_Print( const char *s )
{
	char key[128], value[128], *o;
	int l;

	if ( *s == '\\' )
		s++;
	while ( *s )
	{
		int nCount;

		o = key;
		nCount = 0;
		while ( *s && *s != '\\' && ++nCount < 128 )
		{
			*o++ = *s++;
		}

		l = o - key;
		if ( l < 20 )
		{
			Q_memset( o, ' ', 20 - l );
			key[20] = 0;
		}
		else
			*o = 0;
		Con_Printf( "%s", key );
		if ( !*s )
		{
			Con_Printf( "MISSING VALUE\n" );
			return;
		}
		s++;
		o = value;
		nCount = 0;
		while ( *s && *s != '\\' && ++nCount < 128 )
		{
			*o++ = *s++;
		}
		*o = 0;
		if ( *s )
			s++;
		Con_Printf( "%s\n", value );
	}
}

int Info_IsValid( const char *s )
{
	char key[128], value[128], *o;

	if ( *s == '\\' )
		s++;
	while ( *s )
	{
		int nCount;
		o = key;
		nCount = 0;
		while ( *s && *s != '\\' )
		{
			if ( nCount >= 127 )
				return 0;
			*o++ = *s++;
			nCount++;
		}
		*o = 0;
		if ( !*s )
			return 0;
		s++;
		o = value;
		nCount = 0;
		while ( *s && *s != '\\' )
		{
			if ( nCount >= 127 )
				return 0;
			*o++ = *s++;
			nCount++;
		}
		*o = 0;
		if ( !Q_strlen( value ) )
			return 0;
		if ( *s )
			s++;
	}
	return 1;
}
