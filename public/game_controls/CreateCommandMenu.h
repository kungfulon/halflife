#ifndef CREATECOMMANDMENU_H
#define CREATECOMMANDMENU_H

#include "utlstack.h"

namespace vgui2 { class Panel; class ComboBox; class Menu; }

class CCreateCommandComboMenu
{
protected:
	CUtlStack<vgui2::Menu*> m_pMenuStack;
	int m_iDepth;
	int m_iIgnoring;
	int m_iIgnoreDepth;

public:
	virtual void CreateCommandComboMenu(char *, vgui2::ComboBox *, int);
	virtual vgui2::Menu *CreateCommandMenu(char *, int, vgui2::Panel *);
	virtual vgui2::Menu *CreateCustomButton(vgui2::Panel *, vgui2::Menu *, char *, char *, char *, bool);
	virtual bool IsCustomToken(const char *) { return false; }
};

CCreateCommandComboMenu *CreateCommandCombo();

#endif // CREATECOMMANDMENU_H
