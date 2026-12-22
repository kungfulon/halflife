#ifndef GAMEUI_INTERFACE_H
#define GAMEUI_INTERFACE_H
#ifdef _WIN32
#pragma once
#endif

#include "GameUI/IGameUI.h"
#include "vgui_controls/PHandle.h"

class CSocket;
namespace vgui2 { class TestScriptController; }

class CGameUI : public IGameUI
{
private:
	bool m_bTryingToLoadTracker;
	char m_szPlatformDir[260];
	int m_iNumFactories;
	CreateInterfaceFn m_FactoryList[5];
	int m_iGameIP;
	int m_iGamePort;
	bool m_bActivatedUI;
	float m_flRetryPlatformReleaseMessageTime;
	const char * m_pszCurrentProgressType;
	float m_flProgressStartTime;
	CSocket * m_pMaster;
	vgui2::DHANDLE<vgui2::TestScriptController> m_hTestScriptController;
	bool m_bIsRunningOnDeck;
public:
	CGameUI(  );
	virtual ~CGameUI(  );
	virtual void Initialize( CreateInterfaceFn * arg1, int arg2 );
	virtual void Start( cl_enginefuncs_s * arg1, int arg2, IBaseSystem * arg3 );
	virtual void Shutdown(  );
	virtual int ActivateGameUI(  );
	virtual int ActivateDemoUI(  );
	virtual int HasExclusiveInput(  );
	virtual void RunFrame(  );
	virtual void ConnectToServer( const char * arg1, int arg2, int arg3 );
	virtual void DisconnectFromServer(  );
	virtual void HideGameUI(  );
	virtual bool IsGameUIActive(  );
	virtual void LoadingStarted( const char * arg1, const char * arg2 );
	virtual void LoadingFinished( const char * arg1, const char * arg2 );
	virtual void StartProgressBar( const char * arg1, int arg2 );
	virtual int ContinueProgressBar( int arg1, float arg2 );
	virtual void StopProgressBar( bool arg1, const char * arg2, const char * arg3 );
	virtual int SetProgressBarStatusText( const char * arg1 );
	virtual void SetSecondaryProgressBar( float arg1 );
	virtual void SetSecondaryProgressBarText( const char * arg1 );
	void FinishCareerLoad(  );
	virtual void ValidateCDKey( bool arg1, bool arg2 );
	void RunVguiTestScript( const char * arg1 );
	virtual void OnDisconnectFromServer( int arg1, const char * arg2 );
	virtual void SetIsRunningOnSteamDeck( bool bIsRunningOnDeck ) { m_bIsRunningOnDeck = bIsRunningOnDeck; }
	virtual bool IsRunningOnSteamDeck(  ) const { return m_bIsRunningOnDeck; }
private:
	bool FindPlatformDirectory( char * arg1, int arg2 );
};

CGameUI &GameUI();


#endif // GAMEUI_INTERFACE_H
