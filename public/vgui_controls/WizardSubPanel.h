#ifndef VGUI_WIZARDSUBPANEL_H
#define VGUI_WIZARDSUBPANEL_H

#include "vgui_controls/EditablePanel.h"
#include "vgui_controls/PanelMessageMap.h"

namespace vgui2
{
	class WizardPanel;

	class WizardSubPanel : public EditablePanel
	{
	public:
		DECLARE_CLASS_SIMPLE( WizardSubPanel, EditablePanel );

	private:
		WizardPanel *_wizardPanel;
		int m_iDesiredWide;
		int m_iDesiredTall;

	public:
		WizardSubPanel(Panel *, const char *);
		virtual ~WizardSubPanel( void );
		virtual void OnDisplayAsNext( void ) {  }
		virtual void OnDisplay( void ) {  }
		virtual void OnDisplayAsPrev( void ) {  }
		virtual bool OnNextButton( void ) { return true; }
		virtual bool OnPrevButton( void ) { return true; }
		virtual bool OnFinishButton( void ) { return true; }
		virtual bool OnCancelButton( void ) { return true; }
		virtual bool ShouldDisplayPanel( void ) { return true; }
		virtual bool isNonWizardPanel( void ) { return false; }
		virtual WizardSubPanel *GetNextSubPanel( void ) = 0;
		virtual WizardSubPanel *GetPrevSubPanel( void ) { return NULL; }
		virtual WizardPanel *GetWizardPanel( void ) { return _wizardPanel; }
		virtual void SetWizardPanel( WizardPanel *panel ) { _wizardPanel = panel; }
		virtual KeyValues *GetWizardData( void );
		virtual WizardSubPanel *GetSiblingSubPanelByName(const char *);
		virtual bool GetDesiredSize(int &, int &);

	protected:
		virtual void ApplySettings(KeyValues *);
		virtual void GetSettings(KeyValues *);
		virtual void ApplySchemeSettings(IScheme *);
		virtual const char *GetDescription( void );
	};
}

#endif // VGUI_WIZARDSUBPANEL_H
