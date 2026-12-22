#ifndef IBASEUI_H
#define IBASEUI_H
#ifdef _WIN32
#pragma once
#endif

#include "interface.h"
struct cl_enginefuncs_s;
namespace BaseUIFactory { typedef void *(*CreateInterfaceFn)( const char *, int * ); }

class IBaseUI : public IBaseInterface
{
public:
#ifdef HW_ENGINE
	virtual void Initialize( BaseUIFactory::CreateInterfaceFn * arg1, int arg2 ) = 0;
	virtual void Start( cl_enginefuncs_s * arg1, int arg2 ) = 0;
	virtual void Shutdown(  ) = 0;
	virtual int Key_Event( int arg1, int arg2, const char * arg3 ) = 0;
	virtual void CallEngineSurfaceAppHandler( void * arg1, void * arg2 ) = 0;
	virtual void Paint( int arg1, int arg2, int arg3, int arg4 ) = 0;
	virtual void HideGameUI(  ) = 0;
	virtual void ActivateGameUI(  ) = 0;
	virtual void HideConsole(  ) = 0;
	virtual void ShowConsole(  ) = 0;
#else
	virtual void Initialize( BaseUIFactory::CreateInterfaceFn * arg1, int arg2 );
	virtual void Start( cl_enginefuncs_s * arg1, int arg2 );
	virtual void Shutdown(  );
	virtual int Key_Event( int arg1, int arg2, const char * arg3 );
	virtual void CallEngineSurfaceAppHandler( void * arg1, void * arg2 );
	virtual void Paint( int arg1, int arg2, int arg3, int arg4 );
	virtual void HideGameUI(  );
	virtual void ActivateGameUI(  );
	virtual void HideConsole(  );
	virtual void ShowConsole(  );
#endif
};

#endif // IBASEUI_H
