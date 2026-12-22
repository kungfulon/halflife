#ifndef MOUSEOVERPANELBUTTON_H
#define MOUSEOVERPANELBUTTON_H

#include "vgui_controls/Button.h"

extern vgui2::Panel *g_lastPanel;

class MouseOverPanelButton : public vgui2::Button
{
	vgui2::Panel *m_pPanel;
	int m_iClass;

public:
	MouseOverPanelButton( vgui2::Panel *parent, const char *name, vgui2::Panel *panel )
		: vgui2::Button( parent, name, "MouseOverPanelButton" )
	{
		m_pPanel = panel;
		m_iClass = 0;
	}
	void SetClass( int, int );
	int GetClass() { return m_iClass; }
	virtual void SetPanel( vgui2::Panel *panel ) { m_pPanel = panel; }

	void ShowPage()
	{
		if ( m_pPanel )
		{
			m_pPanel->SetVisible( true );
			m_pPanel->MoveToFront();
			g_lastPanel = m_pPanel;
		}
	}

	void HidePage()
	{
		if ( m_pPanel )
			m_pPanel->SetVisible( false );
	}

private:
	virtual void OnCursorEntered()
	{
		vgui2::Button::OnCursorEntered();
		if ( m_pPanel )
		{
			if ( g_lastPanel )
				g_lastPanel->SetVisible( false );
			ShowPage();
		}
	}
};

#endif // MOUSEOVERPANELBUTTON_H
