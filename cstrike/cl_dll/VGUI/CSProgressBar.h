#ifndef CSPROGRESSBAR_H
#define CSPROGRESSBAR_H

#include "vgui_controls/Frame.h"

namespace vgui2 { class CBitmapImagePanel; class Label; }

class RoundedCornerPanel : public vgui2::Panel
{
	vgui2::CBitmapImagePanel *m_pTopLeftPanel;
	vgui2::CBitmapImagePanel *m_pTopRightPanel;
	vgui2::CBitmapImagePanel *m_pBottomLeftPanel;
	vgui2::CBitmapImagePanel *m_pBottomRightPanel;
	vgui2::CBitmapImagePanel *m_pTopLeftBorderPanel;
	vgui2::CBitmapImagePanel *m_pTopRightBorderPanel;
	vgui2::CBitmapImagePanel *m_pBottomLeftBorderPanel;
	vgui2::CBitmapImagePanel *m_pBottomRightBorderPanel;
	Color m_bgColor;
	Color m_borderColor;

public:
	RoundedCornerPanel(vgui2::Panel *);
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	virtual void PerformLayout( void );
	void Draw( void );
};

class CCSProgressBar : public vgui2::Frame
{
protected:
	bool m_isTimeBased;
	float m_startTime;
	int m_numTicks;
	int m_startTick;
	int m_currentTick;
	vgui2::Label *m_pTitle;
	vgui2::Label *m_pText;
	vgui2::Panel *m_pProgressBarBorder;
	vgui2::Panel *m_pProgressBar;
	vgui2::Panel *m_pProgressBarSizer;
	RoundedCornerPanel *m_pBackgroundPanel;

public:
	CCSProgressBar(vgui2::Panel *);
	virtual ~CCSProgressBar( void );
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	virtual void PerformLayout( void );
	virtual void OnThink( void );
	virtual void PaintBackground( void );
	void Init(const char *, int, int, bool);
	void Update(const char *, int);
};

#endif // CSPROGRESSBAR_H
