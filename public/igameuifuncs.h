#ifndef IGAMEUIFUNCS_H
#define IGAMEUIFUNCS_H
#ifdef _WIN32
#pragma once
#endif

#include "interface.h"
#include "vgui/KeyCode.h"

struct vmode_s;

class IGameUIFuncs : public IBaseInterface
{
public:
	virtual bool IsKeyDown( const char *keyname, bool &isdown ) = 0;
	virtual const char *Key_NameForKey( int keynum ) = 0;
	virtual const char *Key_BindingForKey( int keynum ) = 0;
	virtual vgui2::KeyCode GetVGUI2KeyCodeForBind( const char *bind ) = 0;
	virtual void GetVideoModes( vmode_s **list, int *count ) = 0;
	virtual void GetCurrentVideoMode( int *width, int *height, int *bpp ) = 0;
	virtual void GetCurrentRenderer( char *name, int namelen, int *windowed, int *hdmodels, int *addons ) = 0;
	virtual bool IsConnectedToVACSecureServer() = 0;
	virtual int Key_KeyStringToKeyNum( const char *string ) = 0;
};

#endif // IGAMEUIFUNCS_H
