#ifndef BUYMENU_H
#define BUYMENU_H

#include "vgui_controls/WizardPanel.h"

class CBuySubMenu;

void FitToFullScreen( vgui2::EditablePanel *pBasePanel );

class CBuyMenu : public vgui2::WizardPanel
{
	bool m_isCareer;
	CBuySubMenu *_mainMenu;
	CBuySubMenu *_equipMenu;
	vgui2::Panel *m_pMainBackground;
	vgui2::Button *m_pBuyPresetButtons[4];
	vgui2::Label *m_pMoney;
	int m_lastMoney;

public:
	CBuyMenu(vgui2::Panel *);
	virtual ~CBuyMenu( void );
	void ActivateBuyMenu( void );
	void ActivateEquipmentMenu( void );
	void UpdateBuyPresets(bool);
	virtual void OnClose( void );
	virtual void Paint( void );
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	bool IsFormattedForCareer( void ) { return m_isCareer; }
	virtual void Activate( void );
};

#endif // BUYMENU_H
