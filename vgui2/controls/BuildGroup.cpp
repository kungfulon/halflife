#include "vgui_controls/BuildGroup.h"
#include "vgui_controls/Panel.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/EditablePanel.h"
#include "vgui_controls/MessageBox.h"
#include "vgui_controls/Controls.h"
#include "vgui/KeyValues.h"
#include "vgui/IInput.h"
#include "vgui/IVGui.h"
#include "vgui/Cursor.h"
#include "vgui/ISurface.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>

using namespace vgui2;

BuildGroup::BuildGroup( Panel *parentPanel, Panel *contextPanel )
{
	_enabled = false;
	_snapX = 1;
	_snapY = 1;
	_cursor_sizenwse = dc_sizenwse;
	_cursor_sizenesw = dc_sizenesw;
	_cursor_sizewe = dc_sizewe;
	_cursor_sizens = dc_sizens;
	_cursor_sizeall = dc_sizeall;
	_currentPanel = NULL;
	_dragging = false;
	m_pResourceName = NULL;
	m_pResourcePathID = NULL;
	m_hBuildDialog = NULL;
	m_pParentPanel = parentPanel;
	for ( int i = 0; i < 4; i++ )
	{
		_rulerNumber[i] = NULL;
	}
	SetContextPanel( contextPanel );
	__builtin_memset( &_controlGroup, 0, sizeof( _controlGroup ) );
	__builtin_memset( &_groupDeltaX, 0, sizeof( _groupDeltaX ) );
	_showRulers = false;
}

BuildGroup::~BuildGroup()
{
	if ( m_hBuildDialog )
	{
		delete m_hBuildDialog.Get();
	}
	m_hBuildDialog = NULL;
	delete [] m_pResourceName;
	delete [] m_pResourcePathID;
	for ( int i = 0; i < 4; i++ )
	{
		if ( _rulerNumber[i] )
		{
			delete _rulerNumber[i];
			_rulerNumber[i] = NULL;
		}
	}
}

void BuildGroup::SetEnabled( bool state )
{
	if ( _enabled == state )
	{
		return;
	}
	_enabled = state;
	_currentPanel = NULL;
	if ( state )
	{
		ActivateBuildDialog();
	}
	else
	{
		if ( m_hBuildDialog )
		{
			m_hBuildDialog->OnCommand( "Close" );
		}
		m_pParentPanel->RequestFocus( 0 );
	}
}

bool BuildGroup::IsEnabled()
{
	return _enabled;
}

CUtlVector<PHandle> *BuildGroup::GetControlGroup()
{
	return &_controlGroup;
}

bool BuildGroup::HasRulersOn()
{
	return _showRulers;
}

void BuildGroup::ToggleRulerDisplay()
{
	_showRulers = !_showRulers;
	if ( !_rulerNumber[0] )
	{
		_rulerNumber[0] = new Label( m_pBuildContext, NULL, "" );
		_rulerNumber[1] = new Label( m_pBuildContext, NULL, "" );
		_rulerNumber[2] = new Label( m_pBuildContext, NULL, "" );
		_rulerNumber[3] = new Label( m_pBuildContext, NULL, "" );
	}
	SetRulerLabelsVisible( _showRulers );
	m_pBuildContext->Repaint();
}

void BuildGroup::SetRulerLabelsVisible( bool state )
{
	_rulerNumber[0]->SetVisible( state );
	_rulerNumber[1]->SetVisible( state );
	_rulerNumber[2]->SetVisible( state );
	_rulerNumber[3]->SetVisible( state );
}

void BuildGroup::ApplySchemeSettings( IScheme *pScheme )
{
	DrawRulers();
}

void BuildGroup::DrawRulers()
{
	if ( !_showRulers )
	{
		return;
	}
	if ( m_pBuildContext == _currentPanel )
	{
		SetRulerLabelsVisible( false );
		return;
	}
	SetRulerLabelsVisible( true );
	int x, y, wide, tall, cx, cy, cwide, ctall, twide, ttall;
	m_pBuildContext->GetBounds( x, y, wide, tall );
	m_pBuildContext->ScreenToLocal( x, y );
	_currentPanel->GetBounds( cx, cy, cwide, ctall );
	surface()->PushMakeCurrent( m_pBuildContext->GetVPanel(), false );
	surface()->DrawSetColor( 255, 255, 255, 255 );
	surface()->DrawFilledRect( 0, cy, cx, cy + 1 );
	surface()->DrawFilledRect( cx + cwide, cy, wide, cy + 1 );
	surface()->DrawFilledRect( 0, cy + ctall - 1, cx, cy + ctall );
	surface()->DrawFilledRect( cx + cwide, cy + ctall - 1, wide, cy + ctall );
	surface()->DrawFilledRect( cx, 0, cx + 1, cy );
	surface()->DrawFilledRect( cx + cwide - 1, 0, cx + cwide, cy );
	surface()->DrawFilledRect( cx, cy + ctall, cx + 1, tall );
	surface()->DrawFilledRect( cx + cwide - 1, cy + ctall, cx + cwide, tall );
	surface()->PopMakeCurrent( m_pBuildContext->GetVPanel() );
	char textstring[20];
	sprintf( textstring, "%d", cx );
	_rulerNumber[0]->SetText( textstring );
	_rulerNumber[0]->GetContentSize( twide, ttall );
	_rulerNumber[0]->SetSize( twide, ttall );
	_rulerNumber[0]->SetPos( cx / 2 - twide / 2, cy - ttall + 3 );
	sprintf( textstring, "%d", cy );
	_rulerNumber[1]->SetText( textstring );
	_rulerNumber[1]->GetContentSize( twide, ttall );
	_rulerNumber[1]->SetSize( twide, ttall );
	_rulerNumber[1]->GetSize( twide, ttall );
	_rulerNumber[1]->SetPos( cx - twide + 3, cy / 2 - ttall / 2 );
	sprintf( textstring, "%d", cy );
	_rulerNumber[2]->SetText( textstring );
	_rulerNumber[2]->GetContentSize( twide, ttall );
	_rulerNumber[2]->SetSize( twide, ttall );
	_rulerNumber[2]->SetPos( cx + cwide + ( wide - cx - cwide ) / 2 - twide / 2, cy + ctall - 3 );
	sprintf( textstring, "%d", cy );
	_rulerNumber[3]->SetText( textstring );
	_rulerNumber[3]->GetContentSize( twide, ttall );
	_rulerNumber[3]->SetSize( twide, ttall );
	_rulerNumber[3]->SetPos( cx + cwide, cy + ctall + ( tall - cy - ctall ) / 2 - ttall / 2 );
}

void BuildGroup::CursorMoved( int x, int y, Panel *panel )
{
	if ( !_dragging )
	{
		return;
	}
	input()->GetCursorPos( x, y );
	if ( _dragMouseCode == MOUSE_RIGHT )
	{
		panel->SetSize( x - _dragStartCursorPos[0], y - _dragStartCursorPos[1] );
		ApplySnap( panel );
	}
	else
	{
		for ( int i = 0; i < _controlGroup.Size(); i++ )
		{
			Panel *groupMember = _controlGroup[i].Get();
			groupMember->SetPos( _dragStartPanelPos[0] + _groupDeltaX[i] - _dragStartCursorPos[0] + x,
				_dragStartPanelPos[1] + _groupDeltaY[i] - _dragStartCursorPos[1] + y );
			ApplySnap( groupMember );
		}
	}
	if ( m_hBuildDialog )
	{
		KeyValues *keyval = new KeyValues( "UpdateControlData" );
		keyval->SetPtr( "panel", GetCurrentPanel() );
		ivgui()->PostMessage( m_hBuildDialog->GetVPanel(), keyval, 0, 0.0f );
		keyval = new KeyValues( "EnableSaveButton" );
		ivgui()->PostMessage( m_hBuildDialog->GetVPanel(), keyval, 0, 0.0f );
	}
	panel->Repaint();
	panel->CallParentFunction( new KeyValues( "Repaint" ) );
}

void BuildGroup::MousePressed( MouseCode code, Panel *panel )
{
	if ( panel == m_hBuildDialog )
	{
		ivgui()->PostMessage( m_hBuildDialog->GetVPanel(), new KeyValues( "HideNewControlMenu" ), 0, 0.0f );
		return;
	}
	if ( !*panel->GetName() )
	{
		return;
	}
	bool shift = input()->IsKeyDown( KEY_LSHIFT ) || input()->IsKeyDown( KEY_RSHIFT );
	if ( !shift )
	{
		_controlGroup.RemoveAll();
	}
	if ( code == MOUSE_LEFT )
	{
		if ( _showRulers )
		{
			for ( int i = 0; i < 4; i++ )
			{
				if ( panel == _rulerNumber[i] )
				{
					return;
				}
			}
		}
		_dragging = true;
		_dragMouseCode = MOUSE_LEFT;
		ivgui()->PostMessage( m_hBuildDialog->GetVPanel(), new KeyValues( "HideNewControlMenu" ), 0, 0.0f );
		int x, y;
		input()->GetCursorPos( x, y );
		_dragStartCursorPos[0] = x;
		_dragStartCursorPos[1] = y;
		input()->SetMouseCapture( panel->GetVPanel() );
		_groupDeltaX.RemoveAll();
		_groupDeltaY.RemoveAll();
		Panel *basePanel = NULL;
		int i;
		for ( i = 0; i < _controlGroup.Size(); i++ )
		{
			if ( panel == _controlGroup[i].Get() )
			{
				basePanel = panel;
				break;
			}
		}
		if ( !basePanel )
		{
			PHandle temp;
			temp = panel;
			_controlGroup.AddToTail( temp );
			basePanel = panel;
		}
		basePanel->GetPos( x, y );
		_dragStartPanelPos[0] = x;
		_dragStartPanelPos[1] = y;
		for ( i = 0; i < _controlGroup.Size(); i++ )
		{
			int cx, cy;
			_controlGroup[i].Get()->GetPos( cx, cy );
			_groupDeltaX.AddToTail( cx - x );
			_groupDeltaY.AddToTail( cy - y );
		}
		if ( basePanel != _currentPanel )
		{
			_currentPanel = basePanel;
			if ( m_hBuildDialog )
			{
				KeyValues *keyval = new KeyValues( "SetActiveControl" );
				keyval->SetPtr( "PanelPtr", GetCurrentPanel() );
				ivgui()->PostMessage( m_hBuildDialog->GetVPanel(), keyval, 0, 0.0f );
			}
		}
		ivgui()->PostMessage( m_hBuildDialog->GetVPanel(), new KeyValues( "StoreUndo" ), 0, 0.0f );
		basePanel->RequestFocus( 0 );
	}
	else if ( code == MOUSE_RIGHT )
	{
		ivgui()->PostMessage( m_hBuildDialog->GetVPanel(), new KeyValues( "ShowNewControlMenu" ), 0, 0.0f );
	}
}

void BuildGroup::MouseReleased( MouseCode code, Panel *panel )
{
	_dragging = false;
	input()->SetMouseCapture( 0 );
}

void BuildGroup::MouseDoublePressed( MouseCode code, Panel *panel )
{
}

void BuildGroup::KeyCodeTyped( KeyCode code, Panel *panel )
{

	// Arrow keys move by one grid interval.
	int dx = 0;
	int dy = 0;

	bool shift = input()->IsKeyDown( KEY_LSHIFT ) || input()->IsKeyDown( KEY_RSHIFT );
	bool ctrl = input()->IsKeyDown( KEY_LCONTROL ) || input()->IsKeyDown( KEY_RCONTROL );

	switch ( code )
	{
	case KEY_LEFT:
	{
		dx = -_snapX;
		break;
	}
	case KEY_RIGHT:
	{
		dx = _snapX;
		break;
	}
	case KEY_UP:
	{
		dy = -_snapY;
		break;
	}
	case KEY_DOWN:
	{
		dy = _snapY;
		break;
	}

	case KEY_DELETE:
	{
		ivgui()->PostMessage( m_hBuildDialog->GetVPanel(), new KeyValues( "DeletePanel" ), 0, 0.0f );
		break;
	}
	}

	// The control shortcuts are independent of movement and deletion.
	if ( ctrl )
	{
		switch ( code )
		{
		case KEY_Z:
		{
			ivgui()->PostMessage( m_hBuildDialog->GetVPanel(), new KeyValues( "Undo" ), 0, 0.0f );
			break;
		}

		case KEY_C:
		{
			ivgui()->PostMessage( m_hBuildDialog->GetVPanel(), new KeyValues( "Copy" ), 0, 0.0f );
			break;
		}
		case KEY_V:
		{
			ivgui()->PostMessage( m_hBuildDialog->GetVPanel(), new KeyValues( "Paste" ), 0, 0.0f );
			break;
		}
		}
	}

	if ( dx || dy )
	{
		// Shift changes the size. Otherwise move the panel.

		int x, y, wide, tall;

		panel->GetBounds( x, y, wide, tall );

		if ( shift )
		{
			panel->SetSize( (int)( (unsigned int)dx + (unsigned int)wide ), (int)( (unsigned int)dy + (unsigned int)tall ) );
		}
		else
		{
			panel->SetPos( (int)( (unsigned int)dx + (unsigned int)x ), (int)( (unsigned int)dy + (unsigned int)y ) );
		}

		ApplySnap( panel );

		panel->Repaint();
		if ( panel->GetVParent() )
		{
			panel->PostMessage( panel->GetVParent(), new KeyValues( "Repaint" ), 0.0f );
		}

		// Check the dialog handle again before sending the updates.
		if ( __builtin_expect( m_hBuildDialog ? 1 : 0, 1 ) )
		{
			// The current selection can differ from the panel passed in.
			KeyValues *keyval = new KeyValues( "SetActiveControl" );
			keyval->SetPtr( "PanelPtr", GetCurrentPanel() );
			ivgui()->PostMessage( m_hBuildDialog->GetVPanel(), keyval, 0, 0.0f );

			// Notify the dialog after the selection message.
			ivgui()->PostMessage( m_hBuildDialog->GetVPanel(), new KeyValues( "PanelMoved" ), 0, 0.0f );
		}
	}

}

Panel *BuildGroup::CreateBuildDialog()
{
	Panel *buildDialog = NULL;
	KeyValues *data = new KeyValues( "BuildDialog" );
	data->SetPtr( "BuildGroupPtr", this );
	if ( m_pBuildContext->RequestInfo( data ) )
	{
		buildDialog = (Panel *)data->GetPtr( "PanelPtr" );
		if ( buildDialog )
		{
			input()->ReleaseAppModalSurface();
		}
	}
	return buildDialog;
}

void BuildGroup::ActivateBuildDialog()
{
	if ( !m_hBuildDialog.Get() )
	{
		m_hBuildDialog = CreateBuildDialog();
		if ( !m_hBuildDialog.Get() )
		{
			return;
		}
	}
	m_hBuildDialog->SetVisible( true );
	_currentPanel = m_pParentPanel;
	KeyValues *keyval = new KeyValues( "SetActiveControl" );
	keyval->SetPtr( "PanelPtr", GetCurrentPanel() );
	ivgui()->PostMessage( m_hBuildDialog->GetVPanel(), keyval, 0, 0.0f );
}

HCursor BuildGroup::GetCursor( Panel *panel )
{
	int x, y, wide, tall;
	input()->GetCursorPos( x, y );
	panel->ScreenToLocal( x, y );
	panel->GetSize( wide, tall );
	if ( x <= 1 )
	{
		if ( y <= 3 )
		{
			return _cursor_sizenwse;
		}
		if ( y < tall - 4 )
		{
			return _cursor_sizewe;
		}
		return _cursor_sizenesw;
	}
	return _cursor_sizeall;
}

void BuildGroup::ApplySnap( Panel *panel )
{
	int x, y, wide, tall;
	panel->GetBounds( x, y, wide, tall );
	x = x / _snapX * _snapX;
	y = y / _snapY * _snapY;
	panel->SetPos( x, y );
	int xx, yy;
	xx = x + wide;
	yy = y + tall;
	xx = xx / _snapX * _snapX;
	yy = yy / _snapY * _snapY;
	panel->SetSize( xx - x, yy - y );
}

Panel *BuildGroup::GetCurrentPanel()
{
	return _currentPanel;
}

void BuildGroup::PanelAdded( Panel *panel )
{
	PHandle temp;
	temp = panel;
	_panelDar.AddToTail( temp );
}

void BuildGroup::LoadControlSettings( const char *controlResourceName, const char *pathID )
{
	RegisterControlSettingsFile( controlResourceName, pathID );
	KeyValues *rDat = new KeyValues( controlResourceName );
	bool bSuccess = false;
	if ( !pathID )
	{
		bSuccess = rDat->LoadFromFile( filesystem(), controlResourceName, "SKIN" );
	}
	if ( !bSuccess )
	{
		rDat->LoadFromFile( filesystem(), controlResourceName, pathID );
	}
	if ( m_pResourceName )
	{
		delete [] m_pResourceName;
	}
	m_pResourceName = new char[strlen( controlResourceName ) + 1];
	strcpy( m_pResourceName, controlResourceName );
	if ( pathID )
	{
		if ( m_pResourcePathID )
		{
			delete [] m_pResourcePathID;
		}
		m_pResourcePathID = new char[strlen( pathID ) + 1];
		strcpy( m_pResourcePathID, pathID );
	}
	DeleteAllControlsCreatedByControlSettingsFile();
	ApplySettings( rDat );
	if ( m_pParentPanel )
	{
		m_pParentPanel->InvalidateLayout( false, false );
		m_pParentPanel->Repaint();
	}
	rDat->deleteThis();
}

void BuildGroup::RegisterControlSettingsFile( const char *controlResourceName, const char *pathID )
{
	CUtlSymbol sym( controlResourceName );
	if ( !m_RegisteredControlSettingsFiles.IsValidIndex( m_RegisteredControlSettingsFiles.Find( sym ) ) )
	{
		m_RegisteredControlSettingsFiles.AddToTail( sym );
	}
}

int BuildGroup::GetRegisteredControlSettingsFileCount()
{
	return m_RegisteredControlSettingsFiles.Count();
}

const char *BuildGroup::GetRegisteredControlSettingsFileByIndex( int index )
{
	return m_RegisteredControlSettingsFiles[index].String();
}

void BuildGroup::ReloadControlSettings()
{
	delete m_hBuildDialog.Get();
	m_hBuildDialog = NULL;
	for ( int i = 1; i < _panelDar.Count(); i++ )
	{
		if ( !_panelDar[i].Get() )
		{
			_panelDar.Remove( i );
			i--;
		}
		else if ( _panelDar[i].Get()->IsBuildModeDeletable() )
		{
			delete _panelDar[i].Get();
			_panelDar.Remove( i );
			i--;
		}
	}
	if ( m_pResourceName )
	{
		EditablePanel *edit = dynamic_cast<EditablePanel *>( m_pParentPanel );
		if ( edit )
		{
			edit->LoadControlSettings( m_pResourceName, m_pResourcePathID );
		}
		else
		{
			LoadControlSettings( m_pResourceName, m_pResourcePathID );
		}
	}
	_controlGroup.RemoveAll();
	ActivateBuildDialog();
}

void BuildGroup::ChangeControlSettingsFile( const char *controlResourceName )
{
	_controlGroup.RemoveAll();
	_currentPanel = m_pParentPanel;
	EditablePanel *edit = dynamic_cast<EditablePanel *>( m_pParentPanel );
	if ( edit )
	{
		edit->LoadControlSettings( controlResourceName, m_pResourcePathID );
	}
	else
	{
		LoadControlSettings( controlResourceName, m_pResourcePathID );
	}
	KeyValues *keyval = new KeyValues( "SetActiveControl" );
	keyval->SetPtr( "PanelPtr", GetCurrentPanel() );
	ivgui()->PostMessage( m_hBuildDialog->GetVPanel(), keyval, 0, 0.0f );
}

bool BuildGroup::SaveControlSettings()
{
	bool bSuccess = false;
	if ( m_pResourceName )
	{
		KeyValues *rDat = new KeyValues( m_pResourceName );
		GetSettings( rDat );
		bSuccess = rDat->SaveToFile( filesystem(), m_pResourceName, m_pResourcePathID );
		if ( !bSuccess )
		{
			MessageBox *dlg = new MessageBox( "BuildMode - Error saving file",
				"Error: Could not save changes.  File is most likely read only.", NULL );
			dlg->DoModal( NULL );
		}
		rDat->deleteThis();
	}
	return bSuccess;
}

void BuildGroup::DeleteAllControlsCreatedByControlSettingsFile()
{
	for ( int i = 0; i < _panelDar.Count(); i++ )
	{
		if ( !_panelDar[i].Get() )
		{
			_panelDar.Remove( i );
			i--;
		}
		else if ( _panelDar[i].Get()->IsBuildModeDeletable() )
		{
			delete _panelDar[i].Get();
			_panelDar.Remove( i );
			i--;
		}
	}
	_currentPanel = m_pBuildContext;
	m_pBuildContext->InvalidateLayout( false, false );
	m_pBuildContext->Repaint();
}

void BuildGroup::ApplySettings( KeyValues *resourceData )
{
	for ( KeyValues *controlKeys = resourceData->GetFirstSubKey(); controlKeys; controlKeys = controlKeys->GetNextKey() )
	{
		bool bFound = false;
		if ( controlKeys->GetDataType() != KeyValues::TYPE_NONE )
		{
			continue;
		}
		for ( int i = 0; i < _panelDar.Count(); i++ )
		{
			Panel *panel = _panelDar[i].Get();
			if ( !panel )
			{
				_panelDar.Remove( i );
				i--;
				continue;
			}
			if ( !strcasecmp( panel->GetName(), controlKeys->GetName() ) )
			{
				panel->ApplySettings( controlKeys );
				bFound = true;
				break;
			}
		}
		if ( !bFound )
		{
			const char *missingName = controlKeys->GetName();
			if ( missingName )
			{
				NewControl( controlKeys, 0, 0 );
			}
		}
	}
}

Panel *BuildGroup::NewControl( const char *name, int x, int y )
{
	Panel *newPanel = static_cast<EditablePanel *>( m_pParentPanel )->CreateControlByName( name );
	if ( newPanel )
	{
		newPanel->SetParent( m_pParentPanel );
		newPanel->SetBuildGroup( this );
		newPanel->SetPos( x, y );
		char newFieldName[255];
		GetNewFieldName( newFieldName, newPanel );
		newPanel->SetName( newFieldName );
		newPanel->AddActionSignalTarget( m_pParentPanel );
		newPanel->SetBuildModeEditable( true );
		newPanel->SetBuildModeDeletable( true );
		newPanel->SetAutoDelete( true );
	}
	return newPanel;
}

Panel *BuildGroup::NewControl( KeyValues *controlKeys, int x, int y )
{
	Panel *newPanel = NULL;
	if ( !controlKeys ) return newPanel;
	{
		KeyValues *keyVal = new KeyValues( "ControlFactory", "ControlName", controlKeys->GetString( "ControlName", "" ) );
		m_pBuildContext->RequestInfo( keyVal );
		newPanel = (Panel *)keyVal->GetPtr( "PanelPtr" );
		keyVal->deleteThis();
	}
	if ( newPanel )
	{
		newPanel->SetParent( m_pParentPanel );
		newPanel->SetBuildGroup( this );
		newPanel->SetPos( x, y );
		newPanel->SetName( controlKeys->GetName() );
		newPanel->ApplySettings( controlKeys );
		newPanel->AddActionSignalTarget( m_pParentPanel );
		newPanel->SetBuildModeEditable( true );
		newPanel->SetBuildModeDeletable( true );
		newPanel->SetAutoDelete( true );
	}
	return newPanel;
}

void BuildGroup::GetNewFieldName( char *newFieldName, Panel *newPanel )
{
	int fieldNameNumber = 1;
	char defaultName[25] = "Unnamed dialog";
	strcpy( defaultName, newPanel->GetClassName() );
	for ( ; ; fieldNameNumber++ )
	{
		sprintf( newFieldName, "%s%d", defaultName, fieldNameNumber );
		if ( !FieldNameTaken( newFieldName ) )
		{
			break;
		}
	}
}

Panel *BuildGroup::FieldNameTaken( const char *fieldName )
{
	for ( int i = 0; i < _panelDar.Count(); i++ )
	{
		Panel *panel = _panelDar[i].Get();
		if ( panel && panel->GetName() && !strcasecmp( panel->GetName(), fieldName ) )
		{
			return panel;
		}
	}
	return NULL;
}

void BuildGroup::GetSettings( KeyValues *resourceData )
{
	for ( int i = 0; i < _panelDar.Count(); i++ )
	{
		Panel *panel = _panelDar[i].Get();
		if ( !panel )
		{
			continue;
		}
		bool isRuler = false;
		if ( _showRulers )
		{
			for ( int i = 0; i < 4; i++ )
			{
				if ( panel == _rulerNumber[i] )
				{
					isRuler = true;
					break;
				}
			}
		}
		if ( isRuler )
			continue;
		if ( !strcasecmp( panel->GetName(), "BuildDialog" ) )
			continue;
		if ( panel->GetName() && *panel->GetName() )
		{
			KeyValues *datKey = resourceData->FindKey( panel->GetName(), true );
			panel->GetSettings( datKey );
		}
	}
}

void BuildGroup::RemoveSettings()
{
	int i;
	for ( i = 0; i < _controlGroup.Size(); i++ )
	{
		if ( _controlGroup[i].Get()->IsBuildModeDeletable() )
		{
			delete _controlGroup[i].Get();
			_controlGroup.Remove( i );
			i--;
		}
	}
	for ( i = 0; i < _panelDar.Count(); i++ )
	{
		if ( !_panelDar[i].Get() )
		{
			_panelDar.Remove( i );
			i--;
		}
	}
	_currentPanel = m_pBuildContext;
	m_pBuildContext->InvalidateLayout( false, false );
	m_pBuildContext->Repaint();
}

void BuildGroup::SetContextPanel( Panel *contextPanel )
{
	m_pBuildContext = contextPanel;
}

Panel *BuildGroup::GetContextPanel()
{
	return m_pBuildContext;
}

CUtlVector<PHandle> *BuildGroup::GetPanelList()
{
	return &_panelDar;
}

KeyValues *BuildGroup::GetDialogVariables()
{
	if ( !m_pParentPanel ) return NULL;
	EditablePanel *edit = dynamic_cast<EditablePanel *>( m_pParentPanel );
	if ( edit )
	{
		return edit->GetDialogVariables();
	}
	return NULL;
}
