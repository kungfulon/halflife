#include "vgui_controls/MenuButton.h"
#include "vgui_controls/Menu.h"
#include "vgui_controls/Controls.h"
#include "vgui/IInput.h"
#include "vgui/ISurface.h"
#include "vgui/IVGui.h"
#include "vgui/KeyValues.h"

using namespace vgui2;

MenuButton::MenuButton( Panel *parent, const char *panelName, const char *text )
	: Button( parent, panelName, text )
{
	SetUseCaptureMouse( false );
	SetButtonActivationType( ACTIVATE_ONPRESSED );
	m_pMenu = NULL;
	m_iDirection = DOWN;
}

MenuButton::~MenuButton()
{
}

void MenuButton::SetMenu( Menu *menu )
{
	m_pMenu = menu;
	if ( menu )
	{
		menu->SetVisible( false );
		m_pMenu->AddActionSignalTarget( this );
		m_pMenu->SetParent( this );
	}
}

void MenuButton::DrawFocusBorder( int tx0, int ty0, int tx1, int ty1 )
{
}

void MenuButton::SetOpenDirection( MenuDirection_e direction )
{
	m_iDirection = direction;
}

void MenuButton::SetOpenOffsetY( int yOffset )
{
	_openOffsetY = yOffset;
}

bool MenuButton::CanBeDefaultButton()
{
	return false;
}

void MenuButton::HideMenu()
{
	if ( m_pMenu )
	{
		m_pMenu->SetVisible( false );
		Button::ForceDepressed( false );
		Repaint();
		OnHideMenu( m_pMenu );
	}
}

void MenuButton::OnMenuClose()
{
	HideMenu();
	PostActionSignal( new KeyValues( "MenuClose" ) );
}

void MenuButton::DoClick()
{
	if ( !m_pMenu )
	{
		return;
	}
	if ( m_pMenu->IsVisible() )
	{
		HideMenu();
		return;
	}
	if ( !m_pMenu->IsEnabled() )
	{
		return;
	}
	m_pMenu->PerformLayout();
	int x, y, wide, tall;
	GetSize( wide, tall );
	if ( m_iDirection == CURSOR )
	{
		input()->GetCursorPos( x, y );
	}
	else if ( m_iDirection == ALIGN_WITH_PARENT && GetVParent() )
	{
		x = 0;
		y = tall;
		ParentLocalToScreen( x, y );
		x--;
		y += _openOffsetY;
	}
	else
	{
		x = 0;
		y = tall;
		LocalToScreen( x, y );
	}
	int mwide, mtall, bwide, btall;
	m_pMenu->GetSize( mwide, mtall );
	GetSize( bwide, btall );
	switch ( m_iDirection )
	{
	case UP:
		y = y - mtall - btall;
		m_pMenu->SetPos( x, y - 1 );
		break;
	case DOWN:
		m_pMenu->SetPos( x, y + 1 );
		break;
	default:
		m_pMenu->SetPos( x + 1, y + 1 );
		break;
	}
	int wx, wy, ww, wt, mx, my, mw, mt;
	m_pMenu->GetBounds( mx, my, mw, mt );
	surface()->GetWorkspaceBounds( wx, wy, ww, wt );
	if ( mx < wx )
	{
		mx = wx;
	}
	if ( (int)( (unsigned int)mw + (unsigned int)mx ) > wx + ww )
	{
		mx = wx + ww - mw;
	}
	m_pMenu->SetBounds( mx, my, mw, mt );
	MoveToFront();
	OnShowMenu( m_pMenu );
	Button::ForceDepressed( true );
	m_pMenu->SetVisible( true );
	m_pMenu->RequestFocus( 0 );
}

void MenuButton::OnKillFocus()
{
	if ( !m_pMenu->HasFocus() )
	{
		HideMenu();
	}
	Button::OnKillFocus();
}

void MenuButton::OnKeyCodeTyped( KeyCode code )
{
	bool shift = input()->IsKeyDown( KEY_LSHIFT ) || input()->IsKeyDown( KEY_RSHIFT );
	bool ctrl = input()->IsKeyDown( KEY_LCONTROL ) || input()->IsKeyDown( KEY_RCONTROL );
	bool alt = input()->IsKeyDown( KEY_LALT ) || input()->IsKeyDown( KEY_RALT );
	if ( !shift && !ctrl && !alt )
	{
		switch ( code )
		{
		case KEY_ENTER:
			DoClick();
			break;
		default:
			break;
		}
	}
	Panel::OnKeyCodeTyped( code );
}

void MenuButton::OnCursorEntered()
{
	Button::OnCursorEntered();
	KeyValues *msg = new KeyValues( "CursorEnteredMenuButton" );
	msg->SetInt( "VPanel", GetVPanel() );
	ivgui()->PostMessage( GetVParent(), msg, 0, 0.0f );
}
