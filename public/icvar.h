#ifndef ICVAR_H
#define ICVAR_H
#ifdef _WIN32
#pragma once
#endif
#include "tier1/interface.h"
#include "vstdlib/vstdlib.h"
class ConVar;
class ConCommandBase;
#define VENGINE_CVAR_INTERFACE_VERSION "VEngineCvar002"

class ICvar
{
public:
	virtual void RegisterConCommandBase( ConCommandBase * ) = 0;
	virtual const char *GetCommandLineValue( const char * ) = 0;
	virtual ConVar *FindVar( const char * ) = 0;
	virtual const ConVar *FindVar( const char * ) const = 0;
	virtual ConCommandBase *GetCommands( void ) = 0;
};

void SetCVarIF( ICvar *pCVarIF );
ICvar *GetCVarIF();
VSTDLIB_INTERFACE CreateInterfaceFn VStdLib_GetICVarFactory();
#endif // ICVAR_H
