#ifndef BUYPRESET_EDITMENU_H
#define BUYPRESET_EDITMENU_H

#include "basecareermenu.h"
#include "buy_presets.h"

namespace vgui2 { class TextEntry; class Label; class Button; }
class BuyPresetEditPanel;

class CBuyPresetEditMenu : public CCSCareerBaseMenu
{
	vgui2::TextEntry *m_pPresetName;
	BuyPresetEditPanel *m_pChoicePanel[5];
	int m_numValidChoices;
	int m_selectedIndex;
	Color m_selectedFgColor;
	Color m_selectedBgColor;
	Color m_normalFgColor;
	Color m_normalBgColor;
	Color m_alternateFgColor;
	Color m_alternateBgColor;
	WeaponSet m_weaponSet;
	BuyPreset m_originalBuyPreset;
	vgui2::Button *m_pAcceptButton;
	vgui2::Label *m_pTitleLabel;
	bool m_isDirty;

public:
	CBuyPresetEditMenu(vgui2::Panel *);
	virtual ~CBuyPresetEditMenu( void );
	void Update( void );
	void SetDirty( void );

private:
	void FinishEditingWeaponSet( void );
	void UpdateButtons( void );
	virtual void OnCommand(const char *);
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	void EditFallback(int);
	void DeleteWeaponSet( void );
};

#endif // BUYPRESET_EDITMENU_H
