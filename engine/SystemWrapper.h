#ifndef SYSTEMWRAPPER_H
#define SYSTEMWRAPPER_H

#include "tier1/interface.h"
#include "IBaseSystem.h"
#include "IEngineWrapper.h"
#include "BaseSystemModule.h"

#define ENGINEWRAPPER_INTERFACE_VERSION "enginewrapper002"
#define BASESYSTEM_INTERFACE_VERSION "basesystem002"

class EngineWrapper : public IEngineWrapper, public BaseSystemModule
{
public:
	EngineWrapper();
	virtual ~EngineWrapper();

	virtual bool Init( IBaseSystem *system, int serial, char *name ) { return BaseSystemModule::Init( system, serial, name ); }
	virtual void ShutDown() { BaseSystemModule::ShutDown(); }
	virtual void RunFrame( double time ) { BaseSystemModule::RunFrame( time ); }
	virtual void ExecuteCommand( int commandID, char *commandLine ) { BaseSystemModule::ExecuteCommand( commandID, commandLine ); }
	virtual void ReceiveSignal( ISystemModule *module, unsigned int signal, void *data ) { BaseSystemModule::ReceiveSignal( module, signal, data ); }
	virtual void RegisterListener( ISystemModule *module ) { BaseSystemModule::RegisterListener( module ); }
	virtual void RemoveListener( ISystemModule *module ) { BaseSystemModule::RemoveListener( module ); }
	virtual IBaseSystem *GetSystem() { return BaseSystemModule::GetSystem(); }
	virtual int GetSerial() { return BaseSystemModule::GetSerial(); }
	virtual char *GetName() { return BaseSystemModule::GetName(); }
	virtual int GetState() { return BaseSystemModule::GetState(); }
	virtual int GetVersion() { return BaseSystemModule::GetVersion(); }

	virtual char *GetType();
	virtual char *GetStatusLine();
	virtual bool GetViewOrigin( float *origin );
	virtual bool GetViewAngles( float *angles );
	virtual int GetTraceEntity();
	virtual float GetCvarFloat( char *szName );
	virtual char *GetCvarString( char *szName );
	virtual void SetCvar( char *szName, char *szValue );
	virtual void Cbuf_AddText( char *text );
	virtual void DemoUpdateClientData( client_data_s *cdat );
	virtual void CL_QueueEvent( int flags, int index, float delay, event_args_t *pargs );
	virtual void HudWeaponAnim( int iAnim, int body );
	virtual void CL_DemoPlaySound( int channel, char *sample, float attenuation, float volume, int flags, int pitch );
	virtual void ClientDLL_ReadDemoBuffer( int size, unsigned char *buffer );
	virtual bool ValidStuffText( const char *pMsg );
	virtual void Cbuf_AddFilteredText( char *text );
};

#ifdef HW_ENGINE
namespace vgui { class Panel; }
#endif

class SystemWrapper : public IBaseSystem, public BaseSystemModule
{
public:
	SystemWrapper();
	virtual ~SystemWrapper();
#ifdef HW_ENGINE
	vgui::Panel *GetPanel();
#endif

	virtual double GetTime();
	virtual unsigned int GetTick();
	virtual void SetFPS( float fps ) {}
	virtual void Printf( char *fmt, ... );
	virtual void DPrintf( char *fmt, ... );
	virtual void RedirectOutput( char *buffer, int maxSize );

	virtual IFileSystem *GetFileSystem();
	virtual unsigned char *LoadFile( const char *name, int *length );
	virtual void FreeFile( unsigned char *fileHandle );

	virtual void SetTitle( char *text );
	virtual void SetStatusLine( char *text );
	virtual void ShowConsole( bool visible ) {}
	virtual void LogConsole( char *filename );
	virtual bool InitVGUI( IVGuiModule *module );

	virtual bool RegisterCommand( char *name, ISystemModule *module, int commandID );
	virtual void GetCommandMatches( char *string, ObjectList *pMatchList );
	virtual void ExecuteString( char *commands );
	virtual void ExecuteFile( char *filename );
	virtual void Errorf( char *fmt, ... );
	virtual char *CheckParam( char *param );

	virtual bool AddModule( ISystemModule *module, char *name );
	virtual ISystemModule *GetModule( char *interfacename, char *library, char *instancename );
	virtual bool RemoveModule( ISystemModule *module );

	virtual bool Init( IBaseSystem *system, int serial, char *name );
	virtual void ExecuteCommand( int commandID, char *commandLine );
	virtual void RunFrame( double time );
	virtual char *GetType();
	virtual char *GetStatusLine();
	virtual void ShutDown();
	virtual void Stop();
	// The dedicated build calls this same virtual slot. It has no base case.
	virtual char *COM_GetBaseDir() { return COM_GetBaseDir(); }

private:
	enum LocalCommandIDs
	{
		CMD_ID_MODULES = 1,
		CMD_ID_LOADMODULE,
		CMD_ID_UNLOADMODULE
	};

	typedef struct command_s
	{
		char name[32];
		int commandID;
		ISystemModule *module;
	} command_t;

	typedef struct library_s
	{
		char name[4096];
		CSysModule *handle;
		CreateInterfaceFn createInterfaceFn;
	} library_t;

	library_t *GetLibrary( char *name );
	ISystemModule *FindModule( char *type, char *name );
	bool DispatchCommand( char *command );
	void CMD_Modules( char *cmdLine );
	void CMD_UnloadModule( char *cmdLine );
	void CMD_LoadModule( char *cmdLine );

	ObjectList m_Modules;
	ObjectList m_Libraries;
	ObjectList m_Commands;
	unsigned int m_SerialCounter;
	unsigned int m_Tick;
	double m_LastTime;
	IEngineWrapper *m_EngineWrapper;
};

extern SystemWrapper gSystemWrapper;

#endif // SYSTEMWRAPPER_H
