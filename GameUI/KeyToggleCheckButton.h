#ifndef GAMEUI_KEYTOGGLECHECKBUTTON_H
#define GAMEUI_KEYTOGGLECHECKBUTTON_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/CheckButton.h"

class CKeyToggleCheckButton : public vgui2::CheckButton
{
public:
	CKeyToggleCheckButton( vgui2::Panel *parent, const char *panelName, const char *text, const char *key, const char *cmdname );
	virtual ~CKeyToggleCheckButton();
	virtual void Paint();
	void Reset();
	void ApplyChanges();
	bool HasBeenModified();
private:
	char *m_pszKeyName;
	char *m_pszCmdName;
	bool m_bStartValue;
};

#endif // GAMEUI_KEYTOGGLECHECKBUTTON_H
