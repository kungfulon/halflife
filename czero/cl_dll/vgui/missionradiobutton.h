#ifndef MISSIONRADIOBUTTON_H
#define MISSIONRADIOBUTTON_H
#pragma once

#include "vgui_controls/RadioButton.h"

class CMissionRadioButton : public vgui2::RadioButton
{
public:
	CMissionRadioButton( vgui2::Panel *parent, const char *panelName, const char *text );
	virtual ~CMissionRadioButton();

protected:
	virtual void Paint();
	virtual void ApplySchemeSettings( vgui2::IScheme *pScheme );

private:
	int m_iMarlettTall;
};

#endif // MISSIONRADIOBUTTON_H
