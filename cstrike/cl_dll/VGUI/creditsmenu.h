#ifndef CREDITSMENU_H
#define CREDITSMENU_H

#include "vgui_controls/Frame.h"
#include <vector>

namespace vgui2 { class Label; }
typedef std::vector<vgui2::Label *> LabelVector;
typedef LabelVector::iterator LabelVectorIter;

class CCSCreditsMenu : public vgui2::Frame
{
protected:
	vgui2::Panel *m_panel;
	LabelVector m_labelVector;
	float m_panelSpeed;
	float m_panelOffscreenStart;
	float m_panelHideTime;
	float m_startTime;
	static bool m_shouldDisconnect;

public:
	CCSCreditsMenu(vgui2::Panel *);
	virtual ~CCSCreditsMenu( void );
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	virtual void Activate( void );
	virtual void OnThink( void );
	virtual void OnCommand(const char *);
	static void SetDisconnect(bool);

protected:
	virtual void PerformLayout( void );
	void ReadCreditsFile( void );
};

#endif // CREDITSMENU_H
