#include "vgui_controls/MenuItem.h"
#include "vgui_controls/Menu.h"
#include "vgui_controls/TextImage.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"
#include "vgui/IVGui.h"
#include "vgui/KeyValues.h"
#include <stdlib.h>

using namespace vgui2;

class MenuItemCheckImage : public TextImage
{
public:
	MenuItemCheckImage( MenuItem *item ) : TextImage( "g" )
	{
		_menuItem = item;
		TextImage::SetSize( 20, 13 );
	}
	virtual void Paint()
	{
		DrawSetTextFont( GetFont() );
		DrawSetTextColor( _menuItem->GetBgColor() );
		DrawPrintChar( 0, 0, 'g' );
		if ( _menuItem->IsChecked() )
		{
			if ( _menuItem->IsEnabled() )
			{
				DrawSetTextColor( _menuItem->GetButtonFgColor() );
				DrawPrintChar( 0, 2, 'a' );
			}
			else if ( !_menuItem->IsEnabled() )
			{
				DrawSetTextColor( _menuItem->GetDisabledFgColor1() );
				DrawPrintChar( 1, 3, 'a' );
				DrawSetTextColor( _menuItem->GetDisabledFgColor2() );
				DrawPrintChar( 0, 2, 'a' );
			}
		}
	}
private:
	MenuItem *_menuItem;
};

MenuItem::MenuItem( Menu *parent, const char *panelName, const char *text,
	Menu *cascadeMenu, bool checkable ) : Button( parent, panelName, text )
{
	m_pCascadeMenu = cascadeMenu;
	m_bCheckable = checkable;
	Button::SetButtonActivationType( Button::ACTIVATE_ONRELEASED );
	m_pUserData = NULL;
	Init();
}

MenuItem::MenuItem( Menu *parent, const char *panelName, const wchar_t *wszText,
	Menu *cascadeMenu, bool checkable ) : Button( parent, panelName, wszText )
{
	m_pCascadeMenu = cascadeMenu;
	m_bCheckable = checkable;
	Button::SetButtonActivationType( Button::ACTIVATE_ONRELEASED );
	m_pUserData = NULL;
	Init();
}

MenuItem::~MenuItem()
{
	delete m_pCascadeMenu;
	delete m_pCascadeArrow;
	delete m_pCheck;
	if ( m_pUserData ) m_pUserData->deleteThis();
}

void MenuItem::Init()
{
	m_pCascadeArrow = NULL;
	m_pCheck = NULL;
	if ( m_pCascadeMenu )
	{
		m_pCascadeMenu->SetParent( this );
		m_pCascadeArrow = new TextImage( "4" );
		m_pCascadeMenu->AddActionSignalTarget( this );
	}
	else if ( m_bCheckable )
	{
		SetTextImageIndex( 1 );
		m_pCheck = new MenuItemCheckImage( this );
		SetImageAtIndex( 0, m_pCheck, CHECK_INSET );
		SetChecked( false );
	}
	SetButtonBorderEnabled( false );
	SetContentAlignment( Label::a_west );
	SetUseCaptureMouse( false );
	SetContentAlignment( Label::a_west );
}

Menu *MenuItem::GetParentMenu() { return (Menu *)GetParent(); }

void MenuItem::PerformLayout()
{
	Button::PerformLayout();
	if ( m_pCascadeArrow ) m_pCascadeArrow->SetColor( GetButtonFgColor() );
}

void MenuItem::CloseCascadeMenu()
{
	if ( m_pCascadeMenu )
	{
		if ( m_pCascadeMenu->IsVisible() ) m_pCascadeMenu->SetVisible( false );
		SetArmed( false );
	}
}

void MenuItem::OnCursorMoved( int x, int y )
{
	if ( GetParentMenu()->GetMenuMode() == Menu::KEYBOARD ) OnCursorEntered();
	Panel::CallParentFunction( new KeyValues( "OnCursorMoved", "x", x, "y", y ) );
}

void MenuItem::OnCursorEntered()
{
	KeyValues *msg = new KeyValues( "CursorEnteredMenuItem" );
	msg->SetInt( "VPanel", GetVPanel() );
	ivgui()->PostMessage( GetVParent(), msg, 0, 0.0f );
}

void MenuItem::OnCursorExited()
{
	KeyValues *msg = new KeyValues( "CursorExitedMenuItem" );
	msg->SetInt( "VPanel", GetVPanel() );
	ivgui()->PostMessage( GetVParent(), msg, 0, 0.0f );
}

void MenuItem::OnKeyCodeReleased( KeyCode code )
{
	bool bFallthrough = false;
	if ( code == KEY_ESCAPE || code == KEY_F4 )
		GetParentMenu()->OnKeyCodeTyped( code );
	else
	{
		bFallthrough = GetParentMenu()->GetMenuMode() != Menu::KEYBOARD || !m_pCascadeMenu;
		if ( bFallthrough )
			Button::OnKeyCodeReleased( code );
	}
}

void MenuItem::ArmItem()
{
	OnArmed();
	GetParentMenu()->CloseOtherMenus( this );
	SetArmed( true );
	Menu *parent = GetParentMenu();
	if ( parent ) parent->ForceCalculateWidth();
	Repaint();
}

void MenuItem::DisarmItem()
{
	OnDisarmed();
	if ( !m_pCascadeMenu ) Button::OnCursorExited();
	Menu *parent = GetParentMenu();
	if ( parent ) parent->ForceCalculateWidth();
	Repaint();
}

bool MenuItem::IsItemArmed() { return Button::IsArmed(); }
void MenuItem::OnKillFocus() { GetParentMenu()->OnKillFocus(); }

void MenuItem::FireActionSignal()
{
	if ( !m_pCascadeMenu )
	{
		KeyValues *kv = new KeyValues( "MenuItemSelected" );
		kv->SetPtr( "panel", this );
		ivgui()->PostMessage( GetVParent(), kv, GetVPanel(), 0.0f );
		Button::FireActionSignal();
		if ( m_bCheckable ) SetChecked( !m_bChecked );
	}
	else
	{
		if ( GetParentMenu()->GetMenuMode() == Menu::KEYBOARD ) OpenCascadeMenu();
	}
}

void MenuItem::OpenCascadeMenu()
{
	if ( m_pCascadeMenu )
	{
		m_pCascadeMenu->PerformLayout();
		m_pCascadeMenu->SetVisible( true );
		ArmItem();
	}
}

bool MenuItem::HasMenu() { return m_pCascadeMenu != NULL; }

void MenuItem::ApplySchemeSettings( IScheme *pScheme )
{
	Button::ApplySchemeSettings( pScheme );
	SetDefaultColor( GetSchemeColor( "Menu/FgColor", GetFgColor(), pScheme ),
		GetSchemeColor( "Menu/BgColor", GetBgColor(), pScheme ) );
	SetArmedColor( GetSchemeColor( "Menu/ArmedFgColor", GetFgColor(), pScheme ),
		GetSchemeColor( "Menu/ArmedBgColor", GetBgColor(), pScheme ) );
	SetDepressedColor( GetSchemeColor( "Menu/ArmedFgColor", GetFgColor(), pScheme ),
		GetSchemeColor( "Menu/ArmedBgColor", GetBgColor(), pScheme ) );
	SetTextInset( atoi( pScheme->GetResourceString( "Menu/TextInset" ) ), 0 );
	if ( m_pCascadeArrow )
	{
		m_pCascadeArrow->SetFont( pScheme->GetFontEx( "Marlett", IsProportional(), Panel::IsHDProportional() ) );
		m_pCascadeArrow->ResizeImageToContent();
		AddImage( m_pCascadeArrow, 0 );
	}
	else if ( m_bCheckable )
	{
		((TextImage *)m_pCheck)->SetFont( pScheme->GetFontEx( "Marlett", IsProportional(), Panel::IsHDProportional() ) );
		SetImageAtIndex( 0, m_pCheck, CHECK_INSET );
		((TextImage *)m_pCheck)->ResizeImageToContent();
	}
	Menu *parent = GetParentMenu();
	if ( parent ) parent->ForceCalculateWidth();
}

void MenuItem::GetTextImageSize( int &wide, int &tall ) { GetTextImage()->GetSize( wide, tall ); }
void MenuItem::SetTextImageSize( int wide, int tall ) { GetTextImage()->SetSize( wide, tall ); }

void MenuItem::GetArrowImageSize( int &wide, int &tall )
{
	wide = 0; tall = 0;
	if ( m_pCascadeArrow ) m_pCascadeArrow->GetSize( wide, tall );
}

void MenuItem::GetCheckImageSize( int &wide, int &tall )
{
	wide = 0; tall = 0;
	if ( m_pCheck )
	{
		((TextImage *)m_pCheck)->ResizeImageToContent();
		m_pCheck->GetSize( wide, tall );
		wide += CHECK_INSET;
	}
}

Menu *MenuItem::GetMenu() { return m_pCascadeMenu; }
IBorder *MenuItem::GetBorder( bool depressed, bool armed, bool selected, bool keyfocus ) { return NULL; }

void MenuItem::OnKeyModeSet()
{
	ivgui()->PostMessage( GetVParent(), new KeyValues( "KeyModeSet" ), GetVPanel(), 0.0f );
}

bool MenuItem::IsCheckable() { return m_bCheckable; }
bool MenuItem::IsChecked() { return m_bChecked; }
void MenuItem::SetChecked( bool state ) { if ( m_bCheckable ) m_bChecked = state; }
bool MenuItem::CanBeDefaultButton() { return false; }

KeyValues *MenuItem::GetUserData()
{
	if ( HasMenu() ) return m_pCascadeMenu->GetItemUserData( m_pCascadeMenu->GetActiveItem() );
	return m_pUserData;
}

void MenuItem::SetUserData( const KeyValues *kv )
{
	if ( m_pUserData ) m_pUserData->deleteThis();
	if ( kv ) m_pUserData = kv->MakeCopy();
}
