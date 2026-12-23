#include "../../common/compiler.h"
#include "vgui_controls/ComboBox.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Menu.h"
#include "vgui_controls/MenuItem.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "vgui/IInput.h"
#include "vgui/Cursor.h"
#include "vgui/KeyValues.h"
#include HLSDK_ALLOCA_HEADER
#include <wchar.h>
#include <wctype.h>
#include "../../common/stricmp.h"

using namespace vgui2;

namespace vgui2
{
	class ComboBoxButton : public Button
	{
	private:
		Color m_DisabledBgColor;
		IImage *m_pImage;
	public:
		ComboBoxButton( ComboBox *parent, const char *panelName, const char *text );
		virtual void ApplySchemeSettings( IScheme *pScheme );
		virtual IBorder *GetBorder( bool depressed, bool armed, bool selected, bool keyfocus );
		virtual void OnCursorExited();
		virtual Color GetButtonBgColor() { return IsEnabled() ? Button::GetButtonBgColor() : m_DisabledBgColor; }

	};
}

ComboBoxButton::ComboBoxButton( ComboBox *parent, const char *panelName, const char *text )
	: Button( parent, panelName, "" )
{
	SetButtonActivationType( ACTIVATE_ONPRESSED );
	m_pImage = scheme()->GetImage( text, false );
}

IBorder *ComboBoxButton::GetBorder( bool depressed, bool armed, bool selected, bool keyfocus ) { return NULL; }
void ComboBoxButton::OnCursorExited() { Panel::CallParentFunction( new KeyValues( "CursorExited" ) ); }

void ComboBoxButton::ApplySchemeSettings( IScheme *pScheme )
{
	Button::ApplySchemeSettings( pScheme );
	SetDefaultBorder( pScheme->GetBorder( "ScrollBarButtonBorder" ) );
	SetArmedColor( GetSchemeColor( "MenuButton/ArmedArrowColor", pScheme ),
		GetSchemeColor( "MenuButton/ButtonBgColor", pScheme ) );
	SetDepressedColor( GetSchemeColor( "MenuButton/ArmedArrowColor", pScheme ),
		GetSchemeColor( "MenuButton/ButtonBgColor", pScheme ) );
	SetDefaultColor( GetSchemeColor( "MenuButton/ButtonArrowColor", pScheme ),
		GetSchemeColor( "MenuButton/ButtonBgColor", pScheme ) );
	m_DisabledBgColor = GetSchemeColor( "ControlBG", pScheme );
	if ( m_pImage ) AddImage( m_pImage, 0 );
}

ComboBox::ComboBox( Panel *parent, const char *panelName, int numLines, bool allowEdit )
	: TextEntry( parent, panelName )
{
	TextEntry::SetEditable( allowEdit );
	TextEntry::SetHorizontalScrolling( false );
	m_pDropDown = new Menu( this, NULL );
	m_pDropDown->Panel::AddActionSignalTarget( this );
	m_pButton = new ComboBoxButton( this, NULL, "resource/icon_down" );
	m_pButton->Button::SetCommand( "ButtonClicked" );
	m_pButton->AddActionSignalTarget( this );
	SetNumberOfEditLines( numLines );
	m_bHighlight = false;
	m_iDirection = DOWN;
	m_iOpenOffsetY = 0;
}

ComboBox::~ComboBox() { delete m_pDropDown; delete m_pButton; }
void ComboBox::SetNumberOfEditLines( int numLines ) { m_pDropDown->SetNumberOfVisibleItems( numLines ); }
int ComboBox::AddItem( const char *itemText, const KeyValues *userData )
{
	return m_pDropDown->AddMenuItem( itemText, new KeyValues( "SetText", "text", itemText ), this, userData );
}
int ComboBox::AddItem( const wchar_t *itemText, const KeyValues *userData )
{
	char *text = (char *)HLSDK_ALLOCA( wcslen( itemText ) + 1 );
	localize()->ConvertUnicodeToANSI( itemText, text, wcslen( itemText ) + 1 );
	return m_pDropDown->AddMenuItem( text, new KeyValues( "SetText", "text", itemText ), this, userData );
}
bool ComboBox::UpdateItem( int itemID, const char *itemText, const KeyValues *userData )
{
	if ( !m_pDropDown->IsValidMenuID( itemID ) )
	{
		return false;
	}
	m_pDropDown->UpdateMenuItem( itemID, itemText, new KeyValues( "SetText", "text", itemText ), userData );
	InvalidateLayout( false, false );
	return true;
}
bool ComboBox::UpdateItem( int itemID, const wchar_t *itemText, const KeyValues *userData )
{
	if ( !m_pDropDown->IsValidMenuID( itemID ) )
	{
		return false;
	}
	char *text = (char *)HLSDK_ALLOCA( wcslen( itemText ) + 1 );
	localize()->ConvertUnicodeToANSI( itemText, text, wcslen( itemText ) + 1 );
	m_pDropDown->UpdateMenuItem( itemID, itemText, new KeyValues( "SetText", "text", text ), userData );
	InvalidateLayout( false, false );
	return true;
}
bool ComboBox::IsItemIDValid( int itemID ) { return m_pDropDown->IsValidMenuID( itemID ); }
void ComboBox::SetItemEnabled( const char *itemText, bool state ) { m_pDropDown->SetItemEnabled( itemText, state ); }
void ComboBox::SetItemEnabled( int itemID, bool state ) { m_pDropDown->SetItemEnabled( itemID, state ); }
void ComboBox::DeleteAllItems() { m_pDropDown->DeleteAllItems(); }
int ComboBox::GetItemCount() { return m_pDropDown->GetItemCount(); }
void ComboBox::ActivateItem( int itemID ) { m_pDropDown->ActivateItem( itemID ); }
void ComboBox::ActivateItemByRow( int row ) { m_pDropDown->ActivateItemByRow( row ); }
void ComboBox::SetMenu( Menu *menu )
{
	if ( m_pDropDown ) m_pDropDown->MarkForDeletion();
	m_pDropDown = menu;
}
void ComboBox::PerformLayout()
{
	int wide, tall;
	GetPaintSize( wide, tall );
	TextEntry::PerformLayout();
	m_pButton->Panel::SetBounds( wide - Panel::GetProportionalScaledValue( 20 ), Panel::GetProportionalScaledValue( 2 ),
		Panel::GetProportionalScaledValue( 16 ), tall - Panel::GetProportionalScaledValue( 2 ) );
	if ( IsEditable() ) SetCursor( dc_ibeam );
	else SetCursor( dc_arrow );
	m_pButton->SetEnabled( IsEnabled() );
	DoMenuLayout();
}
void ComboBox::DoMenuLayout()
{
	int x, y, wide, tall;
	Panel::GetSize( wide, tall );
	if ( m_iDirection == CURSOR ) input()->GetCursorPos( x, y );
	else if ( m_iDirection == ALIGN_WITH_PARENT && GetVParent() )
	{
		x = 0;
		y = tall;
		Panel::ParentLocalToScreen( x, y );
		x -= Panel::GetProportionalScaledValue( 1 );
		y += m_iOpenOffsetY;
	}
	else
	{
		x = 0;
		y = tall;
		Panel::LocalToScreen( x, y );
	}
	int mwide, mtall, bwide, btall;
	m_pDropDown->Panel::GetSize( mwide, mtall );
	Panel::GetSize( bwide, btall );
	switch ( m_iDirection )
	{
	case UP:
		y = y - mtall - btall;
		m_pDropDown->Panel::SetPos( x, y - Panel::GetProportionalScaledValue( 1 ) );
		break;
	case DOWN:
		m_pDropDown->Panel::SetPos( x, y + Panel::GetProportionalScaledValue( 1 ) );
		break;
	default:
		m_pDropDown->Panel::SetPos( x + Panel::GetProportionalScaledValue( 1 ), y + Panel::GetProportionalScaledValue( 1 ) );
		break;
	}
	m_pDropDown->SetFixedWidth( Panel::GetWide() );
}
void ComboBox::SortItems() {}

int ComboBox::GetActiveItem() { return m_pDropDown->GetActiveItem(); }

KeyValues *ComboBox::GetActiveItemUserData() { return m_pDropDown->GetItemUserData( GetActiveItem() ); }

KeyValues *ComboBox::GetItemUserData( int itemID ) { return m_pDropDown->GetItemUserData( itemID ); }

bool ComboBox::IsDropdownVisible() { return m_pDropDown->IsVisible(); }

void ComboBox::ApplySchemeSettings( IScheme *pScheme )
{
	TextEntry::ApplySchemeSettings( pScheme );
	SetBorder( pScheme->GetBorder( "ComboBoxBorder" ) );
}

void ComboBox::SetDropdownButtonVisible( bool state ) { m_pButton->SetVisible( state ); }

void ComboBox::OnMousePressed( MouseCode code )
{
	if ( !m_pDropDown ) return;
	if ( !IsEnabled() ) return;
	if ( !IsCursorOver() )
	{
		HideMenu();
	}
	else if ( IsEditable() )
	{
		TextEntry::OnMousePressed( code );
		HideMenu();
	}
	else
	{
		RequestFocus( 0 );
		DoClick();
	}
}

void ComboBox::OnMouseDoublePressed( MouseCode code )
{
	if ( IsEditable() ) TextEntry::OnMouseDoublePressed( code );
	else OnMousePressed( code );
}

void ComboBox::OnCommand( const char *command )
{
	if ( !stricmp( command, "ButtonClicked" ) ) DoClick();
	Panel::OnCommand( command );
}

void ComboBox::OnSetText( const wchar_t *newtext )
{
	const wchar_t *text = newtext;
	if ( *text == '#' )
	{
		char cbuf[255];
		localize()->ConvertUnicodeToANSI( text, cbuf, sizeof( cbuf ) );
		StringIndex_t unlocalizedTextSymbol = localize()->FindIndex( &cbuf[1] );
		if ( unlocalizedTextSymbol != (StringIndex_t)-1 ) text = localize()->GetValueByIndex( unlocalizedTextSymbol );
	}
	wchar_t wbuf[255];
	GetText( wbuf, 254 );
	if ( wcscmp( wbuf, text ) )
	{
		SetText( text );
		PostActionSignal( new KeyValues( "TextChanged", "text", text ) );
		Repaint();
	}
	HideMenu();
}

void ComboBox::HideMenu()
{
	if ( m_pDropDown )
	{
		m_pDropDown->SetVisible( false );
		Repaint();
		OnHideMenu( m_pDropDown );
	}
}

void ComboBox::ShowMenu()
{
	if ( m_pDropDown )
	{
		m_pDropDown->SetVisible( false );
		DoClick();
	}
}

void ComboBox::OnKillFocus() { TextEntry::SelectNoText(); }

void ComboBox::OnMenuClose()
{
	HideMenu();
	if ( HasFocus() ) TextEntry::SelectAllText( false );
	else if ( m_bHighlight )
	{
		m_bHighlight = false;
		RequestFocus( 0 );
	}
	else if ( IsCursorOver() )
	{
		TextEntry::SelectAllText( false );
		OnCursorEntered();
		RequestFocus( 0 );
	}
	else m_pButton->SetArmed( false );
}

void ComboBox::DoClick()
{
	int itemToSelect = -1;
	int i;
	wchar_t comboBoxContents[255];
	if ( m_pDropDown->IsVisible() )
	{
		HideMenu();
		return;
	}
	if ( !m_pDropDown->IsEnabled() ) return;
	
	{
		m_pDropDown->PerformLayout();
		GetText( comboBoxContents, 255 );
		for ( i = 0; i < m_pDropDown->GetItemCount(); ++i )
		{
			wchar_t menuItemName[255];
			int menuID = m_pDropDown->GetMenuID( i );
			m_pDropDown->GetMenuItem( menuID )->GetText( menuItemName, 255 );
			if ( !wcscmp( menuItemName, comboBoxContents ) )
			{
				itemToSelect = i;
				break;
			}
		}
		if ( itemToSelect >= 0 ) m_pDropDown->SetCurrentlyHighlightedItem( itemToSelect );
		DoMenuLayout();
		MoveToFront();
		OnShowMenu( m_pDropDown );
		m_pDropDown->SetVisible( true );
		m_pDropDown->RequestFocus( 0 );
		TextEntry::SelectNoText();
		m_pButton->SetArmed( true );
		Repaint();
	}
}

void ComboBox::OnCursorEntered()
{
	m_pButton->OnCursorEntered();
	TextEntry::OnCursorEntered();
}

void ComboBox::OnCursorExited()
{
	if ( !m_pDropDown->IsVisible() )
	{
		m_pButton->SetArmed( false );
		TextEntry::OnCursorExited();
	}
}

void ComboBox::OnMenuItemSelected() { m_bHighlight = true; Repaint(); }

void ComboBox::OnSizeChanged( int wide, int tall )
{
	TextEntry::OnSizeChanged( wide, tall );
	PerformLayout();
	int bwide, btall;
	m_pButton->Panel::GetSize( bwide, btall );
	TextEntry::SetDrawWidth( wide - bwide );
}

void ComboBox::OnSetFocus()
{
	TextEntry::OnSetFocus();
	GotoTextEnd();
	TextEntry::SelectAllText( false );
}

void ComboBox::OnKeyCodeTyped( KeyCode code )
{
	bool bFallthrough = true;
	switch ( code )
	{
	case KEY_ENTER:
	case KEY_SPACE:
		DoClick();
		bFallthrough = false;
		break;
	case KEY_UP:
		if ( m_pDropDown->IsVisible() )
		{
			MoveAlongMenuItemList( -1 );
			bFallthrough = false;
		}
		break;
	case KEY_DOWN:
		if ( m_pDropDown->IsVisible() )
		{
			MoveAlongMenuItemList( 1 );
			bFallthrough = false;
		}
		break;
	}
	if ( bFallthrough )
		TextEntry::OnKeyCodeTyped( code );
}

void ComboBox::OnKeyTyped( wchar_t unichar )
{
	if ( IsEditable() )
	{
		TextEntry::OnKeyTyped( unichar );
		return;
	}

	int itemToSelect = m_pDropDown->GetActiveItem();
	if ( itemToSelect < 0 )
	{
		itemToSelect = 0;
	}

	int i;
	wchar_t menuItemName[255];

	i = itemToSelect + 1;
	if ( i >= m_pDropDown->GetItemCount() )
	{
		i = 0;
	}

	while ( i != itemToSelect )
	{
		int menuID = m_pDropDown->GetMenuID( i );
		m_pDropDown->GetMenuItem( menuID )->GetText( menuItemName, 254 );

		if ( towlower( menuItemName[0] ) == towlower( unichar ) )
		{
			itemToSelect = i;
			break;
		}

		++i;
		if ( i >= m_pDropDown->GetItemCount() )
		{
			i = 0;
		}
	}

	if ( itemToSelect >= 0 && itemToSelect < m_pDropDown->GetItemCount() )
	{
		int menuID = m_pDropDown->GetMenuID( itemToSelect );
		m_pDropDown->GetMenuItem( menuID )->GetText( menuItemName, 255 );
		OnSetText( menuItemName );
		TextEntry::SelectAllText( false );
		m_pDropDown->ActivateItem( itemToSelect );
	}
	else
	{
		TextEntry::OnKeyTyped( unichar );
	}
}

void ComboBox::MoveAlongMenuItemList( int direction )
{
	int itemToSelect = -1;
	wchar_t menuItemName[255];
	int i;
	wchar_t comboBoxContents[255];
	GetText( comboBoxContents, 254 );
	for ( i = 0; i < m_pDropDown->GetItemCount(); ++i )
	{
		int menuID = m_pDropDown->GetMenuID( i );
		m_pDropDown->GetMenuItem( menuID )->GetText( menuItemName, 254 );
		if ( !wcscmp( menuItemName, comboBoxContents ) )
		{
			itemToSelect = i;
			break;
		}
	}
	if ( itemToSelect >= 0 )
	{
		int newItem = itemToSelect + direction;
		if ( newItem < 0 ) newItem = 0;
		else if ( newItem >= m_pDropDown->GetItemCount() ) newItem = m_pDropDown->GetItemCount() - 1;
		int menuID = m_pDropDown->GetMenuID( newItem );
		m_pDropDown->GetMenuItem( menuID )->GetText( menuItemName, 255 );
		OnSetText( menuItemName );
		TextEntry::SelectAllText( false );
		m_pDropDown->ActivateItem( newItem );
	}
}

void ComboBox::SetOpenDirection( MenuDirection_e direction ) { m_iDirection = direction; }

void ComboBox::SetUseFallbackFont( bool bState, HFont hFallback )
{
	TextEntry::SetUseFallbackFont( bState, hFallback );
	m_pDropDown->Menu::SetUseFallbackFont( bState, hFallback );
}
