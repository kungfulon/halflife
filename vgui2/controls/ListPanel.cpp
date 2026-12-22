#define VGUI_PANEL_DEFER_MESSAGE_MAP_BODY
#define VGUI_LIST_PANEL_DEFER_INLINE_BODIES
#include "vgui_controls/ListPanel.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/ScrollBar.h"
#include "vgui_controls/ImagePanel.h"
#include "vgui_controls/ImageList.h"
#include "vgui_controls/TextImage.h"
#include "vgui_controls/Tooltip.h"
#include "vgui_controls/Menu.h"
#include "vgui_controls/Controls.h"
#include "vgui/IInput.h"
#include "vgui/IVGui.h"
#include "vgui/IPanel.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/Cursor.h"
#include "vgui/KeyValues.h"
#include <stdlib.h>
#include <stdio.h>
#include <strings.h>
#include <wchar.h>

#undef VGUI_PANEL_DEFER_MESSAGE_MAP_BODY
#include "vgui_controls/PanelMessageMapInline.h"

using namespace vgui2;

__attribute__((no_reorder)) const char *ListPanel::GetPanelClassName();
__attribute__((no_reorder)) PanelMessageMap *Button::GetMessageMap();
__attribute__((no_reorder)) PanelMessageMap *Panel::GetMessageMap();
__attribute__((no_reorder)) PanelMessageMap *ListPanel::GetMessageMap();
__attribute__((no_reorder)) void ListPanel::RemoveAll();

class ColumnButton : public Button
{
public:
	inline virtual ~ColumnButton();
	ColumnButton( Panel *parent, const char *panelName, const char *text )
		: Button( parent, panelName, text ) {}
	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		Button::ApplySchemeSettings( pScheme );
		SetContentAlignment( Label::a_west );
		SetFont( pScheme->GetFontEx( "DefaultSmall", IsProportional(), IsHDProportional() ) );
	}
	inline virtual void OnMousePressed( MouseCode code );
	void OpenColumnChoiceMenu()
	{
		CallParentFunction( new KeyValues( "OpenColumnChoiceMenu" ) );
	}
};

class Dragger : public Panel
{
public:
	inline virtual ~Dragger();
	Dragger( int dragger )
	{
		m_iDragger = dragger;
		SetPaintBackgroundEnabled( false );
		SetPaintEnabled( false );
		SetPaintBorderEnabled( false );
		SetCursor( dc_sizewe );
		m_bDragging = false;
		m_bMovable = true;
		m_iDragPos = 0;
	}
	inline virtual void OnMousePressed( MouseCode code );
	__attribute__((no_reorder)) inline virtual void OnMouseDoublePressed( MouseCode code );
	__attribute__((no_reorder)) inline virtual void OnMouseReleased( MouseCode code );
	virtual void OnCursorMoved( int x, int y )
	{
		if ( m_bDragging )
		{
			input()->GetCursorPos( x, y );
			KeyValues *msg = new KeyValues( "ColumnResized" );
			msg->SetInt( "column", m_iDragger );
			msg->SetInt( "delta", x - m_iDragPos );
			m_iDragPos = x;
			if ( GetVParent() ) ivgui()->PostMessage( GetVParent(), msg, GetVPanel(), 0.0f );
		}
	}
	virtual void SetMovable( bool state )
	{
		m_bMovable = state;
		if ( IsVisible() )
		{
			if ( state ) SetCursor( dc_sizewe );
			else SetCursor( dc_arrow );
		}
	}

private:
	int m_iDragger;
	bool m_bDragging;
	int m_iDragPos;
	bool m_bMovable;
};

__attribute__((no_reorder)) void Dragger::SetMovable( bool state );

namespace vgui2
{
class FastSortListPanelItem : public ListPanelItem
{
public:
	CUtlVector<int> m_SortedTreeIndexes;
	bool visible;
	int primarySortIndexValue;
	int secondarySortIndexValue;
};
}

static ListPanel *s_pCurrentSortingListPanel = NULL;
static const char *s_pCurrentSortingColumn = NULL;
static bool s_currentSortingColumnTypeIsText = false;
static SortFunc *s_pSortFunc = NULL;
static bool s_bSortAscending = true;
static SortFunc *s_pSortFuncSecondary = NULL;
static bool s_bSortAscendingSecondary = true;
static int s_iDuplicateIndex = 1;

static int AscendingSortFunc( const void *elem1, const void *elem2 );

static int DefaultSortFunc( ListPanel *pPanel, const ListPanelItem &item1, const ListPanelItem &item2 );

static int FastSortFunc( ListPanel *pPanel, const ListPanelItem &item1, const ListPanelItem &item2 );

__attribute__((no_reorder)) bool ListPanel::RBTreeLessFunc( IndexItem_t &item1, IndexItem_t &item2 )
{
	int result = s_pSortFunc( s_pCurrentSortingListPanel, *item1.dataItem, *item2.dataItem );
	if ( !result )
	{
		if ( !item1.duplicateIndex )
		{
			if ( !item2.duplicateIndex ) item2.duplicateIndex = s_iDuplicateIndex++;
			item1.duplicateIndex = item2.duplicateIndex;
		}
		else item2.duplicateIndex = item1.duplicateIndex;
	}
	return result > 0;
}

__attribute__((no_reorder)) void ListPanel::SetColumnHeaderHeight( int height ) { m_iHeaderHeight = height; }

__attribute__((no_reorder)) void ListPanel::SetColumnHeaderText( int col, const char *text ) { m_ColumnsData[m_CurrentColumns[col]].m_pHeader->SetText( text ); }

ListPanel::ListPanel( Panel *parent, const char *panelName )
	: Panel( parent, panelName ), m_ColumnsData( 0, 0 ), m_DataItems( 0, 0 )
{
	m_iHeaderHeight = GetProportionalScaledValue( 20 );
	m_iRowHeight = GetProportionalScaledValue( 20 );
	m_bCanSelectIndividualCells = false;
	m_iSelectedColumn = -1;
	m_bAllowUserAddDeleteColumns = false;

	m_hbar = new ScrollBar( this, "HorizScrollBar", false );
	m_hbar->AddActionSignalTarget( this );
	m_hbar->SetVisible( false );
	m_vbar = new ScrollBar( this, "VertScrollBar", true );
	m_vbar->SetVisible( false );
	m_vbar->AddActionSignalTarget( this );

	m_pLabel = new Label( this, NULL, "" );
	m_pLabel->SetVisible( false );
	m_pLabel->SetPaintBackgroundEnabled( false );
	m_pLabel->SetContentAlignment( Label::a_west );
	m_pLabel->SetProportionalScaleImages( false );
	m_pTextImage = new TextImage( "" );
	m_pImagePanel = new ImagePanel( NULL, "ListImage" );
	m_pImagePanel->SetAutoDelete( false );

	m_iSortColumn = -1;
	m_iSortColumnSecondary = -1;
	m_bSortAscending = true;
	m_bSortAscendingSecondary = true;
	m_lastBarWidth = 0;
	m_iColumnDraggerMoved = -1;
	m_bNeedsSort = false;
	m_LastItemSelected = -1;
	m_pImageList = NULL;
	m_bDeleteImageListWhenDone = false;
	m_pEmptyListText = new TextImage( "" );
}

void ListPanel::AddColumnHeader( int index, const char *columnName, const char *columnText,
	int width, int minWidth, int maxWidth, int columnFlags )
{
	unsigned char columnDataIndex = m_ColumnsData.AddToTail();
	m_ColumnsHistory.AddToTail( columnDataIndex );
	m_CurrentColumns.InsertBefore( index, columnDataIndex );
	column_t &column = m_ColumnsData[columnDataIndex];
	Button *pButton = SETUP_PANEL( new ColumnButton( this, columnName, columnText ) );
	pButton->SetSize( width, GetProportionalScaledValue( 24 ) );
	pButton->AddActionSignalTarget( this );
	pButton->SetContentAlignment( Label::a_west );
	pButton->SetTextInset( GetProportionalScaledValue( 5 ), 0 );
	column.m_pHeader = pButton;
	column.m_bHidden = false;
	column.m_iMinWidth = minWidth;
	column.m_iMaxWidth = maxWidth;
	column.m_bResizesWithWindow = ( columnFlags & COLUMN_RESIZEWITHWINDOW ) != 0;
	column.m_bTypeIsText = ( columnFlags & COLUMN_IMAGE ) == 0;
	column.m_bUnhidable = ( columnFlags & COLUMN_UNHIDABLE ) != 0;
	Dragger *dragger = new Dragger( index );
	dragger->SetParent( this );
	dragger->AddActionSignalTarget( this );
	dragger->MoveToFront();
	if ( minWidth == maxWidth || ( columnFlags & COLUMN_FIXEDSIZE ) ) dragger->SetMovable( false );
	column.m_pResizer = dragger;
	column.m_pSortFunc = NULL;
	m_ColumnsData[columnDataIndex].m_SortedTree.SetLessFunc( (IndexRBTree_t::LessFunc_t)RBTreeLessFunc );
	ResetColumnHeaderCommands();
	ResortColumnRBTree( index );
	m_vbar->MoveToFront();
	SetColumnVisible( index, ( columnFlags & COLUMN_HIDDEN ) == 0 );
	InvalidateLayout( false, false );
}

void ListPanel::ResortColumnRBTree( int col )
{
	unsigned char dataColumnIndex = m_CurrentColumns[col];
	int columnHistoryIndex = m_ColumnsHistory.Find( dataColumnIndex );
	column_t &column = m_ColumnsData[dataColumnIndex];
	IndexRBTree_t &rbtree = column.m_SortedTree;
	rbtree.RemoveAll();
	s_pCurrentSortingListPanel = this;
	s_currentSortingColumnTypeIsText = column.m_bTypeIsText;
	s_bSortAscending = true;
	SortFunc *sortFunc = column.m_pSortFunc;
	s_pSortFunc = sortFunc ? sortFunc : DefaultSortFunc;
	s_pSortFuncSecondary = NULL;
	for ( int i = m_DataItems.Head(); i != m_DataItems.InvalidIndex(); i = m_DataItems.Next( i ) )
	{
		IndexItem_t item;
		item.dataItem = m_DataItems[i];
		item.duplicateIndex = 0;
		FastSortListPanelItem *dataItem = (FastSortListPanelItem *)m_DataItems[i];
		if ( dataItem->m_SortedTreeIndexes.Count() == m_ColumnsHistory.Count() - 1 && columnHistoryIndex == m_ColumnsHistory.Count() - 1 )
			dataItem->m_SortedTreeIndexes.AddToTail();
		dataItem->m_SortedTreeIndexes[columnHistoryIndex] = rbtree.Insert( item );
	}
}

void ListPanel::ResetColumnHeaderCommands()
{
	for ( int i = 0; i < m_CurrentColumns.Count(); ++i )
	{
		Button *pButton = m_ColumnsData[m_CurrentColumns[i]].m_pHeader;
		pButton->SetCommand( new KeyValues( "SetSortColumn", "column", i ) );
	}
}

__attribute__((no_reorder)) void ListPanel::SetColumnHeaderText( int col, wchar_t *text ) { m_ColumnsData[m_CurrentColumns[col]].m_pHeader->SetText( text ); }

__attribute__((no_reorder)) void ListPanel::SetColumnVisible( int col, bool visible )
{
	column_t &column = m_ColumnsData[m_CurrentColumns[col]];
	bool bHidden = !visible;
	if ( column.m_bHidden != bHidden && !column.m_bUnhidable )
	{
		column.m_bHidden = bHidden;
		if ( bHidden )
		{
			column.m_pHeader->SetVisible( false );
			column.m_pResizer->SetVisible( false );
		}
		else
		{
			column.m_pHeader->SetVisible( true );
			column.m_pResizer->SetVisible( true );
		}
		InvalidateLayout( false, false );
	}
}

__attribute__((no_reorder)) int ListPanel::GetItemCount() { return m_VisibleItems.Count(); }

__attribute__((no_reorder)) int ListPanel::GetItemCurrentRow( int itemID ) { return m_VisibleItems.Find( itemID ); }

__attribute__((no_reorder)) int ListPanel::GetItemIDFromRow( int currentRow ) { return m_VisibleItems.IsValidIndex( currentRow ) ? m_VisibleItems[currentRow] : -1; }

__attribute__((no_reorder)) int ListPanel::InvalidItemID() const { return m_DataItems.InvalidIndex(); }

__attribute__((no_reorder)) void ListPanel::RereadAllItems() { InvalidateLayout( false, false ); }

__attribute__((no_reorder)) int ListPanel::GetSelectedItemsCount() { return m_SelectedItems.Count(); }

__attribute__((no_reorder)) int ListPanel::GetSelectedItem( int selectionIndex ) { return m_SelectedItems.IsValidIndex( selectionIndex ) ? m_SelectedItems[selectionIndex] : -1; }

__attribute__((no_reorder)) int ListPanel::GetSelectedColumn() { return m_iSelectedColumn; }

__attribute__((no_reorder)) void ListPanel::ClearSelectedItems() { m_SelectedItems.RemoveAll(); }

__attribute__((no_reorder)) void ListPanel::OnMouseWheeled( int delta )
{
	int val = m_vbar->GetValue();
	m_vbar->SetValue( val - 3 * delta );
}

__attribute__((no_reorder)) void ListPanel::SetSortColumn( int column ) { m_iSortColumn = column; }

__attribute__((no_reorder)) void ListPanel::OnSliderMoved()
{
	InvalidateLayout( false, false );
	Repaint();
}

__attribute__((no_reorder)) void ListPanel::SetSelectIndividualCells( bool state ) { m_bCanSelectIndividualCells = state; }

__attribute__((no_reorder)) void ListPanel::SetEmptyListText( const char *text )
{
	m_pEmptyListText->SetText( text );
	Repaint();
}

__attribute__((no_reorder)) void ListPanel::SetEmptyListText( const wchar_t *text )
{
	m_pEmptyListText->SetText( text );
	Repaint();
}

__attribute__((no_reorder)) bool ListPanel::HasUserConfigSettings() { return true; }

__attribute__((no_reorder)) void ListPanel::SetAllowUserModificationOfColumns( bool allowed ) { m_bAllowUserAddDeleteColumns = allowed; }

__attribute__((no_reorder)) int ListPanel::FirstItem() const { return m_DataItems.Head(); }

__attribute__((no_reorder)) int ListPanel::NextItem( int iItem ) const { return m_DataItems.Next( iItem ); }

__attribute__((no_reorder)) int ListPanel::GetNumColumnHeaders() const { return m_CurrentColumns.Count(); }

__attribute__((no_reorder)) inline Dragger::~Dragger() = default;

__attribute__((no_reorder)) void ListPanel::SetImageList( ImageList *imageList, bool deleteImageListWhenDone )
{
	if ( m_pImageList && m_bDeleteImageListWhenDone ) delete m_pImageList;
	m_bDeleteImageListWhenDone = deleteImageListWhenDone;
	m_pImageList = imageList;
}

__attribute__((no_reorder)) void ListPanel::PaintBackground() { Panel::PaintBackground(); }

__attribute__((no_reorder)) inline ColumnButton::~ColumnButton() = default;

#undef VGUI_LIST_PANEL_DEFER_INLINE_BODIES
#include "vgui_controls/ListPanelMessageMapInline.h"

__attribute__((no_reorder)) void ListPanel::OnSizeChanged( int wide, int tall )
{
	Panel::OnSizeChanged( wide, tall );
	InvalidateLayout( false, false );
	Repaint();
}

inline void Dragger::OnMouseDoublePressed( MouseCode code )
{
	if ( m_bMovable )
		PostMessage( GetParent(), new KeyValues( "ResizeColumnToContents", "column", m_iDragger ), 0.0f );
}

__attribute__((no_reorder)) int ListPanel::FindColumn( const char *columnName )
{
	for ( int i = 0; i < m_CurrentColumns.Count(); ++i )
		if ( !strcasecmp( columnName, m_ColumnsData[m_CurrentColumns[i]].m_pHeader->GetName() ) ) return i;
	return -1;
}

__attribute__((no_reorder)) int ListPanel::GetItem( const char *itemName )
{
	for ( int i = m_DataItems.Head(); i != m_DataItems.InvalidIndex(); i = m_DataItems.Next( i ) )
		if ( !strcasecmp( m_DataItems[i]->kv->GetName(), itemName ) ) return i;
	return m_DataItems.InvalidIndex();
}

__attribute__((no_reorder)) void ListPanel::SetColumnHeaderImage( int column, int imageListIndex )
{
	m_ColumnsData[m_CurrentColumns[column]].m_pHeader->SetTextImageIndex( -1 );
	m_ColumnsData[m_CurrentColumns[column]].m_pHeader->SetImageAtIndex( 0, m_pImageList->GetImage( imageListIndex ), 0 );
}

__attribute__((no_reorder)) void ListPanel::SetColumnHeaderTooltip( int column, const char *tooltipText )
{
	m_ColumnsData[m_CurrentColumns[column]].m_pHeader->GetTooltip()->SetText( tooltipText );
	m_ColumnsData[m_CurrentColumns[column]].m_pHeader->GetTooltip()->SetTooltipFormatToSingleLine();
	m_ColumnsData[m_CurrentColumns[column]].m_pHeader->GetTooltip()->SetTooltipDelay( 0 );
}

__attribute__((no_reorder)) void ListPanel::OnColumnResized( int col, int delta )
{
	m_iColumnDraggerMoved = col;
	column_t &column = m_ColumnsData[m_CurrentColumns[col]];
	Panel *header = column.m_pHeader;
	int wide, tall;
	header->GetSize( wide, tall );
	wide += delta;
	if ( wide < column.m_iMinWidth ) wide = column.m_iMinWidth;
	if ( wide > column.m_iMaxWidth ) wide = column.m_iMaxWidth;
	int panelWide, panelTall;
	GetSize( panelWide, panelTall );
	int x, y;
	header->GetPos( x, y );
	int restColumnsMinWidth = 0;
	for ( int i = col + 1; i < m_CurrentColumns.Count(); ++i )
	{
		column_t &nextCol = m_ColumnsData[m_CurrentColumns[i]];
		restColumnsMinWidth += nextCol.m_iMinWidth;
	}
	panelWide -= x + restColumnsMinWidth + GetProportionalScaledValue( 20 );
	if ( panelWide < wide ) wide = panelWide;
	header->SetSize( wide, tall );
	header->InvalidateLayout( false, false );
	InvalidateLayout( false, false );
	Repaint();
}

__attribute__((no_reorder)) void ListPanel::OnMousePressed( MouseCode code )
{
	if ( code == MOUSE_LEFT || code == MOUSE_RIGHT )
	{
		// Get the cell in screen coordinates before changing the selection.
		int x, y, row, column;
		input()->GetCursorPos( x, y );
		GetCellAtPos( x, y, row, column );

		if ( m_LastItemSelected < 0 && m_VisibleItems.Count() > 0 && row < m_VisibleItems.Count() )
		{
			// Start the range at the first item.
			m_LastItemSelected = 0;
		}

		if ( m_LastItemSelected != -1 )
		{
			int itemID = -1;
			if ( m_VisibleItems.IsValidIndex( row ) )
			{
				itemID = m_VisibleItems[row];
			}
			if ( code == MOUSE_RIGHT && m_SelectedItems.HasElement( itemID ) )
			{
				// Preserve the existing selection for a right click.

			}
			else if ( row >= 0 && row < m_VisibleItems.Count() )
			{
				int iSelectedColumn = -1;

				// Only cell selection needs a column hit test.
				if ( m_bCanSelectIndividualCells )
				{

					ScreenToLocal( x, y );

					// Scan in display order. The first matching column wins at a shared edge.
					int i;
					for ( i = 0; i < m_CurrentColumns.Count(); ++i )
					{

						int cellX, cellY, w, t;
						GetCellBounds( row, i, cellX, cellY, w, t );
						if ( x >= cellX && x <= cellX + w )
						{
							iSelectedColumn = i;
							break;
						}
					}
				}

				// Shift takes precedence when both modifiers are down.
				if ( input()->IsKeyDown( KEY_LSHIFT ) || input()->IsKeyDown( KEY_RSHIFT ) )
				{

					if ( m_bCanSelectIndividualCells )
					{
						if ( !m_SelectedItems.HasElement( itemID ) )
						{
							ClearSelectedItems();
							AddSelectedItem( itemID );
							m_LastItemSelected = itemID;
						}
					}
					else
					{

						int lastSelectedRow = m_VisibleItems.Find( m_LastItemSelected );
						int startRow, endRow;
						if ( row < lastSelectedRow )
						{
							startRow = row;
							endRow = lastSelectedRow;
						}
						else
						{
							startRow = lastSelectedRow;
							endRow = row;
						}

						// Control preserves the existing selection while extending the range.

						if ( !input()->IsKeyDown( KEY_LCONTROL ) && !input()->IsKeyDown( KEY_RCONTROL ) )
						{
							ClearSelectedItems();
						}

						// Keep the endpoints, but look up each item as we reach its row.
						for ( int i = startRow; i <= endRow; ++i )
						{

							int selectedItemID = m_VisibleItems[i];
							if ( !m_SelectedItems.HasElement( selectedItemID ) )
							{
								AddSelectedItem( selectedItemID );
							}
						}
					}
				}

				else if ( input()->IsKeyDown( KEY_LCONTROL ) || input()->IsKeyDown( KEY_RCONTROL ) )
				{

					if ( m_bCanSelectIndividualCells )
					{
						// Control toggles a selected cell only in the same column.
						if ( m_SelectedItems.HasElement( itemID ) )
						{

							if ( iSelectedColumn == m_iSelectedColumn )
							{
								ClearSelectedItems();
							}
						}
						else
						{

							ClearSelectedItems();
							AddSelectedItem( itemID );
						}
					}
					else
					{
						if ( m_SelectedItems.HasElement( itemID ) )
						{

							m_SelectedItems.FindAndRemove( itemID );
						}
						else
						{

							AddSelectedItem( itemID );
						}
					}

					m_LastItemSelected = itemID;
				}
				else
				{

					m_LastItemSelected = itemID;
					SetSingleSelectedItem( itemID );
				}

				// Apply the column after all selection changes have finished.
				if ( m_SelectedItems.Count() == 1 && m_bCanSelectIndividualCells )
				{
					m_iSelectedColumn = iSelectedColumn;
					SetSelectedCell( itemID, iSelectedColumn );
				}
				else
				{
					Repaint();
				}
			}
		}

		RequestFocus( 0 );
	}

	// RequestFocus can change the selection. Read it again for the menu.
	if ( code == MOUSE_RIGHT )
	{
		if ( m_SelectedItems.Count() > 0 )
		{
			PostActionSignal( new KeyValues( "OpenContextMenu", "itemID", m_SelectedItems[0] ) );
		}
		else
		{
			// A right click can request a menu with no selection.
			PostActionSignal( new KeyValues( "OpenContextMenu", "itemID", -1 ) );
		}
	}
}

__attribute__((no_reorder)) float ListPanel::GetRowsPerPage()
{
	float rowsperpage = (float)( GetTall() - m_iHeaderHeight ) / m_iRowHeight;
	return rowsperpage;
}

__attribute__((no_reorder)) void ListPanel::OpenColumnChoiceMenu()
{
	if ( !m_bAllowUserAddDeleteColumns ) return;
	Menu *menu = new Menu( this, "ContextMenu" );
	int x, y;
	input()->GetCursorPos( x, y );
	menu->SetPos( x, y );
	for ( int i = 0; i < m_CurrentColumns.Count(); ++i )
	{
		column_t &column = m_ColumnsData[m_CurrentColumns[i]];
		char name[128];
		column.m_pHeader->GetText( name, sizeof( name ) );
		int itemID = menu->AddCheckableMenuItem( name, new KeyValues( "ToggleColumnVisible", "col", m_CurrentColumns[i] ), this, NULL );
		menu->SetMenuItemChecked( itemID, !column.m_bHidden );
		if ( column.m_bUnhidable ) menu->SetItemEnabled( itemID, false );
	}
	menu->SetVisible( true );
}

__attribute__((no_reorder)) void ListPanel::ApplyUserConfigSettings( KeyValues *userConfig )
{
	for ( int i = 0; i < m_CurrentColumns.Count(); ++i )
	{
		char name[64];
		snprintf( name, sizeof( name ), "%d_hidden", i );
		int hidden = userConfig->GetInt( name, -1 );
		if ( hidden == 0 )
		{
			SetColumnVisible( i, true );
		}
		else if ( hidden == 1 )
		{
			SetColumnVisible( i, false );
		}
	}
}

__attribute__((no_reorder)) void ListPanel::GetUserConfigSettings( KeyValues *userConfig )
{
	for ( int i = 0; i < m_CurrentColumns.Count(); ++i )
	{
		column_t &column = m_ColumnsData[m_CurrentColumns[i]];
		char name[64];
		snprintf( name, sizeof( name ), "%d_hidden", i );
		userConfig->SetInt( name, column.m_bHidden );
	}
}

__attribute__((no_reorder)) static int FastSortFunc( ListPanel *pPanel, const ListPanelItem &item1, const ListPanelItem &item2 )
{
	const FastSortListPanelItem *p1 = (const FastSortListPanelItem *)&item1;
	const FastSortListPanelItem *p2 = (const FastSortListPanelItem *)&item2;
	if ( p1->primarySortIndexValue < p2->primarySortIndexValue ) return 1;
	if ( p1->primarySortIndexValue > p2->primarySortIndexValue ) return -1;
	if ( p1->secondarySortIndexValue < p2->secondarySortIndexValue ) return 1;
	if ( p1->secondarySortIndexValue > p2->secondarySortIndexValue ) return -1;
	return p1 < p2 ? 1 : -1;
}

__attribute__((no_reorder)) static int DefaultSortFunc( ListPanel *pPanel, const ListPanelItem &item1, const ListPanelItem &item2 )
{
	const ListPanelItem *p1 = &item1;
	const ListPanelItem *p2 = &item2;
	if ( !p1 || !p2 ) return 0;
	const char *col = s_pCurrentSortingColumn;
	if ( s_currentSortingColumnTypeIsText )
	{
		if ( p1->kv->FindKey( col, true )->GetDataType() == KeyValues::TYPE_INT )
		{
			int s1 = p1->kv->GetInt( col, 0 );
			int s2 = p2->kv->GetInt( col, 0 );
			return s1 < s2 ? -1 : s1 > s2 ? 1 : 0;
		}
		else
		{
			const char *s1 = p1->kv->GetString( col, "" );
			const char *s2 = p2->kv->GetString( col, "" );
			return strcasecmp( s1, s2 );
		}
	}
	else
	{
		const char *def = "";
		const ImagePanel *s1 = (const ImagePanel *)p1->kv->GetPtr( col, (void *)def );
		const ImagePanel *s2 = (const ImagePanel *)p2->kv->GetPtr( col, (void *)def );
		return s1 < s2 ? -1 : s1 > s2 ? 1 : 0;
	}
}

__attribute__((no_reorder)) void ListPanel::SetColumnSortable( int col, bool sortable )
{
	if ( sortable ) m_ColumnsData[m_CurrentColumns[col]].m_pHeader->SetCommand( new KeyValues( "SetSortColumn", "column", col ) );
	else m_ColumnsData[m_CurrentColumns[col]].m_pHeader->SetCommand( (const char *)NULL );
}

__attribute__((no_reorder)) void ListPanel::SetFont( HFont font )
{
	if ( font )
	{
		m_pTextImage->SetFont( font );
		m_iRowHeight = surface()->GetFontTall( font ) + 2;
	}
}

inline void Dragger::OnMouseReleased( MouseCode code )
{
	if ( m_bMovable )
	{
		input()->SetMouseCapture( 0 );
		m_bDragging = false;
	}
}

__attribute__((no_reorder)) void ListPanel::AddColumnHeader( int index, const char *columnName, const char *columnText,
	int width, int columnFlags )
{
	if ( ( columnFlags & ( COLUMN_FIXEDSIZE | COLUMN_RESIZEWITHWINDOW ) ) == COLUMN_FIXEDSIZE )
		AddColumnHeader( index, columnName, columnText, width, width, width, columnFlags );
	else
		AddColumnHeader( index, columnName, columnText, width,
			GetProportionalScaledValue( 20 ), GetProportionalScaledValue( 10000 ), columnFlags );
}

__attribute__((no_reorder)) bool ListPanel::GetColumnHeaderText( int index, char *pOut, int maxLen )
{
	if ( index < m_CurrentColumns.Count() )
	{
		m_ColumnsData[m_CurrentColumns[index]].m_pHeader->GetText( pOut, maxLen );
		return true;
	}
	return false;
}

__attribute__((no_reorder)) inline void Dragger::OnMousePressed( MouseCode code )
{
	if ( m_bMovable )
	{
		input()->SetMouseCapture( GetVPanel() );
		int x, y;
		input()->GetCursorPos( x, y );
		m_bDragging = true;
		m_iDragPos = x;
	}
}

__attribute__((no_reorder)) inline void ColumnButton::OnMousePressed( MouseCode code )
{
	if ( !IsEnabled() ) return;
	if ( code == MOUSE_RIGHT ) OpenColumnChoiceMenu();
	else if ( IsMouseClickEnabled( code ) && IsUseCaptureMouseEnabled() )
	{
		SetSelected( true );
		Repaint();
		input()->SetMouseCapture( GetVPanel() );
	}
}

__attribute__((no_reorder)) int ListPanel::GetItemIDFromUserData( unsigned int userData )
{
	for ( int itemID = m_DataItems.Head(); itemID != m_DataItems.InvalidIndex(); itemID = m_DataItems.Next( itemID ) )
		if ( m_DataItems[itemID]->userData == userData ) return itemID;
	return InvalidItemID();
}

__attribute__((no_reorder)) void ListPanel::ApplySchemeSettings( IScheme *pScheme )
{
	m_pLabel->InvalidateLayout( true, false );
	Panel::ApplySchemeSettings( pScheme );
	SetBgColor( GetSchemeColor( "WindowBgColor", pScheme ) );
	SetBorder( pScheme->GetBorder( "ButtonDepressedBorder" ) );
	m_pLabel->SetBgColor( GetSchemeColor( "Menu/ArmedBgColor", pScheme ) );
	SetBgColor( GetSchemeColor( "ListBgColor", GetSchemeColor( "WindowDisabledBgColor", pScheme ), pScheme ) );
	m_LabelFgColor = GetSchemeColor( "WindowFgColor", pScheme );
	m_SelectionFgColor = GetSchemeColor( "ListSelectionFgColor", m_LabelFgColor, pScheme );
	m_pEmptyListText->SetColor( GetSchemeColor( "LabelDimText", pScheme ) );
	SetFont( pScheme->GetFontEx( "Default", IsProportional(), IsHDProportional() ) );
	m_pEmptyListText->SetFont( pScheme->GetFontEx( "Default", IsProportional(), IsHDProportional() ) );
}

__attribute__((no_reorder)) bool ListPanel::IsValidItemID( int itemID ) { return m_DataItems.IsValidIndex( itemID ); }

__attribute__((no_reorder)) unsigned int ListPanel::GetItemUserData( int itemID ) { return m_DataItems.IsValidIndex( itemID ) ? m_DataItems[itemID]->userData : 0; }

__attribute__((no_reorder)) ListPanelItem *ListPanel::GetItemData( int itemID ) { return __builtin_expect( m_DataItems.IsValidIndex( itemID ), 0 ) ? m_DataItems[itemID] : NULL; }

__attribute__((no_reorder)) void ListPanel::SetItemDisabled( int itemID, bool state )
{
	if ( m_DataItems.IsValidIndex( itemID ) ) m_DataItems[itemID]->kv->SetInt( "disabled", state );
}

__attribute__((no_reorder)) KeyValues *ListPanel::GetItem( int itemID ) { return m_DataItems.IsValidIndex( itemID ) ? m_DataItems[itemID]->kv : NULL; }

__attribute__((no_reorder)) void ListPanel::SetUserData( int itemID, unsigned int userData )
{
	if ( m_DataItems.IsValidIndex( itemID ) ) m_DataItems[itemID]->userData = userData;
}

__attribute__((no_reorder)) void ListPanel::DeleteAllItems()
{
	for ( int i = 0; i < m_ColumnsHistory.Count(); ++i )
		m_ColumnsData[m_ColumnsHistory[i]].m_SortedTree.RemoveAll();
	for ( int index = m_DataItems.Head(); index != m_DataItems.InvalidIndex(); index = m_DataItems.Next( index ) )
	{
		if ( m_DataItems[index] )
		{
			if ( m_DataItems[index]->kv ) m_DataItems[index]->kv->deleteThis();
			delete m_DataItems[index];
		}
	}
	m_DataItems.RemoveAll();
	m_VisibleItems.RemoveAll();
	m_SelectedItems.RemoveAll();
	InvalidateLayout( false, false );
}

__attribute__((no_reorder)) int ListPanel::GetStartItem() { return GetRowsPerPage() < m_VisibleItems.Count() ? m_vbar->GetValue() : 0; }

__attribute__((no_reorder)) static int AscendingSortFunc( const void *elem1, const void *elem2 )
{
	int itemID1 = *(const int *)elem1;
	int itemID2 = *(const int *)elem2;
	ListPanelItem *p1 = s_pCurrentSortingListPanel->GetItemData( itemID1 );
	ListPanelItem *p2 = s_pCurrentSortingListPanel->GetItemData( itemID2 );
	int result = s_pSortFunc( s_pCurrentSortingListPanel, *p1, *p2 );
	if ( result )
	{
		if ( !s_bSortAscending ) result = -result;
	}
	else
	{
		result = s_pSortFuncSecondary( s_pCurrentSortingListPanel, *p1, *p2 );
		if ( !s_bSortAscendingSecondary ) result = -result;
		if ( !result ) result = p1 > p2 ? 1 : -1;
	}
	return result;
}

__attribute__((no_reorder)) IImage *ListPanel::GetCellImage( int itemID, int col )
{
	KeyValues *itemData;
	if ( __builtin_expect( !( itemData = GetItem( itemID ) ) || col < 0 || col >= m_CurrentColumns.Count(), 0 ) ) return NULL;
	const char *key = m_ColumnsData[m_CurrentColumns[col]].m_pHeader->GetName();
	if ( !key || !*key ) return NULL;
	if ( !m_pImageList ) return NULL;
	int imageIndex = itemData->GetInt( key, 0 );
	if ( m_pImageList->IsValidIndex( imageIndex ) && imageIndex > 0 )
		return m_pImageList->GetImage( imageIndex );
	return NULL;
}

__attribute__((no_reorder)) Panel *ListPanel::GetCellRenderer( int itemID, int col )
{
	column_t &column = m_ColumnsData[m_CurrentColumns[col]];
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	if ( column.m_bTypeIsText )
	{
		wchar_t tempText[256];
		GetCellText( itemID, col, tempText, 256 );
		m_pTextImage->SetText( tempText );
		int wide, tall;
		m_pTextImage->GetContentSize( wide, tall );
		Panel *header = column.m_pHeader;
		wide = header->GetWide();
		m_pTextImage->SetSize( wide - GetProportionalScaledValue( 5 ), tall );
		m_pLabel->SetImageAtIndex( 0, m_pTextImage, 3 );
		if ( m_SelectedItems.HasElement( itemID ) && ( !m_bCanSelectIndividualCells || col == m_iSelectedColumn ) )
		{
			VPANEL focus = input()->GetFocus();
			if ( HasFocus() || ( focus && ipanel()->HasParent( focus, GetVParent() ) ) )
				m_pLabel->SetBgColor( GetSchemeColor( "Menu/ArmedBgColor", pScheme ) );
			else m_pLabel->SetBgColor( GetSchemeColor( "SelectionBG2", pScheme ) );
			m_pTextImage->SetColor( m_SelectionFgColor );
			m_pLabel->SetPaintBackgroundEnabled( true );
		}
		else
		{
			m_pTextImage->SetColor( m_LabelFgColor );
			m_pLabel->SetPaintBackgroundEnabled( false );
		}
		m_pLabel->SetProportionalScaleImages( false );
		return m_pLabel;
	}
	else
	{
		if ( m_SelectedItems.HasElement( itemID ) && ( !m_bCanSelectIndividualCells || col == m_iSelectedColumn ) )
		{
			VPANEL focus = input()->GetFocus();
			if ( HasFocus() || ( focus && ipanel()->HasParent( focus, GetVParent() ) ) )
				m_pLabel->SetBgColor( GetSchemeColor( "Menu/ArmedBgColor", pScheme ) );
			else m_pLabel->SetBgColor( GetSchemeColor( "SelectionBG2", pScheme ) );
			m_pLabel->SetPaintBackgroundEnabled( true );
		}
		else m_pLabel->SetPaintBackgroundEnabled( false );
		IImage *pIImage = GetCellImage( itemID, col );
		m_pLabel->SetImageAtIndex( 0, pIImage, 0 );
		m_pLabel->SetProportionalScaleImages( true );
		return m_pLabel;
	}
}

__attribute__((no_reorder)) void ListPanel::AddSelectedItem( int itemID )
{
	if ( !m_DataItems.IsValidIndex( itemID ) ) return;
	m_SelectedItems.AddToTail( itemID );
	PostActionSignal( new KeyValues( "ItemSelected" ) );
	Repaint();
}

__attribute__((no_reorder)) void ListPanel::RemoveColumn( int col )
{
	unsigned char columnDataIndex = m_CurrentColumns[col];
	m_CurrentColumns.Remove( col );
	unsigned char i;
	for ( i = 0; i < m_ColumnsHistory.Count(); ++i )
	{
		if ( m_ColumnsHistory[i] == columnDataIndex )
		{
			m_ColumnsHistory[i] = m_ColumnsData.InvalidIndex();
			break;
		}
	}
	m_ColumnsData[columnDataIndex].m_SortedTree.RemoveAll();
	m_ColumnsData[columnDataIndex].m_pHeader->MarkForDeletion();
	m_ColumnsData[columnDataIndex].m_pResizer->MarkForDeletion();
	m_ColumnsData.Remove( columnDataIndex );
	ResetColumnHeaderCommands();
	InvalidateLayout( false, false );
}

int ListPanel::AddItem( const KeyValues *item, unsigned int userData, bool bScrollToItem, bool bSortOnAdd )
{
	FastSortListPanelItem *newitem = new FastSortListPanelItem;
	newitem->kv = item->MakeCopy();
	newitem->userData = userData;
	int itemID = m_DataItems.AddToTail( newitem );
	int displayRow = m_VisibleItems.AddToTail( itemID );
	newitem->visible = true;
	IndexItem( itemID );
	if ( bSortOnAdd ) m_bNeedsSort = true;
	InvalidateLayout( false, false );
	if ( bScrollToItem ) m_vbar->SetValue( displayRow );
	return itemID;
}

void ListPanel::ApplyItemChanges( int itemID )
{
	IndexItem( itemID );
	InvalidateLayout( false, false );
}

void ListPanel::IndexItem( int itemID )
{
	FastSortListPanelItem *newitem = (FastSortListPanelItem *)m_DataItems[itemID];
	int maxCount = newitem->m_SortedTreeIndexes.Count();
	if ( maxCount > m_ColumnsHistory.Count() ) maxCount = m_ColumnsHistory.Count();
	int i;
	for ( i = 0; i < maxCount; ++i )
	{
		IndexRBTree_t &rbtree = m_ColumnsData[m_ColumnsHistory[i]].m_SortedTree;
		rbtree.RemoveAt( newitem->m_SortedTreeIndexes[i] );
	}
	newitem->m_SortedTreeIndexes.RemoveAll();
	newitem->m_SortedTreeIndexes.AddMultipleToTail( m_ColumnsHistory.Count() );
	s_pCurrentSortingListPanel = this;
	for ( i = 0; i < m_ColumnsHistory.Count(); ++i )
	{
		if ( m_ColumnsHistory[i] == m_ColumnsData.InvalidIndex() ) continue;
		column_t &column = m_ColumnsData[m_ColumnsHistory[i]];
		IndexItem_t item;
		item.dataItem = newitem;
		item.duplicateIndex = 0;
		IndexRBTree_t &rbtree = column.m_SortedTree;
		s_pCurrentSortingListPanel = this;
		s_pCurrentSortingColumn = column.m_pHeader->GetName();
		s_bSortAscending = true;
		s_currentSortingColumnTypeIsText = column.m_bTypeIsText;
		SortFunc *sortFunc = column.m_pSortFunc;
		s_pSortFunc = sortFunc ? sortFunc : DefaultSortFunc;
		s_pSortFuncSecondary = NULL;
		newitem->m_SortedTreeIndexes[i] = rbtree.Insert( item );
	}
}

void ListPanel::RemoveItem( int itemID )
{
	FastSortListPanelItem *data = (FastSortListPanelItem *)m_DataItems[itemID];
	if ( !data ) return;
	for ( int i = 0; i < m_ColumnsHistory.Count(); ++i )
		if ( m_ColumnsHistory[i] != m_ColumnsData.InvalidIndex() )
		{
			IndexRBTree_t &rbtree = m_ColumnsData[m_ColumnsHistory[i]].m_SortedTree;
			rbtree.RemoveAt( data->m_SortedTreeIndexes[i] );
		}
	m_SelectedItems.FindAndRemove( itemID );
	m_VisibleItems.FindAndRemove( itemID );
	m_DataItems.Remove( itemID );
	if ( data->kv ) data->kv->deleteThis();
	delete data;
	InvalidateLayout( false, false );
}

void ListPanel::ResetScrollBar()
{
	delete m_vbar;
	m_vbar = new ScrollBar( this, "VertScrollBar", true );
	m_vbar->SetVisible( false );
	m_vbar->AddActionSignalTarget( this );
}

void ListPanel::SetSingleSelectedItem( int itemID )
{
	ClearSelectedItems();
	AddSelectedItem( itemID );
}

bool ListPanel::GetCellText( int itemID, int col, wchar_t *wbuffer, int bufferSize )
{
	if ( !wbuffer || !bufferSize ) return false;
	wcscpy( wbuffer, L"" );
	KeyValues *itemData = GetItem( itemID );
	if ( !itemData ) return false;
	if ( col < 0 || col >= m_CurrentColumns.Count() ) return false;
	const char *key = m_ColumnsData[m_CurrentColumns[col]].m_pHeader->GetName();
	if ( !key || !*key ) return false;
	const wchar_t *val = itemData->GetWString( key, L"" );
	if ( !val || !*key ) return false;
	wcsncpy( wbuffer, val, bufferSize );
	wbuffer[bufferSize - 1] = 0;
	return *wbuffer != 0;
}

void ListPanel::PerformLayout()
{
	if ( m_bNeedsSort )
	{
		SortList();
	}

	int rowsperpage = GetRowsPerPage();

	// The range counts visible rows, including those outside the viewport.
	int visibleItemCount = m_VisibleItems.Count();

	// Update the scroll range before positioning the headers.
	m_vbar->SetVisible( true );
	m_vbar->SetEnabled( false );
	m_vbar->SetRangeWindow( rowsperpage );
	m_vbar->SetRange( 0, visibleItemCount );
	m_vbar->SetButtonPressedScrollValue( 1 );

	int wide, tall;
	GetSize( wide, tall );
	m_vbar->SetPos( wide - GetProportionalScaledValue( 20 ), 0 );
	m_vbar->SetSize( GetProportionalScaledValue( 18 ), tall - GetProportionalScaledValue( 2 ) );
	m_vbar->InvalidateLayout( false, false );

	int buttonMaxXPos = wide - GetProportionalScaledValue( 20 );

	int nColumns = m_CurrentColumns.Count();

	int numToResize = 0;
	if ( m_iColumnDraggerMoved != -1 )
	{
		numToResize = 1;
	}
	else
	{
		for ( int i = 0; i < nColumns; ++i )
		{
			if ( m_ColumnsData[m_CurrentColumns[i]].m_bResizesWithWindow &&
				 !m_ColumnsData[m_CurrentColumns[i]].m_bHidden )
			{
				++numToResize;
			}
		}
	}

	int dxPerBar;

	// Find the rightmost visible column and its previous position.
	int oldSizeX = 0, oldSizeY = 0;
	int lastColumnIndex = nColumns - 1;
	for ( int i = nColumns - 1; i >= 0; --i )
	{
		if ( !m_ColumnsData[m_CurrentColumns[i]].m_bHidden )
		{
			m_ColumnsData[m_CurrentColumns[i]].m_pHeader->GetPos( oldSizeX, oldSizeY );
			lastColumnIndex = i;
			break;
		}
	}

	bool bForceShrink = false;
	if ( !numToResize )
	{
		// With no resizable column, first check whether the minimum widths fit.
		int minWidth = 0;
		for ( int i = 0; i < nColumns; ++i )
		{
			if ( !m_ColumnsData[m_CurrentColumns[i]].m_bHidden )
			{
				minWidth += m_ColumnsData[m_CurrentColumns[i]].m_iMinWidth;
			}
		}

		// If even the minimum widths exceed the window, allow narrower columns.
		if ( buttonMaxXPos < minWidth )
		{
			int dx = buttonMaxXPos - minWidth;
			dxPerBar = (float)dx / nColumns;
			bForceShrink = true;
		}
		else
		{
			dxPerBar = 0;
		}
		m_lastBarWidth = buttonMaxXPos;
	}

	else if ( oldSizeX )
	{
		int dx = buttonMaxXPos - m_lastBarWidth;

		// Share the change since the previous layout.
		dxPerBar = (float)dx / numToResize;
		m_lastBarWidth = buttonMaxXPos;
	}
	else
	{
		int startingBarWidth = 0;
		for ( int i = 0; i < nColumns; ++i )
		{
			if ( !m_ColumnsData[m_CurrentColumns[i]].m_bHidden )
			{
				startingBarWidth += m_ColumnsData[m_CurrentColumns[i]].m_pHeader->GetWide();
			}
		}
		int dx = buttonMaxXPos - startingBarWidth;

		dxPerBar = (float)dx / numToResize;
		m_lastBarWidth = buttonMaxXPos;
	}

	// Retry after shrinking the rightmost columns if the headers overflow.
	do
	{
		int x = -1;
		int i;
		for ( i = 0; i < nColumns; ++i )
		{
			column_t &column = m_ColumnsData[m_CurrentColumns[i]];
			Panel *header = column.m_pHeader;
			if ( column.m_bHidden )
			{
				header->SetVisible( false );
				continue;
			}

			header->SetPos( x, 0 );
			header->SetVisible( true );

			// Stop when the next header will not fit at its minimum width.
			if ( x + column.m_iMinWidth >= buttonMaxXPos && !bForceShrink )
			{
				break;
			}

			int hWide = header->GetWide();

			// The last visible column fills the remaining space.

			if ( i == lastColumnIndex )
			{
				hWide = buttonMaxXPos - x;
			}
			else if ( m_iColumnDraggerMoved == i )
			{
				hWide += dxPerBar;
			}
			else if ( m_iColumnDraggerMoved == -1 )
			{
				// Share the width change across eligible columns.
				if ( column.m_bResizesWithWindow || bForceShrink )
				{
					// A forced shrink also affects fixed-width columns.
					hWide += dxPerBar;
				}
			}

			// A forced shrink may take a column below its minimum.
			if ( hWide < column.m_iMinWidth && !bForceShrink )
			{
				hWide = column.m_iMinWidth;
			}
			else if ( hWide > column.m_iMaxWidth )
			{
				hWide = column.m_iMaxWidth;
			}

			header->SetSize( hWide, GetProportionalScaledValue( 18 ) );
			x += hWide;

			// Only interior boundaries have a resize handle.
			Panel *sizer = column.m_pResizer;
			if ( i == lastColumnIndex )
			{
				sizer->SetVisible( false );
			}
			else
			{
				sizer->SetVisible( true );
			}
			sizer->MoveToFront();
			sizer->SetPos( x - GetProportionalScaledValue( 4 ), 0 );
			sizer->SetSize( GetProportionalScaledValue( 8 ), GetProportionalScaledValue( 18 ) );
		}

		// A hidden column still advances i.
		if ( i == nColumns )
		{
			break;
		}

		// The headers beyond the break still have their previous widths.
		// Include them when measuring the overflow.
		int totalDesiredWidth = 0;

		// Hidden columns occupy no space.
		for ( i = 0; i < nColumns; ++i )
		{
			Panel *pHeader = m_ColumnsData[m_CurrentColumns[i]].m_pHeader;
			if ( !m_ColumnsData[m_CurrentColumns[i]].m_bHidden )
				totalDesiredWidth += pHeader->GetWide();
		}

		// Work backwards until the remaining headers fit.

		for ( i = nColumns - 1; i >= 0; --i )
		{
			column_t &column = m_ColumnsData[m_CurrentColumns[i]];
			if ( !column.m_bHidden )
			{
				Panel *pHeader = column.m_pHeader;

				totalDesiredWidth -= pHeader->GetWide();
				if ( totalDesiredWidth + column.m_iMinWidth <= buttonMaxXPos )
				{
					pHeader->SetSize( buttonMaxXPos - totalDesiredWidth, GetProportionalScaledValue( 18 ) );
					break;
				}
				totalDesiredWidth += column.m_iMinWidth;

				pHeader->SetSize( column.m_iMinWidth, GetProportionalScaledValue( 18 ) );
			}
		}

		if ( i == -1 )
		{
			// No more visible columns can be reduced.
			break;
		}
	}
	while ( true );

	// Keep the drag index across retries.
	Repaint();
	m_iColumnDraggerMoved = -1;
}

void ListPanel::Paint()
{
	if ( m_bNeedsSort ) SortList();
	int wide, tall;
	GetSize( wide, tall );
	m_iTableStartX = 0;
	m_iTableStartY = m_iHeaderHeight + GetProportionalScaledValue( 1 );
	float totalrows = m_VisibleItems.Count();
	int rowsperpage = GetRowsPerPage();
	int startitem = 0;
	if ( totalrows >= rowsperpage ) startitem = m_vbar->GetValue();
	bool done = false;
	int drawcount = 0;
	for ( int i = startitem; i < m_VisibleItems.Count() && !done; ++i )
	{
		if ( !m_VisibleItems.IsValidIndex( i ) ) continue;
		int x = 0;
		int itemID = m_VisibleItems[i];
		for ( int j = 0; j < m_CurrentColumns.Count(); ++j )
		{
			Panel *header = m_ColumnsData[m_CurrentColumns[j]].m_pHeader;
			Panel *render = GetCellRenderer( itemID, j );
			if ( !header->IsVisible() ) continue;
			int wide = header->GetWide();
			if ( render )
			{
				if ( render->GetVParent() != GetVPanel() ) render->SetParent( GetVPanel() );
				if ( !render->IsVisible() ) render->SetVisible( true );
				render->SetPos( m_iTableStartX + x + GetProportionalScaledValue( 2 ),
					m_iTableStartY + m_iRowHeight * drawcount );
				render->SetSize( wide, m_iRowHeight - 1 );
				render->Repaint();
				surface()->SolveTraverse( render->GetVPanel(), false );
				int x0, y0, x1, y1;
				render->GetClipRect( x0, y0, x1, y1 );
				if ( y1 - y0 < m_iRowHeight - GetProportionalScaledValue( 3 ) )
				{
					done = true;
					break;
				}
				surface()->PaintTraverse( render->GetVPanel() );
			}
			x += wide;
		}
		++drawcount;
	}
	m_pLabel->SetVisible( false );
	if ( m_VisibleItems.Count() <= 0 && m_pEmptyListText )
	{
		m_pEmptyListText->SetPos( m_iTableStartX + GetProportionalScaledValue( 8 ),
			m_iTableStartY + GetProportionalScaledValue( 4 ) );
		m_pEmptyListText->SetSize( wide - GetProportionalScaledValue( 8 ), m_iRowHeight );
		m_pEmptyListText->Paint();
	}
}

void ListPanel::OnMouseDoublePressed( MouseCode code )
{
	if ( code == MOUSE_LEFT )
	{
		OnMousePressed( code );
		if ( GetSelectedItemsCount() > 0 )
		{
			OnKeyCodeTyped( KEY_ENTER );
			PostActionSignal( new KeyValues( "ItemDoubleClicked", "itemID", m_SelectedItems[0] ) );
		}
	}
}

bool ListPanel::GetCellBounds( int row, int col, int &x, int &y, int &wide, int &tall )
{
	if ( col < 0 || col >= m_CurrentColumns.Count() ) return false;
	if ( row < 0 || row >= m_VisibleItems.Count() ) return false;
	int startitem = GetStartItem();
	if ( row < startitem || row >= startitem + GetRowsPerPage() ) return false;
	y = m_iTableStartY;
	y += ( row - startitem ) * m_iRowHeight;
	tall = m_iRowHeight;
	x = m_iTableStartX;
	int c;
	for ( c = 0; c < col; ++c ) x += m_ColumnsData[m_CurrentColumns[c]].m_pHeader->GetWide();
	wide = m_ColumnsData[m_CurrentColumns[c]].m_pHeader->GetWide();
	return true;
}

void ListPanel::SetSortFunc( int col, SortFunc *func )
{
	unsigned char dataColumnIndex = m_CurrentColumns[col];
	if ( !m_ColumnsData[dataColumnIndex].m_bTypeIsText && func )
		m_ColumnsData[dataColumnIndex].m_pHeader->SetMouseClickEnabled( MOUSE_LEFT, true );
	m_ColumnsData[dataColumnIndex].m_pSortFunc = func;
	ResortColumnRBTree( col );
}

void ListPanel::SortList()
{
	m_bNeedsSort = false;
	if ( m_VisibleItems.Count() <= 1 ) return;
	int startItem = GetStartItem();
	int rowsperpage = GetRowsPerPage();
	int screenPosition = -1;
	if ( m_LastItemSelected != -1 && m_SelectedItems.Count() > 0 )
	{
		int selectedItemRow = m_VisibleItems.Find( m_LastItemSelected );
		if ( selectedItemRow >= startItem && selectedItemRow <= startItem + rowsperpage )
			screenPosition = selectedItemRow - startItem;
	}
	s_pCurrentSortingListPanel = this;
	s_pSortFunc = FastSortFunc;
	s_bSortAscending = m_bSortAscending;
	s_pSortFuncSecondary = FastSortFunc;
	s_bSortAscendingSecondary = m_bSortAscendingSecondary;
	if ( m_CurrentColumns.IsValidIndex( m_iSortColumn ) )
	{
		IndexRBTree_t &rbtree = m_ColumnsData[m_CurrentColumns[m_iSortColumn]].m_SortedTree;
		unsigned int index = rbtree.FirstInorder();
		unsigned int lastIndex = rbtree.LastInorder();
		int prevDuplicateIndex = 0;
		int sortValue = 1;
		for ( ;; index = rbtree.NextInorder( index ) )
		{
			FastSortListPanelItem *dataItem = (FastSortListPanelItem *)rbtree[index].dataItem;
			if ( dataItem->visible )
			{
				if ( !prevDuplicateIndex || prevDuplicateIndex != rbtree[index].duplicateIndex ) ++sortValue;
				dataItem->primarySortIndexValue = sortValue;
				prevDuplicateIndex = rbtree[index].duplicateIndex;
			}
			if ( index == lastIndex ) break;
		}
	}
	if ( m_CurrentColumns.IsValidIndex( m_iSortColumnSecondary ) )
	{
		IndexRBTree_t &rbtree = m_ColumnsData[m_CurrentColumns[m_iSortColumnSecondary]].m_SortedTree;
		unsigned int index = rbtree.FirstInorder();
		unsigned int lastIndex = rbtree.LastInorder();
		int sortValue = 1;
		int prevDuplicateIndex = 0;
		for ( ;; index = rbtree.NextInorder( index ) )
		{
			FastSortListPanelItem *dataItem = (FastSortListPanelItem *)rbtree[index].dataItem;
			if ( dataItem->visible )
			{
				if ( !prevDuplicateIndex || prevDuplicateIndex != rbtree[index].duplicateIndex ) ++sortValue;
				dataItem->secondarySortIndexValue = sortValue;
				prevDuplicateIndex = rbtree[index].duplicateIndex;
			}
			if ( index == lastIndex ) break;
		}
	}
	qsort( m_VisibleItems.Base(), m_VisibleItems.Count(), sizeof( int ), AscendingSortFunc );
	if ( screenPosition != -1 )
	{
		int selectedItemRow = m_VisibleItems.Find( m_LastItemSelected );
		if ( selectedItemRow > screenPosition )
		{
			m_vbar->SetValue( selectedItemRow - screenPosition );
		}
		else
		{
			m_vbar->SetValue( 0 );
		}
	}
	InvalidateLayout( false, false );
	Repaint();
}

void ListPanel::OnSetSortColumn( int column )
{
	if ( m_iSortColumn == column ) m_bSortAscending = !m_bSortAscending;
	else
	{
		m_iSortColumnSecondary = m_iSortColumn;
		m_bSortAscendingSecondary = m_bSortAscending;
	}
	SetSortColumn( column );
	SortList();
}

void ListPanel::SetItemVisible( int itemID, bool state )
{
	if ( !m_DataItems.IsValidIndex( itemID ) ) return;
	FastSortListPanelItem *data = (FastSortListPanelItem *)m_DataItems[itemID];
	if ( data->visible == state ) return;
	m_bNeedsSort = true;
	data->visible = state;
	if ( state ) m_VisibleItems.AddToTail( itemID );
	else
	{
		if ( m_SelectedItems.HasElement( itemID ) ) m_SelectedItems.FindAndRemove( itemID );
		m_VisibleItems.FindAndRemove( itemID );
		InvalidateLayout( false, false );
	}
}

void ListPanel::ResizeColumnToContents( int column )
{
	column_t &col = m_ColumnsData[m_CurrentColumns[column]];
	if ( !col.m_bTypeIsText ) return;
	int wide = 0, minRequiredWidth = 0, tall = 0;
	col.m_pHeader->GetContentSize( minRequiredWidth, tall );
	for ( int i = 0; i < m_VisibleItems.Count(); ++i )
	{
		if ( !m_VisibleItems.IsValidIndex( i ) ) continue;
		int itemID = m_VisibleItems[i];
		wchar_t tempText[256];
		GetCellText( itemID, column, tempText, 256 );
		m_pTextImage->SetText( tempText );
		m_pTextImage->GetContentSize( wide, tall );
		if ( wide > minRequiredWidth ) minRequiredWidth = wide + 2;
	}
	col.m_pHeader->GetSize( wide, tall );
	OnColumnResized( column, minRequiredWidth - wide );
}

void ListPanel::OnToggleColumnVisible( int col )
{
	if ( !m_CurrentColumns.IsValidIndex( col ) ) return;
	column_t &column = m_ColumnsData[m_CurrentColumns[col]];
	SetColumnVisible( col, column.m_bHidden );
}

void ListPanel::SetMultiSelectEnabled( bool state )
{
}

void ListPanel::SaveSelectionState()
{
}

void ListPanel::RestoreSelectionState() {}

bool ListPanel::IsScrollbarVisible() { return m_vbar->IsVisible(); }

void ListPanel::SetIgnoreDoubleClick( bool state ) {}

void ListPanel::ScrollToItem( int iItemID )
{
	int iRow = m_VisibleItems.Find( iItemID );
	if ( m_VisibleItems.IsValidIndex( iRow ) ) m_vbar->SetValue( iRow );
}

__attribute__((no_reorder)) ListPanel::~ListPanel()
{
	DeleteAllItems();
	for ( unsigned char i = m_ColumnsData.Head(); i != m_ColumnsData.InvalidIndex(); i = m_ColumnsData.Next( i ) )
	{
		m_ColumnsData[i].m_pHeader->MarkForDeletion();
		m_ColumnsData[i].m_pResizer->MarkForDeletion();
	}
	m_ColumnsData.RemoveAll();
	delete m_pTextImage;
	delete m_pImagePanel;
	delete m_vbar;
	if ( m_bDeleteImageListWhenDone ) delete m_pImageList;
	delete m_pEmptyListText;
}

__attribute__((no_reorder)) void ListPanel::OnKeyCodeTyped( KeyCode code )
{
	if ( !m_VisibleItems.Count() )
	{
		Panel::OnKeyCodeTyped( code );
		return;
	}
	int startitem = GetStartItem();
	float totalrows = m_VisibleItems.Count();
	int rowsperpage = GetRowsPerPage();
	int selectedRow = 0;
	if ( m_DataItems.IsValidIndex( m_LastItemSelected ) )
	{
		selectedRow = m_VisibleItems.Find( m_LastItemSelected );
	}
	switch ( code )
	{
	case KEY_HOME:
		selectedRow = 0;
		break;
	case KEY_END:
		selectedRow = m_VisibleItems.Count() - 1;
		break;
	case KEY_PAGEUP:
		if ( startitem >= selectedRow )
		{
			selectedRow -= rowsperpage - 1;
		}
		else
		{
			selectedRow = startitem;
		}
		break;
	case KEY_PAGEDOWN:
		if ( startitem + rowsperpage - 1 <= selectedRow )
		{
			selectedRow = selectedRow + rowsperpage - 1;
		}
		else
		{
			selectedRow = startitem + ( rowsperpage - 1 );
		}
		break;
	case KEY_UP:
		selectedRow--;
		break;
	case KEY_DOWN:
		selectedRow++;
		break;
	case KEY_LEFT:
		if ( m_bCanSelectIndividualCells && GetSelectedItemsCount() == 1 && m_iSelectedColumn >= 0 )
		{
			m_iSelectedColumn--;
			if ( m_iSelectedColumn == -1 ) m_iSelectedColumn = 0;
			break;
		}
		// Fall through.
	case KEY_RIGHT:
		if ( m_bCanSelectIndividualCells && GetSelectedItemsCount() == 1 && m_iSelectedColumn >= 0 )
		{
			m_iSelectedColumn++;
			if ( m_iSelectedColumn >= m_CurrentColumns.Count() ) m_iSelectedColumn = m_CurrentColumns.Count() - 1;
			break;
		}
		// Fall through.
	default:
		Panel::OnKeyCodeTyped( code );
		return;
	}
	selectedRow = selectedRow >= m_VisibleItems.Count() ? m_VisibleItems.Count() - 1 : ( selectedRow < 0 ? 0 : selectedRow );
	m_LastItemSelected = m_VisibleItems[selectedRow];
	SetSingleSelectedItem( m_LastItemSelected );
	if ( totalrows > rowsperpage )
	{
		int startitem = m_vbar->GetValue();
		if ( selectedRow < startitem )
		{
			m_vbar->SetValue( selectedRow );
		}
		else if ( selectedRow >= rowsperpage + startitem )
		{
			m_vbar->SetValue( selectedRow - rowsperpage + 1 );
		}
	}
	InvalidateLayout( false, false );
	Repaint();
}

__attribute__((no_reorder)) bool ListPanel::GetCellAtPos( int x, int y, int &row, int &col )
{
	ScreenToLocal( x, y );
	x -= m_iTableStartX;
	y -= m_iTableStartY;
	int startitem = GetStartItem();
	if ( x >= 0 && y >= 0 )
	{
		for ( row = startitem; row < m_VisibleItems.Count(); ++row )
		{
			if ( y < m_iRowHeight * ( row - startitem + 1 ) ) break;
		}
		int startx = 0;
		for ( col = 0; col < m_CurrentColumns.Count(); ++col )
		{
			startx += m_ColumnsData[m_CurrentColumns[col]].m_pHeader->GetWide();
			if ( startx > x ) break;
		}
		if ( row != m_VisibleItems.Count() && col != m_CurrentColumns.Count() ) return true;
	}
	col = -1;
	row = -1;
	return false;
}

void ListPanel::SetSelectedCell( int itemID, int col )
{
	if ( !m_DataItems.IsValidIndex( itemID ) )
		return;
	if ( !m_CurrentColumns.IsValidIndex( col ) )
		return;
	m_iSelectedColumn = col;
	SetSingleSelectedItem( itemID );
	PostActionSignal( new KeyValues( "ItemSelected" ) );
	Repaint();
}
