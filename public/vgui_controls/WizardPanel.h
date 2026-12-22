#ifndef VGUI_WIZARDPANEL_H
#define VGUI_WIZARDPANEL_H

#include "vgui_controls/Frame.h"
#include "vgui_controls/PanelMessageMap.h"

namespace vgui2
{
	class WizardSubPanel;

	class WizardPanel : public Frame
	{
	public:
		DECLARE_CLASS_SIMPLE( WizardPanel, Frame );
		DECLARE_PANEL_MESSAGE( OnNextButton, "NextButton", 0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		DECLARE_PANEL_MESSAGE( OnPrevButton, "PrevButton", 0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		DECLARE_PANEL_MESSAGE( OnFinishButton, "FinishButton", 0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		DECLARE_PANEL_MESSAGE( OnCancelButton, "CancelButton", 0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );

	protected:
		DECLARE_PANEL_MESSAGE( InternalActivateNextSubPanel, "ActivateNextSubPanel", 1, DATATYPE_PTR, "panel", DATATYPE_VOID, NULL );

	private:
		Button *_prevButton;
		Button *_nextButton;
		Button *_cancelButton;
		Button *_finishButton;
		WizardSubPanel *_currentSubPanel;
		KeyValues *_currentData;
		Dar<WizardSubPanel*> _subPanelStack;
		bool _showButtons;

	public:
		WizardPanel(Panel *, const char *);
		virtual ~WizardPanel( void );
		virtual void Run(WizardSubPanel *);
		virtual void OnNextButton( void );
		virtual void OnPrevButton( void );
		virtual void OnFinishButton( void );
		virtual void OnCancelButton( void );
		virtual void SetNextButtonEnabled(bool);
		virtual void SetPrevButtonEnabled(bool);
		virtual void SetFinishButtonEnabled(bool);
		virtual void SetCancelButtonEnabled(bool);
		virtual void SetNextButtonVisible(bool);
		virtual void SetPrevButtonVisible(bool);
		virtual void SetFinishButtonVisible(bool);
		virtual void SetCancelButtonVisible(bool);
		virtual void SetNextButtonText(const char *);
		virtual void SetPrevButtonText(const char *);
		virtual void SetFinishButtonText(const char *);
		virtual void SetCancelButtonText(const char *);
		virtual KeyValues *GetWizardData( void );
		virtual void ResetKeyFocus( void );
		virtual void ResetDefaultButton( void );
		virtual void ResetHistory( void );
		virtual WizardSubPanel *GetSubPanelByName(const char *);
		virtual void ShowButtons(bool);
		virtual void GetClientArea(int &, int &, int &, int &);

	protected:
		virtual void InternalActivateNextSubPanel( Panel *panel ) { ActivateNextSubPanel( (WizardSubPanel *)panel ); }
		virtual void ActivateNextSubPanel(WizardSubPanel *);
		virtual void ActivatePrevSubPanel( void );
		virtual void CreateButtons( void );
		virtual void RecalculateTabOrdering( void );
		virtual WizardSubPanel *GetCurrentSubPanel( void ) { return _currentSubPanel; }
		virtual void PerformLayout( void );
		virtual void ApplySchemeSettings(IScheme *);
		virtual void ActivateBuildMode( void );
		virtual void OnClose( void );
		virtual void OnCommand(const char *);
		virtual void OnCloseFrameButtonPressed( void );

	private:
		WizardSubPanel *FindNextValidSubPanel(WizardSubPanel *);
	};
}

#endif // VGUI_WIZARDPANEL_H
