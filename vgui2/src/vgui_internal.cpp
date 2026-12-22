#include "vgui_internal.h"
#include "vgui/ISurface.h"
#include "vgui/IPanel.h"
#include "vgui/ILocalize.h"
#include "IKeyValues.h"
#include "FileSystem.h"

IKeyValues *g_pKeyValues = NULL;

IKeyValues *keyvalues()
{
	return g_pKeyValues;
}

namespace vgui2
{
	ISurface *g_pSurface = NULL;
	IFileSystem *g_pFileSystem = NULL;
	ILocalize *g_pLocalize = NULL;
	IPanel *g_pIPanel = NULL;

	static void *InitializeInterface( const char *interfaceName, CreateInterfaceFn *factoryList, int numFactories )
	{
		void *retval = NULL;
		for ( int i = 0; i < numFactories; i++ )
		{
			CreateInterfaceFn factory = factoryList[i];
			if ( factory )
			{
				retval = factory( interfaceName, NULL );
				if ( retval )
					break;
			}
		}
		return retval;
	}

	bool VGui_InternalLoadInterfaces( CreateInterfaceFn *factoryList, int numFactories )
	{
		g_pSurface = (ISurface *)InitializeInterface( VGUI_SURFACE_INTERFACE_VERSION, factoryList, numFactories );
		g_pFileSystem = (IFileSystem *)InitializeInterface( FILESYSTEM_INTERFACE_VERSION, factoryList, numFactories );
		g_pKeyValues = (IKeyValues *)InitializeInterface( "KeyValues003", factoryList, numFactories );
		g_pLocalize = (ILocalize *)InitializeInterface( VGUI_LOCALIZE_INTERFACE_VERSION, factoryList, numFactories );
		g_pIPanel = (IPanel *)InitializeInterface( VGUI_PANEL_INTERFACE_VERSION, factoryList, numFactories );

		return g_pSurface && g_pFileSystem && g_pKeyValues && g_pLocalize;
	}
}
