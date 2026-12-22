#ifndef CAREERROUNDENDMENU_H
#define CAREERROUNDENDMENU_H

#include "basecareermenu.h"
#include "UtlVector.h"

namespace vgui2 { class Label; class Button; }
class TaskLabel;
typedef CUtlVector<TaskLabel *> TaskLabelVector;

void PopulateTaskLabels( TaskLabelVector &taskLabel, TaskLabelVector &statusLabel,
	vgui2::Label *pSummary, bool showTasksRemaining );

class CCSCareerRoundEndMenu : public CCSCareerBaseMenu
{
	vgui2::Label *m_pWinsLabel;
	vgui2::Label *m_pLossesLabel;
	vgui2::Label *m_pNeededLabel;
	vgui2::Label *m_pWinByLabel;
	vgui2::Label *m_pRoundResultLabel;
	vgui2::Label *m_pImminentVictoryLabel;
	vgui2::Button *m_pContinueButton;
	vgui2::Button *m_pSurrenderButton;
	TaskLabelVector m_pTaskLabels;
	TaskLabelVector m_pTaskStatusLabels;
	vgui2::Label *m_pTaskNoticeLabel;

public:
	CCSCareerRoundEndMenu(vgui2::Panel *);
	virtual ~CCSCareerRoundEndMenu( void );
	void Update( void );
	virtual vgui2::Panel *CreateControlByName(const char *);

private:
	virtual void OnCommand(const char *);
};

#endif // CAREERROUNDENDMENU_H
