#ifndef TEAMMENU_H
#define TEAMMENU_H

#include "vgui_controls/Frame.h"
#include "vgui_controls/PanelMessageMap.h"
#include "UtlVector.h"

namespace vgui2 { class RichText; class Button; class Label; }
#ifndef vgui
namespace vgui = vgui2;
#endif

class CTeamMenu : public vgui2::Frame
{
public:
	DECLARE_CLASS_SIMPLE( CTeamMenu, vgui::Frame );

protected:
	CUtlVector<vgui2::Button*> m_pTeamButtons;

private:
	DECLARE_PANEL_MESSAGE( OnTeamButton, "TeamButton", 1, DATATYPE_INT, "team", DATATYPE_VOID, NULL );
	vgui2::RichText *m_pMapInfo;
	vgui2::Label *m_pMapName;
	int m_iNumTeams;
	int m_iJumpKey;
	int m_iScoreBoardKey;

public:
	CTeamMenu(vgui2::Panel *);
	virtual ~CTeamMenu( void );
	virtual void Activate( void );
	void Update(const char *, bool, const char **, int);
	void AutoAssign( void );

protected:
	int GetNumTeams( void ) { return m_iNumTeams; }
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	virtual void OnKeyCodePressed(vgui2::KeyCode);

private:
	void SetLabelText(const char *, const char *);
	void LoadMapPage(const char *);
	void MakeTeamButtons(const char **, int);
	virtual void OnTeamButton(int);
};

#endif // TEAMMENU_H
