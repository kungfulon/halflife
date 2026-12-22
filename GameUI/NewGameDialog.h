#ifndef GAMEUI_NEWGAMEDIALOG_H
#define GAMEUI_NEWGAMEDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "taskframe.h"

namespace vgui2
{
	class ComboBox;
	class Button;
	class RadioButton;
}

class CNewGameDialog : public CTaskFrame
{
public:
	CNewGameDialog( vgui2::Panel *parent );
	virtual ~CNewGameDialog();
	virtual void OnCommand( const char *command );
	virtual void OnClose();
protected:
	int m_nPlayMode;
	vgui2::ComboBox *m_pDifficultySelection;
	vgui2::Button *m_pAltGameButton;
	vgui2::RadioButton *m_pTraining;
	vgui2::RadioButton *m_pEasy;
	vgui2::RadioButton *m_pMedium;
	vgui2::RadioButton *m_pHard;
};

#endif // GAMEUI_NEWGAMEDIALOG_H
