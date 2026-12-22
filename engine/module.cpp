#include "SteamCommon.h"
#include "quakedef.h"
#include <dlfcn.h>

extern "C"
{
	void SV_KickPlayer( int nPlayerSlot, int nReason );
	void *SZ_GetSpace( sizebuf_t *buf, int length );
	extern cmd_function_t *cmd_functions;
	void CloseSecurityModule( void );
}

modshelpers_t g_modshelpers = { SV_KickPlayer };
modfuncs_t g_modfuncs;
module_t g_module;

extern "C" void NullDst()
{
}

cl_enginefunc_dst_t g_engdstAddrs = k_engdstNull;
BlobFootprint_t g_blobfootprintModule;
void *g_pvModuleSpecial;

void *GetModuleHandle( char *name )
{
	if ( !name )
		return NULL;

	void *handle = dlopen( name, RTLD_NOW );
	if ( !handle )
		return NULL;
	dlclose( handle );
	return handle;
}

#define MODULE_VERSION 0x43210004

void CommonLoadSecurityModule( void *nAddrModule )
{
	if ( g_modfuncs.m_nVersion != MODULE_VERSION )
	{
		CloseSecurityModule();
		return;
	}

	if ( g_modfuncs.m_pfnSetEngineVersion )
		g_modfuncs.m_pfnSetEngineVersion( 3 );

	g_modfuncs.m_pfnLoadMod( (char *)nAddrModule );
	g_modfuncs.m_pfnGetEngDstAddrs( &g_engdstAddrs );
	if ( g_modfuncs.m_pfnSetModSHelpers )
		g_modfuncs.m_pfnSetModSHelpers( &g_modshelpers );

	engdata_t engdata =
	{
		NULL, &g_engdstAddrs, NULL, NULL, &g_modfuncs,
		&cmd_functions, NULL, Con_Printf, &cvar_vars, NULL,
		SZ_GetSpace, &g_modfuncs, (void *)dlsym, (void *)GetModuleHandle, &svs,
		NULL, SV_DropClient, Netchan_Transmit, NET_SendPacket, Cvar_FindVar,
		NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL
	};
	g_modfuncs.m_pfnSetEngData( &engdata );
	g_modfuncs.m_pfnModuleLoaded();
	g_module.fLoaded = true;
}

extern "C" void LoadSecurityModuleFromDisk( char *pszDllName )
{
	typedef void (*PTYPE)( void * );
	g_modfuncs.m_nVersion = MODULE_VERSION;
	void *nAddrModule = NLoadBlobFile( pszDllName, &g_blobfootprintModule, &g_modfuncs, true );
	if ( g_blobfootprintModule.m_hDll )
	{
		void *pvPco = malloc( 65536 );
		g_pvModuleSpecial = pvPco;
		PTYPE pfP = (PTYPE)dlsym( (void *)g_blobfootprintModule.m_hDll, "P" );
		pfP( pvPco );
		CommonLoadSecurityModule( pvPco );
	}
	(void)nAddrModule;
}

void CloseSecurityModule()
{
	if ( !g_module.fLoaded )
		return;

	cldll_func_dst_t cldstNull = k_cldstNull;
	cl_enginefunc_dst_t engdstNull = k_engdstNull;
	if ( g_modfuncs.m_pfnCloseMod )
		g_modfuncs.m_pfnCloseMod();
	FreeBlob( &g_blobfootprintModule );

	if ( g_pvModuleSpecial )
	{
		free( g_pvModuleSpecial );
		g_pvModuleSpecial = NULL;
	}
	Q_memset( &g_modfuncs, 0, sizeof( g_modfuncs ) );
	memcpy( &g_engdstAddrs, &engdstNull, sizeof( g_engdstAddrs ) );
	Q_memset( &g_module, 0, sizeof( g_module ) );
}
