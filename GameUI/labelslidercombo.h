#ifndef LABELSLIDERCOMBO_H
#define LABELSLIDERCOMBO_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Slider.h"

namespace vgui2 { class TextEntry; }

class LabelSliderCombo : public vgui2::Slider
{
public:
	LabelSliderCombo( vgui2::Panel *parent, const char *sliderName, const char *textEntryName );
	virtual ~LabelSliderCombo();
	virtual void SetValue( int value, bool bTriggerChangeMessage );
	virtual void OnCursorMoved( int x, int y );
	virtual void SetVisible( bool state );
private:
	void UpdateTextEntry( bool bTriggerChangeMessage );
	vgui2::TextEntry *m_pTextEntry;
	int m_currentValueShown;
};

#endif // LABELSLIDERCOMBO_H
