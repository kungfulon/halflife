#ifndef IDEMOPLAYER_H
#define IDEMOPLAYER_H
#ifdef _WIN32
#pragma once
#endif

class IBaseSystem;
class ISystemModule;
class IWorld;
class IProxy;
class BitBuffer;
class DirectorCmd;
class IObjectContainer;
struct ref_params_s;
typedef struct ref_params_s ref_params_t;

class IDemoPlayer
{
public:
	virtual ~IDemoPlayer() {}
	virtual bool Init( IBaseSystem * arg1, int arg2, char * arg3 ) = 0;
	virtual void RunFrame( double arg1 ) = 0;
	virtual void ReceiveSignal( ISystemModule * arg1, unsigned int arg2, void * arg3 ) = 0;
	virtual void ExecuteCommand( int arg1, char * arg2 ) = 0;
	virtual void RegisterListener( ISystemModule * arg1 ) = 0;
	virtual void RemoveListener( ISystemModule * arg1 ) = 0;
	virtual IBaseSystem * GetSystem() = 0;
	virtual int GetSerial() = 0;
	virtual char * GetStatusLine() = 0;
	virtual char * GetType() = 0;
	virtual char * GetName() = 0;
	virtual int GetState() = 0;
	virtual int GetVersion() = 0;
	virtual void ShutDown() = 0;
	virtual void NewGame( IWorld * arg1, IProxy * arg2 ) = 0;
	virtual char * GetModName() = 0;
	virtual void WriteCommands( BitBuffer * arg1, float arg2, float arg3 ) = 0;
	virtual int AddCommand( DirectorCmd * arg1 ) = 0;
	virtual bool RemoveCommand( int arg1 ) = 0;
	virtual DirectorCmd * GetLastCommand() = 0;
	virtual IObjectContainer * GetCommands() = 0;
	virtual void SetWorldTime( double arg1, bool arg2 ) = 0;
	virtual void SetTimeScale( float arg1 ) = 0;
	virtual void SetPaused( bool arg1 ) = 0;
	virtual void SetEditMode( bool arg1 ) = 0;
	virtual void SetMasterMode( bool arg1 ) = 0;
	virtual bool IsPaused() = 0;
	virtual bool IsLoading() = 0;
	virtual bool IsActive() = 0;
	virtual bool IsEditMode() = 0;
	virtual bool IsMasterMode() = 0;
	virtual void RemoveFrames( double arg1, double arg2 ) = 0;
	virtual void ExecuteDirectorCmd( DirectorCmd * arg1 ) = 0;
	virtual double GetWorldTime() = 0;
	virtual double GetStartTime() = 0;
	virtual double GetEndTime() = 0;
	virtual float GetTimeScale() = 0;
	virtual IWorld * GetWorld() = 0;
	virtual char * GetFileName() = 0;
	virtual bool SaveGame( char * arg1 ) = 0;
	virtual bool LoadGame( char * arg1 ) = 0;
	virtual void Stop() = 0;
	virtual void ForceHLTV( bool arg1 ) = 0;
	virtual void GetDemoViewInfo( ref_params_t * arg1, float * arg2, int * arg3 ) = 0;
	virtual int ReadDemoMessage( unsigned char * arg1, int arg2 ) = 0;
	virtual void ReadNetchanState( int * arg1, int * arg2, int * arg3, int * arg4, int * arg5, int * arg6, int * arg7 ) = 0;
};

#endif // IDEMOPLAYER_H
