#include "vgui_controls/PanelHorizListPanel.h"
#include "vgui_controls/ScrollBar.h"
#include "vgui_controls/Button.h"
#include "vgui/IScheme.h"

using namespace vgui2;

class ScrollBarReversedButtons : public ScrollBar
{
public:
	ScrollBarReversedButtons( Panel *parent, const char *panelName, bool vertical );
	virtual void ApplySchemeSettings( IScheme *pScheme );
};

ScrollBarReversedButtons::ScrollBarReversedButtons( Panel *parent, const char *panelName, bool vertical ) : ScrollBar( parent, panelName, vertical ) {}

void ScrollBarReversedButtons::ApplySchemeSettings( IScheme *pScheme )
{
	ScrollBar::ApplySchemeSettings( pScheme );
	Button *button = GetButton( 0 );
	button->SetArmedColor( button->GetSchemeColor( "DimBaseText", pScheme ), button->GetBgColor() );
	button->SetDepressedColor( button->GetSchemeColor( "DimBaseText", pScheme ), button->GetBgColor() );
	button->SetDefaultColor( button->GetFgColor(), button->GetBgColor() );
	button = GetButton( 1 );
	button->SetArmedColor( button->GetSchemeColor( "DimBaseText", pScheme ), button->GetBgColor() );
	button->SetDepressedColor( button->GetSchemeColor( "DimBaseText", pScheme ), button->GetBgColor() );
	button->SetDefaultColor( button->GetFgColor(), button->GetBgColor() );
}

MessageMapItem_t PanelHorizListPanel::m_MessageMap[1] =
{
	{ "ScrollBarSliderMoved", (MessageFunc_t)&PanelHorizListPanel::OnSliderMoved, 1, DATATYPE_INT, "position", DATATYPE_VOID, NULL, 0, 0, 0 }
};

PanelMap_t PanelHorizListPanel::m_PanelMap =
{
	m_MessageMap, 1, "PanelHorizListPanel", &Panel::m_PanelMap, 0
};

PanelHorizListPanel::PanelHorizListPanel( Panel *parent, const char *panelName ) : Panel( parent, panelName )
{
	SetBounds( 0, 0, 100, 100 );
	_hbar = new ScrollBarReversedButtons( this, "CPanelListPanelHScroll", false );
	_hbar->SetBounds( 0, 0, 20, 20 );
	_hbar->SetVisible( false );
	_hbar->AddActionSignalTarget( this );
	_embedded = new Panel( this, "PanelListEmbedded" );
	_embedded->SetBounds( 0, 0, 20, 20 );
	_embedded->SetPaintBackgroundEnabled( false );
	_embedded->SetPaintBorderEnabled( false );
	m_itemPad = 5;
}

PanelHorizListPanel::~PanelHorizListPanel() { DeleteAllItems(); }

int PanelHorizListPanel::computeHPixelsNeeded()
{
	int pixels = m_itemPad;
	for ( int i = 0; i < _dataItems.GetCount(); ++i )
	{
		DATAITEM *item = GetDataItem( i );
		if ( item && item->panel )
		{
			Panel *panel = item->panel;
			if ( panel->IsVisible() )
			{
				int w = panel->GetWide();
				pixels += w + m_itemPad;
			}
		}
	}
	return pixels;
}
Panel *PanelHorizListPanel::GetCellRenderer( int row )
{
	DATAITEM *item = _dataItems[row];
	if ( item )
	{
		Panel *panel = item->panel;
		return panel;
	}
	return NULL;
}
int PanelHorizListPanel::AddItem( Panel *panel )
{
	InvalidateLayout( false, false );
	DATAITEM *item = new DATAITEM;
	item->panel = panel;
	panel->SetParent( _embedded );
	return _dataItems.PutElement( item );
}

int PanelHorizListPanel::GetItemCount() { return _dataItems.GetCount(); }

Panel *PanelHorizListPanel::GetItem( int itemIndex )
{
	if ( itemIndex < 0 || itemIndex >= _dataItems.GetCount() ) return NULL;
	return _dataItems[itemIndex]->panel;
}

PanelHorizListPanel::DATAITEM *PanelHorizListPanel::GetDataItem( int itemIndex ) { return _dataItems[itemIndex]; }

void PanelHorizListPanel::RemoveItem( int itemIndex )
{
	DATAITEM *item = GetDataItem( itemIndex );
	delete item->panel;
	delete item;
	_dataItems.RemoveElementAt( itemIndex );
	InvalidateLayout( false, false );
}

void PanelHorizListPanel::DeleteAllItems()
{
	for ( int i = 0; i < _dataItems.GetCount(); ++i )
	{
		if ( _dataItems[i] && _dataItems[i]->panel ) delete _dataItems[i]->panel;
		::operator delete( _dataItems[i] );
	}
	_dataItems.RemoveAll();
	InvalidateLayout( false, false );
}

void PanelHorizListPanel::OnMouseWheeled( int delta )
{
	int val = _hbar->GetValue();
	_hbar->SetValue( val - 15 * delta );
}

void PanelHorizListPanel::PerformLayout()
{
	int wide, tall;
	GetSize( wide, tall );
	int hpixels = computeHPixelsNeeded();
	int range = 3 * wide / 4;
	int oldPos = _hbar->GetValue();
	_hbar->SetVisible( true );
	_hbar->SetEnabled( false );
	_hbar->SetRange( 0, hpixels - wide + range );
	_hbar->SetRangeWindow( range );
	_hbar->SetButtonPressedScrollValue( 24 );
	_hbar->SetPos( 0, tall - 20 );
	_hbar->SetSize( wide - 2, 18 );
	_hbar->InvalidateLayout( false, false );
	_hbar->SetValue( oldPos );
	int left = _hbar->GetValue();
	_embedded->SetPos( -left, 0 );
	_embedded->SetSize( hpixels, tall - 20 );
	int x = m_itemPad;
	int w;
	for ( int i = 0; i < _dataItems.GetCount(); ++i )
	{
		DATAITEM *item = _dataItems[i];
		if ( item && item->panel )
		{
			if ( item->panel->IsVisible() )
			{
				w = item->panel->GetWide();
				item->panel->SetBounds( x, m_itemPad, w, tall - 20 - 2 * m_itemPad );
				x += w + m_itemPad;
			}
		}
	}
}

void PanelHorizListPanel::PaintBackground() { Panel::PaintBackground(); }
void PanelHorizListPanel::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	SetBorder( pScheme->GetBorder( "ButtonDepressedBorder" ) );
	SetBgColor( GetSchemeColor( "LabelBgColor", GetSchemeColor( "WindowDisabledBgColor", pScheme ), pScheme ) );
	_hbar->GetButton( 0 )->SetArmedSound( "sound/UI/buttonrollover.wav" );
	_hbar->GetButton( 0 )->SetDepressedSound( "sound/UI/buttonclick.wav" );
	_hbar->GetButton( 0 )->SetReleasedSound( "sound/UI/buttonclickrelease.wav" );
	_hbar->GetButton( 1 )->SetArmedSound( "sound/UI/buttonrollover.wav" );
	_hbar->GetButton( 1 )->SetDepressedSound( "sound/UI/buttonclick.wav" );
	_hbar->GetButton( 1 )->SetReleasedSound( "sound/UI/buttonclickrelease.wav" );
	_hbar->SetBorder( pScheme->GetBorder( "BrowserBorder" ) );
}
void PanelHorizListPanel::OnSliderMoved( int position ) { InvalidateLayout( false, false ); Repaint(); }
void PanelHorizListPanel::GetSliderRange( int &low, int &high ) { _hbar->GetRange( low, high ); }
int PanelHorizListPanel::GetSliderPosition() { return _hbar->GetValue(); }
void PanelHorizListPanel::SetSliderPosition( int position ) { _hbar->SetValue( position ); }

PanelMap_t *PanelHorizListPanel::GetPanelMap() { return &m_PanelMap; }
