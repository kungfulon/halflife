#include "vgui_controls/PropertyPage.h"
#include "vgui/IBorder.h"
#include "vgui/IScheme.h"

using namespace vgui2;

PropertyPage::PropertyPage( Panel *parent, const char *panelName, bool PaintBorder )
	: EditablePanel( parent, panelName )
{
	_paintRaised = PaintBorder;
}

PropertyPage::~PropertyPage() {}
void PropertyPage::OnResetData() {}
void PropertyPage::OnApplyChanges() {}
void PropertyPage::OnPageShow() {}
void PropertyPage::OnPageHide() {}

void PropertyPage::OnPageTabActivated( Panel *pageTab )
{
	_pageTab = pageTab;
}

void PropertyPage::PaintBorder()
{
	IBorder *border = GetBorder();
	if ( _paintRaised && border && _pageTab.Get() )
	{
		int px, py, pwide, ptall, wide, tall;
		_pageTab->GetBounds( px, py, pwide, ptall );
		GetSize( wide, tall );
		border->Paint( 0, 0, wide, tall, 1, px + 1, px + pwide - 1 );
	}
	else Panel::PaintBorder();
}

void PropertyPage::OnKeyCodeTyped( KeyCode code )
{
	switch ( code )
	{
	case KEY_RIGHT:
		if ( _pageTab && _pageTab->HasFocus() )
			EditablePanel::OnKeyCodeTyped( KEY_RIGHT );
		break;
	case KEY_LEFT:
		if ( _pageTab && _pageTab->HasFocus() )
			EditablePanel::OnKeyCodeTyped( KEY_LEFT );
		break;
	default:
		EditablePanel::OnKeyCodeTyped( code );
		break;
	}
}

void PropertyPage::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	if ( _paintRaised ) SetBorder( pScheme->GetBorder( "ButtonBorder" ) );
}

void PropertyPage::SetVisible( bool state )
{
	if ( IsVisible() && !state )
	{
		if ( GetFocusNavGroup().GetCurrentDefaultButton() )
			GetFocusNavGroup().SetCurrentDefaultButton( 0, true );
	}
	Panel::SetVisible( state );
}
