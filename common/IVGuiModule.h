#ifndef IVGUIMODULE_H
#define IVGUIMODULE_H
#ifdef _WIN32
#pragma once
#endif

#include "../public/interface.h"
#include "vgui/VGUI.h"

class IVGuiModule : public IBaseInterface
{
public:
	virtual bool Initialize( CreateInterfaceFn * arg1, int arg2 );
	virtual bool PostInitialize( CreateInterfaceFn * arg1, int arg2 );
	virtual bool Activate(  );
	virtual bool IsValid(  );
	virtual void Deactivate(  );
	virtual void Reactivate(  );
	virtual void Shutdown(  );
	virtual vgui2::VPANEL GetPanel(  );
	virtual void SetParent( vgui2::VPANEL arg1 );
	virtual void RunFrame(  );
};

#endif // IVGUIMODULE_H
