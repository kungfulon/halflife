#include <algorithm>
#include "buypreset_listbox.h"
#include "vgui_controls/ScrollBar.h"
#include "vgui_controls/EditablePanel.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"

using namespace vgui2;

BuyPresetListBox::BuyPresetListBox( Panel *parent, const char *panelName ) : Panel( parent, panelName )
{
	m_visibleIndex = 0;
	m_lastSize = 0;
	SetBounds( 0, 0, 100, 100 );
	m_vbar = new ScrollBar( this, "PanelListPanelVScroll", true );
	m_vbar->SetBounds( 0, 0, 20, 20 );
	m_vbar->SetVisible( false );
	m_vbar->AddActionSignalTarget( this );
	m_pPanelEmbedded = new EditablePanel( this, "PanelListEmbedded" );
	m_pPanelEmbedded->SetBounds( 0, 0, 20, 20 );
	m_pPanelEmbedded->SetPaintBackgroundEnabled( false );
	m_pPanelEmbedded->SetPaintBorderEnabled( false );
	if ( IsProportional() )
	{
		int width, height, sw, sh;
		surface()->GetProportionalBase( width, height );
		surface()->GetScreenSize( sw, sh );
		m_iScrollbarSize = (int)(float)( SCROLLBAR_SIZE * ( (float)sw / (float)width ) );
		m_iDefaultHeight = (int)(float)( DEFAULT_HEIGHT * ( (float)sw / (float)width ) );
		m_iPanelBuffer = (int)(float)( PANELBUFFER * ( (float)sw / (float)width ) );
	}
	else
	{
		m_iScrollbarSize = SCROLLBAR_SIZE;
		m_iDefaultHeight = DEFAULT_HEIGHT;
		m_iPanelBuffer = PANELBUFFER;
	}
}

BuyPresetListBox::~BuyPresetListBox() { DeleteAllItems(); }

void BuyPresetListBox::OnCommand( const char *command )
{
	GetParent()->OnCommand( command );
}

void BuyPresetListBox::OnMouseWheeled( int delta )
{
	int scale = 3;
	if ( m_items.size() )
	{
		Panel *panel = m_items[0].panel;
		if ( panel )
			scale = panel->GetTall() + m_iPanelBuffer;
	}

	int val = m_vbar->GetValue();
	m_vbar->SetValue( val - delta * scale );
}

int BuyPresetListBox::computeVPixelsNeeded()
{
	int pixels = 0;
	int i;
	for ( i = 0; i < m_items.size(); ++i )
	{
		Panel *panel = m_items[i].panel;
		if ( !panel )
			continue;

		int w, h;
		panel->GetSize( w, h );
		pixels += m_iPanelBuffer;
		pixels += h;
	}
	return pixels + m_iPanelBuffer;
}

int BuyPresetListBox::AddItem( Panel *panel, void *userData )
{
	DataItem item = { panel, userData };
	panel->SetParent( m_pPanelEmbedded );
	m_items.push_back( item );
	InvalidateLayout( false, false );
	return m_items.size();
}

void BuyPresetListBox::SwapItems( int index1, int index2 )
{
	if ( index1 < 0 || index2 < 0 || index1 >= m_items.size() || index2 >= m_items.size() )
		return;

	DataItem temp = m_items[index1];
	m_items[index1] = m_items[index2];
	m_items[index2] = temp;
	InvalidateLayout( false, false );
}

int BuyPresetListBox::GetItemCount() const
{
	return m_items.size();
}

Panel *BuyPresetListBox::GetItemPanel( int index ) const
{
	if ( index < 0 || index >= m_items.size() )
		return NULL;

	return m_items[index].panel;
}

void *BuyPresetListBox::GetItemUserData( int index )
{
	if ( index < 0 || index >= m_items.size() )
		return NULL;

	return m_items[index].userData;
}

void BuyPresetListBox::SetItemUserData( int index, void *userData )
{
	if ( index < 0 || index >= m_items.size() )
		return;

	m_items[index].userData = userData;
}

void BuyPresetListBox::RemoveItem( int index )
{
	if ( index < 0 || index >= m_items.size() )
		return;

	DataItem item = m_items[index];
	if ( item.panel )
		item.panel->MarkForDeletion();
	if ( item.userData )
		::operator delete( item.userData );
	m_items.erase( m_items.begin() + index );
	InvalidateLayout( false, false );
}

void BuyPresetListBox::DeleteAllItems()
{
	while ( !m_items.empty() )
		RemoveItem( 0 );

	m_vbar->SetValue( 0 );
	InvalidateLayout( false, false );
}

void BuyPresetListBox::OnSizeChanged( int wide, int tall )
{
	Panel::OnSizeChanged( wide, tall );
	InvalidateLayout( false, false );
}

void BuyPresetListBox::PerformLayout()
{
	int wide, tall;
	GetSize( wide, tall );

	int vpixels = computeVPixelsNeeded();
	int visibleIndex = m_visibleIndex;

	m_vbar->SetVisible( true );
	m_vbar->SetEnabled( false );
	m_vbar->SetRange( 0, std::max( 0, vpixels - tall + m_iDefaultHeight ) );
	m_vbar->SetRangeWindow( m_iDefaultHeight );
	m_vbar->SetButtonPressedScrollValue( m_iDefaultHeight );
	m_vbar->SetPos( wide - m_iScrollbarSize, 1 );
	m_vbar->SetSize( m_iScrollbarSize, tall - 2 );
	m_visibleIndex = visibleIndex;

	int top = std::max( 0, m_vbar->GetValue() );
	m_pPanelEmbedded->SetPos( 1, -top );
	m_pPanelEmbedded->SetSize( wide - m_iScrollbarSize - 2, vpixels );

	int sliderPos = m_vbar->GetValue();
	int y = 0;
	int h;
	int totalh = 0;
	int i;
	for ( i = 0; i < m_items.size(); ++i )
	{
		y += m_iPanelBuffer;
		DataItem item = m_items[i];
		h = item.panel->GetTall();
		totalh += h;
		item.panel->SetBounds( 8, y, wide - m_iScrollbarSize - 16, h );
		item.panel->InvalidateLayout( false, false );
		y += h;
	}

	if ( m_visibleIndex >= 0 && m_visibleIndex < m_items.size() )
	{
		int vpos;
		int wide, tall;
		GetSize( wide, tall );
		int vtop, vbottom;
		m_vbar->GetRange( vtop, vbottom );

		int top = std::max( 0, m_vbar->GetValue() );
		int bottom = top + tall - 2;
		int sliderPos = m_vbar->GetValue();
		int itemTop, itemLeft, itemBottom, itemRight;
		m_items[m_visibleIndex].panel->GetBounds( itemLeft, itemTop, itemRight, itemBottom );
		itemBottom += itemTop;
		itemRight += itemLeft;
		if ( itemTop < top )
		{
			vpos = itemTop - top;
			m_vbar->SetValue( vpos );
			OnSliderMoved( vpos );
		}
		else if ( itemBottom > bottom )
		{
			vpos = itemBottom - bottom;
			m_vbar->SetValue( vpos );
			OnSliderMoved( vpos );
		}
	}
	if ( m_lastSize == vpixels )
		m_visibleIndex = -1;
	m_lastSize = vpixels;
}

void BuyPresetListBox::MakeItemVisible( int index )
{
	m_visibleIndex = index;
	m_lastSize = 0;
}

void BuyPresetListBox::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	SetBgColor( GetSchemeColor( "LabelBgColor", GetSchemeColor( "WindowDisabledBgColor", pScheme ), pScheme ) );
	SetBorder( pScheme->GetBorder( "BrowserBorder" ) );
	m_vbar->SetBorder( pScheme->GetBorder( "BrowserBorder" ) );
	PerformLayout();
}

void BuyPresetListBox::OnSliderMoved( int position )
{
	InvalidateLayout( false, false );
	Repaint();
}

void BuyPresetListBox::MoveScrollBarToTop()
{
	m_vbar->SetValue( 0 );
	OnSliderMoved( 0 );
}
