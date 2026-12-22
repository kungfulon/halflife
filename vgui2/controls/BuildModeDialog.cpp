#include <ctype.h>
#define VGUI_BUILDMODEDIALOG_DEFER_MESSAGE_MAP
#include <vgui_controls/BuildModeDialog.h>
#include "vgui_controls/BuildGroup.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/TextEntry.h"
#include "vgui_controls/ComboBox.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Divider.h"
#include "vgui_controls/MenuButton.h"
#include "vgui_controls/Menu.h"
#include "vgui_controls/PanelListPanel.h"
#include "vgui_controls/MessageBox.h"
#include "vgui_controls/Controls.h"
#include "vgui/ILocalize.h"
#include "vgui/ISystem.h"
#include "vgui/IInput.h"
#include "vgui/ISurface.h"
#include "vgui/KeyValues.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

using namespace vgui2;

struct PanelItem_t
{
	PanelItem_t() {}
	Panel *m_EditLabel;
	TextEntry *m_EditPanel;
	ComboBox *m_pCombo;
	Button *m_EditButton;
	char m_szName[64];
	int m_iType;
};

namespace vgui2
{
class BuildModeDialog::PanelList
{
public:
	CUtlVector<PanelItem_t> m_PanelList;
	KeyValues *m_pResourceData;
	PanelListPanel *m_pControls;
	void AddItem( Panel *label, TextEntry *edit, ComboBox *combo, Button *button, const char *name, int type )
	{
		PanelItem_t item;
		item.m_EditLabel = label;
		item.m_EditPanel = edit;
		strncpy( item.m_szName, name, sizeof( item.m_szName ) - 1 );
		item.m_szName[sizeof( item.m_szName ) - 1] = 0;
		item.m_iType = type;
		item.m_pCombo = combo;
		item.m_EditButton = button;
		m_PanelList.AddToTail( item );
	}
	void RemoveAll()
	{
		for ( int i = 0; i < m_PanelList.Size(); ++i )
		{
			PanelItem_t *item = &m_PanelList[i];
			delete item->m_EditLabel;
			delete item->m_EditPanel;
			delete item->m_EditButton;
		}
		m_PanelList.RemoveAll();
		m_pControls->RemoveAll();
	}
};

}

// This file-local editor has inline debug records but no instance or emitted
// code. Only its registration and token lookup are modeled here. No editing,
// layout or command behavior survives beyond the inherited Frame interface.
class BuildModeLocalizedStringEditDialog : public Frame
{
public:
	class BuildModeLocalizedStringEditDialog_RegisterMap
	{
	public:
		BuildModeLocalizedStringEditDialog_RegisterMap() { BuildModeLocalizedStringEditDialog::ChainToMap(); }
	};
	BuildModeLocalizedStringEditDialog_RegisterMap m_RegisterClass;
	static void AddToMap( const char *, MessageFunc_t, int, int, const char *, int, const char * );
	static void ChainToMap()
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			PanelMessageMap *map = FindOrAddPanelMessageMap( GetPanelClassName() );
			if ( map )
			{
				map->pfnClassName = GetPanelClassName;
				map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
			}
		}
	}
	virtual PanelMessageMap *GetMessageMap()
	{
		static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
		return s_pMap;
	}
	static const char *GetPanelClassName() { return "BuildModeLocalizedStringEditDialog"; }
	static const char *GetPanelBaseClassName() { return "Frame"; }
	BuildModeLocalizedStringEditDialog() : Frame( NULL, NULL, true, false ),
		m_pTokenEntry( NULL ), m_pValueEntry( NULL ), m_pFileCombo( NULL ),
		m_pOKButton( NULL ), m_pCancelButton( NULL )
	{
	}

	virtual void DoModal( const char *token )
	{
		if ( !token || token[0] != '#' )
			return;

		StringIndex_t val = localize()->FindIndex( token + 1 );
		if ( val == (StringIndex_t)-1 )
			return;

		Frame::DoModal();
	}
private:
	virtual void PerformLayout() { Frame::PerformLayout(); }
	virtual void OnClose() { Frame::OnClose(); }
	virtual void OnCommand( const char *command ) { Frame::OnCommand( command ); }

	TextEntry *m_pTokenEntry;
	TextEntry *m_pValueEntry;
	ComboBox *m_pFileCombo;
	Button *m_pOKButton;
	Button *m_pCancelButton;
};

BuildModeDialog::BuildModeDialog( BuildGroup *buildGroup ) : Frame( NULL, NULL, true, false )
{
	SetMinimumSize( 300, 256 );
	SetSize( 300, 400 );
	m_pCurrentPanel = NULL;
	_undoSettings = NULL;
	m_pBuildGroup = buildGroup;
	_copySettings = NULL;
	_autoUpdate = false;
	SetTitle( "VGUI Build Mode Editor", true );
	CreateControls();
	LoadUserConfig( "BuildModeDialog", 0 );
}

// Emit the map and its registration guards together after the constructor.
#include "vgui_controls/BuildModeDialogMessageMapInline.h"
#undef VGUI_BUILDMODEDIALOG_DEFER_MESSAGE_MAP

KeyValues *BuildModeDialog::StoreSettings()
{
	KeyValues *storedSettings = new KeyValues( m_pCurrentPanel->GetName() );
	for ( int i = 0; i < m_pPanelList->m_PanelList.Size(); ++i )
	{
		const char *name = m_pPanelList->m_PanelList[i].m_szName;
		char buf[512];
		if ( m_pPanelList->m_PanelList[i].m_EditPanel ) m_pPanelList->m_PanelList[i].m_EditPanel->GetText( buf, sizeof( buf ) );
		else m_pPanelList->m_PanelList[i].m_EditButton->GetText( buf, sizeof( buf ) );
		switch ( m_pPanelList->m_PanelList[i].m_iType )
		{
		case TYPE_AUTORESIZE:
		case TYPE_CORNER:
			storedSettings->SetInt( name, atoi( buf ) );
			break;
		default:
			storedSettings->SetString( name, buf );
			break;
		}
	}
	return storedSettings;
}

void BuildModeDialog::DoCopy()
{
	if ( _copySettings )
	{
		_copySettings->deleteThis();
		_copySettings = NULL;
	}
	_copySettings = StoreSettings();
	strcpy( _copyClassName, m_pCurrentPanel->GetClassName() );
}

void BuildModeDialog::OnSetClipboardText( const char *text )
{
	system()->SetClipboardText( text, strlen( text ) );
}

BuildModeDialog::~BuildModeDialog()
{
	m_pPanelList->m_pResourceData->deleteThis();
	m_pPanelList->m_pControls->DeleteAllItems();
	if ( _undoSettings ) _undoSettings->deleteThis();
	if ( _copySettings ) _copySettings->deleteThis();
}

void BuildModeDialog::OnClose()
{
	if ( m_pBuildGroup->IsEnabled() ) m_pBuildGroup->SetEnabled( false );
	else
	{
		Frame::OnClose();
		MarkForDeletion();
	}
}

void BuildModeDialog::PerformLayout()
{
	const int BORDER_GAP = 16;
	const int YGAP_SMALL = 4;
	const int YGAP_LARGE = 8;
	const int TITLE_HEIGHT = 24;
	const int BOTTOM_CONTROLS_HEIGHT = 96;
	const int XGAP = 6;
	Frame::PerformLayout();
	int wide, tall;
	GetSize( wide, tall );
	int xpos = BORDER_GAP;
	int ypos = TITLE_HEIGHT + BORDER_GAP;
	m_pFileSelectionCombo->SetBounds( xpos, ypos, wide - 2 * BORDER_GAP, m_pStatusLabel->GetTall() );
	ypos += m_pStatusLabel->GetTall() + YGAP_SMALL;
	m_pStatusLabel->SetBounds( xpos, ypos, wide - 2 * BORDER_GAP, m_pStatusLabel->GetTall() );
	ypos += m_pStatusLabel->GetTall() + YGAP_SMALL;
	m_pPanelList->m_pControls->SetPos( BORDER_GAP, ypos );
	m_pPanelList->m_pControls->SetSize( wide - 2 * BORDER_GAP, tall - ( ypos + BOTTOM_CONTROLS_HEIGHT ) );
	ypos = tall - BORDER_GAP;
	xpos = xpos + m_pVarsButton->GetWide() + m_pDeleteButton->GetWide() + m_pAddNewControlCombo->GetWide() + XGAP * 2;
	ypos -= m_pApplyButton->GetTall();
	xpos -= m_pApplyButton->GetWide();
	m_pApplyButton->SetPos( xpos, ypos );
	xpos = xpos - m_pExitButton->GetWide() - XGAP;
	m_pExitButton->SetPos( xpos, ypos );
	m_pSaveButton->SetPos( xpos - m_pSaveButton->GetWide() - XGAP, ypos );
	ypos -= m_pDivider->GetTall() + YGAP_LARGE;
	m_pDivider->SetBounds( BORDER_GAP, ypos, wide - 2 * BORDER_GAP, 2 );
	ypos -= m_pVarsButton->GetTall() + YGAP_LARGE;
	m_pVarsButton->SetPos( BORDER_GAP, ypos );
	xpos = BORDER_GAP + m_pVarsButton->GetWide() + XGAP;
	m_pDeleteButton->SetPos( xpos, ypos );
	m_pAddNewControlCombo->SetPos( xpos + m_pDeleteButton->GetWide() + XGAP, ypos );
}

void BuildModeDialog::OnCommand( const char *command )
{
	if ( !strcasecmp( command, "Save" ) )
	{
		ApplyDataToControls();
		if ( m_pBuildGroup->SaveControlSettings() ) m_pSaveButton->SetEnabled( false );
	}
	else if ( !strcasecmp( command, "Exit" ) ) ExitBuildMode();
	else if ( !strcasecmp( command, "Apply" ) ) ApplyDataToControls();
	else if ( !strcasecmp( command, "DeletePanel" ) ) OnDeletePanel();
	else if ( !strcasecmp( command, "RevertToSaved" ) ) RevertToSaved();
	else if ( !strcasecmp( command, "ShowHelp" ) ) ShowHelp();
	else Frame::OnCommand( command );
}

void BuildModeDialog::CreateControls()
{
	m_pPanelList = new PanelList;
	m_pPanelList->m_pResourceData = new KeyValues( "BuildDialog" );
	m_pPanelList->m_pControls = new PanelListPanel( this, "BuildModeControls" );
	m_pFileSelectionCombo = new ComboBox( this, "FileSelectionCombo", 10, false );
	for ( int i = 0; i < m_pBuildGroup->GetRegisteredControlSettingsFileCount(); ++i )
		m_pFileSelectionCombo->AddItem( m_pBuildGroup->GetRegisteredControlSettingsFileByIndex( i ), NULL );
	if ( m_pFileSelectionCombo->GetItemCount() <= 1 ) m_pFileSelectionCombo->SetEnabled( false );
	m_pStatusLabel = new Label( this, "StatusLabel", "[nothing currently selected]" );
	m_pStatusLabel->SetTextColorState( Label::CS_DULL );
	m_pDivider = new Divider( this, "Divider" );
	m_pAddNewControlCombo = new ComboBox( this, NULL, 15, false );
	m_pAddNewControlCombo->SetSize( 116, 24 );
	m_pAddNewControlCombo->SetOpenDirection( ComboBox::UP );
	int defaultItem = m_pAddNewControlCombo->AddItem( "None", NULL );
	m_pAddNewControlCombo->AddItem( "Button", NULL );
	m_pAddNewControlCombo->AddItem( "CheckButton", NULL );
	m_pAddNewControlCombo->AddItem( "ComboBox", NULL );
	m_pAddNewControlCombo->AddItem( "Divider", NULL );
	m_pAddNewControlCombo->AddItem( "ImagePanel", NULL );
	m_pAddNewControlCombo->AddItem( "Label", NULL );
	m_pAddNewControlCombo->AddItem( "URLLabel", NULL );
	m_pAddNewControlCombo->AddItem( "ProgressBar", NULL );
	m_pAddNewControlCombo->AddItem( "RadioButton", NULL );
	m_pAddNewControlCombo->AddItem( "TextEntry", NULL );
	m_pAddNewControlCombo->AddItem( "ToggleButton", NULL );
	m_pAddNewControlCombo->ActivateItem( defaultItem );
	m_pExitButton = new Button( this, "ExitButton", "&Exit" );
	m_pExitButton->SetSize( 64, 24 );
	m_pSaveButton = new Button( this, "SaveButton", "&Save" );
	m_pSaveButton->SetSize( 64, 24 );
	m_pApplyButton = new Button( this, "ApplyButton", "&Apply" );
	m_pApplyButton->SetSize( 64, 24 );
	m_pExitButton->SetCommand( "Exit" );
	m_pSaveButton->SetCommand( "Save" );
	m_pApplyButton->SetCommand( "Apply" );
	m_pDeleteButton = new Button( this, "DeletePanelButton", "Delete" );
	m_pDeleteButton->SetSize( 64, 24 );
	m_pDeleteButton->SetCommand( "DeletePanel" );
	m_pVarsButton = new MenuButton( this, "VarsButton", "Variables" );
	m_pVarsButton->SetSize( 72, 24 );
	m_pVarsButton->SetOpenDirection( MenuButton::UP );
	KeyValues *vars = m_pBuildGroup->GetDialogVariables();
	if ( vars && vars->GetFirstSubKey() )
	{
		m_pVarsButton->SetEnabled( true );
		Menu *menu = new Menu( m_pVarsButton, "VarsMenu" );
		for ( KeyValues *kv = vars->GetFirstSubKey(); kv; kv = kv->GetNextKey() )
		{
			char buf[32];
			snprintf( buf, sizeof( buf ), "%%%s%%", kv->GetName() );
			menu->AddMenuItem( kv->GetName(), new KeyValues( "SetClipboardText", "text", buf ), this, NULL );
		}
		m_pVarsButton->SetMenu( menu );
	}
	else m_pVarsButton->SetEnabled( false );
	m_pApplyButton->SetTabPosition( 1 );
	m_pPanelList->m_pControls->SetTabPosition( 2 );
	m_pVarsButton->SetTabPosition( 3 );
	m_pDeleteButton->SetTabPosition( 4 );
	m_pAddNewControlCombo->SetTabPosition( 5 );
	m_pSaveButton->SetTabPosition( 6 );
	m_pExitButton->SetTabPosition( 7 );
}

void BuildModeDialog::RemoveAllControls()
{
	m_pPanelList->RemoveAll();
}

const char *ParseTokenFromString( const char **string )
{
	static char buf[128];
	buf[0] = 0;
	const char *tok = *string;
	while ( !isalnum( *tok ) && *tok ) ++tok;
	int pos = 0;
	for ( ; isalnum( tok[pos] ); pos++ )
	{
		buf[pos] = tok[pos];
	}
	buf[pos] = 0;
	*string = tok + pos;
	return buf;
}

void BuildModeDialog::SetActiveControl( Panel *controlToEdit )
{
	if ( m_pCurrentPanel == controlToEdit )
	{
		if ( m_pCurrentPanel ) UpdateControlData( m_pCurrentPanel );
		return;
	}
	m_pCurrentPanel = controlToEdit;
	RemoveAllControls();
	m_pPanelList->m_pControls->MoveScrollBarToTop();
	if ( !m_pCurrentPanel )
	{
		m_pStatusLabel->SetText( "[nothing currently selected]" );
		m_pStatusLabel->SetTextColorState( Label::CS_DULL );
		RemoveAllControls();
		return;
	}
	const char *controlDesc = m_pCurrentPanel->GetDescription();
	int tabPosition = 1;
	while ( true )
	{
		const char *dataType = ParseTokenFromString( &controlDesc );
		if ( !dataType[0] ) break;
		int datat = TYPE_STRING;
		if ( !strcasecmp( dataType, "int" ) ) datat = TYPE_STRING;
		else if ( !strcasecmp( dataType, "alignment" ) ) datat = TYPE_ALIGNMENT;
		else if ( !strcasecmp( dataType, "autoresize" ) ) datat = TYPE_AUTORESIZE;
		else if ( !strcasecmp( dataType, "corner" ) ) datat = TYPE_CORNER;
		else if ( !strcasecmp( dataType, "localize" ) ) datat = TYPE_LOCALIZEDSTRING;
		const char *fieldName = ParseTokenFromString( &controlDesc );
		Label *label = new Label( this, NULL, fieldName );
		label->SetSize( 96, 24 );
		label->SetContentAlignment( Label::a_east );
		TextEntry *edit = NULL;
		ComboBox *editCombo = NULL;
		Button *editButton = NULL;
		if ( datat == TYPE_ALIGNMENT )
		{
			editCombo = new ComboBox( this, NULL, 9, false );
			editCombo->ComboBox::AddItem( "north-west", NULL );
			editCombo->AddItem( "north", NULL );
			editCombo->AddItem( "north-east", NULL );
			editCombo->AddItem( "west", NULL );
			editCombo->AddItem( "center", NULL );
			editCombo->AddItem( "east", NULL );
			editCombo->AddItem( "south-west", NULL );
			editCombo->AddItem( "south", NULL );
			editCombo->AddItem( "south-east", NULL );
			edit = editCombo;
		}
		else if ( datat == TYPE_AUTORESIZE )
		{
			editCombo = new ComboBox( this, NULL, 4, false );
			editCombo->ComboBox::AddItem( "0 - no auto-resize", NULL );
			editCombo->AddItem( "1 - resize right", NULL );
			editCombo->AddItem( "2 - resize down", NULL );
			editCombo->AddItem( "3 - down & right", NULL );
			edit = editCombo;
		}
		else if ( datat == TYPE_CORNER )
		{
			editCombo = new ComboBox( this, NULL, 4, false );
			editCombo->ComboBox::AddItem( "0 - top-left", NULL );
			editCombo->AddItem( "1 - top-right", NULL );
			editCombo->AddItem( "2 - bottom-left", NULL );
			editCombo->AddItem( "3 - bottom-right", NULL );
			edit = editCombo;
		}
		else if ( datat == TYPE_LOCALIZEDSTRING )
		{
			editButton = new Button( this, NULL, "..." );
			editButton->SetParent( this );
			editButton->AddActionSignalTarget( this );
			editButton->SetTabPosition( tabPosition++ );
			label->SetAssociatedControl( editButton );
		}
		else
		{
			edit = new TextEntry( this, NULL );
		}
		if ( edit )
		{
			edit->SetParent( this );
			edit->AddActionSignalTarget( this );
			edit->SetTabPosition( tabPosition++ );
			label->SetAssociatedControl( edit );
		}
		m_pPanelList->AddItem( label, edit, editCombo, editButton, fieldName, datat );
		if ( edit ) m_pPanelList->m_pControls->AddItem( label, edit );
		else m_pPanelList->m_pControls->AddItem( label, editButton );
	}
	if ( controlToEdit->IsBuildModeDeletable() ) m_pDeleteButton->SetEnabled( true );
	else m_pDeleteButton->SetEnabled( false );
	UpdateControlData( m_pCurrentPanel );
	if ( m_pBuildGroup->GetResourceName() ) m_pFileSelectionCombo->SetText( m_pBuildGroup->GetResourceName() );
	else m_pFileSelectionCombo->SetText( "[ no resource file associated with dialog ]" );
	m_pApplyButton->SetEnabled( false );
	InvalidateLayout( false, false );
	Repaint();
}

void BuildModeDialog::UpdateControlData( Panel *control )
{
	KeyValues *dat = m_pPanelList->m_pResourceData->FindKey( control->GetName(), true );
	control->GetSettings( dat );
	for ( int i = 0; i < m_pPanelList->m_PanelList.Size(); ++i )
	{
		const char *name = m_pPanelList->m_PanelList[i].m_szName;
		const char *datstring = dat->GetString( name, "" );
		UpdateEditControl( m_pPanelList->m_PanelList[i], datstring );
	}
	char statusText[512];
	snprintf( statusText, sizeof( statusText ) - 1, "%s: '%s'", control->GetClassName(), control->GetName() );
	m_pStatusLabel->SetText( statusText );
	m_pStatusLabel->SetTextColorState( Label::CS_NORMAL );
}

void BuildModeDialog::UpdateEditControl( PanelItem_t &panelItem, const char *datstring )
{
	switch ( panelItem.m_iType )
	{
	case TYPE_AUTORESIZE:
	case TYPE_CORNER:
		{
			int dat = atoi( datstring );
			panelItem.m_pCombo->ActivateItemByRow( dat );
		}
		break;
	case TYPE_LOCALIZEDSTRING:
		panelItem.m_EditButton->SetText( datstring );
		break;
	default:
		{
			wchar_t unicode[512];
			localize()->ConvertANSIToUnicode( datstring, unicode, sizeof( unicode ) );
			panelItem.m_EditPanel->SetText( unicode );
		}
		break;
	}
}

void BuildModeDialog::OnDeletePanel()
{
	if ( m_pCurrentPanel->IsBuildModeEditable() )
	{
		m_pBuildGroup->RemoveSettings();
		SetActiveControl( m_pBuildGroup->GetCurrentPanel() );
		_undoSettings->deleteThis();
		_undoSettings = NULL;
		m_pSaveButton->SetEnabled( true );
	}
}

void BuildModeDialog::ApplyDataToControls()
{
	if ( !m_pCurrentPanel->IsBuildModeEditable() )
	{
		UpdateControlData( m_pCurrentPanel );
		return;
	}
	char fieldName[512];
	if ( m_pPanelList->m_PanelList[0].m_EditPanel ) m_pPanelList->m_PanelList[0].m_EditPanel->GetText( fieldName, sizeof( fieldName ) );
	else m_pPanelList->m_PanelList[0].m_EditButton->GetText( fieldName, sizeof( fieldName ) );
	Panel *panel = m_pBuildGroup->FieldNameTaken( fieldName );
	if ( panel && panel != m_pCurrentPanel )
	{
		char messageString[255];
		sprintf( messageString, "Fieldname is not unique: %s\nRename it and try again.", fieldName );
		MessageBox *errorBox = new MessageBox( "Cannot Apply", messageString, NULL );
		errorBox->DoModal( NULL );
		UpdateControlData( m_pCurrentPanel );
		m_pApplyButton->SetEnabled( false );
		return;
	}
	localize()->ReloadLocalizationFiles( filesystem() );
	KeyValues *dat = new KeyValues( m_pCurrentPanel->GetName() );
	for ( int i = 0; i < m_pPanelList->m_PanelList.Size(); ++i )
	{
		const char *name = m_pPanelList->m_PanelList[i].m_szName;
		char buf[512];
		if ( m_pPanelList->m_PanelList[i].m_EditPanel ) m_pPanelList->m_PanelList[i].m_EditPanel->GetText( buf, sizeof( buf ) );
		else m_pPanelList->m_PanelList[i].m_EditButton->GetText( buf, sizeof( buf ) );
		switch ( m_pPanelList->m_PanelList[i].m_iType )
		{
		case TYPE_AUTORESIZE:
		case TYPE_CORNER:
			dat->SetInt( name, atoi( buf ) );
			break;
		default:
			dat->SetString( name, buf );
			break;
		}
	}
	m_pCurrentPanel->ApplySettings( dat );
	m_pApplyButton->SetEnabled( false );
	m_pSaveButton->SetEnabled( true );
}

void BuildModeDialog::StoreUndoSettings()
{
	if ( !m_pCurrentPanel->IsBuildModeEditable() )
	{
		if ( _undoSettings ) _undoSettings->deleteThis();
		_undoSettings = NULL;
		return;
	}
	if ( _undoSettings )
	{
		_undoSettings->deleteThis();
		_undoSettings = NULL;
	}
	_undoSettings = StoreSettings();
}

void BuildModeDialog::DoUndo()
{
	if ( _undoSettings )
	{
		m_pCurrentPanel->ApplySettings( _undoSettings );
		UpdateControlData( m_pCurrentPanel );
		_undoSettings->deleteThis();
		_undoSettings = NULL;
	}
	m_pSaveButton->SetEnabled( true );
}

void BuildModeDialog::DoPaste()
{
	int x, y;
	input()->GetCursorPos( x, y );
	m_pBuildGroup->GetContextPanel()->ScreenToLocal( x, y );
	Panel *newPanel = OnNewControl( _copyClassName, x, y );
	if ( newPanel )
	{
		newPanel->ApplySettings( _copySettings );
		newPanel->SetPos( x, y );
		char name[255];
		m_pBuildGroup->GetNewFieldName( name, newPanel );
		newPanel->SetName( name );
	}
}

void BuildModeDialog::OnKeyCodeTyped( KeyCode code )
{
	if ( code == KEY_ENTER ) ApplyDataToControls();
	else Frame::OnKeyCodeTyped( code );
}

void BuildModeDialog::OnTextChanged( Panel *panel )
{
	if ( panel == m_pFileSelectionCombo )
	{
		char newFile[512];
		m_pFileSelectionCombo->GetText( newFile, sizeof( newFile ) );
		if ( strcasecmp( newFile, m_pBuildGroup->GetResourceName() ) )
		{
			SetActiveControl( NULL );
			m_pBuildGroup->ChangeControlSettingsFile( newFile );
		}
	}
	else
	{
		if ( panel == m_pAddNewControlCombo )
		{
			char buf[40];
			static_cast<ComboBox *>( panel )->GetText( buf, sizeof( buf ) );
			if ( strcasecmp( buf, "None" ) )
			{
				OnNewControl( buf, 0, 0 );
				m_pAddNewControlCombo->ActivateItemByRow( 0 );
			}
		}
		if ( m_pCurrentPanel && m_pCurrentPanel->IsBuildModeEditable() ) m_pApplyButton->SetEnabled( true );
		if ( _autoUpdate ) ApplyDataToControls();
	}
}

void BuildModeDialog::ExitBuildMode()
{
	if ( m_pBuildGroup->HasRulersOn() ) m_pBuildGroup->ToggleRulerDisplay();
	m_pBuildGroup->SetEnabled( false );
}

Panel *BuildModeDialog::OnNewControl( const char *name, int x, int y )
{
	Panel *newPanel = m_pBuildGroup->NewControl( name, x, y );
	if ( newPanel )
	{
		m_pBuildGroup->MousePressed( MOUSE_LEFT, newPanel );
		m_pBuildGroup->MouseReleased( MOUSE_LEFT, newPanel );
	}
	m_pSaveButton->SetEnabled( true );
	return newPanel;
}

void BuildModeDialog::EnableSaveButton() { m_pSaveButton->SetEnabled( true ); }

void BuildModeDialog::RevertToSaved()
{
	surface()->SetPanelVisible( GetVPanel(), false );
	m_pBuildGroup->ReloadControlSettings();
}

void BuildModeDialog::ShowHelp()
{
	char helpText[1012] = 
		"In the Build Mode Dialog Window:\n"
		"Delete button - deletes the currently selected panel if it is deletable.\n"
		"Apply button - applies changes to the Context Panel.\n"
		"Save button - saves all settings to file. \n"
		"Revert to saved- reloads the last saved file.\n"
		"Auto Update - any changes apply instantly.\n"
		"Typing Enter in any text field applies changes.\n"
		"New Control menu - creates a new panel in the upper left corner.\n"
		"\n"
		"In the Context Panel:\n"
		"After selecting and moving a panel Ctrl-z will undo the move.\n"
		"Shift clicking panels allows multiple panels to be selected into a group.\n"
		"Ctrl-c copies the settings of the last selected panel.\n"
		"Ctrl-v creates a new panel with the copied settings at the location of the mouse pointer.\n"
		"Arrow keys slowly move panels, holding shift + arrow will slowly resize it.\n"
		"Holding right mouse button down opens a dropdown panel creation menu.\n"
		"  Panel will be created where the menu was opened.\n"
		"Delete key deletes the currently selected panel if it is deletable.\n"
		"  Does nothing to multiple selections.";
	MessageBox *helpDlg = new MessageBox( "Build Mode Help", helpText, this );
	helpDlg->AddActionSignalTarget( this );
	helpDlg->DoModal( NULL );
}

void BuildModeDialog::ShutdownBuildMode() { m_pBuildGroup->SetEnabled( false ); }

void BuildModeDialog::OnPanelMoved() { m_pApplyButton->SetEnabled( true ); }





