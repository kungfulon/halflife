#ifndef VGUI_INTERNAL_H
#define VGUI_INTERNAL_H
#ifdef _WIN32
#pragma once
#endif

#include "interface.h"

class IFileSystem;
class IKeyValues;
IKeyValues *keyvalues();

namespace vgui2
{
	class IInputInternal;
	class ISchemeManager;
	class ISurface;
	class ISystem;
	class IVGui;
	class ILocalize;
	class IPanel;

	bool VGui_InternalLoadInterfaces( CreateInterfaceFn *factoryList, int numFactories );

	extern IInputInternal *g_pInput;
	extern ISchemeManager *g_pScheme;
	extern ISurface *g_pSurface;
	extern ISystem *g_pSystem;
	extern IVGui *g_pIVgui;
	extern IFileSystem *g_pFileSystem;
	extern ILocalize *g_pLocalize;
	extern IPanel *g_pIPanel;
}

#endif // VGUI_INTERNAL_H
