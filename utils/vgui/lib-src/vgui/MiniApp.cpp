#include <VGUI_MiniApp.h>
#include <string.h>

using namespace vgui;

MiniApp::MiniApp()
{
	_name = "";
}

void MiniApp::getName( char *buf, int bufLen )
{
	if ( !buf )
		return;
	int len = strlen( _name ) + 1;
	if ( len > bufLen )
		len = bufLen;
	memcpy( buf, _name, len - 1 );
	buf[len - 1] = 0;
}

void MiniApp::setName( const char *name )
{
	_name = strdup( name );
}
