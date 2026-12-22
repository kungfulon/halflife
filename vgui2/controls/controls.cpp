#include "vgui_controls/Controls.h"
#include "vgui/IVGui.h"
#include "vgui/IPanel.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/ISystem.h"
#include "vgui/IInput.h"
#include "vgui/ILocalize.h"
#include "IKeyValues.h"
#include "vgui/KeyValues.h"
#include "FileSystem.h"
#include <locale.h>
#include <string.h>

IKeyValues *g_pKeyValuesInterface = NULL;

IKeyValues *keyvalues()
{
	return g_pKeyValuesInterface;
}

namespace vgui2
{
	IInput *g_pInputInterface = NULL;
	ISchemeManager *g_pSchemeInterface = NULL;
	ISurface *g_pSurfaceInterface = NULL;
	ISystem *g_pSystemInterface = NULL;
	IVGui *g_pVGuiInterface = NULL;
	IPanel *g_pPanelInterface = NULL;
	IFileSystem *g_pFileSystemInterface = NULL;
	ILocalize *g_pLocalizeInterface = NULL;
	static char g_szControlsModuleName[256];

	IInput *input() { return g_pInputInterface; }
	ISchemeManager *scheme() { return g_pSchemeInterface; }
	ISurface *surface() { return g_pSurfaceInterface; }
	ISystem *system() { return g_pSystemInterface; }
	IVGui *ivgui() { return g_pVGuiInterface; }
	IPanel *ipanel() { return g_pPanelInterface; }
	IFileSystem *filesystem() { return g_pFileSystemInterface; }
	ILocalize *localize() { return g_pLocalizeInterface; }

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
				{
					break;
				}
			}
		}
		return retval;
	}

	bool VGuiControls_Init( const char *moduleName, CreateInterfaceFn *factoryList, int numFactories )
	{
		strncpy( g_szControlsModuleName, moduleName, sizeof( g_szControlsModuleName ) );
		g_szControlsModuleName[sizeof( g_szControlsModuleName ) - 1] = 0;
		setlocale( LC_CTYPE, "" );
		setlocale( LC_TIME, "" );
		setlocale( LC_COLLATE, "" );
		setlocale( LC_MONETARY, "" );

		g_pVGuiInterface = (IVGui *)InitializeInterface( VGUI_IVGUI_INTERFACE_VERSION, factoryList, numFactories );
		g_pPanelInterface = (IPanel *)InitializeInterface( VGUI_PANEL_INTERFACE_VERSION, factoryList, numFactories );
		g_pSurfaceInterface = (ISurface *)InitializeInterface( VGUI_SURFACE_INTERFACE_VERSION, factoryList, numFactories );
		g_pSchemeInterface = (ISchemeManager *)InitializeInterface( VGUI_SCHEME_INTERFACE_VERSION, factoryList, numFactories );
		g_pSystemInterface = (ISystem *)InitializeInterface( VGUI_SYSTEM_INTERFACE_VERSION, factoryList, numFactories );
		g_pInputInterface = (IInput *)InitializeInterface( VGUI_INPUT_INTERFACE_VERSION, factoryList, numFactories );
		g_pLocalizeInterface = (ILocalize *)InitializeInterface( VGUI_LOCALIZE_INTERFACE_VERSION, factoryList, numFactories );
		g_pFileSystemInterface = (IFileSystem *)InitializeInterface( "VFileSystem009", factoryList, numFactories );
		g_pKeyValuesInterface = (IKeyValues *)InitializeInterface( "KeyValues003", factoryList, numFactories );

		if ( !g_pVGuiInterface )
		{
			return false;
		}
		g_pVGuiInterface->Init( factoryList, numFactories );
		if ( g_pKeyValuesInterface )
		{
			g_pKeyValuesInterface->RegisterSizeofKeyValues( sizeof( KeyValues ) );
		}
		return g_pSchemeInterface && g_pSurfaceInterface && g_pSystemInterface && g_pInputInterface &&
			g_pVGuiInterface && g_pFileSystemInterface && g_pLocalizeInterface && g_pKeyValuesInterface && g_pPanelInterface;
	}

	void VGuiControls_Shutdown()
	{
	}

	const char *GetControlsModuleName()
	{
		return g_szControlsModuleName;
	}
}
