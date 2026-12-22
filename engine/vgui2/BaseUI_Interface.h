#ifndef BASEUI_INTERFACE_H
#define BASEUI_INTERFACE_H

#include "tier1/interface.h"
#include "BaseUI/IBaseUI.h"

class CBaseUI : public IBaseUI
{
	enum { MAX_NUM_FACTORIES = 6 };
	CreateInterfaceFn m_FactoryList[MAX_NUM_FACTORIES];
	int m_iNumFactories;
	CSysModule *m_hVGuiModule;
	CSysModule *m_hStaticGameUIModule;
	CSysModule *m_hChromeModule;
	bool m_bHidingGameUI;

public:
	CBaseUI();
	virtual ~CBaseUI();
	virtual void Initialize( CreateInterfaceFn *factories, int count );
	virtual void Start( cl_enginefuncs_s *engineFuncs, int interfaceVersion );
	virtual void Shutdown();
	virtual int Key_Event( int down, int keynum, const char *pszCurrentBinding );
	virtual void CallEngineSurfaceAppHandler( void *event, void *userData );
	virtual void Paint( int x, int y, int right, int bottom );
	virtual void HideGameUI();
	virtual void ActivateGameUI();
	virtual void HideConsole();
	virtual void ShowConsole();
};

CBaseUI &BaseUI( void );
extern CBaseUI *g_pBaseUI;
static_assert( sizeof( CBaseUI ) == 48, "Base UI ABI" );

#endif // BASEUI_INTERFACE_H
