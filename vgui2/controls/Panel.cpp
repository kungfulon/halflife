#include "vgui_controls/PHandle.h"
#include "vgui_controls/Tooltip.h"
#include "vgui_controls/Panel.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"
#include "vgui/IPanel.h"
#include "vgui/IVGui.h"
#include "vgui_controls/BuildGroup.h"
#include "vgui_controls/HTML.h"
#include "IKeyValues.h"
#include "vgui/KeyValues.h"
#include "utldict.h"
#include "vgui/Cursor.h"
#include "MemPool.h"
#include <strings.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

using namespace vgui2;

__attribute__((no_reorder)) const char *Panel::GetPanelClassName();

void PreparePanelMessageMap( PanelMessageMap *panelMap );

Panel::Panel()
{
	Init( 0, 0, 64, 24 );
}

Panel::Panel( Panel *parent )
{
	Init( 0, 0, 64, 24 );
	SetParent( parent );
}

Panel::Panel( Panel *parent, const char *panelName )
{
	Init( 0, 0, 64, 24 );
	SetName( panelName );
	SetParent( parent );
	SetBuildModeEditable( true );
}

Panel::Panel( Panel *parent, const char *panelName, HScheme scheme )
{
	Init( 0, 0, 64, 24 );
	SetName( panelName );
	SetParent( parent );
	SetBuildModeEditable( true );
	SetScheme( scheme );
}

void Panel::Init( int x, int y, int wide, int tall )
{
	_vpanel = ivgui()->AllocPanel();
	ipanel()->Init( _vpanel, this );
	m_pTooltips = NULL;
	SetPos( x, y );
	SetSize( wide, tall );
	_needsRepaint = false;
	_markedForDeletion = false;
	_autoDelete = true;
	_autoResizeDirection = AUTORESIZE_NO;
	_pinCorner = PIN_TOPLEFT;
	_cursor = dc_arrow;
	_needsLayout = true;
	_needsSchemeUpdate = true;
	_border = NULL;
	_buildGroup = NULL;
	_paintBorderEnabled = true;
	_paintBackgroundEnabled = true;
	_paintEnabled = true;
	_postChildPaintEnabled = false;
	_panelName = NULL;
	_tabPosition = 0;
	m_bProportional = false;
	m_eIsHDProportional = HD_PROPORTIONAL_USE_PARENT;
	m_iScheme = 0;
	_buildModeFlags = 0;
	m_bInPerformLayout = false;
}



void Panel::MakeReadyForUse()
{
	surface()->SolveTraverse( GetVPanel(), true );
}

void Panel::SetName( const char *panelName )
{
	if ( _panelName )
	{
		delete [] _panelName;
		_panelName = NULL;
	}
	if ( panelName )
	{
		_panelName = new char[strlen( panelName ) + 1];
		strcpy( _panelName, panelName );
	}
}

__attribute__((no_reorder)) const char *Panel::GetName()
{
	return _panelName ? _panelName : "";
}



__attribute__((no_reorder)) const char *Panel::GetClassName()
{
	PanelMessageMap *panelMap = GetMessageMap();
	return panelMap ? panelMap->pfnClassName() : "Panel";
}

void Panel::SetPos( int x, int y )
{
	ipanel()->SetPos( GetVPanel(), x, y );
}

void Panel::GetPos( int &x, int &y )
{
	ipanel()->GetPos( GetVPanel(), x, y );
}

void Panel::SetSize( int wide, int tall )
{
	ipanel()->SetSize( GetVPanel(), wide, tall );
}

void Panel::GetSize( int &wide, int &tall )
{
	ipanel()->GetSize( GetVPanel(), wide, tall );
}

void Panel::SetBounds( int x, int y, int wide, int tall )
{
	SetPos( x, y );
	SetSize( wide, tall );
}

void Panel::GetBounds( int &x, int &y, int &wide, int &tall )
{
	GetPos( x, y );
	GetSize( wide, tall );
}





void Panel::SetVisible( bool state )
{
	ipanel()->SetVisible( GetVPanel(), state );
	for ( int i = 0; i < GetChildCount(); i++ )
	{
		HTML *html = dynamic_cast<HTML *>( GetChild( i ) );
		if ( html )
		{
			html->SetVisible( state );
		}
	}
}



void Panel::SetEnabled( bool state )
{
	if ( ipanel()->IsEnabled( GetVPanel() ) != state )
	{
		ipanel()->SetEnabled( GetVPanel(), state );
		InvalidateLayout( false, false );
		Repaint();
	}
}







void Panel::SetHDProportional( bool bIsProportional )
{
	m_eIsHDProportional = bIsProportional ? HD_PROPORTIONAL_ENABLED : HD_PROPORTIONAL_USE_PARENT;
	if ( bIsProportional && !m_bProportional )
	{
		SetProportional( true );
	}
}

void Panel::SetHDProportional( eHDProportionalStyle eStyle )
{
	m_eIsHDProportional = eStyle;
	if ( eStyle == HD_PROPORTIONAL_ENABLED && !m_bProportional )
	{
		SetProportional( true );
	}
}

bool Panel::IsHDProportional()
{
	Panel *pPanel = this;
	while ( pPanel )
	{
		if ( pPanel->m_eIsHDProportional == HD_PROPORTIONAL_ENABLED )
		{
			return true;
		}
		if ( pPanel->m_eIsHDProportional == HD_PROPORTIONAL_USE_PARENT )
		{
			pPanel = pPanel->GetParent();
		}
		else
		{
			break;
		}
	}
	return false;
}



void Panel::PaintTraverse( bool repaint, bool allowForce )
{
	if ( !IsVisible() )
	{
		return;
	}
	if ( _needsRepaint && allowForce )
	{
		repaint = true;
	}
	if ( allowForce )
	{
		_needsRepaint = false;
	}

	int clipRect[4];
	ipanel()->GetClipRect( GetVPanel(), clipRect[0], clipRect[1], clipRect[2], clipRect[3] );
	if ( clipRect[2] <= clipRect[0] || clipRect[3] <= clipRect[1] )
	{
		repaint = false;
	}
	if ( repaint && ( _paintBorderEnabled || _paintBackgroundEnabled || _paintEnabled ) )
	{
		surface()->PushMakeCurrent( GetVPanel(), false );
		if ( _paintBackgroundEnabled )
		{
			PaintBackground();
		}
		surface()->PopMakeCurrent( GetVPanel() );
		surface()->PushMakeCurrent( GetVPanel(), true );
		if ( _paintEnabled )
		{
			Paint();
		}
		surface()->PopMakeCurrent( GetVPanel() );
	}

	int childCount = ipanel()->GetChildCount( GetVPanel() );
	for ( int i = 0; i < childCount; i++ )
	{
		VPANEL child = ipanel()->GetChild( GetVPanel(), i );
		if ( surface()->ShouldPaintChildPanel( child ) )
		{
			ipanel()->PaintTraverse( child, repaint, allowForce );
		}
		else
		{
			surface()->Invalidate( child );
			ipanel()->PaintTraverse( child, false, false );
		}
	}

	if ( repaint && _paintBorderEnabled && _border )
	{
		surface()->PushMakeCurrent( GetVPanel(), false );
		PaintBorder();
		surface()->PopMakeCurrent( GetVPanel() );
	}
	if ( repaint )
	{
		if ( IsBuildGroupEnabled() )
		{
			CUtlVector<PHandle> *controlGroup = _buildGroup->GetControlGroup();
			for ( int i = 0; i < controlGroup->Size(); i++ )
			{
				surface()->PushMakeCurrent( ( *controlGroup )[i].Get()->GetVPanel(), false );
				( *controlGroup )[i].Get()->PaintBuildOverlay();
				surface()->PopMakeCurrent( ( *controlGroup )[i].Get()->GetVPanel() );
			}
			_buildGroup->DrawRulers();
		}
	}
	if ( repaint && _postChildPaintEnabled )
	{
		surface()->PushMakeCurrent( GetVPanel(), false );
		PostChildPaint();
		surface()->PopMakeCurrent( GetVPanel() );
	}
	surface()->SwapBuffers( GetVPanel() );
}



void Panel::PaintBackground()
{
	int wide, tall;
	GetSize( wide, tall );
	Color col;
	col = GetBgColor();
	surface()->DrawSetColor( col );
	surface()->DrawFilledRect( 0, 0, wide, tall );
}





void Panel::PaintBuildOverlay()
{
	int wide, tall;
	GetSize( wide, tall );
	surface()->DrawSetColor( 0, 0, 0, 255 );
	surface()->DrawFilledRect( 0, 0, wide, 2 );
	surface()->DrawFilledRect( 0, tall - 2, wide, tall );
	surface()->DrawFilledRect( 0, 2, 2, tall - 2 );
	surface()->DrawFilledRect( wide - 2, 2, wide, tall - 2 );
}

bool Panel::IsOpaque()
{
	return __builtin_expect( IsVisible(), 1 ) && _paintBackgroundEnabled && _bgColor[3] == 255;
}








__attribute__((no_reorder)) void Panel::OnSizeChanged( int newWide, int newTall )
{
	InvalidateLayout( false, false );
}


void Panel::SetZPos( int z )
{
	ipanel()->SetZPos( GetVPanel(), z );
}

void Panel::MoveToFront()
{
	if ( IsPopup() )
	{
		surface()->BringToFront( GetVPanel() );
	}
	else
	{
		ipanel()->MoveToFront( GetVPanel() );
	}
}



Panel *Panel::FindChildByName( const char *childName, bool recurseDown )
{
	for ( int i = 0; i < GetChildCount(); i++ )
	{
		if ( !strcasecmp( GetChild( i )->GetName(), childName ) )
		{
			return GetChild( i );
		}
		if ( recurseDown )
		{
			Panel *panel = GetChild( i )->FindChildByName( childName, recurseDown );
			if ( panel )
			{
				return panel;
			}
		}
	}
	return NULL;
}

Panel *Panel::FindSiblingByName( const char *siblingName )
{
	int siblingCount = ipanel()->GetChildCount( GetVParent() );
	for ( int i = 0; i < siblingCount; i++ )
	{
		VPANEL sibling = ipanel()->GetChild( GetVParent(), i );
		Panel *panel = ipanel()->GetPanel( sibling, GetControlsModuleName() );
		if ( !strcasecmp( panel->GetName(), siblingName ) )
		{
			return panel;
		}
	}
	return NULL;
}

void Panel::CallParentFunction( KeyValues *message )
{
	if ( GetVParent() )
	{
		ipanel()->SendMessage( GetVParent(), message, GetVPanel() );
	}
	if ( message )
	{
		message->deleteThis();
	}
}


__attribute__((no_reorder)) void Panel::SetAutoDelete( bool state )
{
	_autoDelete = state;
}



__attribute__((no_reorder)) bool Panel::IsAutoDeleteSet()
{
	return _autoDelete;
}









__attribute__((no_reorder)) void Panel::SetScheme( HScheme scheme )
{
	if ( m_iScheme != scheme )
	{
		m_iScheme = scheme;
	}
}



__attribute__((no_reorder)) Panel *Panel::HasHotkey( wchar_t key )
{
	return NULL;
}


void Panel::InternalCursorMoved( int x, int y )
{
	if ( !IsCursorNone() && IsMouseInputEnabled() )
	{
		if ( IsBuildGroupEnabled() )
		{
			_buildGroup->CursorMoved( x, y, this );
		}
		else
		{
			if ( m_pTooltips )
			{
				m_pTooltips->ShowTooltip( this );
			}
			ScreenToLocal( x, y );
			OnCursorMoved( x, y );
		}
	}
}

void Panel::InternalCursorEntered()
{
	if ( !IsCursorNone() && IsMouseInputEnabled() )
	{
		if ( !IsBuildGroupEnabled() )
		{
			if ( m_pTooltips )
			{
				m_pTooltips->ResetDelay();
				m_pTooltips->ShowTooltip( this );
			}
			OnCursorEntered();
		}
	}
}

void Panel::InternalCursorExited()
{
	if ( !IsCursorNone() && IsMouseInputEnabled() )
	{
		if ( !IsBuildGroupEnabled() )
		{
			if ( m_pTooltips )
			{
				m_pTooltips->HideTooltip();
			}
			OnCursorExited();
		}
	}
}

void Panel::InternalMouseWheeled( int delta )
{
	if ( !IsBuildGroupEnabled() && IsMouseInputEnabled() )
	{
		OnMouseWheeled( delta );
	}
}

void Panel::InternalKeyCodePressed( int code )
{
	if ( IsKeyBoardInputEnabled() )
	{
		OnKeyCodePressed( (KeyCode)code );
	}
	else
	{
		CallParentFunction( new KeyValues( "KeyCodePressed", "code", code ) );
	}
}

void Panel::InternalKeyCodeTyped( int code )
{
	if ( IsKeyBoardInputEnabled() )
	{
		if ( IsBuildGroupEnabled() )
		{
			_buildGroup->KeyCodeTyped( (KeyCode)code, this );
		}
		else
		{
			OnKeyCodeTyped( (KeyCode)code );
		}
	}
	else
	{
		CallParentFunction( new KeyValues( "KeyCodeTyped", "code", code ) );
	}
}

void Panel::InternalKeyTyped( int unichar )
{
	if ( IsKeyBoardInputEnabled() )
	{
		if ( !IsBuildGroupEnabled() )
		{
			OnKeyTyped( unichar );
		}
	}
	else
	{
		CallParentFunction( new KeyValues( "KeyTyped", "unichar", unichar ) );
	}
}

void Panel::InternalKeyCodeReleased( int code )
{
	if ( IsKeyBoardInputEnabled() )
	{
		OnKeyCodeReleased( (KeyCode)code );
	}
	else
	{
		CallParentFunction( new KeyValues( "KeyCodeReleased", "code", code ) );
	}
}

void Panel::InternalKeyFocusTicked()
{
	if ( !IsBuildGroupEnabled() )
	{
		OnKeyFocusTicked();
	}
}

void Panel::InternalMouseFocusTicked()
{
	if ( IsBuildGroupEnabled() )
	{
		if ( _buildGroup->HasRulersOn() )
		{
			PaintTraverse( true, true );
		}
	}
	else
	{
		InternalSetCursor();
		OnMouseFocusTicked();
	}
}

void Panel::InternalSetCursor()
{
	bool visible = IsVisible();
	if ( visible )
	{
		VPANEL p = GetVParent();
		while ( p )
		{
			visible &= ipanel()->IsVisible( p );
			p = ipanel()->GetParent( p );
		}
		if ( visible )
		{
			HCursor cursor = GetCursor();
			if ( IsBuildGroupEnabled() )
			{
				cursor = _buildGroup->GetCursor( this );
			}
			if ( input()->GetCursorOveride() )
			{
				cursor = input()->GetCursorOveride();
			}
			surface()->SetCursor( cursor );
		}
	}
}




__attribute__((no_reorder)) void Panel::OnCursorMoved( int x, int y )
{
}

__attribute__((no_reorder)) void Panel::OnChildAdded( VPANEL child )
{
}







__attribute__((no_reorder)) void Panel::OnMousePressed( MouseCode code )
{
}



__attribute__((no_reorder)) void Panel::OnMouseDoublePressed( MouseCode code )
{
}



__attribute__((no_reorder)) void Panel::OnMouseReleased( MouseCode code )
{
}


void Panel::OnMouseWheeled( int delta )
{
	CallParentFunction( new KeyValues( "MouseWheeled", "delta", delta ) );
}

void Panel::OnKeyCodePressed( KeyCode code )
{
	CallParentFunction( new KeyValues( "KeyCodePressed", "code", code ) );
}

void Panel::OnKeyCodeTyped( KeyCode code )
{
	if ( code == KEY_TAB )
	{
		if ( input()->IsKeyDown( KEY_LSHIFT ) || input()->IsKeyDown( KEY_RSHIFT ) || input()->IsKeyDown( KEY_LCONTROL ) )
		{
			RequestFocusPrev( 0 );
		}
		else
		{
			RequestFocusNext( 0 );
		}
	}
	else if ( code == KEY_UP || code == KEY_LEFT )
	{
		RequestFocusPrev( 0 );
	}
	else if ( code == KEY_DOWN || code == KEY_RIGHT )
	{
		RequestFocusNext( 0 );
	}
	else
	{
		CallParentFunction( new KeyValues( "KeyCodeTyped", "code", code ) );
	}
}

void Panel::OnKeyTyped( wchar_t unichar )
{
	CallParentFunction( new KeyValues( "KeyTyped", "unichar", unichar ) );
}

void Panel::OnKeyCodeReleased( KeyCode code )
{
	CallParentFunction( new KeyValues( "KeyCodeReleased", "code", code ) );
}

void Panel::OnKeyFocusTicked()
{
	CallParentFunction( new KeyValues( "KeyFocusTicked" ) );
}

void Panel::OnMouseFocusTicked()
{
	CallParentFunction( new KeyValues( "OnMouseFocusTicked" ) );
}

bool Panel::IsWithin( int x, int y )
{
	int clipRect[4];
	ipanel()->GetClipRect( GetVPanel(), clipRect[0], clipRect[1], clipRect[2], clipRect[3] );
	return x >= clipRect[0] && y >= clipRect[1] && x < clipRect[2] && y < clipRect[3];
}

VPANEL Panel::IsWithinTraverse( int x, int y, bool traversePopups )
{
	if ( IsVisible() && IsMouseInputEnabled() )
	{
		if ( traversePopups )
		{
			int i;
			for ( i = GetChildCount() - 1; i >= 0; i-- )
			{
				VPANEL panel = ipanel()->GetChild( GetVPanel(), i );
				if ( ipanel()->IsPopup( panel ) )
				{
					panel = ipanel()->IsWithinTraverse( panel, x, y, true );
					if ( panel )
					{
						return panel;
					}
				}
			}
			for ( i = GetChildCount() - 1; i >= 0; i-- )
			{
				VPANEL panel = ipanel()->GetChild( GetVPanel(), i );
				if ( !ipanel()->IsPopup( panel ) )
				{
					panel = ipanel()->IsWithinTraverse( panel, x, y, true );
					if ( panel )
					{
						return panel;
					}
				}
			}
			if ( !IsWithin( x, y ) )
			{
				return 0;
			}
		}
		else
		{
			if ( !IsWithin( x, y ) )
			{
				return 0;
			}
			for ( int i = GetChildCount() - 1; i >= 0; i-- )
			{
				VPANEL panel = ipanel()->GetChild( GetVPanel(), i );
				if ( !ipanel()->IsPopup( panel ) )
				{
					panel = ipanel()->IsWithinTraverse( panel, x, y, false );
					if ( panel )
					{
						return panel;
					}
				}
			}
		}
		return GetVPanel();
	}
	return 0;
}

void Panel::LocalToScreen( int &x, int &y )
{
	int px, py;
	ipanel()->GetAbsPos( GetVPanel(), px, py );
	x += px;
	y += py;
}

void Panel::ScreenToLocal( int &x, int &y )
{
	int px, py;
	ipanel()->GetAbsPos( GetVPanel(), px, py );
	x -= px;
	y -= py;
}

void Panel::ParentLocalToScreen( int &x, int &y )
{
	int px, py;
	ipanel()->GetAbsPos( GetVParent(), px, py );
	x += px;
	y += py;
}

void Panel::MakePopup( bool showTaskbarIcon, bool disabled )
{
	surface()->CreatePopup( GetVPanel(), false, showTaskbarIcon, disabled, true, true );
}


__attribute__((no_reorder)) void Panel::SetCursor( HCursor cursor )
{
	_cursor = cursor;
}



__attribute__((no_reorder)) HCursor Panel::GetCursor()
{
	return _cursor;
}


void Panel::SetMinimumSize( int wide, int tall )
{
	ipanel()->SetMinimumSize( GetVPanel(), wide, tall );
}

void Panel::GetMinimumSize( int &wide, int &tall )
{
	ipanel()->GetMinimumSize( GetVPanel(), wide, tall );
}

bool Panel::IsBuildModeEditable()
{
	return true;
}

void Panel::SetBuildModeEditable( bool state )
{
	if ( state )
	{
		_buildModeFlags |= BUILDMODE_EDITABLE;
	}
	else
	{
		_buildModeFlags &= ~BUILDMODE_EDITABLE;
	}
}

bool Panel::IsBuildModeDeletable()
{
	return ( _buildModeFlags & BUILDMODE_DELETABLE ) != 0;
}

void Panel::SetBuildModeDeletable( bool state )
{
	if ( state )
	{
		_buildModeFlags |= BUILDMODE_DELETABLE;
	}
	else
	{
		_buildModeFlags &= ~BUILDMODE_DELETABLE;
	}
}

bool Panel::IsBuildModeActive()
{
	return _buildGroup && _buildGroup->IsEnabled();
}

int Panel::GetChildCount()
{
	return ipanel()->GetChildCount( GetVPanel() );
}

Panel *Panel::GetChild( int index )
{
	return ipanel()->GetPanel( ipanel()->GetChild( GetVPanel(), index ), GetControlsModuleName() );
}







void Panel::OnRequestFocus( VPANEL subFocus, VPANEL defaultPanel )
{
	CallParentFunction( new KeyValues( "OnRequestFocus", "subFocus", subFocus, "defaultPanel", defaultPanel ) );
}


__attribute__((no_reorder)) VPANEL Panel::GetCurrentKeyFocus()
{
	return 0;
}








__attribute__((no_reorder)) void Panel::SetTabPosition( int position )
{
	_tabPosition = position;
}



__attribute__((no_reorder)) int Panel::GetTabPosition()
{
	return _tabPosition;
}



__attribute__((no_reorder)) void Panel::InternalFocusChanged( bool lost )
{
}















__attribute__((no_reorder)) IBorder *Panel::GetBorder()
{
	return _border;
}



__attribute__((no_reorder)) void Panel::SetPaintBorderEnabled( bool state )
{
	_paintBorderEnabled = state;
}



__attribute__((no_reorder)) void Panel::SetPaintBackgroundEnabled( bool state )
{
	_paintBackgroundEnabled = state;
}



__attribute__((no_reorder)) void Panel::SetPaintEnabled( bool state )
{
	_paintEnabled = state;
}



__attribute__((no_reorder)) void Panel::SetPostChildPaintEnabled( bool state )
{
	_postChildPaintEnabled = state;
}




void Panel::GetPaintSize( int &wide, int &tall )
{
	GetSize( wide, tall );
	if ( _border )
	{
		int left, top, right, bottom;
		_border->GetInset( left, top, right, bottom );
		wide -= left + right;
		tall -= top + bottom;
	}
}

int Panel::GetWide()
{
	int wide, tall;
	ipanel()->GetSize( GetVPanel(), wide, tall );
	return wide;
}

MessageMapItem_t Panel::m_MessageMap[1] =
{
	{ "RequestFocus", (MessageFunc_t)&Panel::RequestFocus, 1, DATATYPE_INT, "direction", DATATYPE_VOID, NULL, 0, 0, 0 }
};

PanelMap_t Panel::m_PanelMap =
{
	Panel::m_MessageMap, 1, "Panel", NULL, 0
};

void Panel::SetWide( int wide )
{
	ipanel()->SetSize( GetVPanel(), wide, GetTall() );
}

int Panel::GetTall()
{
	int wide, tall;
	ipanel()->GetSize( GetVPanel(), wide, tall );
	return tall;
}

void Panel::SetTall( int tall )
{
	ipanel()->SetSize( GetVPanel(), GetWide(), tall );
}


__attribute__((no_reorder)) void Panel::SetBuildGroup( BuildGroup *buildGroup )
{
	_buildGroup = buildGroup;
	buildGroup->PanelAdded( this );
}



__attribute__((no_reorder)) bool Panel::IsBuildGroupEnabled()
{
	if ( _buildGroup )
		return _buildGroup->IsEnabled();
	return false;
}



__attribute__((no_reorder)) void Panel::SetBgColor( Color color )
{
	_bgColor = color;
}



__attribute__((no_reorder)) void Panel::SetFgColor( Color color )
{
	_fgColor = color;
}



__attribute__((no_reorder)) Color Panel::GetBgColor()
{
	return _bgColor;
}



__attribute__((no_reorder)) Color Panel::GetFgColor()
{
	return _fgColor;
}


void Panel::InternalPerformLayout()
{
	m_bInPerformLayout = true;
	_needsLayout = false;
	bool bProportionalHDPrev = false;
	(void)bProportionalHDPrev;
	PerformLayout();
	m_bInPerformLayout = false;
}



void Panel::InvalidateLayout( bool layoutNow, bool reloadScheme )
{
	_needsLayout = true;
	if ( reloadScheme )
	{
		_needsSchemeUpdate = true;
		for ( int i = 0; i < GetChildCount(); i++ )
		{
			GetChild( i )->InvalidateLayout( layoutNow, true );
		}
		PerformApplySchemeSettings();
	}
	if ( m_pTooltips )
	{
		m_pTooltips->InvalidateLayout();
	}
	if ( layoutNow )
	{
		InternalPerformLayout();
		Repaint();
	}
}



bool Panel::IsCursorOver()
{
	int x, y;
	input()->GetCursorPos( x, y );
	return IsWithin( x, y );
}



void Panel::OnSetFocus()
{
	Repaint();
}

void Panel::OnKillFocus()
{
	Repaint();
}




__attribute__((no_reorder)) bool Panel::IsLayoutInvalid()
{
	return _needsLayout;
}


void Panel::SetPinCorner( PinCorner_e pinCorner )
{
	_pinCorner = pinCorner;
}

Panel::PinCorner_e Panel::GetPinCorner()
{
	return _pinCorner;
}

void Panel::SetAutoResize( AutoResize_e resizeDir )
{
	_autoResizeDirection = resizeDir;
}

Panel::AutoResize_e Panel::GetAutoResize()
{
	return _autoResizeDirection;
}

void Panel::ApplySchemeSettings( IScheme *pScheme )
{
	SetFgColor( GetSchemeColor( "FgColor", pScheme ) );
	SetBgColor( GetSchemeColor( "BgColor", pScheme ) );
	_needsSchemeUpdate = false;
	if ( IsBuildGroupEnabled() )
	{
		_buildGroup->ApplySchemeSettings( pScheme );
	}
}

void Panel::PerformApplySchemeSettings()
{
	if ( _needsSchemeUpdate )
	{
		IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
		if ( pScheme )
		{
			ApplySchemeSettings( pScheme );
		}
	}
}

void Panel::ApplySettings( KeyValues *inResourceData )
{
	_buildModeFlags &= ~( BUILDMODE_SAVE_XPOS_RIGHTALIGNED | BUILDMODE_SAVE_XPOS_CENTERALIGNED |
		BUILDMODE_SAVE_YPOS_BOTTOMALIGNED | BUILDMODE_SAVE_YPOS_CENTERALIGNED );
	int screenWide, screenTall;
	surface()->GetScreenSize( screenWide, screenTall );
	int x, y;
	GetPos( x, y );
	const char *xstr = inResourceData->GetString( "xpos", NULL );
	const char *ystr = inResourceData->GetString( "ypos", NULL );
	if ( xstr )
	{
		if ( *xstr == 'r' || *xstr == 'R' )
		{
			_buildModeFlags |= BUILDMODE_SAVE_XPOS_RIGHTALIGNED;
			xstr++;
		}
		else if ( *xstr == 'c' || *xstr == 'C' )
		{
			_buildModeFlags |= BUILDMODE_SAVE_XPOS_CENTERALIGNED;
			xstr++;
		}
		x = atoi( xstr );
		x = GetProportionalScaledValue( x );
		if ( _buildModeFlags & BUILDMODE_SAVE_XPOS_RIGHTALIGNED )
		{
			x = screenWide - x;
		}
		else if ( _buildModeFlags & BUILDMODE_SAVE_XPOS_CENTERALIGNED )
		{
			x += screenWide / 2;
		}
	}
	if ( ystr )
	{
		if ( *ystr == 'r' || *ystr == 'R' )
		{
			_buildModeFlags |= BUILDMODE_SAVE_YPOS_BOTTOMALIGNED;
			ystr++;
		}
		else if ( *ystr == 'c' || *ystr == 'C' )
		{
			_buildModeFlags |= BUILDMODE_SAVE_YPOS_CENTERALIGNED;
			ystr++;
		}
		y = atoi( ystr );
		y = GetProportionalScaledValue( y );
		if ( _buildModeFlags & BUILDMODE_SAVE_YPOS_BOTTOMALIGNED )
		{
			y = screenTall - y;
		}
		else if ( _buildModeFlags & BUILDMODE_SAVE_YPOS_CENTERALIGNED )
		{
			y += screenTall / 2;
		}
	}
	SetPos( x, y );
	if ( inResourceData->FindKey( "zpos" ) )
	{
		SetZPos( inResourceData->GetInt( "zpos" ) );
	}
	int wide, tall;
	GetSize( wide, tall );
	wide = inResourceData->GetInt( "wide", wide );
	tall = inResourceData->GetInt( "tall", tall );
	wide = GetProportionalScaledValue( wide );
	tall = GetProportionalScaledValue( tall );
	SetSize( wide, tall );
	SetAutoResize( (AutoResize_e)inResourceData->GetInt( "AutoResize", 0 ) );
	SetPinCorner( (PinCorner_e)inResourceData->GetInt( "PinCorner", 0 ) );
	if ( inResourceData->GetInt( "IgnoreScheme", 0 ) )
	{
		PerformApplySchemeSettings();
	}
	int state = inResourceData->GetInt( "visible", 1 );
	if ( state == 0 )
	{
		SetVisible( false );
	}
	else if ( state == 1 )
	{
		SetVisible( true );
	}
	SetEnabled( inResourceData->GetInt( "enabled", 1 ) != 0 );
	SetTabPosition( inResourceData->GetInt( "tabPosition", 0 ) );
	const char *tooltip = inResourceData->GetString( "tooltiptext", NULL );
	if ( tooltip && *tooltip )
	{
		GetTooltip()->SetText( tooltip );
	}
	int nPaintBackground = inResourceData->GetInt( "paintbackground", -1 );
	if ( nPaintBackground >= 0 )
	{
		SetPaintBackgroundEnabled( nPaintBackground != 0 );
	}
	int nPaintBorder = inResourceData->GetInt( "paintborder", -1 );
	if ( nPaintBorder >= 0 )
	{
		SetPaintBorderEnabled( nPaintBorder != 0 );
	}
	const char *newName = inResourceData->GetString( "fieldName", NULL );
	if ( newName )
	{
		SetName( newName );
	}
}


__attribute__((no_reorder)) bool Panel::IsProportional()
{
	if ( m_bProportional )
		return true;
	return false;
}


void Panel::GetSettings( KeyValues *outResourceData )
{
	outResourceData->SetString( "ControlName", GetClassName() );
	outResourceData->SetString( "fieldName", _panelName );
	int screenWide, screenTall;
	surface()->GetScreenSize( screenWide, screenTall );
	int x, y;
	GetPos( x, y );
	if ( IsProportional() )
	{
		x = GetProportionalNormalizedValue( x );
		y = GetProportionalNormalizedValue( y );
	}
	if ( _buildModeFlags & BUILDMODE_SAVE_XPOS_RIGHTALIGNED )
	{
		x = screenWide - x;
		char xstr[32];
		sprintf( xstr, "r%d", x );
		outResourceData->SetString( "xpos", xstr );
	}
	else if ( _buildModeFlags & BUILDMODE_SAVE_XPOS_CENTERALIGNED )
	{
		x += screenWide / 2;
		char xstr[32];
		sprintf( xstr, "c%d", x );
		outResourceData->SetString( "xpos", xstr );
	}
	else
	{
		outResourceData->SetInt( "xpos", x );
	}
	if ( _buildModeFlags & BUILDMODE_SAVE_YPOS_BOTTOMALIGNED )
	{
		y = screenTall - y;
		char ystr[32];
		sprintf( ystr, "r%d", y );
		outResourceData->SetString( "ypos", ystr );
	}
	else if ( _buildModeFlags & BUILDMODE_SAVE_YPOS_CENTERALIGNED )
	{
		y += screenTall / 2;
		char ystr[32];
		sprintf( ystr, "c%d", y );
		outResourceData->SetString( "ypos", ystr );
	}
	else
	{
		outResourceData->SetInt( "ypos", y );
	}
	if ( m_pTooltips )
	{
		if ( *m_pTooltips->GetText() )
		{
			outResourceData->SetString( "tooltiptext", m_pTooltips->GetText() );
		}
	}
	int wide, tall;
	GetSize( wide, tall );
	if ( IsProportional() )
	{
		wide = GetProportionalNormalizedValue( wide );
		tall = GetProportionalNormalizedValue( tall );
	}
	int z = ipanel()->GetZPos( GetVPanel() );
	if ( z )
	{
		outResourceData->SetInt( "zpos", z );
	}
	outResourceData->SetInt( "wide", wide );
	outResourceData->SetInt( "tall", tall );
	outResourceData->SetInt( "AutoResize", GetAutoResize() );
	outResourceData->SetInt( "PinCorner", GetPinCorner() );
	outResourceData->SetInt( "visible", IsVisible() );
	outResourceData->SetInt( "enabled", IsEnabled() );
	outResourceData->SetInt( "tabPosition", GetTabPosition() );
	outResourceData->SetInt( "paintbackground", _paintBackgroundEnabled );
}


__attribute__((no_reorder)) Color Panel::GetSchemeColor( const char *keyName, IScheme *pScheme )
{
	return pScheme->GetColor( keyName, Color( 255, 255, 255, 255 ) );
}



__attribute__((no_reorder)) Color Panel::GetSchemeColor( const char *keyName, Color defaultColor, IScheme *pScheme )
{
	return pScheme->GetColor( keyName, defaultColor );
}


__attribute__((no_reorder)) const char *Panel::GetDescription()
{
	const char * const panelDescription = "string fieldName, int xpos, int ypos, int wide, int tall, bool visible, bool enabled, int tabPosition, corner pinCorner, autoresize autoResize, string tooltiptext, bool paintbackground";
	return panelDescription;
}
__attribute__((no_reorder)) void Panel::OnCommand( const char *command )
{
}



__attribute__((no_reorder)) void Panel::ApplyUserConfigSettings( KeyValues *userConfig )
{
}



__attribute__((no_reorder)) void Panel::GetUserConfigSettings( KeyValues *userConfig )
{
}



__attribute__((no_reorder)) bool Panel::HasUserConfigSettings()
{
	return false;
}



__attribute__((no_reorder)) void Panel::InternalInvalidateLayout()
{
	InvalidateLayout( false, false );
}

__attribute__((no_reorder)) void Panel::Paint()
{
}

__attribute__((no_reorder)) void Panel::PostChildPaint()
{
}

__attribute__((no_reorder)) void Panel::OnThink()
{
}

__attribute__((no_reorder)) void Panel::OnCursorEntered()
{
}

__attribute__((no_reorder)) void Panel::OnCursorExited()
{
}

__attribute__((no_reorder)) void Panel::PerformLayout()
{
}



__attribute__((no_reorder)) void Panel::OnMove()
{
}



__attribute__((no_reorder)) void Panel::OnTick()
{
}



__attribute__((no_reorder)) void *Panel::QueryInterface( EInterfaceID id )
{
	return id == ICLIENTPANEL_STANDARD_INTERFACE ? this : NULL;
}



__attribute__((no_reorder)) PanelMap_t *Panel::GetPanelMap()
{
	return &m_PanelMap;
}

__attribute__((no_reorder)) bool Panel::SetInfo( KeyValues *inputData )
{
	return false;
}

__attribute__((no_reorder)) void Panel::DeletePanel()
{
	delete this;
}

__attribute__((no_reorder)) void Panel::OnDelete()
{
	delete this;
}

class CPanelMessageMapDictionary
{
public:
	CPanelMessageMapDictionary();
	~CPanelMessageMapDictionary();
	PanelMessageMap *FindOrAddPanelMessageMap( const char *className );
	PanelMessageMap *FindPanelMessageMap( const char *className );

private:
	struct PanelMessageMapDictionaryEntry
	{
		PanelMessageMap *map;
	};
	const char *StripNamespace( const char *className );
	CUtlDict<PanelMessageMapDictionaryEntry, int> m_MessageMaps;
	CMemoryPool m_PanelMessageMapPool;
};

// The comparator and destructor have distinct positions in the original unwind table.
template __attribute__((no_reorder)) bool CUtlDict<CPanelMessageMapDictionary::PanelMessageMapDictionaryEntry, int>::DictLessFunc(
	const DictElement_t &, const DictElement_t & );

__attribute__((no_reorder)) const char *Panel::GetModuleName()
{
	return GetControlsModuleName();
}

__attribute__((no_reorder)) void Panel::OnMouseCaptureLost()
{
	if ( m_pTooltips )
	{
		m_pTooltips->ResetDelay();
	}
}

__attribute__((no_reorder)) HScheme Panel::GetScheme()
{
	if ( m_iScheme )
	{
		return m_iScheme;
	}
	if ( GetVParent() )
	{
		return ipanel()->GetScheme( GetVParent() );
	}
	return scheme()->GetDefaultScheme();
}

__attribute__((no_reorder)) bool Panel::RequestInfo( KeyValues *outputData )
{
	if ( GetVParent() )
	{
		return ipanel()->RequestInfo( GetVParent(), outputData );
	}
	return false;
}

__attribute__((no_reorder)) void Panel::SetParent( Panel *newParent )
{
	if ( newParent )
	{
		SetParent( newParent->GetVPanel() );
	}
	else
	{
		SetParent( (VPANEL)0 );
	}
}

__attribute__((no_reorder)) void Panel::SetParent( VPANEL newParent )
{
	if ( newParent )
	{
		ipanel()->SetParent( GetVPanel(), newParent );
	}
	else
	{
		ipanel()->SetParent( GetVPanel(), 0 );
	}
	if ( GetVParent() && !IsPopup() )
	{
		SetProportional( ipanel()->IsProportional( GetVParent() ) );
		if ( ipanel()->IsKeyBoardInputEnabled( GetVParent() ) != IsKeyBoardInputEnabled() )
		{
			SetKeyBoardInputEnabled( ipanel()->IsKeyBoardInputEnabled( GetVParent() ) );
		}
		if ( ipanel()->IsMouseInputEnabled( GetVParent() ) != IsMouseInputEnabled() )
		{
			SetMouseInputEnabled( ipanel()->IsMouseInputEnabled( GetVParent() ) );
		}
	}
}

__attribute__((no_reorder)) Panel::~Panel()
{
	_autoDelete = false;
	_markedForDeletion = true;
	SetParent( (VPANEL)0 );
	while ( ipanel()->GetChildCount( _vpanel ) )
	{
		VPANEL child = ipanel()->GetChild( _vpanel, 0 );
		if ( ipanel()->IsAutoDeleteSet( child ) )
		{
			ipanel()->DeletePanel( child );
		}
		else
		{
			ipanel()->SetParent( child, 0 );
		}
	}
	delete [] _panelName;
	ivgui()->FreePanel( _vpanel );
	_vpanel = 0;
}

__attribute__((no_reorder)) bool Panel::IsVisible()
{
	return ipanel()->IsVisible( GetVPanel() );
}

__attribute__((no_reorder)) bool Panel::IsEnabled()
{
	return ipanel()->IsEnabled( GetVPanel() );
}

__attribute__((no_reorder)) bool Panel::IsPopup()
{
	return ipanel()->IsPopup( GetVPanel() );
}

__attribute__((no_reorder)) void Panel::Repaint()
{
	_needsRepaint = true;
	surface()->Invalidate( GetVPanel() );
}

__attribute__((no_reorder)) void Panel::PaintBorder()
{
	_border->Paint( GetVPanel() );
}

__attribute__((no_reorder)) VPANEL Panel::GetVParent()
{
	return ipanel()->GetParent( GetVPanel() );
}

__attribute__((no_reorder)) Panel *Panel::GetParent()
{
	VPANEL parent = ipanel()->GetParent( GetVPanel() );
	if ( parent )
	{
		Panel *pParent = ipanel()->GetPanel( parent, GetControlsModuleName() );
		return pParent;
	}
	return NULL;
}

__attribute__((no_reorder)) bool Panel::RequestFocusNext( VPANEL panel )
{
	if ( GetVParent() )
	{
		return ipanel()->RequestFocusNext( GetVParent(), GetVPanel() );
	}
	return false;
}

__attribute__((no_reorder)) bool Panel::RequestFocusPrev( VPANEL panel )
{
	if ( GetVParent() )
	{
		return ipanel()->RequestFocusPrev( GetVParent(), GetVPanel() );
	}
	return false;
}

__attribute__((no_reorder)) void Panel::MarkForDeletion()
{
	if ( !_markedForDeletion )
	{
		_markedForDeletion = true;
		_autoDelete = false;
		if ( ivgui()->IsRunning() )
		{
			ivgui()->MarkPanelForDeletion( GetVPanel() );
		}
		else
		{
			delete this;
		}
	}
}

__attribute__((no_reorder)) bool Panel::HasParent( VPANEL potentialParent )
{
	return potentialParent ? __builtin_expect( ipanel()->HasParent( GetVPanel(), potentialParent ), 0 ) : false;
}


void Panel::InternalMove()
{
	OnMove();
	for ( int i = 0; i < GetChildCount(); i++ )
	{
		GetChild( i )->OnMove();
	}
}

void PreparePanelMessageMap( PanelMessageMap *panelMap )
{
	if ( !panelMap || panelMap->processed )
	{
		return;
	}
	for ( int i = 0; i < panelMap->entries.Count(); i++ )
	{
		MessageMapItem_t *item = &panelMap->entries[i];
		if ( item->name ) item->nameSymbol = keyvalues()->GetSymbolForString( item->name );
		else item->nameSymbol = -1;
		if ( item->firstParamName ) item->firstParamSymbol = keyvalues()->GetSymbolForString( item->firstParamName );
		else item->firstParamSymbol = -1;
		if ( item->secondParamName ) item->secondParamSymbol = keyvalues()->GetSymbolForString( item->secondParamName );
		else item->secondParamSymbol = -1;
	}
	panelMap->processed = true;
	PreparePanelMessageMap( panelMap->baseMap );
}

void Panel::OnMessage( const KeyValues *params, VPANEL ifromPanel )
{
	PanelMessageMap *panelMap = GetMessageMap();
	bool bFound = false;
	int iMessageName = params->GetNameSymbol();
	if ( !panelMap->processed )
	{
		PreparePanelMessageMap( panelMap );
	}
	for ( ; panelMap && !bFound; panelMap = panelMap->baseMap )
	{
		for ( int i = 0; i < panelMap->entries.Count(); i++ )
		{
			MessageMapItem_t *pMap = &panelMap->entries[i];
			if ( pMap->nameSymbol == iMessageName )
			{
				bFound = true;
				switch ( pMap->numParams )
				{
				case 0:
				{
					(this->*pMap->func)();
				}
					break;
				case 1:
				{
					KeyValues *param1 = params->FindKey( pMap->firstParamSymbol );
					if ( !param1 )
					{
						param1 = (KeyValues *)params;
					}
					switch ( pMap->firstParamType )
					{
					case DATATYPE_INT:
						(this->*(void (Panel::*)(int))pMap->func)( param1->GetInt() );
						break;
					case DATATYPE_UINT64:
						(this->*(void (Panel::*)(uint64))pMap->func)( param1->GetUint64() );
						break;
					case DATATYPE_PTR:
						(this->*(void (Panel::*)(void *))pMap->func)( param1->GetPtr() );
						break;
					case DATATYPE_FLOAT:
						(this->*(void (Panel::*)(float))pMap->func)( param1->GetFloat() );
						break;
					case DATATYPE_CONSTCHARPTR:
						(this->*(void (Panel::*)(const char *))pMap->func)( param1->GetString() );
						break;
					case DATATYPE_CONSTWCHARPTR:
						(this->*(void (Panel::*)(const wchar_t *))pMap->func)( param1->GetWString() );
						break;
					case DATATYPE_KEYVALUES:
						if ( pMap->firstParamName )
						{
							(this->*(void (Panel::*)(KeyValues *))pMap->func)( (KeyValues *)param1->GetPtr() );
						}
						else
						{
							(this->*(void (Panel::*)(KeyValues *))pMap->func)( (KeyValues *)params );
						}
						break;
					}
				}
					break;
				case 2:
				{
					KeyValues *param1 = params->FindKey( pMap->firstParamSymbol );
					if ( !param1 )
					{
						param1 = (KeyValues *)params;
					}
					KeyValues *param2 = params->FindKey( pMap->secondParamSymbol );
					if ( !param2 )
					{
						param2 = (KeyValues *)params;
					}
					if ( pMap->firstParamType == DATATYPE_INT && pMap->secondParamType == DATATYPE_INT )
					{
						(this->*(void (Panel::*)(int, int))pMap->func)( param1->GetInt(), param2->GetInt() );
					}
					else if ( pMap->firstParamType == DATATYPE_PTR && pMap->secondParamType == DATATYPE_INT )
					{
						(this->*(void (Panel::*)(void *, int))pMap->func)( param1->GetPtr(), param2->GetInt() );
					}
					else if ( pMap->firstParamType == DATATYPE_CONSTCHARPTR && pMap->secondParamType == DATATYPE_INT )
					{
						(this->*(void (Panel::*)(const char *, int))pMap->func)( param1->GetString(), param2->GetInt() );
					}
					else if ( pMap->firstParamType == DATATYPE_CONSTCHARPTR && pMap->secondParamType == DATATYPE_CONSTCHARPTR )
					{
						(this->*(void (Panel::*)(const char *, const char *))pMap->func)( param1->GetString(), param2->GetString() );
					}
					else if ( pMap->firstParamType == DATATYPE_INT && pMap->secondParamType == DATATYPE_CONSTCHARPTR )
					{
						(this->*(void (Panel::*)(int, const char *))pMap->func)( param1->GetInt(), param2->GetString() );
					}
					else if ( pMap->firstParamType == DATATYPE_PTR && pMap->secondParamType == DATATYPE_CONSTCHARPTR )
					{
						(this->*(void (Panel::*)(void *, const char *))pMap->func)( param1->GetPtr(), param2->GetString() );
					}
					else if ( pMap->firstParamType == DATATYPE_PTR && pMap->secondParamType == DATATYPE_CONSTWCHARPTR )
					{
						(this->*(void (Panel::*)(void *, const wchar_t *))pMap->func)( param1->GetPtr(), param2->GetWString() );
					}
					else
					{
						ivgui()->DPrintf( "Message '%s', sent to '%s', has invalid parameter types\n", params->GetName(), GetName() );
					}
				}
					break;
				}
				break;
			}
		}
	}
	if ( !bFound )
	{
		OnOldMessage( (KeyValues *)params, ifromPanel );
	}
}

void Panel::OnOldMessage( KeyValues *params, VPANEL ifromPanel )
{
	bool bFound = false;
	int iMessageName = params->GetNameSymbol();
	PanelMap_t *panelMap = GetPanelMap();
	if ( !panelMap->processed )
	{
		PreparePanelMap( panelMap );
	}
	for ( ; panelMap && !bFound; panelMap = panelMap->baseMap )
	{
		MessageMapItem_t *pMessageMap = panelMap->dataDesc;
		for ( int i = 0; i < panelMap->dataNumFields; i++ )
		{
			if ( pMessageMap[i].nameSymbol == iMessageName )
			{
				bFound = true;
				switch ( pMessageMap[i].numParams )
				{
				case 2:
				{
					if ( pMessageMap[i].firstParamType == DATATYPE_INT && pMessageMap[i].secondParamType == DATATYPE_INT )
					{
						(this->*(void (Panel::*)(int, int))pMessageMap[i].func)( params->GetInt( pMessageMap[i].firstParamName ), params->GetInt( pMessageMap[i].secondParamName ) );
					}
					else if ( pMessageMap[i].firstParamType == DATATYPE_PTR && pMessageMap[i].secondParamType == DATATYPE_INT )
					{
						(this->*(void (Panel::*)(void *, int))pMessageMap[i].func)( params->GetPtr( pMessageMap[i].firstParamName ), params->GetInt( pMessageMap[i].secondParamName ) );
					}
					else if ( pMessageMap[i].firstParamType == DATATYPE_CONSTCHARPTR && pMessageMap[i].secondParamType == DATATYPE_INT )
					{
						(this->*(void (Panel::*)(const char *, int))pMessageMap[i].func)( params->GetString( pMessageMap[i].firstParamName ), params->GetInt( pMessageMap[i].secondParamName ) );
					}
					else if ( pMessageMap[i].firstParamType == DATATYPE_CONSTCHARPTR && pMessageMap[i].secondParamType == DATATYPE_CONSTCHARPTR )
					{
						(this->*(void (Panel::*)(const char *, const char *))pMessageMap[i].func)( params->GetString( pMessageMap[i].firstParamName ), params->GetString( pMessageMap[i].secondParamName ) );
					}
					else if ( pMessageMap[i].firstParamType == DATATYPE_INT && pMessageMap[i].secondParamType == DATATYPE_CONSTCHARPTR )
					{
						(this->*(void (Panel::*)(int, const char *))pMessageMap[i].func)( params->GetInt( pMessageMap[i].firstParamName ), params->GetString( pMessageMap[i].secondParamName ) );
					}
					else if ( pMessageMap[i].firstParamType == DATATYPE_PTR && pMessageMap[i].secondParamType == DATATYPE_CONSTCHARPTR )
					{
						(this->*(void (Panel::*)(void *, const char *))pMessageMap[i].func)( params->GetPtr( pMessageMap[i].firstParamName ), params->GetString( pMessageMap[i].secondParamName ) );
					}
					else if ( pMessageMap[i].firstParamType == DATATYPE_PTR && pMessageMap[i].secondParamType == DATATYPE_CONSTWCHARPTR )
					{
						(this->*(void (Panel::*)(void *, const wchar_t *))pMessageMap[i].func)( params->GetPtr( pMessageMap[i].firstParamName ), params->GetWString( pMessageMap[i].secondParamName ) );
					}
					else
					{
						ivgui()->DPrintf( "Message '%s', sent to '%s', has invalid parameter types\n", params->GetName(), GetName() );
					}
				}
					break;
				case 1:
				{
					switch ( pMessageMap[i].firstParamType )
					{
					case DATATYPE_INT:
						(this->*(void (Panel::*)(int))pMessageMap[i].func)( params->GetInt( pMessageMap[i].firstParamName ) );
						break;
					case DATATYPE_CONSTCHARPTR:
						(this->*(void (Panel::*)(const char *))pMessageMap[i].func)( params->GetString( pMessageMap[i].firstParamName ) );
						break;
					case DATATYPE_CONSTWCHARPTR:
						(this->*(void (Panel::*)(const wchar_t *))pMessageMap[i].func)( params->GetWString( pMessageMap[i].firstParamName ) );
						break;
					case DATATYPE_BOOL:
						(this->*(void (Panel::*)(bool))pMessageMap[i].func)( params->GetInt( pMessageMap[i].firstParamName ) != 0 );
						break;
					case DATATYPE_UINT64:
						(this->*(void (Panel::*)(uint64))pMessageMap[i].func)( params->GetUint64( pMessageMap[i].firstParamName ) );
						break;
					case DATATYPE_FLOAT:
						(this->*(void (Panel::*)(float))pMessageMap[i].func)( params->GetFloat( pMessageMap[i].firstParamName ) );
						break;
					case DATATYPE_PTR:
						(this->*(void (Panel::*)(void *))pMessageMap[i].func)( params->GetPtr( pMessageMap[i].firstParamName ) );
						break;
					case DATATYPE_KEYVALUES:
						if ( pMessageMap[i].firstParamName )
						{
							(this->*(void (Panel::*)(KeyValues *))pMessageMap[i].func)( (KeyValues *)params->GetPtr( pMessageMap[i].firstParamName ) );
						}
						else
						{
							(this->*(void (Panel::*)(KeyValues *))pMessageMap[i].func)( (KeyValues *)params );
						}
						break;
					default:
						ivgui()->DPrintf( "Message '%s', sent to '%s', has an invalid parameter type\n", params->GetName(), GetName() );
						break;
					}
				}
					break;
				default:
				{
					(this->*pMessageMap[i].func)();
				}
					break;
				}
				break;
			}
		}
	}
}

bool Panel::RequestInfoFromChild( const char *childName, KeyValues *outputData )
{
	Panel *panel = FindChildByName( childName, false );
	if ( panel )
	{
		return panel->RequestInfo( outputData );
	}
	return false;
}


__attribute__((no_reorder)) void Panel::PostMessage( Panel *target, KeyValues *message, float delay )
{
	ivgui()->PostMessage( target->GetVPanel(), message, GetVPanel(), delay );
}



__attribute__((no_reorder)) void Panel::PostMessage( VPANEL target, KeyValues *message, float delaySeconds )
{
	ivgui()->PostMessage( target, message, GetVPanel(), delaySeconds );
}


void Panel::PostMessageToChild( const char *childName, KeyValues *message )
{
	Panel *panel = FindChildByName( childName, false );
	if ( panel )
	{
		ivgui()->PostMessage( panel->GetVPanel(), message, GetVPanel(), 0.0f );
	}
	else
	{
		message->deleteThis();
	}
}





void Panel::PreparePanelMap( PanelMap_t *panelMap )
{
	if ( !panelMap || panelMap->processed )
	{
		return;
	}
	if ( panelMap->baseMap == (PanelMap_t *)1 )
	{
		panelMap->baseMap = &m_PanelMap;
	}
	for ( int i = 0; i < panelMap->dataNumFields; i++ )
	{
		MessageMapItem_t *item = &panelMap->dataDesc[i];
		if ( item->name ) item->nameSymbol = keyvalues()->GetSymbolForString( item->name );
		else item->nameSymbol = -1;
		if ( item->firstParamName ) item->firstParamSymbol = keyvalues()->GetSymbolForString( item->firstParamName );
		else item->firstParamSymbol = -1;
		if ( item->secondParamName ) item->secondParamSymbol = keyvalues()->GetSymbolForString( item->secondParamName );
		else item->secondParamSymbol = -1;
	}
	panelMap->processed = 1;
	PreparePanelMap( panelMap->baseMap );
}



Panel *PHandle::Get()
{
	if ( m_iPanelID != (HPanel)-1 )
	{
		VPANEL panel = ivgui()->HandleToPanel( m_iPanelID );
		if ( panel )
		{
			Panel *vguiPanel = ipanel()->GetPanel( panel, GetControlsModuleName() );
			if ( vguiPanel )
			{
				return vguiPanel;
			}
		}
	}
	return NULL;
}

Panel *PHandle::Set( Panel *pent )
{
	if ( pent )
	{
		m_iPanelID = ivgui()->PanelToHandle( pent->GetVPanel() );
	}
	else
	{
		m_iPanelID = (HPanel)-1;
	}
	return pent;
}

VPANEL VPanelHandle::Get()
{
	return m_iPanelID == (HPanel)-1 ? 0 : ivgui()->HandleToPanel( m_iPanelID );
}

VPANEL VPanelHandle::Set( VPANEL pent )
{
	if ( pent )
	{
		m_iPanelID = ivgui()->PanelToHandle( pent );
	}
	else
	{
		m_iPanelID = (HPanel)-1;
	}
	return pent;
}

Tooltip *Panel::GetTooltip()
{
	if ( !m_pTooltips )
	{
		m_pTooltips = new Tooltip( this, NULL );
	}
	return m_pTooltips;
}

void Panel::SetProportional( bool state )
{
	if ( m_bProportional != state )
	{
		m_bProportional = state;
		for ( int i = 0; i < GetChildCount(); i++ )
		{
			GetChild( i )->SetProportional( IsProportional() );
		}
	}
	InvalidateLayout( false, false );
}


__attribute__((no_reorder)) void Panel::SetMouseInputEnabled( bool state )
{
	ipanel()->SetMouseInputEnabled( GetVPanel(), state );
	surface()->CalculateMouseVisible();
}



__attribute__((no_reorder)) bool Panel::IsKeyBoardInputEnabled()
{
	return ipanel()->IsKeyBoardInputEnabled( GetVPanel() );
}



__attribute__((no_reorder)) bool Panel::IsMouseInputEnabled()
{
	return ipanel()->IsMouseInputEnabled( GetVPanel() );
}

__attribute__((no_reorder)) void Panel::AddActionSignalTarget( Panel *messageTarget )
{
	HPanel target = ivgui()->PanelToHandle( messageTarget->GetVPanel() );
	if ( !_actionSignalTargetDar.HasElement( target ) )
	{
		_actionSignalTargetDar.AddElement( target );
	}
}

__attribute__((no_reorder)) void Panel::RemoveActionSignalTarget( Panel *oldTarget )
{
	_actionSignalTargetDar.RemoveElement( ivgui()->PanelToHandle( oldTarget->GetVPanel() ) );
}

__attribute__((no_reorder)) void Panel::PostActionSignal( KeyValues *message )
{
	message->SetPtr( "panel", this );
	int i;
	for ( i = _actionSignalTargetDar.GetCount() - 1; i > 0; i-- )
	{
		VPANEL panel = ivgui()->HandleToPanel( _actionSignalTargetDar[i] );
		if ( panel )
		{
			ivgui()->PostMessage( panel, message->MakeCopy(), GetVPanel(), 0.0f );
		}
	}
	if ( i == 0 )
	{
		VPANEL panel = ivgui()->HandleToPanel( _actionSignalTargetDar[i] );
		if ( panel )
		{
			ivgui()->PostMessage( panel, message, GetVPanel(), 0.0f );
		}
	}
	else
	{
		message->deleteThis();
	}
}

__attribute__((no_reorder)) void Panel::SetBorder( IBorder *border )
{
	_border = border;
	if ( border )
	{
		int x, y, x2, y2;
		border->GetInset( x, y, x2, y2 );
		ipanel()->SetInset( GetVPanel(), x, y, x2, y2 );
	}
	else
	{
		ipanel()->SetInset( GetVPanel(), 0, 0, 0, 0 );
	}
}

__attribute__((no_reorder)) void Panel::GetInset( int &left, int &top, int &right, int &bottom )
{
	ipanel()->GetInset( GetVPanel(), left, top, right, bottom );
}

__attribute__((no_reorder)) void Panel::RequestFocus( int direction )
{
	OnRequestFocus( GetVPanel(), 0 );
}

__attribute__((no_reorder)) bool Panel::HasFocus()
{
	return input()->GetFocus() == GetVPanel();
}

__attribute__((no_reorder)) void Panel::GetClipRect( int &x0, int &y0, int &x1, int &y1 )
{
	ipanel()->GetClipRect( GetVPanel(), x0, y0, x1, y1 );
}

__attribute__((no_reorder)) bool Panel::IsCursorNone()
{
	HCursor cursor = GetCursor();
	if ( !cursor )
	{
		return true;
	}
	return false;
}

__attribute__((no_reorder)) void Panel::Think()
{
	OnThink();
	if ( IsVisible() )
	{
		if ( m_pTooltips )
		{
			m_pTooltips->PerformLayout();
		}
		if ( _needsLayout )
		{
			InternalPerformLayout();
		}
	}
}

__attribute__((no_reorder)) void Panel::SetScheme( const char *tag )
{
	if ( tag[0] && scheme()->GetScheme( tag ) )
	{
		SetScheme( scheme()->GetScheme( tag ) );
	}
}

__attribute__((no_reorder)) inline CPanelMessageMapDictionary::~CPanelMessageMapDictionary() = default;

__attribute__((no_reorder)) void Panel::AddActionSignalTarget( VPANEL messageTarget )
{
	HPanel target = ivgui()->PanelToHandle( messageTarget );
	if ( !_actionSignalTargetDar.HasElement( target ) )
	{
		_actionSignalTargetDar.AddElement( target );
	}
}

int Panel::GetProportionalScaledValue( int value )
{
	if ( IsHDProportional() )
	{
		return scheme()->GetHDProportionalScaledValue( value );
	}
	if ( IsProportional() )
	{
		return scheme()->GetProportionalScaledValue( value );
	}
	return value;
}

void Panel::GetProportionalBase( int &width, int &height )
{
	if ( IsHDProportional() )
	{
		surface()->GetHDProportionalBase( width, height );
	}
	else
	{
		surface()->GetProportionalBase( width, height );
	}
}

int Panel::GetProportionalNormalizedValue( int value )
{
	if ( IsHDProportional() )
	{
		return scheme()->GetHDProportionalNormalizedValue( value );
	}
	if ( IsProportional() )
	{
		return scheme()->GetProportionalNormalizedValue( value );
	}
	return value;
}

void Panel::SetKeyBoardInputEnabled( bool state )
{
	ipanel()->SetKeyBoardInputEnabled( GetVPanel(), state );
	for ( int i = 0; i < GetChildCount(); i++ )
	{
		GetChild( i )->SetKeyBoardInputEnabled( state );
	}
}

__attribute__((no_reorder)) void Panel::InternalMousePressed( int code )
{
	if ( !IsCursorNone() && IsMouseInputEnabled() )
	{
		if ( IsBuildGroupEnabled() )
		{
			_buildGroup->MousePressed( (MouseCode)code, this );
		}
		else
		{
			OnMousePressed( (MouseCode)code );
		}
	}
}

__attribute__((no_reorder)) void Panel::InternalMouseDoublePressed( int code )
{
	if ( !IsCursorNone() && IsMouseInputEnabled() )
	{
		if ( IsBuildGroupEnabled() )
		{
			_buildGroup->MouseDoublePressed( (MouseCode)code, this );
		}
		else
		{
			OnMouseDoublePressed( (MouseCode)code );
		}
	}
}

__attribute__((no_reorder)) void Panel::InternalMouseReleased( int code )
{
	if ( !IsCursorNone() && IsMouseInputEnabled() )
	{
		if ( IsBuildGroupEnabled() )
		{
			_buildGroup->MouseReleased( (MouseCode)code, this );
		}
		else
		{
			OnMouseReleased( (MouseCode)code );
		}
	}
}

const char *CPanelMessageMapDictionary::StripNamespace( const char *className )
{
	return strncasecmp( className, "vgui::", 6 ) == 0 ? className + 6 : className;
}

PanelMessageMap *CPanelMessageMapDictionary::FindOrAddPanelMessageMap( const char *className )
{
	PanelMessageMap *map = FindPanelMessageMap( className );
	if ( map )
	{
		return map;
	}
	PanelMessageMapDictionaryEntry entry;
	PanelMessageMap *pMem = (PanelMessageMap *)m_PanelMessageMapPool.Alloc( sizeof( PanelMessageMap ) );
	Construct( pMem );
	entry.map = pMem;
	Construct( entry.map );
	m_MessageMaps.Insert( StripNamespace( className ), entry );
	return entry.map;
}

inline CPanelMessageMapDictionary::CPanelMessageMapDictionary()
	: m_MessageMaps( true ), m_PanelMessageMapPool( sizeof( PanelMessageMap ), 32 )
{
	m_MessageMaps.RemoveAll();
}

PanelMessageMap *CPanelMessageMapDictionary::FindPanelMessageMap( const char *className )
{
	int lookup = m_MessageMaps.Find( StripNamespace( className ) );
	return lookup == m_MessageMaps.InvalidIndex() ? NULL : m_MessageMaps[lookup].map;
}

CPanelMessageMapDictionary &GetPanelMessageMapDictionary()
{
	static CPanelMessageMapDictionary dictionary;
	return dictionary;
}

PanelMessageMap *vgui2::FindOrAddPanelMessageMap( const char *className )
{
	return GetPanelMessageMapDictionary().FindOrAddPanelMessageMap( className );
}

PanelMessageMap *vgui2::FindPanelMessageMap( const char *className )
{
	return GetPanelMessageMapDictionary().FindPanelMessageMap( className );
}
