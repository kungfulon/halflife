#ifndef ICLIENTVGUI_H
#define ICLIENTVGUI_H

#include "interface.h"
#include "vgui/VGUI.h"

class IClientVGUI : public IBaseInterface
{
public:
	virtual void Initialize(CreateInterfaceFn *, int) = 0;
	virtual void Start( void ) = 0;
	virtual void SetParent(vgui2::VPANEL) = 0;
	virtual bool UseVGUI1( void ) = 0;
	virtual void HideScoreBoard( void ) = 0;
	virtual void HideAllVGUIMenu( void ) = 0;
	virtual void ActivateClientUI( void ) = 0;
	virtual void HideClientUI( void ) = 0;
	virtual void Shutdown( void ) = 0;
};

#endif // ICLIENTVGUI_H
