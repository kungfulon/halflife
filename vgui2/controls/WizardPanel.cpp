#include "vgui_controls/WizardPanel.h"
#include "vgui_controls/WizardSubPanel.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/FocusNavGroup.h"
#include "vgui_controls/Controls.h"
#include "vgui/KeyValues.h"
#include "vgui/IVGui.h"
#include "../../common/stricmp.h"

using namespace vgui2;

WizardPanel::WizardPanel( Panel *parent, const char *panelName ) : Frame( parent, panelName, true, false )
{
	_currentSubPanel = NULL;
	_currentData = new KeyValues( "WizardData" );
	_showButtons = true;
	SetSizeable( false );
	CreateButtons();
}

WizardPanel::~WizardPanel()
{
	if ( _currentData )
		_currentData->deleteThis();
}

void WizardPanel::PerformLayout()
{
	BaseClass::PerformLayout();
	int x, y, wide, tall;
	GetClientArea( x, y, wide, tall );
	if ( _currentSubPanel && _currentSubPanel->isNonWizardPanel() )
	{
		_currentSubPanel->SetBounds( x, y, wide, tall );
		_cancelButton->SetVisible( false );
		_prevButton->SetVisible( false );
		_nextButton->SetVisible( false );
		_finishButton->SetVisible( false );
		return;
	}

	if ( _currentSubPanel )
		_currentSubPanel->SetBounds( x, y, wide, _showButtons ? tall - 35 : tall );

	GetSize( wide, tall );
	int bwide, btall;
	_cancelButton->GetSize( bwide, btall );
	x = wide - (bwide + 20);
	y = tall - (btall + 12);
	_cancelButton->SetPos( x, y );

	x -= bwide + 20;
	if ( _showButtons )
	{
		if ( _finishButton->IsEnabled() )
		{
			_nextButton->SetVisible( false );
			_finishButton->SetVisible( true );
			_finishButton->SetPos( x, y );
		}
		else
		{
			_nextButton->SetVisible( true );
			_finishButton->SetVisible( false );
			_nextButton->SetPos( x, y );
		}
	}
	x -= bwide + 1;
	_prevButton->SetPos( x, y );
	ResetDefaultButton();
}

void WizardPanel::GetClientArea( int &x, int &y, int &wide, int &tall )
{
	if ( _showButtons )
		BaseClass::GetClientArea( x, y, wide, tall );
	else
	{
		x = 0;
		y = 0;
		GetSize( wide, tall );
	}
}

void WizardPanel::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
}

void WizardPanel::Run( WizardSubPanel *startPanel )
{
	startPanel = FindNextValidSubPanel( startPanel );
	ActivateNextSubPanel( startPanel );
	Activate();
}

void WizardPanel::ActivateBuildMode()
{
	if ( _currentSubPanel )
		_currentSubPanel->ActivateBuildMode();
}

void WizardPanel::ResetDefaultButton()
{
	if ( _nextButton->IsEnabled() )
		_nextButton->SetAsDefaultButton( true );
	else if ( _finishButton->IsEnabled() )
		_finishButton->SetAsDefaultButton( true );
	else if ( _prevButton->IsEnabled() )
		_prevButton->SetAsDefaultButton( true );

	_nextButton->InvalidateLayout( false, false );
	_prevButton->InvalidateLayout( false, false );
	_cancelButton->InvalidateLayout( false, false );
	_finishButton->InvalidateLayout( false, false );
	Repaint();
}

void WizardPanel::ResetKeyFocus()
{
	FocusNavGroup &navGroup = GetFocusNavGroup();
	Panel *def = navGroup.GetDefaultPanel();
	if ( def )
	{
		if ( def->IsEnabled() && def->IsVisible() )
			def->RequestFocus( 0 );
		else
			def->RequestFocusNext( 0 );
	}
	ResetDefaultButton();
}

void WizardPanel::CreateButtons()
{
	_prevButton = new Button( this, "PrevButton", "" );
	_nextButton = new Button( this, "NextButton", "" );
	_cancelButton = new Button( this, "CancelButton", "" );
	_finishButton = new Button( this, "FinishButton", "" );

	_prevButton->SetCommand( new KeyValues( "PrevButton" ) );
	_nextButton->SetCommand( new KeyValues( "NextButton" ) );
	_cancelButton->SetCommand( new KeyValues( "CancelButton" ) );
	_finishButton->SetCommand( new KeyValues( "FinishButton" ) );

	SetNextButtonText( NULL );
	SetPrevButtonText( NULL );
	SetFinishButtonText( NULL );
	SetCancelButtonText( NULL );

	_prevButton->SetSize( 82, 24 );
	_nextButton->SetSize( 82, 24 );
	_cancelButton->SetSize( 82, 24 );
	_finishButton->SetSize( 82, 24 );
}

void WizardPanel::ResetHistory()
{
	_subPanelStack.RemoveAll();
}

void WizardPanel::ActivateNextSubPanel( WizardSubPanel *subPanel )
{
	WizardSubPanel *prevPanel = _currentSubPanel;
	if ( prevPanel && prevPanel->ShouldDisplayPanel() )
	{
		prevPanel->SetVisible( false );
		_subPanelStack.AddElement( _currentSubPanel );
	}

	_prevButton->SetEnabled( true );
	_nextButton->SetEnabled( true );
	_cancelButton->SetEnabled( true );
	_finishButton->SetEnabled( true );
	if ( _showButtons )
	{
		_prevButton->SetVisible( true );
		_cancelButton->SetVisible( true );
	}

	_currentSubPanel = subPanel;
	_currentSubPanel->SetParent( this );
	_currentSubPanel->SetVisible( true );
	_currentSubPanel->SetWizardPanel( this );
	_currentSubPanel->OnDisplayAsNext();
	_currentSubPanel->OnDisplay();
	_currentSubPanel->InvalidateLayout( false, false );

	SETUP_PANEL( _currentSubPanel );
	int wide, tall;
	if ( _currentSubPanel->GetDesiredSize( wide, tall ) )
		SetSize( wide, tall );

	if ( !prevPanel )
		_prevButton->SetEnabled( false );
	_currentSubPanel->RequestFocus( 0 );

	RecalculateTabOrdering();
	InvalidateLayout( false, false );
	Repaint();
}

void WizardPanel::ActivatePrevSubPanel()
{
	_currentSubPanel->SetVisible( false );
	WizardSubPanel *prevPanel = NULL;
	if ( _subPanelStack.GetCount() )
	{
		WizardSubPanel *searchPanel = _currentSubPanel->GetPrevSubPanel();
		if ( searchPanel && _subPanelStack.HasElement( searchPanel ) )
		{
			while ( _subPanelStack.GetCount() && prevPanel != searchPanel )
			{
				prevPanel = _subPanelStack[_subPanelStack.GetCount() - 1];
				_subPanelStack.RemoveElementAt( _subPanelStack.GetCount() - 1 );
			}
		}
		else
		{
			prevPanel = _subPanelStack[_subPanelStack.GetCount() - 1];
			_subPanelStack.RemoveElementAt( _subPanelStack.GetCount() - 1 );
		}
	}

	if ( !prevPanel )
	{
		ivgui()->DPrintf2( "Error: WizardPanel::ActivatePrevSubPanel(): no previous panel to go back to\n" );
		return;
	}

	_currentSubPanel->SetVisible( false );
	_prevButton->SetEnabled( true );
	_nextButton->SetEnabled( true );
	_cancelButton->SetEnabled( true );
	_finishButton->SetEnabled( true );

	_currentSubPanel = prevPanel;
	_currentSubPanel->RequestFocus( 0 );
	_currentSubPanel->SetWizardPanel( this );
	_currentSubPanel->OnDisplayAsPrev();
	_currentSubPanel->OnDisplay();
	_currentSubPanel->InvalidateLayout( false, false );

	SETUP_PANEL( _currentSubPanel );
	int wide, tall;
	if ( _currentSubPanel->GetDesiredSize( wide, tall ) )
		SetSize( wide, tall );

	_currentSubPanel->SetVisible( true );
	if ( !_subPanelStack.GetCount() )
		_prevButton->SetEnabled( false );

	RecalculateTabOrdering();
	InvalidateLayout( false, false );
	Repaint();
}

void WizardPanel::RecalculateTabOrdering()
{
	if ( _currentSubPanel )
		_currentSubPanel->SetTabPosition( 1 );
	_prevButton->SetTabPosition( 2 );
	_nextButton->SetTabPosition( 3 );
	_finishButton->SetTabPosition( 4 );
	_cancelButton->SetTabPosition( 5 );
}

void WizardPanel::SetNextButtonEnabled( bool state )
{
	if ( _nextButton->IsEnabled() != state )
	{
		_nextButton->SetEnabled( state );
		InvalidateLayout( false, false );
	}
}

void WizardPanel::SetPrevButtonEnabled( bool state )
{
	if ( _prevButton->IsEnabled() != state )
	{
		_prevButton->SetEnabled( state );
		InvalidateLayout( false, false );
	}
}

void WizardPanel::SetFinishButtonEnabled( bool state )
{
	if ( _finishButton->IsEnabled() != state )
	{
		_finishButton->SetEnabled( state );
		InvalidateLayout( false, false );
	}
}

void WizardPanel::SetCancelButtonEnabled( bool state )
{
	if ( _cancelButton->IsEnabled() != state )
	{
		_cancelButton->SetEnabled( state );
		InvalidateLayout( false, false );
	}
}

void WizardPanel::SetNextButtonVisible( bool state )
{
	_nextButton->SetVisible( state );
}

void WizardPanel::SetPrevButtonVisible( bool state )
{
	_prevButton->SetVisible( state );
}

void WizardPanel::SetFinishButtonVisible( bool state )
{
	_finishButton->SetVisible( state );
}

void WizardPanel::SetCancelButtonVisible( bool state )
{
	_cancelButton->SetVisible( state );
}

void WizardPanel::SetNextButtonText( const char *text )
{
	if ( text )
		_nextButton->SetText( text );
	else
		_nextButton->SetText( "#WizardPanel_Next" );
}

void WizardPanel::SetPrevButtonText( const char *text )
{
	if ( text )
		_prevButton->SetText( text );
	else
		_prevButton->SetText( "#WizardPanel_Back" );
}

void WizardPanel::SetFinishButtonText( const char *text )
{
	if ( text )
		_finishButton->SetText( text );
	else
		_finishButton->SetText( "#WizardPanel_Finish" );
}

void WizardPanel::SetCancelButtonText( const char *text )
{
	if ( text )
		_cancelButton->SetText( text );
	else
		_cancelButton->SetText( "#WizardPanel_Cancel" );
}

WizardSubPanel *WizardPanel::FindNextValidSubPanel( WizardSubPanel *currentPanel )
{
	while ( currentPanel )
	{
		currentPanel->SetWizardPanel( this );
		if ( currentPanel->ShouldDisplayPanel() )
			break;
		currentPanel = currentPanel->GetNextSubPanel();
	}
	return currentPanel;
}

void WizardPanel::OnNextButton()
{
	if ( _currentSubPanel )
	{
		bool shouldAdvance = _currentSubPanel->OnNextButton();
		if ( shouldAdvance )
		{
			WizardSubPanel *nextPanel = FindNextValidSubPanel( _currentSubPanel->GetNextSubPanel() );
			if ( nextPanel )
			{
				KeyValues *kv = new KeyValues( "ActivateNextSubPanel" );
				kv->SetPtr( "panel", nextPanel );
				ivgui()->PostMessage( GetVPanel(), kv, GetVPanel(), 0.0f );
			}
		}
	}
}

void WizardPanel::OnPrevButton()
{
	bool shouldRetreat = true;
	if ( _currentSubPanel )
		shouldRetreat = _currentSubPanel->OnPrevButton();

	if ( shouldRetreat )
		ActivatePrevSubPanel();
}

void WizardPanel::OnFinishButton()
{
	if ( _currentSubPanel && _currentSubPanel->OnFinishButton() )
	{
		BaseClass::OnClose();
		if ( IsAutoDeleteSet() )
			MarkForDeletion();
	}
}

void WizardPanel::OnCancelButton()
{
	if ( _currentSubPanel && _currentSubPanel->OnCancelButton() )
	{
		BaseClass::OnClose();
		if ( IsAutoDeleteSet() )
			MarkForDeletion();
	}
}

void WizardPanel::OnCommand( const char *command )
{
	if ( !stricmp( command, "Cancel" ) )
	{
		if ( _cancelButton->IsEnabled() )
			_cancelButton->DoClick();
	}
	else
		BaseClass::OnCommand( command );
}

void WizardPanel::OnClose()
{
	if ( _cancelButton->IsEnabled() )
		_cancelButton->DoClick();
	else if ( _finishButton->IsEnabled() )
		_finishButton->DoClick();
}

KeyValues *WizardPanel::GetWizardData()
{
	return _currentData;
}

void WizardPanel::ShowButtons( bool state )
{
	_showButtons = state;
	SetNextButtonVisible( state );
	SetPrevButtonVisible( state );
	SetFinishButtonVisible( state );
	SetCancelButtonVisible( state );
}

void WizardPanel::OnCloseFrameButtonPressed()
{
	if ( _cancelButton->IsEnabled() )
		BaseClass::OnCloseFrameButtonPressed();
}

WizardSubPanel *WizardPanel::GetSubPanelByName( const char *pageName )
{
	return dynamic_cast<WizardSubPanel *>( FindChildByName( pageName, false ) );
}
