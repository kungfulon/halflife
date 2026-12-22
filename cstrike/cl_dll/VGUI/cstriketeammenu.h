#ifndef CSTRIKETEAMMENU_H
#define CSTRIKETEAMMENU_H

#include "game_controls/teammenu.h"

class CCSTeamMenu : public CTeamMenu
{
	bool m_bVIPMap;

public:
	CCSTeamMenu(vgui2::Panel *);
	virtual ~CCSTeamMenu( void );
	void Update(const char *, bool, const char **, int);

private:
	virtual void OnCommand(const char *);
	void SetVisibleButton(const char *, bool);
};

#endif // CSTRIKETEAMMENU_H
