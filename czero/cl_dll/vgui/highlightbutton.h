#ifndef HIGHLIGHTBUTTON_H
#define HIGHLIGHTBUTTON_H
#pragma once

#include "vgui_controls/Button.h"

class CHighlightButton : public vgui2::Button
{
public:
	CHighlightButton( vgui2::Panel *parent, const char *panelName, const char *text );
	virtual ~CHighlightButton();

protected:
	virtual void ApplySchemeSettings( vgui2::IScheme *pScheme );
	virtual void SetArmedBorder( vgui2::IBorder *border );
	virtual vgui2::IBorder *GetBorder( bool depressed, bool armed, bool selected, bool keyfocus );

private:
	vgui2::IBorder *m_armedBorder;
};

#endif // HIGHLIGHTBUTTON_H
