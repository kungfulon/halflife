#ifndef IVGUIMODULELOADER_H
#define IVGUIMODULELOADER_H
#ifdef _WIN32
#pragma once
#endif

#include "../public/interface.h"

class IVGuiModuleLoader : public IBaseInterface
{
public:
	virtual int GetModuleCount(  ) = 0;
	virtual const char * GetModuleLabel( int arg1 ) = 0;
	virtual CreateInterfaceFn GetModuleFactory( int arg1 ) = 0;
	virtual bool ActivateModule( int arg1 ) = 0;
	virtual bool ActivateModule( const char * arg1 ) = 0;
	virtual void SetPlatformToRestart(  ) = 0;
};

#endif // IVGUIMODULELOADER_H
