#include "tier1/interface.h"
#include "tier1/utlvector.h"
#include "vstdlib/strtools.h"
#include <stdio.h>

CUtlVector<ModuleCount_t> g_VecLoadedModules;

InterfaceReg *InterfaceReg::s_pInterfaceRegs = NULL;

InterfaceReg::InterfaceReg( InstantiateInterfaceFn fn, const char *pName )
{
	m_pName = pName;
	m_CreateFn = fn;
	m_pNext = s_pInterfaceRegs;
	s_pInterfaceRegs = this;
}

void *CreateInterface( const char *pName, int *pReturnCode )
{
	InterfaceReg *pCur;
	for ( pCur = InterfaceReg::s_pInterfaceRegs; pCur; pCur = pCur->m_pNext )
	{
		if ( !strcmp( pCur->m_pName, pName ) )
		{
			if ( pReturnCode )
				*pReturnCode = IFACE_OK;
			return pCur->m_CreateFn();
		}
	}

	if ( pReturnCode )
		*pReturnCode = IFACE_FAILED;
	return NULL;
}

void *GetModuleHandle( const char *name )
{
	void *handle;
	if ( !name )
		return NULL;

	handle = dlopen( name, RTLD_NOW );
	if ( !handle )
	{
		printf( "DLOPEN Error:%s\n", dlerror() );
		return NULL;
	}

	dlclose( handle );
	return handle;
}

CSysModule *Sys_LoadModule( const char *pModuleName )
{
	char szCwd[1024];
	char szAbsoluteModuleName[1024];
	if ( !Q_IsAbsolutePath( pModuleName ) )
	{
		getcwd( szCwd, sizeof( szCwd ) );
		if ( szCwd[strlen( szCwd ) - 1] == '/' )
			szCwd[strlen( szCwd ) - 1] = '\0';

		Q_snprintf( szAbsoluteModuleName, sizeof( szAbsoluteModuleName ), "%s/%s", szCwd, pModuleName );
	}
	else
	{
		Q_strncpy( szAbsoluteModuleName, pModuleName, sizeof( szAbsoluteModuleName ) );
	}
	Q_FixSlashes( szAbsoluteModuleName, '/' );

	void *hDLL = dlopen( szAbsoluteModuleName, RTLD_NOW );
	if ( !hDLL )
	{
		char str[260];
		Q_snprintf( str, sizeof( str ), "%s_i486.so", szAbsoluteModuleName );
		Q_FixSlashes( str, '/' );
		hDLL = dlopen( str, RTLD_NOW );
		if ( !hDLL )
		{
			if ( !Q_stristr( pModuleName, "_i486.so" ) )
				Q_snprintf( str, sizeof( str ), "%s_i486.so", pModuleName );
			else
				Q_snprintf( str, sizeof( str ), "%s", pModuleName );
			Q_FixSlashes( str, '/' );
			hDLL = dlopen( str, RTLD_NOW );
		}
	}

	if ( hDLL )
	{
		ModuleCount_t moduleCount;
		moduleCount.m_pSysModule = (CSysModule *)hDLL;
		int iLoadedModule = g_VecLoadedModules.Find( moduleCount );
		if ( iLoadedModule == -1 )
		{
			moduleCount.m_cRef = 1;
			g_VecLoadedModules.AddToTail( moduleCount );
		}
		else
		{
			g_VecLoadedModules[iLoadedModule].m_cRef++;
		}
	}
	return (CSysModule *)hDLL;
}

void Sys_UnloadModule( CSysModule *pModule )
{
	if ( !pModule )
		return;

	ModuleCount_t moduleCount;
	moduleCount.m_pSysModule = pModule;
	int iLoadedModule = g_VecLoadedModules.Find( moduleCount );
	if ( iLoadedModule != -1 )
	{
		if ( --g_VecLoadedModules[iLoadedModule].m_cRef == 0 )
			g_VecLoadedModules.Remove( iLoadedModule );
	}

	void *hDLL = (void *)pModule;
	dlclose( hDLL );
}

CreateInterfaceFn Sys_GetFactory( CSysModule *pModule )
{
	if ( !pModule )
		return NULL;
	void *hDLL = (void *)pModule;
	return (CreateInterfaceFn)dlsym( hDLL, CREATEINTERFACE_PROCNAME );
}

CreateInterfaceFn Sys_GetFactoryThis()
{
	return CreateInterface;
}

CreateInterfaceFn Sys_GetFactory( const char *pModuleName )
{
	return (CreateInterfaceFn)dlsym( GetModuleHandle( pModuleName ), CREATEINTERFACE_PROCNAME );
}

bool Sys_LoadInterface( const char *pModuleName, const char *pInterfaceVersionName,
	CSysModule **pOutModule, void **pOutInterface )
{
	CSysModule *pMod = Sys_LoadModule( pModuleName );
	if ( !pMod )
		return false;

	CreateInterfaceFn fn = Sys_GetFactory( pMod );
	if ( !fn )
	{
		Sys_UnloadModule( pMod );
		return false;
	}

	*pOutInterface = fn( pInterfaceVersionName, NULL );
	if ( !*pOutInterface )
	{
		Sys_UnloadModule( pMod );
		return false;
	}

	if ( pOutModule )
		*pOutModule = pMod;

	return true;
}
