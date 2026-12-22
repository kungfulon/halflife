#ifndef IDEdicatedExports_H
#define IDEdicatedExports_H

#include "tier1/interface.h"

#define VENGINE_DEDICATEDEXPORTS_API_VERSION "VENGINE_DEDICATEDEXPORTS_API_VERSION001"

class IDedicatedExports : public IBaseInterface
{
public:
	virtual void Sys_Printf( char *text ) = 0;
};

#endif // IDEdicatedExports_H
