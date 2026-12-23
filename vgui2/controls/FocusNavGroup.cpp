#include "vgui_controls/FocusNavGroup.h"
#include "../../common/compiler.h"
#include "vgui_controls/Panel.h"
#include "vgui_controls/Controls.h"
#include "vgui/KeyValues.h"
#include "vgui/IPanel.h"
#include "vgui/IVGui.h"
#include "vgui/ISurface.h"

using namespace vgui2;

FocusNavGroup::FocusNavGroup( Panel *panel )
{
	_mainPanel = panel;
	_currentFocus = 0;
	_topLevelFocus = false;
	_defaultButton = 0;
	_currentDefaultButton = 0;
}

FocusNavGroup::~FocusNavGroup()
{
}

bool FocusNavGroup::RequestFocusPrev( VPANEL panel )
{
	_currentFocus = 0;
	int newPosition = 9999999;
	if ( panel )
	{
		newPosition = ipanel()->GetTabPosition( panel );
	}
	bool bFound = false;
	bool bRepeat = true;
	Panel *best = NULL;
	while ( !bFound )
	{
		newPosition--;
		if ( newPosition > 0 )
		{
			best = NULL;
			int bestPosition = 0;
			for ( int i = 0; i < _mainPanel->GetChildCount(); i++ )
			{
				Panel *child = _mainPanel->GetChild( i );
				if ( child && child->IsVisible() && child->IsEnabled() && child->GetTabPosition() )
				{
					int tabPosition = child->GetTabPosition();
					if ( newPosition == tabPosition )
					{
						best = child;
						break;
					}
					if ( newPosition > tabPosition && bestPosition < tabPosition )
					{
						bestPosition = tabPosition;
						best = child;
					}
				}
			}
			if ( !bRepeat )
				break;
			if ( best )
				break;
		}
		if ( !_topLevelFocus )
		{
			if ( _mainPanel->GetVParent() && _mainPanel->GetVParent() != surface()->GetEmbeddedPanel() )
			{
				if ( ipanel()->RequestFocusPrev( _mainPanel->GetVParent(), _mainPanel->GetVPanel() ) )
				{
					bFound = true;
					SetCurrentDefaultButton( 0, true );
					break;
				}
			}
		}
		newPosition = 9999999;
		bRepeat = false;
	}
	if ( best )
	{
		_currentFocus = best->GetVPanel();
		best->RequestFocus( -1 );
		bFound = true;
		if ( !CanButtonBeDefault( best->GetVPanel() ) )
		{
			if ( _defaultButton )
			{
				SetCurrentDefaultButton( _defaultButton, true );
			}
			else
			{
				SetCurrentDefaultButton( 0, true );
				if ( _mainPanel->GetVParent() )
				{
					ivgui()->PostMessage( _mainPanel->GetVParent(), new KeyValues( "FindDefaultButton" ), 0, 0.0f );
				}
			}
		}
		else
		{
			SetCurrentDefaultButton( best->GetVPanel(), true );
		}
	}
	return bFound;
}

bool FocusNavGroup::RequestFocusNext( VPANEL panel )
{
	static int stack_depth = 0;
	stack_depth++;
	_currentFocus = 0;
	int newPosition = 0;
	if ( panel )
	{
		newPosition = ipanel()->GetTabPosition( panel );
	}
	bool bFound = false;
	bool bRepeat = true;
	Panel *best = NULL;
	while ( true )
	{
		newPosition++;
		best = NULL;
		int bestPosition = 999999;
		for ( int i = 0; i < _mainPanel->GetChildCount(); i++ )
		{
			Panel *child = _mainPanel->GetChild( i );
			if ( child && child->IsVisible() && child->IsEnabled() && child->GetTabPosition() )
			{
				int tabPosition = child->GetTabPosition();
				if ( newPosition == tabPosition )
				{
					best = child;
					break;
				}
				if ( newPosition < tabPosition && bestPosition > tabPosition )
				{
					bestPosition = tabPosition;
					best = child;
				}
			}
		}
		if ( !bRepeat )
		{
			break;
		}
		if ( best )
		{
			break;
		}
		if ( !_topLevelFocus && _mainPanel->GetVParent() && _mainPanel->GetVParent() != surface()->GetEmbeddedPanel() )
		{
			if ( HLSDK_UNLIKELY( stack_depth < 15 ) )
			{
				if ( ipanel()->RequestFocusNext( _mainPanel->GetVParent(), _mainPanel->GetVPanel() ) )
				{
					bFound = true;
					SetCurrentDefaultButton( 0, true );
					break;
				}
			}
		}
		newPosition = 0;
		bRepeat = false;
	}
	if ( best )
	{
		_currentFocus = best->GetVPanel();
		best->RequestFocus( 1 );
		bFound = true;
		if ( !CanButtonBeDefault( best->GetVPanel() ) )
		{
			if ( _defaultButton )
			{
				SetCurrentDefaultButton( _defaultButton, true );
			}
			else
			{
				SetCurrentDefaultButton( 0, true );
				if ( _mainPanel->GetVParent() )
				{
					ivgui()->PostMessage( _mainPanel->GetVParent(), new KeyValues( "FindDefaultButton" ), 0, 0.0f );
				}
			}
		}
		else
		{
			SetCurrentDefaultButton( best->GetVPanel(), true );
		}
	}
	stack_depth--;
	return bFound;
}

void FocusNavGroup::SetFocusTopLevel( bool state )
{
	_topLevelFocus = state;
}

void FocusNavGroup::SetDefaultButton( Panel *panel )
{
	if ( ( !panel && !_defaultButton.Get() ) || panel->GetVPanel() == _defaultButton.Get() )
	{
		return;
	}
	_defaultButton = panel->GetVPanel();
	SetCurrentDefaultButton( _defaultButton, true );
}

void FocusNavGroup::SetCurrentDefaultButton( VPANEL panel, bool sendCurrentDefaultButtonMessage )
{
	if ( _currentDefaultButton.Get() == panel )
	{
		return;
	}
	if ( sendCurrentDefaultButtonMessage && _currentDefaultButton.Get() )
	{
		ivgui()->PostMessage( _currentDefaultButton,
			new KeyValues( "SetAsCurrentDefaultButton", "state", 0 ), 0, 0.0f );
	}
	_currentDefaultButton = panel;
	if ( sendCurrentDefaultButtonMessage && _currentDefaultButton.Get() )
	{
		ivgui()->PostMessage( _currentDefaultButton,
			new KeyValues( "SetAsCurrentDefaultButton", "state", 1 ), 0, 0.0f );
	}
}

VPANEL FocusNavGroup::GetCurrentDefaultButton()
{
	return _currentDefaultButton;
}

VPANEL FocusNavGroup::GetDefaultButton()
{
	return _defaultButton;
}

Panel *FocusNavGroup::FindPanelByHotkey( wchar_t key )
{
	for ( int i = 0; i < _mainPanel->GetChildCount(); i++ )
	{
		Panel *child = _mainPanel->GetChild( i );
		if ( !child )
		{
			continue;
		}
		Panel *hot = child->HasHotkey( key );
		if ( hot && hot->IsVisible() && hot->IsEnabled() )
		{
			return hot;
		}
	}
	return NULL;
}

Panel *FocusNavGroup::GetDefaultPanel()
{
	for ( int i = 0; i < _mainPanel->GetChildCount(); i++ )
	{
		Panel *child = _mainPanel->GetChild( i );
		if ( child && child->GetTabPosition() == 1 )
		{
			return child;
		}
	}
	return NULL;
}

Panel *FocusNavGroup::GetCurrentFocus()
{
	if ( !_currentFocus )
	{
		return NULL;
	}
	return ipanel()->GetPanel( _currentFocus, GetControlsModuleName() );
}

VPANEL FocusNavGroup::SetCurrentFocus( VPANEL focus, VPANEL defaultPanel )
{
	_currentFocus = focus;
	if ( !defaultPanel )
	{
		if ( CanButtonBeDefault( focus ) )
		{
			defaultPanel = focus;
		}
		else if ( _defaultButton )
		{
			defaultPanel = _defaultButton;
		}
	}
	SetCurrentDefaultButton( defaultPanel, true );
	return defaultPanel;
}

bool FocusNavGroup::CanButtonBeDefault( VPANEL panel )
{
	KeyValues *data = new KeyValues( "CanBeDefaultButton" );
	bool bResult = false;
	if ( ipanel()->RequestInfo( panel, data ) )
	{
		bResult = data->GetInt( "result" ) == 1;
	}
	data->deleteThis();
	return bResult;
}
