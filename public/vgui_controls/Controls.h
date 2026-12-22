#ifndef VGUI_CONTROLS_H
#define VGUI_CONTROLS_H
#ifdef _WIN32
#pragma once
#endif

#include "interface.h"

class IFileSystem;
class IKeyValues;
IKeyValues *keyvalues();

namespace vgui2
{
	class IInput;
	class ISchemeManager;
	class ISurface;
	class ISystem;
	class IVGui;
	class IPanel;
	class ILocalize;

	IInput *input();
	ISchemeManager *scheme();
	ISurface *surface();
	ISystem *system();
	IVGui *ivgui();
	IPanel *ipanel();
	IFileSystem *filesystem();
	ILocalize *localize();
	bool VGuiControls_Init( const char *moduleName, CreateInterfaceFn *factoryList, int numFactories );
	void VGuiControls_Shutdown();
	const char *GetControlsModuleName();
}

#endif // VGUI_CONTROLS_H
