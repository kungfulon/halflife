#include <VGUI.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

using namespace vgui;

static void *( *staticMalloc )( size_t ) = malloc;
static void ( *staticFree )( void * ) = free;

void *operator new( size_t size )
{
	return staticMalloc( size );
}

void operator delete( void *memblock )
{
	staticFree( memblock );
}

void vgui_setMalloc( void *( *theMalloc )( size_t ) )
{
	staticMalloc = theMalloc ? theMalloc : malloc;
}

void vgui_setFree( void ( *theFree )( void * ) )
{
	staticFree = theFree ? theFree : free;
}

void vgui::vgui_strcpy( char *dst, int dstLen, const char *src )
{
	int srcLen = strlen( src ) + 1;
	if ( srcLen > dstLen )
		srcLen = dstLen;
	memcpy( dst, src, srcLen - 1 );
	dst[srcLen - 1] = 0;
}

char *vgui::vgui_strdup( const char *src )
{
	int len = strlen( src );
	char *dst = new char[len + 1];
	memcpy( dst, src, len );
	dst[len] = 0;
	return dst;
}

int vgui::vgui_printf( const char *format, ... )
{
	char buf[2048];
	va_list argList;
	va_start( argList, format );
	int ret = vsprintf( buf, format, argList );
	va_end( argList );
	printf( "%s", buf );
	return ret;
}
