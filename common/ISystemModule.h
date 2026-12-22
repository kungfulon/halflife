#ifndef ISYSTEMMODULE_H
#define ISYSTEMMODULE_H
#ifdef _WIN32
#pragma once
#endif

#include "../public/interface.h"
class IBaseSystem;

class ISystemModule : public IBaseInterface
{
public:
	virtual ~ISystemModule() {}
	virtual bool Init( IBaseSystem * arg1, int arg2, char * arg3 ) = 0;
	virtual void RunFrame( double arg1 ) = 0;
	virtual void ReceiveSignal( ISystemModule * arg1, unsigned int arg2, void * arg3 ) = 0;
	virtual void ExecuteCommand( int arg1, char * arg2 ) = 0;
	virtual void RegisterListener( ISystemModule * arg1 ) = 0;
	virtual void RemoveListener( ISystemModule * arg1 ) = 0;
	virtual IBaseSystem * GetSystem(  ) = 0;
	virtual int GetSerial(  ) = 0;
	virtual char * GetStatusLine(  ) = 0;
	virtual char * GetType(  ) = 0;
	virtual char * GetName(  ) = 0;
	virtual int GetState(  ) = 0;
	virtual int GetVersion(  ) = 0;
	virtual void ShutDown(  ) = 0;
};

#endif // ISYSTEMMODULE_H
