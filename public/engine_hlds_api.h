#ifndef ENGINE_HLDS_API_H
#define ENGINE_HLDS_API_H

#include "tier1/interface.h"

#define VENGINE_HLDS_API_VERSION "VENGINE_HLDS_API_VERSION002"

class IDedicatedServerAPI : public IBaseInterface
{
public:
	virtual bool Init( char *basedir, char *cmdline, CreateInterfaceFn launcherFactory, CreateInterfaceFn filesystemFactory ) = 0;
	virtual int Shutdown() = 0;
	virtual bool RunFrame() = 0;
	virtual void AddConsoleText( char *text ) = 0;
	virtual void UpdateStatus( float *fps, int *nActive, int *nMaxPlayers, char *pszMap ) = 0;
};

#endif // ENGINE_HLDS_API_H
