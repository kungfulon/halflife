#ifndef TEAMMENU_H
#define TEAMMENU_H

#include "vgui_controls/Frame.h"
#include "UtlVector.h"

namespace vgui2 { class RichText; class Button; class Label; }
#ifndef vgui
namespace vgui = vgui2;
#endif

class CTeamMenu : public vgui2::Frame
{
public:
	static vgui2::MessageMapItem_t m_MessageMap[1];
	static vgui2::PanelMap_t m_PanelMap;
	virtual vgui2::PanelMap_t *GetPanelMap();

protected:
	CUtlVector<vgui2::Button*> m_pTeamButtons;

private:
	vgui2::RichText *m_pMapInfo;
	int m_iNumTeams;
	int m_iJumpKey;

public:
	CTeamMenu(vgui2::Panel *);
	virtual ~CTeamMenu( void );
	virtual void Activate( void );
	void Update(const char *, bool, const char (*)[32], int);
	void AutoAssign( void );

protected:
	int GetNumTeams( void ) { return m_iNumTeams; }
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	virtual void OnKeyCodePressed(vgui2::KeyCode);

private:
	void SetLabelText(const char *, const char *);
	void LoadMapPage(const char *);
	void MakeTeamButtons(const char (*)[32], int);
	void OnTeamButton(int);
};

#endif // TEAMMENU_H
