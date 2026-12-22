#ifndef GAMEUI_HELPDIALOG_H
#define GAMEUI_HELPDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "taskframe.h"

namespace vgui2
{
	class Label;
	class Button;
	class CheckButton;
}

class CHelpDialog : public CTaskFrame
{
public:
	CHelpDialog();
	virtual ~CHelpDialog();
protected:
	virtual void OnClose();
	virtual void OnCommand( const char *command );
private:
	vgui2::Label *m_pInfoText;
	vgui2::Button *m_pClose;
	vgui2::CheckButton *m_pNeverShowAgain;
};

#endif // GAMEUI_HELPDIALOG_H
