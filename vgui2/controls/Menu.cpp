#define VGUI_MENU_DEFER_MESSAGE_MAP
#include "vgui_controls/Menu.h"
#include "vgui_controls/MenuItem.h"
#include "vgui_controls/ScrollBar.h"
#include "vgui_controls/TextImage.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/IInput.h"
#include "vgui/IPanel.h"
#include "vgui/IVGui.h"
#include <wctype.h>
#include "vgui/KeyValues.h"
#include <strings.h>
#include <algorithm>

using namespace vgui2;

Menu::Menu( Panel *parent, const char *panelName ) : Panel( parent, panelName ),
	m_MenuItems( 0, 0 )
{
	m_iFixedWidth = 0;
	m_iMinimumWidth = 0;
	m_iNumVisibleLines = 99;
	m_iMenuItemBlurOffset = 0;
	m_pScroller = new ScrollBar( this, "MenuScrollBar", true );
	m_pScroller->Panel::SetVisible( false );
	m_pScroller->AddActionSignalTarget( this );
	_sizedForScrollBar = false;
	Panel::SetZPos( 1 );
	SetVisible( false );
	Panel::MakePopup( false, false );
	Panel::SetParent( parent );
	_recalculateWidth = true;
	m_iCurrentlySelectedItemID = m_MenuItems.InvalidIndex();
	m_iInputMode = MOUSE;
	m_iCheckImageWidth = 0;
	m_iActivatedItem = 0;
	m_bUseFallbackFont = false;
	m_hFallbackItemFont = 0;
	if ( Panel::IsProportional() )
	{
		int width, height, sw, sh;
		Panel::GetProportionalBase( width, height );
		surface()->GetScreenSize( sw, sh );
		m_iProportionalScrollBarSize = (int)(float)( (float)sw / width * SCROLLBAR_SIZE );
		m_iMenuItemHeight = DEFAULT_MENU_ITEM_HEIGHT;
	}
	else
	{
		m_iProportionalScrollBarSize = SCROLLBAR_SIZE;
		m_iMenuItemHeight = DEFAULT_MENU_ITEM_HEIGHT;
	}
	m_hItemFont = 0;
}





int Menu::AddMenuItem( MenuItem *panel )
{
	panel->SetParent( this );
	int itemID = m_MenuItems.AddToTail( panel );
	m_SortedItems.AddToTail( itemID );
	InvalidateLayout( false, false );
	_recalculateWidth = true;
	if ( m_hItemFont ) panel->SetFont( m_hItemFont );
	if ( m_bUseFallbackFont && m_hFallbackItemFont )
	{
		Label *l = panel;
		if ( l )
		{
			TextImage *ti = l->GetTextImage();
			if ( ti ) ti->SetUseFallbackFont( m_bUseFallbackFont, m_hFallbackItemFont );
		}
	}
	return itemID;
}

int Menu::AddMenuItemCharCommand( MenuItem *item, const char *command,
	Panel *target, const KeyValues *userData )
{
	item->SetCommand( command );
	item->AddActionSignalTarget( target );
	item->SetUserData( userData );
	return AddMenuItem( item );
}

int Menu::AddMenuItemKeyValuesCommand( MenuItem *item, KeyValues *message,
	Panel *target, const KeyValues *userData )
{
	item->SetCommand( message );
	item->AddActionSignalTarget( target );
	item->SetUserData( userData );
	return AddMenuItem( item );
}






































void Menu::PerformLayout()
{
	// The visible range can change when the item count changes.
	if ( m_iNumVisibleLines < m_SortedItems.Count() )
	{
		// Set up the scrollbar before determining which items fit.
		AddScrollBar();
		MakeItemsVisibleInScrollRange();
	}
	else
	{
		RemoveScrollBar();
	}

	// The border determines the insets.
	LayoutMenuBorder();

	// Include the top and bottom insets in the final height.
	int ileft, iright, itop, ibottom;
	GetInset( ileft, iright, itop, ibottom );

	int itemHeight = m_iMenuItemHeight;
	if ( IsProportional() )
	{
		itemHeight = Panel::GetProportionalScaledValue( m_iMenuItemHeight );
	}


	// Stack visible items in display order.
	int menuTall = 0;
	int i;
	for ( i = 0; i < m_SortedItems.Count(); ++i )
	{
		MenuItem *child = m_MenuItems[m_SortedItems[i]];
		if ( child && child->IsVisible() )
		{
			// Leave the child's font alone when the menu has no override.
			child->Panel::SetPos( 0, menuTall );
			if ( m_hItemFont )
			{
				child->SetFont( m_hItemFont );
			}

			menuTall += itemHeight;

			// Reserve the check image column on items without a check.
			if ( !child->IsCheckable() && m_iCheckImageWidth > 0 )
			{
				// Align their text with checkable items.
				child->SetTextInset( m_iCheckImageWidth, 0 );
			}
			else if ( __builtin_expect( child->IsCheckable(), 0 ) )
			{
				child->SetTextInset( 0, 0 );
			}
		}
	}

	if ( !m_iFixedWidth )
	{
		CalculateWidth();
	}
	else
	{
		_menuWide = m_iFixedWidth;

		// A fixed width includes the scrollbar, if present.
		if ( _sizedForScrollBar <= 0 )
			goto sizeMenuItems;
		_menuWide -= m_iProportionalScrollBarSize;
	}

sizeMenuItems: __attribute__((hot));
	SizeMenuItems();

	int extraWidth = 0;
	if ( _sizedForScrollBar )
	{
		extraWidth = m_iProportionalScrollBarSize;
	}

	// Use the scrollbar state after sizing the children.
	Panel::SetSize( _menuWide + extraWidth + Panel::GetProportionalScaledValue( 5 ), menuTall + itop + ibottom );

	// Position a cascading menu relative to its parent item.
	MenuItem *parent = GetParentMenuItem();
	if ( parent )
	{
		// The final height is needed to keep the menu on screen.
		PositionCascadingMenu();
	}

	// Size the scrollbar only if it is still visible.
	if ( m_pScroller->IsVisible() )
	{
		LayoutScrollBar();
	}

	for ( int j = m_MenuItems.Head(); j != m_MenuItems.InvalidIndex(); j = m_MenuItems.Next( j ) )
	{
		m_MenuItems[j]->InvalidateLayout( false, false );
	}

	Repaint();
}


//-----------------------------------------------------------------------------
// Recalculate even when the cached width is valid.
//-----------------------------------------------------------------------------
void Menu::ForceCalculateWidth()
{
	_recalculateWidth = true;
	CalculateWidth();
	PerformLayout();
}

//-----------------------------------------------------------------------------
// Measure the menu items for automatic widths, then apply the minimum.
//-----------------------------------------------------------------------------
void Menu::CalculateWidth()
{
	if ( __builtin_expect( !_recalculateWidth, 0 ) )
		return;

	_menuWide = 0;
	if ( m_iFixedWidth )
		goto applyMinimum;

	for ( int i = m_MenuItems.Head(); i != m_MenuItems.InvalidIndex(); i = m_MenuItems.Next( i ) )
	{
		int wide, tall;
		m_MenuItems[i]->GetContentSize( wide, tall );
		if ( _menuWide - 7 <= wide )
		{
			_menuWide = wide + Label::Content;
		}
	}

	// ForceCalculateWidth also reaches this check for a fixed width.
applyMinimum:
	if ( __builtin_expect( m_iMinimumWidth > _menuWide, 1 ) )
	{
		_menuWide = m_iMinimumWidth;
	}

	_recalculateWidth = false;
}

void Menu::LayoutScrollBar()
{
	m_pScroller->SetEnabled( false );
	m_pScroller->SetRangeWindow( m_iNumVisibleLines );
	m_pScroller->SetRange( 0, m_MenuItems.Count() );
	m_pScroller->SetButtonPressedScrollValue( 1 );
	int wide, tall, ileft, iright, itop, ibottom;
	Panel::GetSize( wide, tall );
	GetInset( ileft, iright, itop, ibottom );
	wide -= iright;
	m_pScroller->Panel::SetPos( wide - m_iProportionalScrollBarSize, 1 );
	m_pScroller->Panel::SetSize( m_iProportionalScrollBarSize, tall - ibottom - itop );
}

void Menu::PositionCascadingMenu()
{
	int parentX, parentY, parentWide, parentTall;
	ipanel()->GetSize( GetVParent(), parentWide, parentTall );
	ipanel()->GetPos( GetVParent(), parentX, parentY );
	parentY = 0;
	parentX += parentWide;
	Panel::ParentLocalToScreen( parentX, parentY );
	Panel::SetPos( parentX, parentY );
	int workX, workY, workWide, workTall, x, y, wide, tall;
	Panel::GetBounds( x, y, wide, tall );
	surface()->GetWorkspaceBounds( workX, workY, workWide, workTall );
	if ( x + wide > workX + workWide )
	{
		x -= parentWide + wide;
		x -= 2;
	}
	else
	{
		++x;
	}
	--y;
	Panel::SetPos( x, y );
	MoveToFront();
}

void Menu::SizeMenuItems()
{
	int ileft, iright, itop, ibottom;
	GetInset( ileft, iright, itop, ibottom );
	int itemHeight = Panel::GetProportionalScaledValue( m_iMenuItemHeight );
	int itemBlurOffset = Panel::GetProportionalScaledValue( m_iMenuItemBlurOffset );
	int itemWidth = _menuWide - ileft - iright + itemBlurOffset;
	for ( int i = m_MenuItems.Head(); i != m_MenuItems.InvalidIndex(); i = m_MenuItems.Next( i ) )
	{
		MenuItem *child = m_MenuItems[i];
		if ( child ) child->Panel::SetSize( itemWidth, itemHeight );
	}
}









MenuItem *Menu::GetMenuItem( int itemID )
{
	return m_MenuItems.IsValidIndex( itemID ) ? m_MenuItems[itemID] : NULL;
}

int Menu::GetMenuItemID( MenuItem *pItem )
{
	int nIdx = m_MenuItems.InvalidIndex();
	for ( int i = m_MenuItems.Head(); i != m_MenuItems.InvalidIndex(); i = m_MenuItems.Next( i ) )
	{
		if ( m_MenuItems[i] == pItem )
		{
			nIdx = i;
			break;
		}
	}
	return nIdx;
}





void Menu::CloseOtherMenus( MenuItem *item )
{
	for ( int i = m_MenuItems.Head(); i != m_MenuItems.InvalidIndex(); i = m_MenuItems.Next( i ) )
		if ( m_MenuItems[i] != item ) m_MenuItems[i]->CloseCascadeMenu();
}



void Menu::OnKeyCodeTyped( KeyCode code )
{
	bool ctrl = input()->IsKeyDown( KEY_LCONTROL ) || input()->IsKeyDown( KEY_RCONTROL );
	bool alt = input()->IsKeyDown( KEY_LALT ) || input()->IsKeyDown( KEY_RALT );
	if ( alt )
	{
		Panel::OnKeyCodeTyped( code );
		PostActionSignal( new KeyValues( "MenuClose" ) );
	}
	switch ( code )
	{
	case KEY_F4:
		if ( ctrl ) SetVisible( false );
		break;
	case KEY_ESCAPE:
		SetVisible( false );
		break;
	case KEY_UP:
		MoveAlongMenuItemList( UP, 0 );
		m_MenuItems[m_iCurrentlySelectedItemID]->ArmItem();
		break;
	case KEY_DOWN:
		MoveAlongMenuItemList( DOWN, 0 );
		m_MenuItems[m_iCurrentlySelectedItemID]->ArmItem();
		break;
	case KEY_RIGHT:
		if ( m_MenuItems.IsValidIndex( m_iCurrentlySelectedItemID ) )
		{
			if ( m_MenuItems[m_iCurrentlySelectedItemID]->HasMenu() )
				ActivateItem( m_iCurrentlySelectedItemID );
			else Panel::OnKeyCodeTyped( code );
		}
		else Panel::OnKeyCodeTyped( code );
		break;
	case KEY_LEFT:
		if ( GetParentMenuItem() ) SetVisible( false );
		else Panel::OnKeyCodeTyped( code );
		break;
	case KEY_ENTER:
		if ( m_MenuItems.IsValidIndex( m_iCurrentlySelectedItemID ) )
			ActivateItem( m_iCurrentlySelectedItemID );
		else Panel::OnKeyCodeTyped( code );
		break;
	default:
		break;
	}
}

void Menu::OnKeyTyped( wchar_t unichar )
{
	int itemToSelect = m_iCurrentlySelectedItemID;
	itemToSelect = itemToSelect < 0 ? 0 : itemToSelect;
	int i = itemToSelect + 1;
	if ( i >= m_MenuItems.Count() ) i = 0;
	wchar_t menuItemName[255];
	while ( i != itemToSelect )
	{
		m_MenuItems[i]->GetText( menuItemName, 254 );
		if ( towlower( menuItemName[0] ) == towlower( unichar ) ) break;
		if ( ++i >= m_MenuItems.Count() ) i = 0;
	}
	if ( i >= 0 )
	{
		SetCurrentlyHighlightedItem( i );
		InvalidateLayout( false, false );
	}
}







void Menu::SetVisible( bool state )
{
	if ( IsVisible() != state )
	{
		if ( IsVisible() && !state )
		{
			PostActionSignal( new KeyValues( "MenuClose" ) );
			CloseOtherMenus( NULL );
			SetCurrentlySelectedItem( m_MenuItems.InvalidIndex() );
		}
		else if ( state )
		{
			MoveToFront();
			RequestFocus( 0 );
		}
		Panel::SetVisible( state );
		_sizedForScrollBar = false;
	}
}

void Menu::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	SetFgColor( GetSchemeColor( "Menu/FgColor", pScheme ) );
	SetBgColor( GetSchemeColor( "Menu/BgColor", pScheme ) );
	_borderDark = pScheme->GetColor( "BorderDark", Color( 255, 255, 255, 0 ) );
	for ( int i = m_MenuItems.Head(); i != m_MenuItems.InvalidIndex(); i = m_MenuItems.Next( i ) )
	{
		if ( m_MenuItems[i]->IsCheckable() )
		{
			int wide, tall;
			m_MenuItems[i]->GetCheckImageSize( wide, tall );
			m_iCheckImageWidth = std::max( m_iCheckImageWidth, wide );
		}
	}
	_recalculateWidth = true;
	CalculateWidth();
	InvalidateLayout( false, false );
}







MenuItem *Menu::GetParentMenuItem() { return dynamic_cast<MenuItem *>( GetParent() ); }

void Menu::OnMenuItemSelected( Panel *panel )
{
	SetVisible( false );
	m_pScroller->SetVisible( false );
	MenuItem *item = GetParentMenuItem();
	if ( item )
	{
		Menu *parentMenu = item->GetParentMenu();
		if ( parentMenu )
		{
			KeyValues *kv = new KeyValues( "MenuItemSelected" );
			kv->SetPtr( "panel", panel );
			ivgui()->PostMessage( parentMenu->GetVPanel(), kv, GetVPanel(), 0.0f );
		}
	}
	bool activeItemSet = false;
	for ( int i = m_MenuItems.Head(); i != m_MenuItems.InvalidIndex(); i = m_MenuItems.Next( i ) )
	{
		if ( m_MenuItems[i] == panel )
		{
			m_iActivatedItem = i;
			activeItemSet = true;
			break;
		}
	}
	if ( !activeItemSet )
	{
		for ( int i = m_MenuItems.Head(); i != m_MenuItems.InvalidIndex(); i = m_MenuItems.Next( i ) )
			m_MenuItems[i]->HasMenu();
	}
	if ( GetVParent() )
	{
		KeyValues *kv = new KeyValues( "MenuItemSelected" );
		kv->SetPtr( "panel", panel );
		ivgui()->PostMessage( GetVParent(), kv, GetVPanel(), 0.0f );
	}
}













int Menu::GetCurrentlyVisibleItemsCount()
{
	return m_MenuItems.Count() < m_iNumVisibleLines ? m_MenuItems.Count() : m_iNumVisibleLines;
}















void Menu::SetCurrentlySelectedItem( MenuItem *item )
{
	int itemNum = m_MenuItems.InvalidIndex();
	for ( int i = m_MenuItems.Head(); i != m_MenuItems.InvalidIndex(); i = m_MenuItems.Next( i ) )
	{
		MenuItem *child = m_MenuItems[i];
		if ( child == item )
		{
			itemNum = i;
			break;
		}
	}
	SetCurrentlySelectedItem( itemNum );
}

void Menu::ClearCurrentlyHighlightedItem()
{
	if ( m_MenuItems.IsValidIndex( m_iCurrentlySelectedItemID ) )
		m_MenuItems[m_iCurrentlySelectedItemID]->DisarmItem();
	m_iCurrentlySelectedItemID = m_MenuItems.InvalidIndex();
}

void Menu::SetCurrentlySelectedItem( int itemID )
{
	if ( m_iCurrentlySelectedItemID != itemID )
	{
		if ( m_MenuItems.IsValidIndex( m_iCurrentlySelectedItemID ) )
			m_MenuItems[m_iCurrentlySelectedItemID]->DisarmItem();
		PostActionSignal( new KeyValues( "MenuItemHighlight", "itemID", itemID ) );
		m_iCurrentlySelectedItemID = itemID;
	}
}

void Menu::SetCurrentlyHighlightedItem( int itemID )
{
	SetCurrentlySelectedItem( itemID );
	int row = m_SortedItems.Find( itemID );
	if ( m_pScroller->IsVisible() )
	{
		if ( row >= m_pScroller->GetValue() + m_iNumVisibleLines || row < m_pScroller->GetValue() )
		{
			if ( !m_pScroller->IsVisible() ) return;
			m_pScroller->SetValue( row );
		}
	}
	if ( m_MenuItems.IsValidIndex( m_iCurrentlySelectedItemID ) )
	{
		if ( !m_MenuItems[m_iCurrentlySelectedItemID]->IsArmed() )
		{
			m_MenuItems[m_iCurrentlySelectedItemID]->ArmItem();
		}
	}
}

int Menu::GetCurrentlyHighlightedItem() { return m_iCurrentlySelectedItemID; }

void Menu::OnCursorEnteredMenuItem( int VPanel )
{
	VPANEL menuItem = VPanel;
	if ( m_iInputMode == MOUSE )
	{
		MenuItem *item = (MenuItem *)ipanel()->GetPanel( menuItem, GetModuleName() );
		item->ArmItem();
		item->OpenCascadeMenu();
		SetCurrentlySelectedItem( item );
	}
}





void Menu::MoveAlongMenuItemList( int direction, int loopCount )
{
	int itemID = m_iCurrentlySelectedItemID;
	int row = m_SortedItems.Find( itemID ) + direction;
	if ( row >= m_SortedItems.Count() )
		row = m_pScroller->IsVisible() ? m_SortedItems.Count() - 1 : 0;
	else if ( row < 0 )
		row = m_pScroller->IsVisible() ? m_pScroller->GetValue() : m_SortedItems.Count() - 1;
	if ( m_pScroller->IsVisible() )
	{
		if ( row >= m_pScroller->GetValue() + m_iNumVisibleLines )
		{
			int val = m_pScroller->GetValue();
			m_pScroller->SetValue( val + direction );
			InvalidateLayout( false, false );
		}
		else if ( row < m_pScroller->GetValue() )
		{
			int val = m_pScroller->GetValue();
			m_pScroller->SetValue( val + direction );
			InvalidateLayout( false, false );
		}
		if ( row >= m_pScroller->GetValue() + m_iNumVisibleLines || row < m_pScroller->GetValue() )
			m_pScroller->SetValue( row );
	}
	SetCurrentlySelectedItem( m_SortedItems[row] );
	if ( loopCount < m_MenuItems.Count() )
	{
		wchar_t text[256];
		m_MenuItems[m_iCurrentlySelectedItemID]->GetText( text, 255 );
		if ( !text[0] || !m_MenuItems[m_iCurrentlySelectedItemID]->IsVisible() )
			MoveAlongMenuItemList( direction, ++loopCount );
	}
}

int Menu::GetMenuMode() { return m_iInputMode; }



void Menu::SetMenuItemChecked( int itemID, bool state ) { m_MenuItems[itemID]->SetChecked( state ); }

bool Menu::IsChecked( int itemID ) { return m_MenuItems[itemID]->IsChecked(); }

void Menu::SetMinimumWidth( int width ) { m_iMinimumWidth = width; }

int Menu::GetMinimumWidth() { return m_iMinimumWidth; }





void Menu::PlaceContextMenu( Panel *parent, Menu *menu )
{
	if ( !menu || !parent )
	{
		return;
	}
	menu->SetVisible( false );
	menu->SetParent( parent );
	menu->AddActionSignalTarget( parent );
	int cursorX, cursorY;
	input()->GetCursorPos( cursorX, cursorY );
	menu->SetVisible( true );
	menu->InvalidateLayout( true, false );
	int menuWide, menuTall;
	menu->Panel::GetSize( menuWide, menuTall );
	int wide, tall;
	surface()->GetScreenSize( wide, tall );
	if ( wide - menuWide > cursorX )
	{
		if ( tall - menuTall > cursorY )
		{
			menu->Panel::SetPos( cursorX, cursorY );
		}
		else
		{
			menu->Panel::SetPos( cursorX, cursorY - menuTall );
		}
	}
	else
	{
		if ( tall - menuTall > cursorY )
		{
			menu->Panel::SetPos( cursorX - menuWide, cursorY );
		}
		else
		{
			menu->Panel::SetPos( cursorX - menuWide, cursorY - menuTall );
		}
	}
	menu->RequestFocus( 0 );
}



void Menu::SetUseFallbackFont( bool bState, HFont hFallback )
{
	m_hFallbackItemFont = hFallback;
	m_bUseFallbackFont = bState;
}


// Definitions retained in original machine entry order.
__attribute__((no_reorder)) void Menu::DeleteAllItems()
{
	for ( int i = m_MenuItems.Head(); i != m_MenuItems.InvalidIndex(); i = m_MenuItems.Next( i ) )
		m_MenuItems[i]->MarkForDeletion();
	m_MenuItems.RemoveAll();
	m_SortedItems.RemoveAll();
	InvalidateLayout( false, false );
}

__attribute__((no_reorder)) void Menu::SetFixedWidth( int width ) { m_iFixedWidth = width; InvalidateLayout( false, false ); }

__attribute__((no_reorder)) void Menu::SetMenuItemHeight( int itemHeight ) { m_iMenuItemHeight = itemHeight; }

__attribute__((no_reorder)) void Menu::SetMenuItemBlurOffset( int itemBlurOffset ) { m_iMenuItemBlurOffset = itemBlurOffset; }

__attribute__((no_reorder)) void Menu::MakeItemsVisibleInScrollRange()
{
	int count = 0;
	int startItem = m_pScroller->GetValue();
	while ( startItem < m_SortedItems.Count() )
	{
		int i;
		for ( i = 0; i < startItem; ++i )
			m_MenuItems[m_SortedItems[i]]->SetVisible( false );
		for ( i = startItem; count < m_iNumVisibleLines && i < m_SortedItems.Count(); ++i )
		{
			m_MenuItems[m_SortedItems[i]]->SetVisible( true );
			++count;
		}
		for ( ; i < m_SortedItems.Count(); ++i )
			m_MenuItems[m_SortedItems[i]]->SetVisible( false );
		if ( count < m_iNumVisibleLines )
		{
			--startItem;
			count = 0;
		}
		if ( count >= m_iNumVisibleLines - 1 ) return;
	}
}

__attribute__((no_reorder)) void Menu::SetNumberOfVisibleItems( int numItems ) { m_iNumVisibleLines = numItems; InvalidateLayout( false, false ); }

__attribute__((no_reorder)) int Menu::GetInvalidMenuID() { return m_MenuItems.InvalidIndex(); }

__attribute__((no_reorder)) int Menu::GetActiveItem() { return m_iActivatedItem; }

__attribute__((no_reorder)) int Menu::GetItemCount() { return m_MenuItems.Count(); }

__attribute__((no_reorder)) int Menu::GetMenuID( int index ) { return m_SortedItems.IsValidIndex( index ) ? m_SortedItems[index] : m_MenuItems.InvalidIndex(); }

__attribute__((no_reorder)) void Menu::AddScrollBar() { m_pScroller->SetVisible( true ); _sizedForScrollBar = true; }

__attribute__((no_reorder)) void Menu::RemoveScrollBar() { m_pScroller->SetVisible( false ); _sizedForScrollBar = false; }

__attribute__((no_reorder)) void Menu::OnKeyModeSet() { m_iInputMode = KEYBOARD; }

__attribute__((no_reorder)) void Menu::SetFont( HFont font )
{
	m_hItemFont = font;
	if ( font ) m_iMenuItemHeight = surface()->GetFontTall( font ) + 2;
	InvalidateLayout( false, false );
}

__attribute__((no_reorder)) void Menu::OnCursorExitedMenuItem( int VPanel )
{
	VPANEL menuItem = VPanel;
	if ( m_iInputMode == MOUSE )
	{
		MenuItem *item = (MenuItem *)ipanel()->GetPanel( menuItem, GetModuleName() );
		item->DisarmItem();
	}
}

__attribute__((no_reorder)) void Menu::OnCommand( const char *command )
{
	PostActionSignal( new KeyValues( "Command", "command", command ) );
	Panel::OnCommand( command );
}

__attribute__((no_reorder)) void Menu::SetBorder( IBorder *border ) { Panel::SetBorder( border ); }

__attribute__((no_reorder)) void Menu::SetItemEnabled( const char *itemName, bool state )
{
	for ( int i = m_MenuItems.Head(); i != m_MenuItems.InvalidIndex(); i = m_MenuItems.Next( i ) )
		if ( !strcasecmp( itemName, m_MenuItems[i]->GetName() ) ) m_MenuItems[i]->SetEnabled( state );
}

__attribute__((no_reorder)) void Menu::SetItemVisible( const char *itemName, bool state )
{
	for ( int i = m_MenuItems.Head(); i != m_MenuItems.InvalidIndex(); i = m_MenuItems.Next( i ) )
		if ( !strcasecmp( itemName, m_MenuItems[i]->GetName() ) ) m_MenuItems[i]->SetVisible( state );
}

__attribute__((no_reorder)) void Menu::OnCursorMoved( int x, int y )
{
	m_iInputMode = MOUSE;
	Panel::CallParentFunction( new KeyValues( "OnCursorMoved", "x", x, "y", y ) );
	RequestFocus( 0 );
	InvalidateLayout( false, false );
}

#include "vgui_controls/MenuMessageMapInline.h"
#undef VGUI_MENU_DEFER_MESSAGE_MAP
#include "vgui_controls/MenuMessagesInline.h"

__attribute__((no_reorder)) void Menu::Paint()
{
	if ( m_pScroller->IsVisible() )
	{
		int wide, tall;
		Panel::GetSize( wide, tall );
		surface()->DrawSetColor( _borderDark );
		IsProportional();
		surface()->DrawFilledRect( wide - m_iProportionalScrollBarSize, -1,
			wide - m_iProportionalScrollBarSize + 1, tall );
	}
}

__attribute__((no_reorder)) void Menu::OnMouseWheeled( int delta )
{
	int val;
	if ( m_pScroller->IsVisible() )
	{
		val = m_pScroller->GetValue();
		m_pScroller->SetValue( val - delta );
		InvalidateLayout( false, false );
	}
}

__attribute__((no_reorder)) void Menu::OnKeyCodePressed( KeyCode code )
{
	m_iInputMode = KEYBOARD;
	if ( GetVParent() )
	{
		ivgui()->PostMessage( GetVParent(), new KeyValues( "KeyModeSet" ), GetVPanel(), 0.0f );
	}
}

__attribute__((no_reorder)) void Menu::LayoutMenuBorder()
{
	IBorder *menuBorder;
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	menuBorder = pScheme->GetBorder( "MenuBorder" );
	if ( menuBorder ) SetBorder( menuBorder );
}

__attribute__((no_reorder)) bool Menu::IsValidMenuID( int itemID ) { return m_MenuItems.IsValidIndex( itemID ); }

__attribute__((no_reorder)) void Menu::OnSliderMoved()
{
	CloseOtherMenus( NULL );
	InvalidateLayout( false, false );
	Repaint();
}

__attribute__((no_reorder)) void Menu::ActivateItem( int itemID )
{
	if ( m_MenuItems.IsValidIndex( itemID ) )
	{
		MenuItem *menuItem = m_MenuItems[itemID];
		if ( menuItem && menuItem->IsEnabled() )
		{
			menuItem->DoClick();
			m_iActivatedItem = itemID;
		}
	}
}

__attribute__((no_reorder)) void Menu::SetItemEnabled( int itemID, bool state )
{
	if ( m_MenuItems.IsValidIndex( itemID ) ) m_MenuItems[itemID]->SetEnabled( state );
}

__attribute__((no_reorder)) void Menu::SetItemVisible( int itemID, bool state )
{
	if ( m_MenuItems.IsValidIndex( itemID ) ) m_MenuItems[itemID]->SetVisible( state );
}

__attribute__((no_reorder)) void Menu::UpdateMenuItem( int itemID, const char *itemText, KeyValues *message,
	const KeyValues *userData )
{
	if ( m_MenuItems.IsValidIndex( itemID ) )
	{
		MenuItem *menuItem = m_MenuItems[itemID];
		if ( menuItem )
		{
			menuItem->SetText( itemText );
			menuItem->SetCommand( message );
			if ( userData ) menuItem->SetUserData( userData );
		}
	}
}

__attribute__((no_reorder)) void Menu::UpdateMenuItem( int itemID, const wchar_t *wszItemText, KeyValues *message,
	const KeyValues *userData )
{
	if ( m_MenuItems.IsValidIndex( itemID ) )
	{
		MenuItem *menuItem = m_MenuItems[itemID];
		if ( menuItem )
		{
			menuItem->SetText( wszItemText );
			menuItem->SetCommand( message );
			if ( userData ) menuItem->SetUserData( userData );
		}
	}
}

__attribute__((no_reorder)) Menu::~Menu()
{
	delete m_pScroller;
}

__attribute__((no_reorder)) KeyValues *Menu::GetItemUserData( int itemID )
{
	if ( m_MenuItems.IsValidIndex( itemID ) )
	{
		MenuItem *menuItem = m_MenuItems[itemID];
		if ( menuItem && menuItem->IsEnabled() ) return menuItem->GetUserData();
	}
	return NULL;
}

__attribute__((no_reorder)) void Menu::ActivateItemByRow( int row )
{
	if ( m_SortedItems.IsValidIndex( row ) ) ActivateItem( m_SortedItems[row] );
}

__attribute__((no_reorder)) void Menu::SetFgColor( Color newColor )
{
	Panel::SetFgColor( newColor );
	for ( int i = m_MenuItems.Head(); i != m_MenuItems.InvalidIndex(); i = m_MenuItems.Next( i ) )
		if ( m_MenuItems[i]->HasMenu() ) m_MenuItems[i]->GetMenu()->SetFgColor( newColor );
}

__attribute__((no_reorder)) void Menu::SetBgColor( Color newColor )
{
	Panel::SetBgColor( newColor );
	for ( int i = m_MenuItems.Head(); i != m_MenuItems.InvalidIndex(); i = m_MenuItems.Next( i ) )
		if ( m_MenuItems[i]->HasMenu() ) m_MenuItems[i]->GetMenu()->SetBgColor( newColor );
}

__attribute__((no_reorder)) int Menu::AddMenuItem( const char *itemName, const char *itemText, const char *command,
	Panel *target, const KeyValues *userData )
{
	MenuItem *item = new MenuItem( this, itemName, itemText, NULL, false );
	return AddMenuItemCharCommand( item, command, target, userData );
}

__attribute__((no_reorder)) int Menu::AddMenuItem( const char *itemName, const wchar_t *wszItemText, const char *command,
	Panel *target, const KeyValues *userData )
{
	MenuItem *item = new MenuItem( this, itemName, wszItemText, NULL, false );
	return AddMenuItemCharCommand( item, command, target, userData );
}

__attribute__((no_reorder)) int Menu::AddMenuItem( const char *itemName, const char *itemText, KeyValues *message,
	Panel *target, const KeyValues *userData )
{
	MenuItem *item = new MenuItem( this, itemName, itemText, NULL, false );
	return AddMenuItemKeyValuesCommand( item, message, target, userData );
}

__attribute__((no_reorder)) int Menu::AddMenuItem( const char *itemName, const wchar_t *wszItemText, KeyValues *message,
	Panel *target, const KeyValues *userData )
{
	MenuItem *item = new MenuItem( this, itemName, wszItemText, NULL, false );
	return AddMenuItemKeyValuesCommand( item, message, target, userData );
}

__attribute__((no_reorder)) int Menu::AddCascadingMenuItem( const char *itemName, const char *itemText, KeyValues *message,
	Panel *target, Menu *cascadeMenu, const KeyValues *userData )
{
	MenuItem *item = new MenuItem( this, itemName, itemText, cascadeMenu, false );
	return AddMenuItemKeyValuesCommand( item, message, target, userData );
}

__attribute__((no_reorder)) int Menu::AddCascadingMenuItem( const char *itemName, const wchar_t *wszItemText, KeyValues *message,
	Panel *target, Menu *cascadeMenu, const KeyValues *userData )
{
	MenuItem *item = new MenuItem( this, itemName, wszItemText, cascadeMenu, false );
	return AddMenuItemKeyValuesCommand( item, message, target, userData );
}

__attribute__((no_reorder)) int Menu::AddCascadingMenuItem( const char *itemName, const wchar_t *wszItemText, const char *command,
	Panel *target, Menu *cascadeMenu, const KeyValues *userData )
{
	MenuItem *item = new MenuItem( this, itemName, wszItemText, cascadeMenu, false );
	return AddMenuItemCharCommand( item, command, target, userData );
}

__attribute__((no_reorder)) int Menu::AddCheckableMenuItem( const char *itemName, const char *itemText, const char *command,
	Panel *target, const KeyValues *userData )
{
	MenuItem *item = new MenuItem( this, itemName, itemText, NULL, true );
	return AddMenuItemCharCommand( item, command, target, userData );
}

__attribute__((no_reorder)) int Menu::AddCheckableMenuItem( const char *itemName, const wchar_t *wszItemText, const char *command,
	Panel *target, const KeyValues *userData )
{
	MenuItem *item = new MenuItem( this, itemName, wszItemText, NULL, true );
	return AddMenuItemCharCommand( item, command, target, userData );
}

__attribute__((no_reorder)) int Menu::AddCheckableMenuItem( const char *itemName, const char *itemText, KeyValues *message,
	Panel *target, const KeyValues *userData )
{
	MenuItem *item = new MenuItem( this, itemName, itemText, NULL, true );
	return AddMenuItemKeyValuesCommand( item, message, target, userData );
}

__attribute__((no_reorder)) int Menu::AddCheckableMenuItem( const char *itemName, const wchar_t *wszItemText, KeyValues *message,
	Panel *target, const KeyValues *userData )
{
	MenuItem *item = new MenuItem( this, itemName, wszItemText, NULL, true );
	return AddMenuItemKeyValuesCommand( item, message, target, userData );
}

__attribute__((no_reorder)) int Menu::AddCascadingMenuItem( const char *itemName, const char *itemText, const char *command,
	Panel *target, Menu *cascadeMenu, const KeyValues *userData )
{
	MenuItem *item = new MenuItem( this, itemName, itemText, cascadeMenu, false );
	return AddMenuItemCharCommand( item, command, target, userData );
}

__attribute__((no_reorder)) int Menu::AddMenuItem( const char *itemText, KeyValues *message, Panel *target,
	const KeyValues *userData )
{
	return AddMenuItem( itemText, itemText, message, target, userData );
}

__attribute__((no_reorder)) int Menu::AddCheckableMenuItem( const char *itemText, const char *command, Panel *target,
	const KeyValues *userData )
{
	return AddCheckableMenuItem( itemText, itemText, command, target, userData );
}

__attribute__((no_reorder)) int Menu::AddMenuItem( const char *itemText, const char *command, Panel *target,
	const KeyValues *userData )
{
	return AddMenuItem( itemText, itemText, command, target, userData );
}

__attribute__((no_reorder)) int Menu::AddCheckableMenuItem( const char *itemText, KeyValues *message, Panel *target,
	const KeyValues *userData )
{
	return AddCheckableMenuItem( itemText, itemText, message, target, userData );
}

__attribute__((no_reorder)) int Menu::AddCascadingMenuItem( const char *itemText, const char *command, Panel *target,
	Menu *cascadeMenu, const KeyValues *userData )
{
	return AddCascadingMenuItem( itemText, itemText, command, target, cascadeMenu, userData );
}

__attribute__((no_reorder)) int Menu::AddCascadingMenuItem( const char *itemText, KeyValues *message, Panel *target,
	Menu *cascadeMenu, const KeyValues *userData )
{
	return AddCascadingMenuItem( itemText, itemText, message, target, cascadeMenu, userData );
}

__attribute__((no_reorder)) int Menu::AddCheckableMenuItem( const char *itemText, Panel *target, const KeyValues *userData )
{
	return AddCheckableMenuItem( itemText, itemText, target, userData );
}

__attribute__((no_reorder)) int Menu::AddMenuItem( const char *itemText, Panel *target, const KeyValues *userData )
{
	return AddMenuItem( itemText, itemText, target, userData );
}

__attribute__((no_reorder)) int Menu::AddCascadingMenuItem( const char *itemText, Panel *target, Menu *cascadeMenu, const KeyValues *userData )
{
	return AddCascadingMenuItem( itemText, itemText, target, cascadeMenu, userData );
}

__attribute__((no_reorder)) void Menu::OnKillFocus()
{
	if ( __builtin_expect( !input()->GetFocus(), 1 ) )
	{
		if ( !IsKeyBoardInputEnabled() && !input()->GetFocus() ) return;
	}
	else if ( ipanel()->HasParent( input()->GetFocus(), GetVPanel() ) ) return;
	else if ( !__builtin_expect( IsKeyBoardInputEnabled(), 0 ) && !input()->GetFocus() ) return;

	{
		MenuItem *item = GetParentMenuItem();
		if ( item && input()->GetFocus() == item->GetVParent() && m_iInputMode == MOUSE )
		{
			MoveToFront();
			return;
		}
		PostActionSignal( new KeyValues( "MenuClose" ) );
		SetVisible( false );
	}
}

