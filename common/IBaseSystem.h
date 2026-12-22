#ifndef IBASESYSTEM_H
#define IBASESYSTEM_H
#ifdef _WIN32
#pragma once
#endif

#include "ISystemModule.h"
class IFileSystem;
class IVGuiModule;
class ObjectList;

class IBaseSystem : public virtual ISystemModule
{
public:
	virtual ~IBaseSystem() {}
	virtual double GetTime(  ) = 0;
	virtual unsigned int GetTick(  ) = 0;
	virtual void SetFPS( float arg1 ) = 0;
	virtual void Printf( char * arg1, ... ) = 0;
	virtual void DPrintf( char * arg1, ... ) = 0;
	virtual void RedirectOutput( char * arg1, int arg2 ) = 0;
	virtual IFileSystem * GetFileSystem(  ) = 0;
	virtual unsigned char * LoadFile( const char * arg1, int * arg2 ) = 0;
	virtual void FreeFile( unsigned char * arg1 ) = 0;
	virtual void SetTitle( char * arg1 ) = 0;
	virtual void SetStatusLine( char * arg1 ) = 0;
	virtual void ShowConsole( bool arg1 ) = 0;
	virtual void LogConsole( char * arg1 ) = 0;
	virtual bool InitVGUI( IVGuiModule * arg1 ) = 0;
	virtual bool RegisterCommand( char * arg1, ISystemModule * arg2, int arg3 ) = 0;
	virtual void GetCommandMatches( char * arg1, ObjectList * arg2 ) = 0;
	virtual void ExecuteString( char * arg1 ) = 0;
	virtual void ExecuteFile( char * arg1 ) = 0;
	virtual void Errorf( char * arg1, ... ) = 0;
	virtual char * CheckParam( char * arg1 ) = 0;
	virtual bool AddModule( ISystemModule * arg1, char * arg2 ) = 0;
	virtual ISystemModule * GetModule( char * arg1, char * arg2, char * arg3 ) = 0;
	virtual bool RemoveModule( ISystemModule * arg1 ) = 0;
	virtual void Stop(  ) = 0;
	virtual char * COM_GetBaseDir(  ) = 0;
};

#endif // IBASESYSTEM_H
