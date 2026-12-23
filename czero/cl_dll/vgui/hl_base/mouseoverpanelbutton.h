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
	void SetClass( int pClass, int index = -1 ) { m_iClass = pClass; }
	int GetClass() { return m_iClass; }
	virtual void SetPanel( vgui2::Panel *panel ) {
		m_pPanel = panel;
		m_pPanel->SetName( GetName() );
	}

	virtual void SetVisible( bool state )
	{
		vgui2::Button::SetVisible( state );
		m_pPanel->SetName( GetName() );
	}

	void ShowPage()
	{
		if ( m_pPanel )
		{
			m_pPanel->SetVisible( true );
			m_pPanel->MoveToFront();
			g_lastPanel = m_pPanel;
		}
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
