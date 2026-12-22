#ifndef IENGINEVGUI_H
#define IENGINEVGUI_H
#ifdef _WIN32
#pragma once
#endif

#include "../public/interface.h"
#include "vgui/VGUI.h"
#include "SteamCommon.h"
using vgui2::VPANEL;

enum VGUIPANEL
{
	PANEL_ROOT = 0,
	PANEL_CLIENTDLL = 1,
	PANEL_GAMEUIDLL = 2,
};

class IEngineVGui : public IBaseInterface
{
public:
#ifdef HW_ENGINE
	virtual ~IEngineVGui() {}
	virtual VPANEL GetPanel( VGUIPANEL arg1 ) = 0;
	virtual bool SteamRefreshLogin( const char * arg1, bool arg2 ) = 0;
	virtual bool SteamProcessCall( bool * arg1, TSteamProgress * arg2, TSteamError * arg3 ) = 0;
#else
	virtual ~IEngineVGui(  );
	virtual VPANEL GetPanel( VGUIPANEL arg1 );
	virtual bool SteamRefreshLogin( const char * arg1, bool arg2 );
	virtual bool SteamProcessCall( bool * arg1, TSteamProgress * arg2, TSteamError * arg3 );
#endif
};

#define VENGINE_VGUI_VERSION "VEngineVGui001"

#endif // IENGINEVGUI_H
