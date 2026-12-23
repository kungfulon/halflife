#include "vgui_controls/PropertyDialog.h"
#include "vgui_controls/PropertySheet.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/FocusNavGroup.h"
#include "vgui/KeyValues.h"
#include "../../common/stricmp.h"

using namespace vgui2;

PropertyDialog::PropertyDialog( Panel *parent, const char *panelName ) : Frame( parent, panelName, true, false )
{
	_propertySheet = new PropertySheet( this, "Sheet" );
	_propertySheet->AddActionSignalTarget( this );
	_propertySheet->SetTabPosition( 1 );
	_okButton = new Button( this, "OKButton", "#PropertyDialog_OK" );
	_okButton->AddActionSignalTarget( this );
	_okButton->SetTabPosition( 2 );
	_okButton->SetCommand( "OK" );
	GetFocusNavGroup().SetDefaultButton( _okButton );
	_cancelButton = new Button( this, "CancelButton", "#PropertyDialog_Cancel" );
	_cancelButton->AddActionSignalTarget( this );
	_cancelButton->SetTabPosition( 3 );
	_cancelButton->SetCommand( "Close" );
	_applyButton = new Button( this, "ApplyButton", "#PropertyDialog_Apply" );
	_applyButton->AddActionSignalTarget( this );
	_applyButton->SetTabPosition( 4 );
	_applyButton->SetVisible( false );
	_applyButton->SetEnabled( false );
	_applyButton->SetCommand( "Apply" );
	SetSizeable( false );
}

PropertyDialog::~PropertyDialog()
{
}

PropertySheet *PropertyDialog::GetPropertySheet() { return _propertySheet; }
Panel *PropertyDialog::GetActivePage() { return _propertySheet->GetActivePage(); }
void PropertyDialog::AddPage( Panel *page, const char *title ) { _propertySheet->AddPage( page, title ); }
void PropertyDialog::ResetAllData() { _propertySheet->ResetAllData(); }
void PropertyDialog::PerformLayout()
{
	Frame::PerformLayout();
	int x, y, wide, tall;
	GetClientArea( x, y, wide, tall );
	_propertySheet->SetBounds( x, y, wide, tall - GetProportionalScaledValue( 32 ) );
	int xpos = x + wide - GetProportionalScaledValue( 80 );
	int ypos = tall + y - GetProportionalScaledValue( 28 );
	if ( _applyButton->IsVisible() )
	{
		int buttonTall = GetProportionalScaledValue( 24 );
		int buttonWide = GetProportionalScaledValue( 72 );
		_applyButton->SetBounds( xpos, ypos, buttonWide, buttonTall );
		xpos -= GetProportionalScaledValue( 80 );
	}
	if ( _cancelButton->IsVisible() )
	{
		int buttonTall = GetProportionalScaledValue( 24 );
		int buttonWide = GetProportionalScaledValue( 72 );
		_cancelButton->SetBounds( xpos, ypos, buttonWide, buttonTall );
		xpos -= GetProportionalScaledValue( 80 );
	}
	int buttonTall = GetProportionalScaledValue( 24 );
	int buttonWide = GetProportionalScaledValue( 72 );
	_okButton->SetBounds( xpos, ypos, buttonWide, buttonTall );
	_propertySheet->InvalidateLayout( false, false );
	Repaint();
}

void PropertyDialog::OnCommand( const char *command )
{
	if ( !stricmp( command, "OK" ) )
	{
		OnOK();
		OnCommand( "Close" );
	}
	else if ( !stricmp( command, "Cancel" ) )
		OnCommand( "Close" );
	else if ( !stricmp( command, "Apply" ) )
	{
		OnOK();
		_applyButton->SetEnabled( false );
		InvalidateLayout( false, false );
	}
	else
		Frame::OnCommand( command );
}

void PropertyDialog::OnKeyCodeTyped( KeyCode code ) { Frame::OnKeyCodeTyped( code ); }

void PropertyDialog::OnOK()
{
	_propertySheet->ApplyChanges();
	PostActionSignal( new KeyValues( "ApplyChanges" ) );
}

void PropertyDialog::ActivateBuildMode()
{
	Panel *page = GetActivePage();
	if ( page )
	{
		EditablePanel *editable = dynamic_cast<EditablePanel *>( page );
		if ( editable ) editable->ActivateBuildMode();
	}
}
void PropertyDialog::SetOKButtonText( const char *text ) { _okButton->SetText( text ); }
void PropertyDialog::SetCancelButtonText( const char *text ) { _cancelButton->SetText( text ); }
void PropertyDialog::SetApplyButtonText( const char *text ) { _applyButton->SetText( text ); }
void PropertyDialog::SetOKButtonVisible( bool state ) { _okButton->SetVisible( state ); InvalidateLayout( false, false ); }
void PropertyDialog::SetCancelButtonVisible( bool state ) { _cancelButton->SetVisible( state ); InvalidateLayout( false, false ); }
void PropertyDialog::SetApplyButtonVisible( bool state ) { _applyButton->SetVisible( state ); InvalidateLayout( false, false ); }
void PropertyDialog::OnApplyButtonEnable()
{
	if ( !_applyButton->IsEnabled() )
	{
		_applyButton->SetEnabled( true );
		InvalidateLayout( false, false );
	}
}

void PropertyDialog::EnableApplyButton( bool bEnable ) { _applyButton->SetEnabled( bEnable ); InvalidateLayout( false, false ); }

void PropertyDialog::RequestFocus( int direction ) { _propertySheet->RequestFocus( direction ); }
bool PropertyDialog::IsApplyButtonEnabled() { return _applyButton->IsEnabled(); }

void PropertyDialog::ApplyChanges() { OnCommand( "Apply" ); }
