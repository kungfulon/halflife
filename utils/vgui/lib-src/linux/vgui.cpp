#include <VGUI.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

using namespace vgui;

int vgui::vgui_dprintf( const char *format, ... )
{
	char buf[2048];
	va_list argList;
	va_start( argList, format );
	int ret = vsprintf( buf, format, argList );
	va_end( argList );
	fprintf( stderr, "%s", buf );
	return ret;
}

int vgui::vgui_dprintf2( const char *format, ... )
{
	char buf[2048];
	va_list argList;
	static int ctr = 0;
	sprintf( buf, "%d:", ctr++ );
	va_start( argList, format );
	int ret = vsprintf( buf + strlen( buf ), format, argList );
	va_end( argList );
	fprintf( stderr, "%s", buf );
	return ret;
}
