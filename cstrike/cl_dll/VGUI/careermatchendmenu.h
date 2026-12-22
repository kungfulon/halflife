#ifndef CAREERMATCHENDMENU_H
#define CAREERMATCHENDMENU_H

#include "basecareermenu.h"

namespace vgui2 { class Label; class Button; class CBitmapImagePanel; }

class CCSCareerMatchEndMenu : public CCSCareerBaseMenu
{
	vgui2::Label *m_pWinsLabel;
	vgui2::Label *m_pLossesLabel;
	vgui2::Label *m_pResultLabel;
	vgui2::Label *m_pNewPointsLabel;
	vgui2::Label *m_pNewLocationsLabel;
	vgui2::Label *m_pCampaignCompleteLabel;
	vgui2::Label *m_pMedalEarnedLabel;
	vgui2::Label *m_pMedalNameLabel;
	vgui2::Label *m_pMapCompleteLabel[3];
	vgui2::Label *m_pMapLabel[3];
	vgui2::Button *m_pFinishButton;
	vgui2::Button *m_pRetryButton;
	vgui2::CBitmapImagePanel *m_pMedalPanel;
	vgui2::CBitmapImagePanel *m_pMapPanel[3];

public:
	CCSCareerMatchEndMenu(vgui2::Panel *);
	virtual ~CCSCareerMatchEndMenu( void );
	void Update( void );

private:
	virtual void OnCommand(const char *);
	void ShowMap(int, const char *);
};

#endif // CAREERMATCHENDMENU_H
