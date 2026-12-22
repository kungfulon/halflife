#ifndef VGUISYSTEMMODULELOADER_H
#define VGUISYSTEMMODULELOADER_H
#ifdef _WIN32
#pragma once
#endif

#include "IVGuiModuleLoader.h"
#include "UtlVector.h"
class KeyValues;
class IVGuiModule;

class CVGuiSystemModuleLoader : public IVGuiModuleLoader
{
private:
	struct module_t
	{
	public:
		CSysModule * module;
		IVGuiModule * moduleInterface;
		KeyValues * data;
	};
	bool m_bModulesInitialized;
	bool m_bPlatformShouldRestartAfterExit;
	CUtlVector<CVGuiSystemModuleLoader::module_t> m_Modules;
	KeyValues * m_pPlatformModuleData;
public:
	CVGuiSystemModuleLoader(  );
	virtual ~CVGuiSystemModuleLoader(  );
	bool LoadPlatformModules( CreateInterfaceFn * arg1, int arg2, bool arg3 );
	bool IsPlatformReady(  );
	void RunFrame(  );
	virtual int GetModuleCount(  );
	virtual const char * GetModuleLabel( int arg1 );
	bool IsModuleHidden( int arg1 );
	virtual CreateInterfaceFn GetModuleFactory( int arg1 );
	virtual bool ActivateModule( int arg1 );
	virtual bool ActivateModule( const char * arg1 );
	void DeactivatePlatformModules(  );
	void ReactivatePlatformModules(  );
	void ShutdownPlatformModules(  );
	void UnloadPlatformModules(  );
	void PostMessageToAllModules( KeyValues * arg1 );
	virtual void SetPlatformToRestart(  );
	bool ShouldPlatformRestart(  );
private:
	bool InitializeAllModules( CreateInterfaceFn * arg1, int arg2 );
};

extern CVGuiSystemModuleLoader g_VModuleLoader;

#endif // VGUISYSTEMMODULELOADER_H
