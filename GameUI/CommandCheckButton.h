#ifndef GAMEUI_COMMANDCHECKBUTTON_H
#define GAMEUI_COMMANDCHECKBUTTON_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/CheckButton.h"

class CCommandCheckButton : public vgui2::CheckButton
{
public:
	CCommandCheckButton( vgui2::Panel *parent, const char *panelName, const char *text, const char *downcmd, const char *upcmd );
	virtual ~CCommandCheckButton();
	virtual void SetSelected( bool state );
private:
	char *m_pszDown;
	char *m_pszUp;
};

#endif // GAMEUI_COMMANDCHECKBUTTON_H
