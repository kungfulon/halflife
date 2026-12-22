#ifndef COMMANDMENU_H
#define COMMANDMENU_H

#include "vgui_controls/Panel.h"

namespace vgui2 { class Menu; }

class CCommandMenu : public vgui2::Panel
{
	int m_iTeamNumber;
	char m_szMap[256];
	char m_szFilename[256];
	float m_flCommandMenuOpened;
	vgui2::Menu *m_pMenu;

public:
	CCommandMenu(vgui2::Panel *, const char *);
	virtual ~CCommandMenu( void );
	void ShowCommandMenu( void );
	void UpdateCommandMenu( void );
	void HideCommandMenu( void );
	void ClearCommandMenu( void );
	void PositionCommandMenu( void );
	bool SlotInput(int);

private:
	virtual void OnCommand(const char *);
	void SetMenuVisible(bool);
};

#endif // COMMANDMENU_H
