#ifndef GAMEUI_DOTTEDLABEL_H
#define GAMEUI_DOTTEDLABEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Label.h"

class CDottedBgLabel : public vgui2::Label
{
private:
	int m_dash;
	int m_gap;
	int m_corner;
	Color m_color;
public:
	CDottedBgLabel( vgui2::Panel *parent, const char *name, const char *text, int dash, int gap, int corner );
	virtual void PaintBackground();
	void SetColor( Color color ) { m_color = color; }
};

#endif // GAMEUI_DOTTEDLABEL_H
