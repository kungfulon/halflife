#ifndef IENGINEWRAPPER_H
#define IENGINEWRAPPER_H
#ifdef _WIN32
#pragma once
#endif

class IBaseSystem;
class ISystemModule;
struct client_data_s;
struct event_args_s;
typedef struct event_args_s event_args_t;

class IEngineWrapper
{
public:
	virtual ~IEngineWrapper() {}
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
	virtual bool GetViewOrigin( float * arg1 ) = 0;
	virtual bool GetViewAngles( float * arg1 ) = 0;
	virtual int GetTraceEntity(  ) = 0;
	virtual float GetCvarFloat( char * arg1 ) = 0;
	virtual char * GetCvarString( char * arg1 ) = 0;
	virtual void SetCvar( char * arg1, char * arg2 ) = 0;
	virtual void Cbuf_AddText( char * arg1 ) = 0;
	virtual void DemoUpdateClientData( client_data_s * arg1 ) = 0;
	virtual void CL_QueueEvent( int arg1, int arg2, float arg3, event_args_t * arg4 ) = 0;
	virtual void HudWeaponAnim( int arg1, int arg2 ) = 0;
	virtual void CL_DemoPlaySound( int arg1, char * arg2, float arg3, float arg4, int arg5, int arg6 ) = 0;
	virtual void ClientDLL_ReadDemoBuffer( int arg1, unsigned char * arg2 ) = 0;
	virtual bool ValidStuffText( const char * arg1 ) = 0;
	virtual void Cbuf_AddFilteredText( char * arg1 ) = 0;
};

#endif // IENGINEWRAPPER_H
