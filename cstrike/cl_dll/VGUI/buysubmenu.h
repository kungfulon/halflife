#ifndef BUYSUBMENU_H
#define BUYSUBMENU_H

#include "vgui_controls/WizardSubPanel.h"
#include "UtlVector.h"

class BuyMouseOverPanelButton;

class CBuySubMenu : public vgui2::WizardSubPanel
{
protected:
	CUtlVector<BuyMouseOverPanelButton *> m_pItemButtons;
	vgui2::Panel *m_pPanel;
	BuyMouseOverPanelButton *m_pFirstButton;

	class ClassHelperPanel : public vgui2::EditablePanel
	{
		BuyMouseOverPanelButton *m_pAssociatedButton;
	public:
		ClassHelperPanel( vgui2::Panel *parent, const char *name ) : vgui2::EditablePanel( parent, name )
		{
			m_pAssociatedButton = NULL;
		}
		virtual void SetAssociatedButton( BuyMouseOverPanelButton *button ) { m_pAssociatedButton = button; }
		virtual BuyMouseOverPanelButton *GetAssociatedButton() { return m_pAssociatedButton; }
	private:
		virtual void ApplySchemeSettings( vgui2::IScheme *pScheme );
		const char *GetClassPage( const char *className );
	};

private:
	vgui2::WizardSubPanel *_nextPanel;
	struct SubMenuEntry_t
	{
		char filename[4096];
		CBuySubMenu *panel;
	};
	CUtlVector<SubMenuEntry_t> m_SubMenus;

public:
	CBuySubMenu( vgui2::Panel *parent, const char *name );
	virtual ~CBuySubMenu();
	virtual void SetVisible( bool state );
	virtual void DeleteSubPanels();
protected:
	virtual void OnDisplay();
private:
	virtual vgui2::WizardSubPanel *GetNextSubPanel();
	virtual vgui2::Panel *CreateControlByName( const char *controlName );
	virtual void OnCommand( const char *command );
};

#endif // BUYSUBMENU_H
