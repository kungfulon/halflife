#include <stdio.h>
#include <string.h>
#include <strings.h>

const char *Info_ValueForKey( const char *s, const char *key )
{
	char pkey[512];
	static char value[4][512];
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
		while ( *s != '\\' && nCount < sizeof( pkey ) - 1 )
		{
			if ( !*s )
				return "";
			*o++ = *s++;
			nCount++;
		}
		*o = 0;
		s++;

		o = value[valueindex];
		nCount = 0;
		while ( *s != '\\' && *s && nCount < sizeof( value[0] ) - 1 )
		{
			if ( !*s )
				return "";
			*o++ = *s++;
			nCount++;
		}
		*o = 0;

		if ( !strcasecmp( key, pkey ) )
			return value[valueindex];
		if ( !*s )
			return "";
		s++;
	}
}

void Info_RemoveKey( char *s, const char *key )
{
	char *start;
	char pkey[512], value[512];
	char *o;

	if ( strstr( key, "\\" ) )
		return;

	while ( 1 )
	{
		int nCount;

		start = s;
		if ( *s == '\\' )
			s++;
		o = pkey;
		nCount = 0;
		while ( *s != '\\' && nCount < sizeof( pkey ) - 1 )
		{
			if ( !*s )
				return;
			*o++ = *s++;
			nCount++;
		}
		*o = 0;
		s++;

		o = value;
		nCount = 0;
		while ( *s != '\\' && *s && nCount < sizeof( value ) - 1 )
		{
			if ( !*s )
				return;
			*o++ = *s++;
			nCount++;
		}
		*o = 0;

		if ( !strcasecmp( key, pkey ) )
		{
			strcpy( start, s );
			return;
		}
		if ( !*s )
			return;
	}
}

void Info_RemovePrefixedKeys( char *start, char prefix )
{
	char *s = start;
	char pkey[512], value[512];
	char *o;

	while ( 1 )
	{
		int nCount;

		if ( *s == '\\' )
			s++;
		o = pkey;
		nCount = 0;
		while ( *s != '\\' && nCount < sizeof( pkey ) - 1 )
		{
			if ( !*s )
				return;
			*o++ = *s++;
			nCount++;
		}
		*o = 0;
		s++;

		o = value;
		nCount = 0;
		while ( *s != '\\' && *s && nCount < sizeof( value ) - 1 )
		{
			if ( !*s )
				return;
			*o++ = *s++;
			nCount++;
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

bool Info_IsKeyImportant( const char *key )
{
	return key[0] == '*' || !strcasecmp( key, "tracker" );
}

char *Info_FindLargestKey( char *s, int maxsize )
{
	char key[256], value[256], *o;
	static char largest_key[256];
	int largest_size;

	largest_size = 0;
	largest_key[0] = 0;
	if ( *s == '\\' )
		s++;
	while ( *s )
	{
		int nCount;
		int size;

		o = key;
		nCount = 0;
		while ( *s && *s != '\\' && nCount < sizeof( key ) - 1 )
		{
			*o++ = *s++;
			nCount++;
		}
		*o = 0;
		size = strlen( key );
		if ( !*s )
			break;
		s++;

		o = value;
		nCount = 0;
		while ( *s && *s != '\\' && nCount < sizeof( value ) - 1 )
		{
			*o++ = *s++;
			nCount++;
		}
		*o = 0;
		if ( *s )
			s++;
		size += strlen( value );
		if ( size > largest_size && !Info_IsKeyImportant( key ) )
		{
			strcpy( largest_key, key );
			largest_size = size;
		}
	}
	return largest_key;
}

void Info_SetValueForStarKey( char *s, const char *key, const char *value, int maxsize )
{
	char news[1024], *v;
	int c;

	if ( strstr( key, "\\" ) || strstr( value, "\\" ) )
		return;
	if ( strstr( key, ".." ) || strstr( value, ".." ) )
		return;
	if ( strstr( key, "\"" ) || strstr( value, "\"" ) )
		return;
	if ( strlen( key ) >= 128 || strlen( value ) >= 128 )
		return;

	Info_RemoveKey( s, key );
	if ( !value || !strlen( value ) )
		return;

	sprintf( news, "\\%s\\%s", key, value );
	if ( (int)(strlen( news ) + strlen( s )) >= maxsize )
	{
		char *largekey;
		if ( !Info_IsKeyImportant( key ) )
			return;
		do
		{
			largekey = Info_FindLargestKey( s, maxsize );
			Info_RemoveKey( s, largekey );
		} while ( (int)(strlen( news ) + strlen( s )) >= maxsize && *largekey );

		if ( !*largekey )
			return;
	}

	s += strlen( s );
	v = news;
	while ( *v )
	{
		c = (unsigned char)*v++;
		c &= 127;
		if ( c > 13 )
			*s++ = c;
	}
	*s = 0;
}

void Info_SetValueForKey( char *s, const char *key, const char *value, int maxsize )
{
	if ( key[0] == '*' )
		return;
	Info_SetValueForStarKey( s, key, value, maxsize );
}
