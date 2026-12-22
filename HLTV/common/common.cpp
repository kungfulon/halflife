#include "common.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <ctype.h>

char com_token[1024];
bool s_com_token_unget;

extern "C" void *Mem_ZeroMalloc( unsigned int size )
{
	return calloc( size, 1 );
}

int COM_BuildNumber()
{
	int m = 0;
	int d = 0;
	int y = 0;
	static int b = 0;
	if ( b ) return b;
	char *date = "Oct  8 2024";
	char *mon[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
	char mond[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
	for ( m = 0; m < 11; ++m )
	{
		if ( !strncmp( date, mon[m], 3 ) ) break;
		d += mond[m];
	}
	d += atoi( date + 4 ) - 1;
	y = atoi( date + 7 ) - 1900;
	b = d + (int)( ( y - 1 ) * 365.25 );
	if ( ( y % 4 ) == 0 && m > 1 ) ++b;
	b -= 34995;
	return b;
}

char *COM_TimeString()
{
	static char timedate[16];
	time_t ltime;
	time( &ltime );
	strftime( timedate, sizeof( timedate ), "%y%m%d%H%M", localtime( &ltime ) );
	return timedate;
}

char *COM_SkipPath( char *pathname )
{
	char *last = pathname;
	for ( char *p = pathname; *p; ++p )
		if ( *p == '\\' || *p == '/' ) last = p + 1;
	return last;
}

void COM_FileBase( char *in, char *out )
{
	int len, start, end;
	len = strlen( in );
	end = len - 1;
	while ( end && in[end] != '.' && in[end] != '/' && in[end] != '\\' ) --end;
	if ( in[end] == '.' ) --end;
	else end = len - 1;
	start = len - 1;
	while ( start >= 0 && in[start] != '/' && in[start] != '\\' ) --start;
	if ( start < 0 || ( in[start] != '/' && in[start] != '\\' ) ) start = 0;
	else ++start;
	len = end - start + 1;
	strncpy( out, in + start, len );
	out[len] = 0;
}

void COM_UngetToken() { s_com_token_unget = true; }

char *COM_Parse( char *data )
{
	int c;
	int len = 0;
	if ( s_com_token_unget )
	{
		s_com_token_unget = false;
		return data;
	}
	com_token[0] = 0;
	if ( !data ) return NULL;
skipwhite:
	while ( ( c = *data ) <= ' ' )
	{
		if ( !c ) return NULL;
		++data;
	}
	if ( c == '/' && data[1] == '/' )
	{
		while ( *data && *data != '\n' ) ++data;
		goto skipwhite;
	}
	if ( c == '"' )
	{
		++data;
		while ( true )
		{
			c = *data++;
			if ( c == '"' || !c ) break;
			com_token[len] = c;
			++len;
		}
		com_token[len] = 0;
		return data;
	}
	if ( c == '{' || c == '}' || c == '(' || c == ')' || c == '\'' || c == ',' || c == ':' )
	{
		com_token[0] = c;
		com_token[1] = 0;
		return data + 1;
	}
	do
	{
		com_token[len] = c;
		++data;
		++len;
		c = *data;
		if ( c == '{' || c == '}' || c == '(' || c == ')' || c == '\'' || c == ',' || c == ':' ) break;
	}
	while ( c > ' ' );
	com_token[len] = 0;
	return data;
}

char *COM_VarArgs( char *format, ... )
{
	static char string[1024];
	va_list argptr;
	va_start( argptr, format );
	vsnprintf( string, sizeof( string ), format, argptr );
	va_end( argptr );
	return string;
}

unsigned char COM_Nibble( char c )
{
	if ( c >= '0' && c <= '9' ) return c - '0';
	if ( c >= 'A' && c <= 'F' ) return c - 'A' + 10;
	if ( c >= 'a' && c <= 'f' ) return c - 'a' + 10;
	return '0';
}

void COM_HexConvert( const char *pszInput, int nInputLength, unsigned char *pOutput )
{
	unsigned char *p = pOutput;
	int i;
	const char *pIn;
	for ( i = 0; i < nInputLength; i += 2 )
	{
		pIn = pszInput + i;
		*p = ( COM_Nibble( pIn[0] ) << 4 ) | COM_Nibble( pIn[1] );
		++p;
	}
}

char *COM_BinPrintf( unsigned char *buf, int nLen )
{
	static char szReturn[4096];
	char szChunk[10];
	memset( szReturn, 0, sizeof( szReturn ) );
	for ( int i = 0; i < nLen; ++i )
	{
		snprintf( szChunk, sizeof( szChunk ), "%02x", buf[i] );
		strncat( szReturn, szChunk, sizeof( szReturn ) - strlen( szReturn ) - 1 );
	}
	return szReturn;
}

char *COM_FormatTime( float seconds )
{
	int hours;
	static char time[32];

	if ( seconds < 3600.0 )
	{
		snprintf( time, sizeof( time ), "%02i:%02i", (int)(seconds / 60), (int)seconds % 60 );
	}
	else
	{
		hours = (int)seconds / 3600;
		seconds -= 3600 * hours;
		snprintf( time, sizeof( time ), "%02i:%2i:%02i", hours, (int)(seconds / 60), (int)seconds % 60 );
	}
	return time;
}

void COM_RemoveEvilChars( char *string )
{
	for ( char *c = string; c && *c; ++c )
		if ( (unsigned char)( *c - 32 ) > 94 || *c == '%' || *c == ';' ) *c = ' ';
}

int COM_FileNameCmp( const char *file1, const char *file2 )
{
	while ( true )
	{
		switch ( *file1 )
		{
		default:
			if ( ( *file1 == '\\' ) & ( *file2 == '/' ) )
			{
				++file1;
				++file2;
				continue;
			}
			if ( tolower( *file1 ) != tolower( *file2 ) )
				return -1;
			if ( !*file1 )
				return 0;
			break;

		case '/':
			if ( *file2 == '\\' )
			{
				++file1;
				++file2;
				continue;
			}
			if ( tolower( *file1 ) != tolower( *file2 ) )
				return -1;
			break;
		}

		if ( !*file2 )
			return 0;

		++file1;
		++file2;
	}
}

bool COM_IsWhiteSpace( char space )
{
	return space == ' ' || space == '\t' || space == '\r' || space == '\n';
}

void COM_TrimSpace( const char *source, char *dest )
{
	int start = 0, end = strlen( source ), length;
	while ( source[start] && COM_IsWhiteSpace( source[start] ) ) ++start;
	--end;
	while ( end > 0 && COM_IsWhiteSpace( source[end] ) ) --end;
	length = end + 1 - start;
	if ( length > 0 )
		strncpy( dest, source + start, length );
	else
		length = 0;
	dest[length] = 0;
}

void COM_UnpackRGB( int &r, int &g, int &b, uint32 ulRGB )
{
	r = ( ulRGB & 0x00ff0000 ) >> 16;
	g = ( ulRGB >> 8 ) & 255;
	b = ulRGB & 255;
}

unsigned int COM_PackRGB( int r, int g, int b )
{
	return ( (unsigned char)r << 16 ) | ( ( (unsigned int)g << 8 ) & 0xff00U ) | (unsigned char)b;
}

char *COM_FileExtension( char *in )
{
	static char exten[8];
	int i;
	while ( *in && *in != '.' ) ++in;
	if ( !*in ) return "";
	++in;
	for ( i = 0; i < 7 && *in; ++i )
	{
		exten[i] = *in++;
	}
	exten[i] = 0;
	return exten;
}

char *COM_LastFileExtension( char *in )
{
	if ( !in ) return "";
	char *cur = in;
	int i = -1;
	for ( ; *cur; ++cur )
	{
		if ( *cur == '.' ) i = cur - in;
	}
	if ( i >= 0 ) return COM_FileExtension( in + i );
	return "";
}

void COM_DefaultExtension( char *path, char *extension )
{
	char *src = path + strlen( path ) - 1;
	while ( *src != '/' && src != path )
	{
		if ( *src == '.' ) return;
		--src;
	}
	strcat( path, extension );
}
