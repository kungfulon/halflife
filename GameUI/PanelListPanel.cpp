#include "PanelListPanel.h"
#include "vgui_controls/ScrollBar.h"
#include "vgui_controls/Button.h"
#include "vgui/IScheme.h"

using namespace vgui2;

class VScrollBarReversedButtons : public ScrollBar
{
public:
	VScrollBarReversedButtons( Panel *parent, const char *panelName, bool vertical );
	virtual void ApplySchemeSettings( IScheme *pScheme );
};

VScrollBarReversedButtons::VScrollBarReversedButtons( Panel *parent, const char *panelName, bool vertical ) : ScrollBar( parent, panelName, vertical ) {}

void VScrollBarReversedButtons::ApplySchemeSettings( IScheme *pScheme )
{
	ScrollBar::ApplySchemeSettings( pScheme );
	Button *pButton = GetButton( 0 );
	pButton->SetArmedColor( pButton->GetSchemeColor( "DimBaseText", pScheme ), pButton->GetBgColor() );
	pButton->SetDepressedColor( pButton->GetSchemeColor( "DimBaseText", pScheme ), pButton->GetBgColor() );
	pButton->SetDefaultColor( pButton->GetFgColor(), pButton->GetBgColor() );
	pButton = GetButton( 1 );
	pButton->SetArmedColor( pButton->GetSchemeColor( "DimBaseText", pScheme ), pButton->GetBgColor() );
	pButton->SetDepressedColor( pButton->GetSchemeColor( "DimBaseText", pScheme ), pButton->GetBgColor() );
	pButton->SetDefaultColor( pButton->GetFgColor(), pButton->GetBgColor() );
}

CPanelListPanel::CPanelListPanel( Panel *parent, const char *panelName, bool inverseButtons ) : Panel( parent, panelName )
{
	int tall = GetProportionalScaledValue( 100 );
	int wide = GetProportionalScaledValue( 100 );
	SetBounds( 0, 0, wide, tall );
	_sliderYOffset = 0;
	if ( inverseButtons ) _vbar = new VScrollBarReversedButtons( this, "CPanelListPanelVScroll", true );
	else _vbar = new ScrollBar( this, "CPanelListPanelVScroll", true );
	tall = GetProportionalScaledValue( 20 );
	wide = GetProportionalScaledValue( 20 );
	_vbar->SetBounds( 0, 0, wide, tall );
	_vbar->SetVisible( false );
	_vbar->AddActionSignalTarget( this );
	_embedded = new Panel( this, "PanelListEmbedded" );
	tall = GetProportionalScaledValue( 20 );
	wide = GetProportionalScaledValue( 20 );
	_embedded->SetBounds( 0, 0, wide, tall );
	_embedded->SetPaintBackgroundEnabled( false );
	_embedded->SetPaintBorderEnabled( false );
}

CPanelListPanel::~CPanelListPanel() { DeleteAllItems(); }

int CPanelListPanel::computeVPixelsNeeded()
{
	int pixels = 0;
	DATAITEM *item;
	Panel *panel;
	for ( int i = 0; i < _dataItems.GetCount(); ++i )
	{
		item = _dataItems[i];
		if ( !item )
			continue;

		panel = item->panel;
		if ( !panel )
			continue;

		int w, h;
		panel->GetSize( w, h );

		pixels += h;
	}
	pixels += GetProportionalScaledValue( 5 );

	return pixels;
}
Panel *CPanelListPanel::GetCellRenderer( int row )
{
	DATAITEM *item = _dataItems[row];
	if ( item )
	{
		Panel *panel = item->panel;
		return panel;
	}
	return NULL;
}
int CPanelListPanel::AddItem( Panel *panel )
{
	InvalidateLayout( false, false );
	DATAITEM *item = new DATAITEM;
	item->panel = panel;
	panel->SetParent( _embedded );
	return _dataItems.PutElement( item );
}

int CPanelListPanel::GetItemCount() { return _dataItems.GetCount(); }

Panel *CPanelListPanel::GetItem( int itemIndex )
{
	if ( itemIndex < 0 || itemIndex >= _dataItems.GetCount() ) return NULL;
	return _dataItems[itemIndex]->panel;
}

CPanelListPanel::DATAITEM *CPanelListPanel::GetDataItem( int itemIndex ) { return _dataItems[itemIndex]; }

void CPanelListPanel::RemoveItem( int itemIndex )
{
	DATAITEM *item = GetDataItem( itemIndex );
	delete item->panel;
	delete item;
	_dataItems.RemoveElementAt( itemIndex );
	InvalidateLayout( false, false );
}

void CPanelListPanel::DeleteAllItems()
{
	for ( int i = 0; i < _dataItems.GetCount(); ++i )
	{
		if ( _dataItems[i] && _dataItems[i]->panel ) delete _dataItems[i]->panel;
		// The original also calls the allocator for a null record.
		::operator delete( _dataItems[i] );
	}
	_dataItems.RemoveAll();
	InvalidateLayout( false, false );
}

void CPanelListPanel::OnMouseWheeled( int delta )
{
	int value = _vbar->GetValue();
	int pixels = GetProportionalScaledValue( 15 );
	_vbar->SetValue( value - pixels * delta );
}

void CPanelListPanel::PerformLayout()
{
	int wide, tall;
	GetSize( wide, tall );
	int vpixels = computeVPixelsNeeded();
	_vbar->SetVisible( true );
	_vbar->SetEnabled( false );
	_vbar->SetRange( 0, vpixels - tall + GetProportionalScaledValue( 24 ) );
	_vbar->SetRangeWindow( GetProportionalScaledValue( 24 ) );
	_vbar->SetButtonPressedScrollValue( GetProportionalScaledValue( 24 ) );
	_vbar->SetPos( wide - GetProportionalScaledValue( 20 ), _sliderYOffset );
	_vbar->SetSize( GetProportionalScaledValue( 18 ), tall - GetProportionalScaledValue( 2 ) - _sliderYOffset );
	_vbar->InvalidateLayout( false, false );
	int top = _vbar->GetValue();
	_embedded->SetPos( 0, -top );
	_embedded->SetSize( wide - GetProportionalScaledValue( 20 ), vpixels );
	int y = 0, h = 0;
	for ( int i = 0; i < _dataItems.GetCount(); ++i )
	{
		DATAITEM *item = _dataItems[i];
		if ( item && item->panel )
		{
			h = item->panel->GetTall();
			item->panel->SetBounds( GetProportionalScaledValue( 8 ), y, wide - GetProportionalScaledValue( 36 ), h );
		}
		// Empty rows retain the preceding row height in the original.
		y += h;
	}
}

void CPanelListPanel::PaintBackground() { Panel::PaintBackground(); }

void CPanelListPanel::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	SetBorder( pScheme->GetBorder( "ButtonDepressedBorder" ) );
	SetBgColor( GetSchemeColor( "LabelBgColor", GetSchemeColor( "WindowDisabledBgColor", pScheme ), pScheme ) );
}

void CPanelListPanel::OnSliderMoved( int position ) { InvalidateLayout( false, false ); Repaint(); }

void CPanelListPanel::SetSliderYOffset( int pixels ) { _sliderYOffset = pixels; }
