#ifndef BUYPRESET_MAINMENU_H
#define BUYPRESET_MAINMENU_H

#include "basecareermenu.h"
#include "buy_presets.h"

namespace vgui2 { class TextEntry; class Label; class Button; }
class BuyPresetEditPanel;

enum
{
	MENU_BUY = 28,
	MENU_BUYPRESET_MAIN = 38,
	MENU_BUYPRESET_EDIT = 39
};

void MaintainBuyPresetInputFocus();

class CBuyPresetEditMainMenu : public CCSCareerBaseMenu
{
	vgui2::Label *m_pTitleLabel;
	vgui2::Button *m_pSaveButton;
	BuyPresetEditPanel *m_pWeaponSetLabel[4];
	bool m_dirty;

public:
	CBuyPresetEditMainMenu(vgui2::Panel *);
	virtual ~CBuyPresetEditMainMenu( void );
	void Update( void );
	void EditPreset(int);

private:
	void UpdateButtons( void );
	virtual void OnCommand(const char *);
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	void SetDirty(bool);
};

#endif // BUYPRESET_MAINMENU_H
