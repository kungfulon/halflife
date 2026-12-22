#include "vgui/ILocalize.h"
#include "vgui_controls/EditablePanel.h"
#include "vgui_controls/BuildGroup.h"
#include "vgui_controls/BuildModeDialog.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/CheckButton.h"
#include "vgui_controls/ComboBox.h"
#include "vgui_controls/Menu.h"
#include "vgui_controls/MenuItem.h"
#include "vgui_controls/MessageBox.h"
#include "vgui_controls/ProgressBar.h"
#include "vgui_controls/RadioButton.h"
#include "vgui_controls/ScrollBar.h"
#include "vgui_controls/TextEntry.h"
#include "vgui_controls/RichText.h"
#include "vgui_controls/ToggleButton.h"
#include "vgui_controls/ImagePanel.h"
#include "vgui_controls/AnimatingImagePanel.h"
#include "vgui_controls/Divider.h"
#include "vgui_controls/URLLabel.h"
#include "vgui_controls/BitmapImagePanel.h"
#include "vgui_controls/Controls.h"
#include "vgui/IPanel.h"
#include "vgui/ISystem.h"
#include "vgui/KeyValues.h"
#include <string.h>
#include <strings.h>

using namespace vgui2;

EditablePanel::EditablePanel( Panel *parent, const char *panelName )
	: Panel( parent, panelName ), m_NavGroup( this )
{
	_buildGroup = new BuildGroup( this, this );
	m_pszConfigName = NULL;
	m_iConfigID = 0;
	m_pDialogVariables = NULL;
	GetSize( _baseWide, _baseTall );
}

EditablePanel::EditablePanel( Panel *parent, const char *panelName, HScheme hScheme )
	: Panel( parent, panelName, hScheme ), m_NavGroup( this )
{
	_buildGroup = new BuildGroup( this, this );
	m_pszConfigName = NULL;
	m_iConfigID = 0;
	m_pDialogVariables = NULL;
	GetSize( _baseWide, _baseTall );
}

EditablePanel::~EditablePanel()
{
	delete [] m_pszConfigName;
	delete _buildGroup;
	if ( m_pDialogVariables )
	{
		m_pDialogVariables->deleteThis();
	}
}

void EditablePanel::OnChildAdded( VPANEL child )
{
	Panel::OnChildAdded( child );
	Panel *panel = ipanel()->GetPanel( child, GetModuleName() );
	if ( panel )
	{
		panel->SetBuildGroup( _buildGroup );
		panel->AddActionSignalTarget( this );
	}
}

void EditablePanel::OnKeyCodeTyped( KeyCode code )
{
	if ( code == KEY_ENTER || code == KEY_PAD_ENTER )
	{
		VPANEL panel = GetFocusNavGroup().GetCurrentDefaultButton();
		if ( panel && ipanel()->IsVisible( panel ) && ipanel()->IsEnabled( panel ) )
		{
			PostMessage( panel, new KeyValues( "Hotkey" ), 0.0f );
			return;
		}
	}
	Panel::OnKeyCodeTyped( code );
}

void EditablePanel::OnSizeChanged( int wide, int tall )
{
	Panel::OnSizeChanged( wide, tall );
	InvalidateLayout( false, false );
	int dx = wide - _baseWide;
	int dy = tall - _baseTall;
	for ( int i = 0; i < GetChildCount(); i++ )
	{
		Panel *child = GetChild( i );
		if ( !child )
		{
			continue;
		}
		int x, y, w, t;
		child->GetBounds( x, y, w, t );
		if ( child->GetPinCorner() == PIN_TOPRIGHT || child->GetPinCorner() == PIN_BOTTOMRIGHT )
		{
			x += dx;
		}
		if ( child->GetPinCorner() == PIN_BOTTOMLEFT || child->GetPinCorner() == PIN_BOTTOMRIGHT )
		{
			y += dy;
		}
		if ( child->GetAutoResize() == AUTORESIZE_RIGHT || child->GetAutoResize() == AUTORESIZE_DOWNANDRIGHT )
		{
			w += dx;
		}
		if ( child->GetAutoResize() == AUTORESIZE_DOWN || child->GetAutoResize() == AUTORESIZE_DOWNANDRIGHT )
		{
			t += dy;
		}
		if ( x + w > wide )
		{
			w = wide - x;
			if ( w < 0 )
			{
				continue;
			}
		}
		if ( y + t > tall )
		{
			t = tall - y;
			if ( t < 0 )
			{
				continue;
			}
		}
		child->SetBounds( x, y, w, t );
		child->InvalidateLayout( false, false );
	}
	Repaint();
	_baseWide = wide;
	_baseTall = tall;
}

void EditablePanel::OnCurrentDefaultButtonSet( Panel *defaultButton )
{
	m_NavGroup.SetCurrentDefaultButton( defaultButton->GetVPanel(), false );
	if ( GetVParent() )
	{
		KeyValues *msg = new KeyValues( "CurrentDefaultButtonSet" );
		msg->SetPtr( "button", defaultButton );
		PostMessage( GetVParent(), msg, 0.0f );
	}
}

void EditablePanel::OnDefaultButtonSet( Panel *defaultButton )
{
	m_NavGroup.SetDefaultButton( defaultButton );
}

void EditablePanel::OnFindDefaultButton()
{
	if ( m_NavGroup.GetDefaultButton() )
	{
		m_NavGroup.SetCurrentDefaultButton( m_NavGroup.GetDefaultButton(), true );
	}
	else if ( GetVParent() )
	{
		PostMessage( GetVParent(), new KeyValues( "FindDefaultButton" ), 0.0f );
	}
}

struct leaf_t
{
	short x, y, wide, tall;
	unsigned char split;
	bool filled;
	short splitpos;
	leaf_t *left, *right;
};

leaf_t g_Leaves[256];
int g_iNextLeaf;

inline leaf_t *AllocLeaf()
{
	return &g_Leaves[g_iNextLeaf++];
}

void AddSolidToTree( leaf_t *leaf, int x, int y, int wide, int tall )
{
	if ( leaf->x > x )
	{
		wide -= leaf->x - x;
		if ( wide <= 0 )
			return;
		x = leaf->x;
	}
	if ( leaf->y > y )
	{
		tall -= leaf->y - y;
		if ( tall <= 0 )
			return;
		y = leaf->y;
	}
	if ( x + wide > leaf->x + leaf->wide )
	{
		wide -= ( x + wide ) - ( leaf->x + leaf->wide );
		if ( wide <= 0 )
			return;
	}
	if ( y + tall > leaf->y + leaf->tall )
	{
		tall -= ( y + tall ) - ( leaf->y + leaf->tall );
		if ( tall <= 0 )
			return;
	}
	if ( leaf->split == 1 )
	{
		if ( x < leaf->splitpos )
			AddSolidToTree( leaf->left, x, y, wide, tall );
		else if ( leaf->splitpos < x + wide )
			AddSolidToTree( leaf->right, x, y, wide, tall );
		else
			return;
		return;
	}
	if ( leaf->split == 2 )
	{
		if ( y < leaf->splitpos )
			AddSolidToTree( leaf->left, x, y, wide, tall );
		else if ( leaf->splitpos < y + tall )
			AddSolidToTree( leaf->right, x, y, wide, tall );
		else
			return;
		return;
	}
	if ( x > leaf->x )
	{
		leaf->split = 1;
		leaf->splitpos = x;
		leaf_t *left = AllocLeaf();
		leaf_t *right = AllocLeaf();
		memset( left, 0, sizeof( *left ) );
		memset( right, 0, sizeof( *right ) );
		leaf->left = left;
		leaf->right = right;
		left->x = leaf->x;
		left->y = leaf->y;
		left->wide = leaf->splitpos - leaf->x;
		left->tall = leaf->tall;
		right->x = leaf->splitpos;
		right->y = leaf->y;
		right->wide = leaf->wide - left->wide;
		right->tall = leaf->tall;
		AddSolidToTree( leaf->right, x, y, wide, tall );
		return;
	}
	if ( y > leaf->y )
	{
		leaf->split = 2;
		leaf->splitpos = y;
		leaf_t *left = AllocLeaf();
		leaf_t *right = AllocLeaf();
		memset( left, 0, sizeof( *left ) );
		memset( right, 0, sizeof( *right ) );
		leaf->left = left;
		leaf->right = right;
		left->x = leaf->x;
		left->y = leaf->y;
		left->wide = leaf->wide;
		left->tall = y - leaf->y;
		right->x = leaf->x;
		right->y = leaf->splitpos;
		right->wide = leaf->wide;
		right->tall = leaf->tall + leaf->y - right->y;
		AddSolidToTree( leaf->right, x, y, wide, tall );
		return;
	}
	if ( leaf->x + leaf->wide > x + wide )
	{
		leaf->split = 1;
		leaf->splitpos = x + wide;
		leaf_t *left = AllocLeaf();
		leaf_t *right = AllocLeaf();
		memset( left, 0, sizeof( *left ) );
		memset( right, 0, sizeof( *right ) );
		leaf->left = left;
		leaf->right = right;
		left->x = leaf->x;
		left->y = leaf->y;
		left->wide = leaf->splitpos - leaf->x;
		left->tall = leaf->tall;
		right->x = leaf->splitpos;
		right->y = leaf->y;
		right->wide = leaf->wide - left->wide;
		right->tall = leaf->tall;
		AddSolidToTree( leaf->left, x, y, wide, tall );
		return;
	}
	if ( leaf->y + leaf->tall > y + tall )
	{
		leaf->split = 2;
		leaf->splitpos = y + tall;
		leaf_t *left = AllocLeaf();
		leaf_t *right = AllocLeaf();
		memset( left, 0, sizeof( *left ) );
		memset( right, 0, sizeof( *right ) );
		leaf->left = left;
		leaf->right = right;
		left->x = leaf->x;
		left->y = leaf->y;
		left->wide = leaf->wide;
		left->tall = leaf->splitpos - leaf->y;
		right->x = leaf->x;
		right->y = leaf->splitpos;
		right->wide = leaf->wide;
		right->tall = leaf->tall - left->tall;
		AddSolidToTree( leaf->left, x, y, wide, tall );
		return;
	}
	leaf->filled = true;
	return;
}

void EditablePanel::PaintBackground()
{
	Panel::PaintBackground();
}

void EditablePanel::ActivateBuildMode()
{
	_buildGroup->SetEnabled( true );
}

void EditablePanel::LoadControlSettings( const char *resourceName, const char *pathID )
{
	_buildGroup->LoadControlSettings( resourceName, pathID );
	ForceSubPanelsToUpdateWithNewDialogVariables();
	InvalidateLayout( false, false );
}

void EditablePanel::RegisterControlSettingsFile( const char *resourceName, const char *pathID )
{
	_buildGroup->RegisterControlSettingsFile( resourceName, pathID );
}

void EditablePanel::LoadUserConfig( const char *configName, int dialogID )
{
	KeyValues *data = system()->GetUserConfigFileData( configName, dialogID );
	if ( m_pszConfigName )
	{
		delete [] m_pszConfigName;
	}
	m_pszConfigName = new char[strlen( configName ) + 1];
	strcpy( m_pszConfigName, configName );
	m_iConfigID = dialogID;
	if ( data )
	{
		ApplyUserConfigSettings( data );
	}
}

void EditablePanel::SaveUserConfig()
{
	if ( m_pszConfigName )
	{
		KeyValues *data = system()->GetUserConfigFileData( m_pszConfigName, m_iConfigID );
		if ( data )
		{
			GetUserConfigSettings( data );
		}
	}
}

void EditablePanel::LoadControlSettingsAndUserConfig( const char *dialogResourceName, int dialogID )
{
	LoadControlSettings( dialogResourceName, NULL );
	LoadUserConfig( dialogResourceName, dialogID );
}

void EditablePanel::ApplyUserConfigSettings( KeyValues *userConfig )
{
	for ( int i = 0; i < GetChildCount(); i++ )
	{
		Panel *child = GetChild( i );
		if ( child->HasUserConfigSettings() )
		{
			const char *name = child->GetName();
			if ( name && *name )
			{
				child->ApplyUserConfigSettings( userConfig->FindKey( name, true ) );
			}
		}
	}
}

void EditablePanel::GetUserConfigSettings( KeyValues *userConfig )
{
	for ( int i = 0; i < GetChildCount(); i++ )
	{
		Panel *child = GetChild( i );
		if ( child->HasUserConfigSettings() )
		{
			const char *name = child->GetName();
			if ( name && *name )
			{
				child->GetUserConfigSettings( userConfig->FindKey( name, true ) );
			}
		}
	}
}

void EditablePanel::OnClose()
{
	SaveUserConfig();
}

bool EditablePanel::RequestInfo( KeyValues *data )
{
	if ( !strcasecmp( data->GetName(), "BuildDialog" ) )
	{
		data->SetPtr( "PanelPtr", new BuildModeDialog( (BuildGroup *)data->GetPtr( "BuildGroupPtr" ) ) );
		return true;
	}
	if ( !strcasecmp( data->GetName(), "ControlFactory" ) )
	{
		Panel *newPanel = CreateControlByName( data->GetString( "ControlName", "" ) );
		if ( newPanel )
		{
			data->SetPtr( "PanelPtr", newPanel );
			return true;
		}
	}
	return Panel::RequestInfo( data );
}

BuildGroup *EditablePanel::GetBuildGroup()
{
	return _buildGroup;
}

FocusNavGroup &EditablePanel::GetFocusNavGroup()
{
	return m_NavGroup;
}

bool EditablePanel::RequestFocusNext( VPANEL panel )
{
	return m_NavGroup.RequestFocusNext( panel );
}

bool EditablePanel::RequestFocusPrev( VPANEL panel )
{
	return m_NavGroup.RequestFocusPrev( panel );
}

void EditablePanel::RequestFocus( int direction )
{
	if ( direction == 1 )
	{
		RequestFocusNext( 0 );
	}
	else if ( direction == -1 )
	{
		RequestFocusPrev( 0 );
	}
	else
	{
		Panel::RequestFocus( 0 );
	}
}

void EditablePanel::OnSetFocus()
{
	Panel *focus = m_NavGroup.GetCurrentFocus();
	if ( !focus || focus == this )
	{
		focus = m_NavGroup.GetDefaultPanel();
		if ( focus )
		{
			focus->RequestFocus( 0 );
			focus->OnSetFocus();
		}
	}
	else
	{
		focus->RequestFocus( 0 );
	}
	Panel::OnSetFocus();
}

void EditablePanel::ApplySettings( KeyValues *inResourceData )
{
	Panel::ApplySettings( inResourceData );
	_buildGroup->ApplySettings( inResourceData );
	GetSize( _baseWide, _baseTall );
}

void EditablePanel::OnRequestFocus( VPANEL subFocus, VPANEL defaultPanel )
{
	if ( !ipanel()->IsPopup( subFocus ) )
	{
		defaultPanel = m_NavGroup.SetCurrentFocus( subFocus, defaultPanel );
	}
	Panel::OnRequestFocus( GetVPanel(), defaultPanel );
}

VPANEL EditablePanel::GetCurrentKeyFocus()
{
	Panel *focus = m_NavGroup.GetCurrentFocus();
	if ( focus == this )
	{
		return 0;
	}
	if ( focus && !focus->IsPopup() )
	{
		VPANEL subFocus = focus->GetCurrentKeyFocus();
		if ( subFocus )
			return subFocus;
		return focus->GetVPanel();
	}
	return Panel::GetCurrentKeyFocus();
}

Panel *EditablePanel::HasHotkey( wchar_t key )
{
	if ( IsVisible() && IsEnabled() )
	{
		for ( int i = 0; i < GetChildCount(); i++ )
		{
			Panel *hot = GetChild( i )->HasHotkey( key );
			if ( hot && hot->IsVisible() && hot->IsEnabled() )
			{
				return hot;
			}
		}
	}
	return NULL;
}

void EditablePanel::SetControlEnabled( const char *controlName, bool enabled )
{
	Panel *control = FindChildByName( controlName, false );
	if ( control )
	{
		control->SetEnabled( enabled );
	}
}

void EditablePanel::SetControlVisible( const char *controlName, bool visible )
{
	Panel *control = FindChildByName( controlName, false );
	if ( control )
	{
		control->SetVisible( visible );
	}
}

void EditablePanel::SetControlString( const char *controlName, const char *string )
{
	Panel *control = FindChildByName( controlName, false );
	if ( control )
	{
		PostMessage( control, new KeyValues( "SetText", "text", string ), 0.0f );
	}
}

void EditablePanel::SetControlInt( const char *controlName, int state )
{
	Panel *control = FindChildByName( controlName, false );
	if ( control )
	{
		PostMessage( control, new KeyValues( "SetState", "state", state ), 0.0f );
	}
}

int EditablePanel::GetControlInt( const char *controlName, int defaultState )
{
	Panel *control = FindChildByName( controlName, false );
	if ( control )
	{
		KeyValues *data = new KeyValues( "GetState" );
		if ( control->RequestInfo( data ) )
		{
			int state = data->GetInt( "state", defaultState );
			data->deleteThis();
			return state;
		}
	}
	return defaultState;
}

const char *EditablePanel::GetControlString( const char *controlName, const char *defaultString )
{
	static char buf[512];
	GetControlString( controlName, buf, sizeof( buf ) - 1, defaultString );
	return buf;
}

void EditablePanel::GetControlString( const char *controlName, char *buf, int bufSize, const char *defaultString )
{
	Panel *control = FindChildByName( controlName, false );
	KeyValues *data = new KeyValues( "GetText" );
	if ( control && control->RequestInfo( data ) )
	{
		strncpy( buf, data->GetString( "text", defaultString ), bufSize - 1 );
	}
	else
	{
		strncpy( buf, defaultString, bufSize - 1 );
	}
	buf[bufSize - 1] = 0;
	data->deleteThis();
}

void EditablePanel::SetDialogVariable( const char *varName, const char *value )
{
	GetDialogVariables()->SetString( varName, value );
	ForceSubPanelsToUpdateWithNewDialogVariables();
}

void EditablePanel::SetDialogVariable( const char *varName, const wchar_t *value )
{
	GetDialogVariables()->SetWString( varName, value );
	ForceSubPanelsToUpdateWithNewDialogVariables();
}

void EditablePanel::SetDialogVariable( const char *varName, int value )
{
	GetDialogVariables()->SetInt( varName, value );
	ForceSubPanelsToUpdateWithNewDialogVariables();
}

void EditablePanel::SetDialogVariable( const char *varName, float value )
{
	GetDialogVariables()->SetFloat( varName, value );
	ForceSubPanelsToUpdateWithNewDialogVariables();
}

void EditablePanel::ForceSubPanelsToUpdateWithNewDialogVariables()
{
	if ( !m_pDialogVariables )
	{
		return;
	}
	ipanel()->SendMessage( GetVPanel(), m_pDialogVariables, GetVPanel() );
	for ( int i = 0; i < ipanel()->GetChildCount( GetVPanel() ); i++ )
	{
		ipanel()->SendMessage( ipanel()->GetChild( GetVPanel(), i ), m_pDialogVariables, GetVPanel() );
	}
}

KeyValues *EditablePanel::GetDialogVariables()
{
	if ( !m_pDialogVariables )
	{
		m_pDialogVariables = new KeyValues( "DialogVariables" );
	}
	return m_pDialogVariables;
}

Panel *EditablePanel::CreateControlByName( const char *controlName )
{
	if ( !strcasecmp( controlName, "Label" ) )
		return new Label( NULL, NULL, "Label" );
	if ( !strcasecmp( controlName, "Button" ) )
		return new Button( NULL, NULL, "Button" );
	if ( !strcasecmp( controlName, "CheckButton" ) )
		return new CheckButton( NULL, NULL, "CheckButton" );
	if ( !strcasecmp( controlName, "ComboBox" ) )
		return new ComboBox( NULL, NULL, 5, true );
	if ( !strcasecmp( controlName, "Menu" ) )
		return new Menu( NULL, "Menu" );
	if ( !strcasecmp( controlName, "MenuItem" ) )
		return new MenuItem( NULL, NULL, "MenuItem", NULL, false );
	if ( !strcasecmp( controlName, "MessageBox" ) )
		return new MessageBox( "MessageBox", "MessageBoxText", NULL );
	if ( !strcasecmp( controlName, "ProgressBar" ) )
		return new ProgressBar( NULL, NULL );
	if ( !strcasecmp( controlName, "RadioButton" ) )
		return new RadioButton( NULL, NULL, "RadioButton" );
	if ( !strcasecmp( controlName, "ScrollBar" ) )
		return new ScrollBar( NULL, NULL, false );
	if ( !strcasecmp( controlName, "TextEntry" ) )
		return new TextEntry( NULL, NULL );
	if ( !strcasecmp( controlName, "RichText" ) )
		return new RichText( NULL, NULL, true );
	if ( !strcasecmp( controlName, "ToggleButton" ) )
		return new ToggleButton( NULL, NULL, "ToggleButton" );
	if ( !strcasecmp( controlName, "ImagePanel" ) )
		return new ImagePanel( NULL, "ResourceImagePanel" );
	if ( !strcasecmp( controlName, "AnimatingImagePanel" ) )
		return new AnimatingImagePanel( NULL, NULL );
	if ( !strcasecmp( controlName, "Panel" ) )
		return new Panel( NULL, NULL );
	if ( !strcasecmp( controlName, "Divider" ) )
		return new Divider( NULL, "Divider" );
	if ( !strcasecmp( controlName, "URLLabel" ) )
		return new URLLabel( NULL, NULL, "URLLabel", NULL );
	if ( !strcasecmp( controlName, "EditablePanel" ) )
		return new EditablePanel( NULL, NULL );
	if ( !strcasecmp( controlName, "BitmapImagePanel" ) )
		return new CBitmapImagePanel( NULL, "BitmapImagePanel", NULL );
	return NULL;
}


