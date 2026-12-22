#ifndef IGAMEUI_H
#define IGAMEUI_H
#ifdef _WIN32
#pragma once
#endif

#include "interface.h"

struct cl_enginefuncs_s;
class IBaseSystem;

class IGameUI : public IBaseInterface
{
public:
	virtual void Initialize( CreateInterfaceFn * arg1, int arg2 ) = 0;
	virtual void Start( cl_enginefuncs_s * arg1, int arg2, IBaseSystem * arg3 ) = 0;
	virtual void Shutdown(  ) = 0;
	virtual int ActivateGameUI(  ) = 0;
	virtual int ActivateDemoUI(  ) = 0;
	virtual int HasExclusiveInput(  ) = 0;
	virtual void RunFrame(  ) = 0;
	virtual void ConnectToServer( const char * arg1, int arg2, int arg3 ) = 0;
	virtual void DisconnectFromServer(  ) = 0;
	virtual void HideGameUI(  ) = 0;
	virtual bool IsGameUIActive(  ) = 0;
	virtual void LoadingStarted( const char * arg1, const char * arg2 ) = 0;
	virtual void LoadingFinished( const char * arg1, const char * arg2 ) = 0;
	virtual void StartProgressBar( const char * arg1, int arg2 ) = 0;
	virtual int ContinueProgressBar( int arg1, float arg2 ) = 0;
	virtual void StopProgressBar( bool arg1, const char * arg2, const char * arg3 ) = 0;
	virtual int SetProgressBarStatusText( const char * arg1 ) = 0;
	virtual void SetSecondaryProgressBar( float arg1 ) = 0;
	virtual void SetSecondaryProgressBarText( const char * arg1 ) = 0;
	virtual void ValidateCDKey( bool arg1, bool arg2 ) = 0;
	virtual void OnDisconnectFromServer( int arg1, const char * arg2 ) = 0;
	virtual void SetIsRunningOnSteamDeck( bool arg1 ) = 0;
	virtual bool IsRunningOnSteamDeck(  ) const = 0;
};

#endif // IGAMEUI_H
