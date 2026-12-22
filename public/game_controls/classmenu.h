#ifndef CLASSMENU_H
#define CLASSMENU_H

#include "vgui_controls/Frame.h"
#include "game_controls/mouseoverpanelbutton.h"
#include "UtlVector.h"

class CClassMenu : public vgui2::Frame
{
protected:
	MouseOverPanelButton *m_pFirstButton;
	vgui2::Panel *m_pPanel;

private:
	int m_iScoreBoardKey;
	int m_iFirst;
	CUtlVector<MouseOverPanelButton*> m_pClassButtons;

public:
	CClassMenu(vgui2::Panel *, bool);
	virtual ~CClassMenu( void );
	virtual void Activate( void );
	virtual void Update(int *, int);

protected:
	virtual vgui2::Panel *CreateControlByName(const char *);
	virtual void OnKeyCodePressed(vgui2::KeyCode);

private:
	void SetLabelText(const char *, const char *);
	virtual void OnCommand(const char *);

	class ClassHelperPanel : public vgui2::EditablePanel
	{
		MouseOverPanelButton *m_pButton;

	public:
		ClassHelperPanel( vgui2::Panel *parent, const char *name ) : vgui2::EditablePanel( parent, name )
		{
			m_pButton = NULL;
		}
		void SetButton( MouseOverPanelButton *button ) { m_pButton = button; }

	private:
		virtual void ApplySchemeSettings(vgui2::IScheme *);
		const char *GetClassPage(const char *);
	};
};

#endif // CLASSMENU_H
