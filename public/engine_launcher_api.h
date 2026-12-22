#ifndef ENGINE_LAUNCHER_API_H
#define ENGINE_LAUNCHER_API_H

#include "tier1/interface.h"

#define VENGINE_LAUNCHER_API_VERSION "VENGINE_LAUNCHER_API_VERSION002"

enum
{
	ENGINE_RESULT_NONE = 0,
	ENGINE_RESULT_RESTART,
	ENGINE_RESULT_UNSUPPORTEDVIDEO
};

class IEngineAPI : public IBaseInterface
{
public:
	virtual int Run( void *instance, char *basedir, char *cmdline, char *postRestartCmdLineArgs,
		CreateInterfaceFn launcherFactory, CreateInterfaceFn filesystemFactory ) = 0;
};

extern "C" __attribute__((visibility("default"))) void F( IEngineAPI **api );

#endif // ENGINE_LAUNCHER_API_H
