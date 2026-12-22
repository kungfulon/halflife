#include "vgui_controls/PanelListPanel.h"
#include "vgui_controls/ScrollBar.h"
#include "vgui_controls/EditablePanel.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"

using namespace vgui2;

PanelListPanel::PanelListPanel( Panel *parent, const char *panelName ) : Panel( parent, panelName ), m_DataItems( 0, 0 )
{
	SetBounds( 0, 0, 100, 100 );
	m_vbar = new ScrollBar( this, "PanelListPanelVScroll", true );
	m_vbar->SetBounds( 0, 0, 20, 20 );
	m_vbar->SetVisible( false );
	m_vbar->AddActionSignalTarget( this );
	m_pPanelEmbedded = new EditablePanel( this, "PanelListEmbedded" );
	m_pPanelEmbedded->SetBounds( 0, 0, 20, 20 );
	m_pPanelEmbedded->SetPaintBackgroundEnabled( false );
	m_pPanelEmbedded->SetPaintBorderEnabled( false );
	m_iFirstColumnWidth = 100;
	if ( IsProportional() )
	{
		int width, height, sw, sh;
		GetProportionalBase( width, height );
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

PanelListPanel::~PanelListPanel() { DeleteAllItems(); }

int PanelListPanel::computeVPixelsNeeded()
{
	int pixels = 0;
	int i;
	for ( i = 0; i < m_SortedItems.Count(); ++i )
	{
		Panel *panel = m_DataItems[m_SortedItems[i]]->panel;
		if ( !panel )
			continue;
		int w, h;
		panel->GetSize( w, h );
		pixels += m_iPanelBuffer;
		pixels += h;
	}
	return pixels + m_iPanelBuffer;
}

Panel *PanelListPanel::GetCellRenderer( int row )
{
	if ( !m_SortedItems.IsValidIndex( row ) ) return NULL;
	Panel *panel = m_DataItems[m_SortedItems[row]]->panel;
	return panel;
}

int PanelListPanel::AddItem( Panel *labelPanel, Panel *panel )
{
	DATAITEM *newitem = new DATAITEM;
	newitem->labelPanel = labelPanel;
	newitem->panel = panel;
	labelPanel->SetParent( m_pPanelEmbedded );
	panel->SetParent( m_pPanelEmbedded );
	int itemID = m_DataItems.AddToTail( newitem );
	m_SortedItems.AddToTail( itemID );
	InvalidateLayout( false, false );
	return itemID;
}

int PanelListPanel::GetItemCount() { return m_DataItems.Count(); }

Panel *PanelListPanel::GetItemLabel( int itemID )
{
	return m_DataItems.IsValidIndex( itemID ) ? m_DataItems[itemID]->labelPanel : NULL;
}

Panel *PanelListPanel::GetItemPanel( int itemID )
{
	return m_DataItems.IsValidIndex( itemID ) ? m_DataItems[itemID]->panel : NULL;
}

void PanelListPanel::RemoveItem( int itemID )
{
	if ( !m_DataItems.IsValidIndex( itemID ) ) return;
	DATAITEM *item = m_DataItems[itemID];
	if ( item->panel ) item->panel->MarkForDeletion();
	if ( item->labelPanel ) item->labelPanel->MarkForDeletion();
	delete item;
	m_DataItems.Remove( itemID );
	m_SortedItems.FindAndRemove( itemID );
	InvalidateLayout( false, false );
}

void PanelListPanel::DeleteAllItems()
{
	for ( int i = m_DataItems.Head(); i != m_DataItems.InvalidIndex(); i = m_DataItems.Next( i ) )
	{
		if ( m_DataItems[i] )
		{
			if ( m_DataItems[i]->panel ) delete m_DataItems[i]->panel;
			delete m_DataItems[i];
		}
	}
	m_DataItems.RemoveAll();
	m_SortedItems.RemoveAll();
	InvalidateLayout( false, false );
}

void PanelListPanel::RemoveAll()
{
	m_DataItems.RemoveAll();
	m_SortedItems.RemoveAll();
	m_vbar->SetValue( 0 );
	InvalidateLayout( false, false );
}

void PanelListPanel::OnSizeChanged( int wide, int tall ) { Panel::OnSizeChanged( wide, tall ); InvalidateLayout( false, false ); }

void PanelListPanel::PerformLayout()
{
	int wide, tall;
	GetSize( wide, tall );
	int vpixels = computeVPixelsNeeded();
	m_vbar->SetVisible( true );
	m_vbar->SetEnabled( false );
	m_vbar->SetRange( 0, ( vpixels - tall ) + m_iDefaultHeight );
	m_vbar->SetRangeWindow( m_iDefaultHeight );
	m_vbar->SetButtonPressedScrollValue( m_iDefaultHeight );
	m_vbar->SetPos( wide - m_iScrollbarSize, 1 );
	m_vbar->SetSize( m_iScrollbarSize, tall - 2 );
	int top = m_vbar->GetValue();
	m_pPanelEmbedded->SetPos( 1, -top );
	m_pPanelEmbedded->SetSize( wide - m_iScrollbarSize - 2, vpixels );
	int sliderPos = m_vbar->GetValue();
	int y = 0;
	int h;
	int totalh = 0;
	int i;
	for ( i = 0; i < m_SortedItems.Count(); ++i )
	{
		y += m_iPanelBuffer;
		DATAITEM *item = m_DataItems[m_SortedItems[i]];
		h = item->panel->GetTall();
		totalh += h;
		if ( totalh >= sliderPos )
		{
			item->labelPanel->SetBounds( 8, y, m_iFirstColumnWidth, h );
			item->panel->SetBounds( m_iFirstColumnWidth + ( m_iPanelBuffer + 8 ), y,
				wide - m_iFirstColumnWidth - m_iScrollbarSize - 10, h );
		}
		y += h;
	}
}
void PanelListPanel::PaintBackground() { Panel::PaintBackground(); }
void PanelListPanel::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	SetBorder( pScheme->GetBorder( "ButtonDepressedBorder" ) );
	SetBgColor( GetSchemeColor( "LabelBgColor", GetSchemeColor( "WindowDisabledBgColor", pScheme ), pScheme ) );
}
void PanelListPanel::OnSliderMoved( int position ) { InvalidateLayout( false, false ); Repaint(); }
void PanelListPanel::MoveScrollBarToTop() { m_vbar->SetValue( 0 ); }
void PanelListPanel::SetFirstColumnWidth( int width ) { m_iFirstColumnWidth = width; }

int PanelListPanel::GetFirstColumnWidth() { return m_iFirstColumnWidth; }
