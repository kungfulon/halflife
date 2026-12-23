#include "IInputInternal.h"
#include "../../common/compiler.h"
#include "VPanel.h"
#include "vgui_internal.h"
#include "vgui/IVGui.h"
#include "vgui/KeyValues.h"
#include "vgui/ISurface.h"
#include "utllinkedlist.h"
#include <string.h>

using namespace vgui2;

class CInputWin32 : public IInputInternal
{
public:
	CInputWin32();
	virtual void RunFrame();
	virtual void PanelDeleted( VPANEL focus );
	virtual void UpdateMouseFocus( int x, int y );
	virtual void SetMouseFocus( VPANEL newMouseFocus );
	virtual void SetCursorPos( int x, int y );
	virtual void GetCursorPos( int &x, int &y );
	virtual void SetCursorOveride( HCursor cursor );
	virtual HCursor GetCursorOveride();
	virtual void SetMouseCapture( VPANEL panel );
	virtual VPANEL GetMouseCapture();
	virtual VPANEL GetFocus();
	virtual VPANEL GetMouseOver();
	virtual bool WasMousePressed( MouseCode code );
	virtual bool WasMouseDoublePressed( MouseCode code );
	virtual bool IsMouseDown( MouseCode code );
	virtual bool WasMouseReleased( MouseCode code );
	virtual bool WasKeyPressed( KeyCode code );
	virtual bool IsKeyDown( KeyCode code );
	virtual bool WasKeyTyped( KeyCode code );
	virtual bool WasKeyReleased( KeyCode code );
	virtual void GetKeyCodeText( KeyCode code, char *buf, int buflen );
	virtual void InternalCursorMoved( int x, int y );
	virtual void InternalMousePressed( MouseCode code );
	virtual void InternalMouseDoublePressed( MouseCode code );
	virtual void InternalMouseReleased( MouseCode code );
	virtual void InternalMouseWheeled( int delta );
	virtual void InternalKeyCodePressed( KeyCode code );
	virtual void InternalKeyCodeTyped( KeyCode code );
	virtual void InternalKeyTyped( wchar_t unichar );
	virtual void InternalKeyCodeReleased( KeyCode code );
	virtual VPANEL GetAppModalSurface();
	virtual void SetAppModalSurface( VPANEL panel );
	virtual void ReleaseAppModalSurface();
	virtual bool IsChildOfModalPanel( VPANEL panel );
	virtual HInputContext CreateInputContext();
	virtual void DestroyInputContext( HInputContext context );
	virtual void AssociatePanelWithInputContext( HInputContext context, VPANEL pRoot );
	virtual void ActivateInputContext( HInputContext context );
	virtual void ResetInputContext( HInputContext context );
	virtual void GetCursorPosition( int &x, int &y );

private:
	void PostKeyMessage( KeyValues *message );
	VPanel *CalculateNewKeyFocus();
	void UpdateToggleButtonState();

	struct InputContext_t
	{
		VPANEL _rootPanel;

		bool _mousePressed[MOUSE_LAST];
		bool _mouseDoublePressed[MOUSE_LAST];
		bool _mouseDown[MOUSE_LAST];
		bool _mouseReleased[MOUSE_LAST];
		bool _keyPressed[KEY_LAST];
		bool _keyTyped[KEY_LAST];
		bool _keyDown[KEY_LAST];
		bool _keyReleased[KEY_LAST];

		VPanel *_keyFocus;
		VPanel *_oldMouseFocus;
		VPanel *_mouseFocus;
		VPanel *_mouseOver;
		VPanel *_mouseCapture;
		VPanel *_appModalPanel;
		int m_nCursorX, m_nCursorY;
	};

	void InitInputContext( InputContext_t *pContext );
	InputContext_t *GetInputContext( HInputContext context );
	void PanelDeleted( VPANEL vfocus, InputContext_t &context );

	bool _updateToggleButtonState;
	char *_keyTrans[KEY_LAST];
	InputContext_t m_DefaultInputContext;
	HInputContext m_hContext;
	CUtlLinkedList<InputContext_t, int> m_Contexts;
};

CInputWin32 g_Input;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CInputWin32, IInput, VGUI_INPUT_INTERFACE_VERSION, g_Input );
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CInputWin32, IInputInternal, "VGUI_InputInternal001", g_Input );

namespace vgui2
{
	IInputInternal *g_pInput = &g_Input;
}

CInputWin32::CInputWin32()
	: m_Contexts( 0, 0 )
{
	InitInputContext( &m_DefaultInputContext );
	m_hContext = DEFAULT_INPUT_CONTEXT;
}

void CInputWin32::InitInputContext( CInputWin32::InputContext_t *pContext )
{
	pContext->_rootPanel = 0;
	pContext->_keyFocus = NULL;
	pContext->_oldMouseFocus = NULL;
	pContext->_mouseFocus = NULL;
	pContext->_mouseOver = NULL;
	pContext->_mouseCapture = NULL;
	pContext->_appModalPanel = NULL;

	pContext->m_nCursorX = pContext->m_nCursorY = 0;

	memset( pContext->_mousePressed, 0, sizeof( pContext->_mousePressed ) );
	memset( pContext->_mouseDoublePressed, 0, sizeof( pContext->_mouseDoublePressed ) );
	memset( pContext->_mouseDown, 0, sizeof( pContext->_mouseDown ) );
	memset( pContext->_mouseReleased, 0, sizeof( pContext->_mouseReleased ) );
	memset( pContext->_keyPressed, 0, sizeof( pContext->_keyPressed ) );
	memset( pContext->_keyTyped, 0, sizeof( pContext->_keyTyped ) );
	memset( pContext->_keyDown, 0, sizeof( pContext->_keyDown ) );
	memset( pContext->_keyReleased, 0, sizeof( pContext->_keyReleased ) );
}

void CInputWin32::ResetInputContext( HInputContext context )
{
	InitInputContext( GetInputContext( context ) );
}

HInputContext CInputWin32::CreateInputContext()
{
	HInputContext context = m_Contexts.AddToTail();
	InitInputContext( &m_Contexts[context] );
	return context;
}

void CInputWin32::DestroyInputContext( HInputContext context )
{
	if ( m_hContext == context )
	{
		ActivateInputContext( DEFAULT_INPUT_CONTEXT );
	}
	m_Contexts.Remove( context );
}

CInputWin32::InputContext_t *CInputWin32::GetInputContext( HInputContext context )
{
	if ( context == DEFAULT_INPUT_CONTEXT )
		return &m_DefaultInputContext;
	return &m_Contexts[context];
}

void CInputWin32::AssociatePanelWithInputContext( HInputContext context, VPANEL pRoot )
{
	if ( GetInputContext( context )->_rootPanel != pRoot )
	{
		ResetInputContext( context );
		GetInputContext( context )->_rootPanel = pRoot;
	}
}

void CInputWin32::ActivateInputContext( HInputContext context )
{
	m_hContext = context;
}

void CInputWin32::RunFrame()
{
	InputContext_t *pContext = GetInputContext( m_hContext );

	if ( m_hContext == DEFAULT_INPUT_CONTEXT )
		_updateToggleButtonState = true;

	if ( pContext->_keyFocus && IsChildOfModalPanel( (VPANEL)pContext->_keyFocus ) )
	{
		g_pIVgui->PostMessage( (VPANEL)pContext->_keyFocus, new KeyValues( "KeyFocusTicked" ), 0, 0.0f );
	}

	if ( pContext->_mouseFocus && IsChildOfModalPanel( (VPANEL)pContext->_mouseFocus ) )
	{
		g_pIVgui->PostMessage( (VPANEL)pContext->_mouseFocus, new KeyValues( "MouseFocusTicked" ), 0, 0.0f );
	}

	int i;
	for ( i = 0; i < MOUSE_LAST; i++ )
	{
		pContext->_mousePressed[i] = false;
		pContext->_mouseDoublePressed[i] = false;
		pContext->_mouseReleased[i] = false;
	}
	for ( i = 0; i < KEY_LAST; i++ )
	{
		pContext->_keyPressed[i] = false;
		pContext->_keyTyped[i] = false;
		pContext->_keyReleased[i] = false;
	}

	VPanel *wantedKeyFocus = CalculateNewKeyFocus();
	if ( pContext->_keyFocus != wantedKeyFocus )
	{
		if ( pContext->_keyFocus )
		{
			pContext->_keyFocus->Client()->InternalFocusChanged( true );
			g_pIVgui->PostMessage( (VPANEL)pContext->_keyFocus, new KeyValues( "KillFocus" ), 0, 0.0f );
			pContext->_keyFocus->Client()->Repaint();

			VPanel *dlg = pContext->_keyFocus;
			while ( dlg && !dlg->IsPopup() )
			{
				dlg = dlg->GetParent();
			}
			if ( dlg )
				dlg->Client()->Repaint();
		}

		if ( wantedKeyFocus )
		{
			wantedKeyFocus->Client()->InternalFocusChanged( false );
			g_pIVgui->PostMessage( (VPANEL)wantedKeyFocus, new KeyValues( "SetFocus" ), 0, 0.0f );
			wantedKeyFocus->Client()->Repaint();

			VPanel *dlg = wantedKeyFocus;
			while ( dlg && !dlg->IsPopup() )
			{
				dlg = dlg->GetParent();
			}
			if ( dlg )
				dlg->Client()->Repaint();
		}

		pContext->_keyFocus = wantedKeyFocus;
		if ( pContext->_keyFocus )
			pContext->_keyFocus->MoveToFront();
	}
}

VPanel *CInputWin32::CalculateNewKeyFocus()
{
	InputContext_t *pContext = GetInputContext( m_hContext );

	VPanel *top = NULL;
	VPanel *wantedKeyFocus = NULL;

	if ( !pContext->_rootPanel )
	{
		if ( g_pSurface->GetPopupCount() > 0 )
		{
			int index = g_pSurface->GetPopupCount();
			while ( index )
			{
				top = (VPanel *)g_pSurface->GetPopup( --index );
				if ( top->IsPopup() && top->IsVisible() && top->IsKeyBoardInputEnabled() &&
					!g_pSurface->IsMinimized( (VPANEL)top ) )
				{
					bool IsVisible = top->IsVisible();
					VPanel *p = top->GetParent();

					while ( p && IsVisible )
					{
						if ( !p->IsVisible() )
						{
							IsVisible = false;
							break;
						}
						p = p->GetParent();
					}

					if ( IsVisible && !g_pSurface->IsMinimized( (VPANEL)top ) )
						break;
				}
				top = NULL;
			}
		}
	}
	else
	{
		top = (VPanel *)pContext->_rootPanel;
	}

	if ( top )
	{
		wantedKeyFocus = (VPanel *)top->Client()->GetCurrentKeyFocus();
		if ( !wantedKeyFocus )
			wantedKeyFocus = top;
	}

	if ( !g_pSurface->HasFocus() )
		wantedKeyFocus = NULL;

	if ( !IsChildOfModalPanel( (VPANEL)wantedKeyFocus ) )
		wantedKeyFocus = NULL;

	return wantedKeyFocus;
}

void CInputWin32::PanelDeleted( VPANEL vfocus, CInputWin32::InputContext_t &context )
{
	VPanel *focus = (VPanel *)vfocus;
	if ( context._keyFocus == focus )
	{
		context._keyFocus = NULL;
	}
	if ( context._mouseOver == focus )
	{
		context._mouseOver = NULL;
	}
	if ( context._oldMouseFocus == focus )
	{
		context._oldMouseFocus = NULL;
	}
	if ( context._mouseFocus == focus )
	{
		context._mouseFocus = NULL;
	}

	if ( context._mouseCapture == focus )
	{
		SetMouseCapture( 0 );
		context._mouseCapture = NULL;
	}
	if ( context._appModalPanel == focus )
	{
		ReleaseAppModalSurface();
	}
}

void CInputWin32::PanelDeleted( VPANEL focus )
{
	HInputContext i;
	for ( i = m_Contexts.Head(); i != m_Contexts.InvalidIndex(); i = m_Contexts.Next( i ) )
	{
		PanelDeleted( focus, m_Contexts[i] );
	}
	PanelDeleted( focus, m_DefaultInputContext );
}

void CInputWin32::SetMouseFocus( VPANEL newMouseFocus )
{
	if ( !IsChildOfModalPanel( newMouseFocus ) )
		return;

	bool wantsMouse, isPopup;
	VPanel *panel = (VPanel *)newMouseFocus;

	InputContext_t *pContext = GetInputContext( m_hContext );

	if ( newMouseFocus )
	{
		do
		{
			wantsMouse = panel->IsMouseInputEnabled();
			isPopup = panel->IsPopup();
			panel = panel->GetParent();
		}
		while ( wantsMouse && !isPopup && panel && panel->GetParent() );
	}
	if ( newMouseFocus && !wantsMouse )
		return;

	if ( (VPANEL)pContext->_mouseOver != newMouseFocus ||
		( !pContext->_mouseCapture && (VPANEL)pContext->_mouseFocus != newMouseFocus ) )
	{
		pContext->_oldMouseFocus = pContext->_mouseOver;
		pContext->_mouseOver = (VPanel *)newMouseFocus;

		if ( pContext->_oldMouseFocus )
		{
			if ( !pContext->_mouseCapture || pContext->_oldMouseFocus->HasParent( pContext->_mouseCapture ) )
			{
				g_pIVgui->PostMessage( (VPANEL)pContext->_oldMouseFocus, new KeyValues( "CursorExited" ), 0, 0.0f );
			}
		}

		if ( pContext->_mouseOver )
		{
			if ( !pContext->_mouseCapture || pContext->_mouseOver->HasParent( pContext->_mouseCapture ) )
			{
				g_pIVgui->PostMessage( (VPANEL)pContext->_mouseOver, new KeyValues( "CursorEntered" ), 0, 0.0f );
			}
		}

		if ( pContext->_mouseCapture )
			pContext->_mouseFocus = pContext->_mouseCapture;
		else
			pContext->_mouseFocus = pContext->_mouseOver;
	}
}

void CInputWin32::UpdateMouseFocus( int x, int y )
{
	VPanel *focus = NULL;
	InputContext_t *pContext = GetInputContext( m_hContext );

	if ( !pContext->_rootPanel )
	{
		if ( g_pSurface->IsCursorVisible() && g_pSurface->IsWithin( x, y ) )
		{
			for ( int i = g_pSurface->GetPopupCount() - 1; i >= 0; i-- )
			{
				VPanel *popup = (VPanel *)g_pSurface->GetPopup( i );
				VPanel *panel = popup;
				bool wantsMouse = popup->IsMouseInputEnabled();
				bool isVisible = !g_pSurface->IsMinimized( (VPANEL)popup );

				while ( panel && isVisible && panel->GetParent() )
				{
					isVisible = panel->IsVisible();
					panel = panel->GetParent();
				}

				if ( wantsMouse && isVisible )
				{
					focus = (VPanel *)popup->Client()->IsWithinTraverse( x, y, false );
					if ( focus )
						break;
				}
			}

			if ( HLSDK_LIKELY( !focus ) )
				focus = (VPanel *)((VPanel *)g_pSurface->GetEmbeddedPanel())->Client()->IsWithinTraverse( x, y, false );
		}
	}
	else
	{
		VPanel *pRoot = (VPanel *)pContext->_rootPanel;
		if ( pRoot && pRoot->Client() )
			focus = (VPanel *)pRoot->Client()->IsWithinTraverse( x, y, false );
	}

	if ( focus && !IsChildOfModalPanel( (VPANEL)focus ) )
		focus = NULL;

	SetMouseFocus( (VPANEL)focus );
}

void CInputWin32::SetMouseCapture( VPANEL panel )
{
	if ( !IsChildOfModalPanel( panel ) )
		return;

	InputContext_t *pContext = GetInputContext( m_hContext );

	if ( pContext->_mouseCapture && (VPANEL)pContext->_mouseCapture != panel )
	{
		g_pIVgui->PostMessage( (VPANEL)pContext->_mouseCapture, new KeyValues( "MouseCaptureLost" ), 0, 0.0f );
	}

	if ( !panel )
	{
		if ( pContext->_mouseCapture )
		{
			g_pSurface->EnableMouseCapture( (VPANEL)pContext->_mouseCapture, false );
		}
	}
	else
	{
		g_pSurface->EnableMouseCapture( panel, true );
	}

	pContext->_mouseCapture = (VPanel *)panel;
}

VPANEL CInputWin32::GetMouseCapture()
{
	return (VPANEL)m_DefaultInputContext._mouseCapture;
}

bool CInputWin32::IsChildOfModalPanel( VPANEL panel )
{
	if ( !panel )
		return true;

	InputContext_t *pContext = GetInputContext( m_hContext );

	if ( pContext->_appModalPanel )
	{
		if ( !((VPanel *)panel)->HasParent( pContext->_appModalPanel ) )
			return false;
	}

	return true;
}

VPANEL CInputWin32::GetFocus()
{
	return (VPANEL)GetInputContext( m_hContext )->_keyFocus;
}

VPANEL CInputWin32::GetMouseOver()
{
	return (VPANEL)GetInputContext( m_hContext )->_mouseOver;
}

bool CInputWin32::WasMousePressed( MouseCode code )
{
	return GetInputContext( m_hContext )->_mousePressed[code];
}

bool CInputWin32::WasMouseDoublePressed( MouseCode code )
{
	return GetInputContext( m_hContext )->_mouseDoublePressed[code];
}

bool CInputWin32::IsMouseDown( MouseCode code )
{
	return GetInputContext( m_hContext )->_mouseDown[code];
}

bool CInputWin32::WasMouseReleased( MouseCode code )
{
	return GetInputContext( m_hContext )->_mouseReleased[code];
}

bool CInputWin32::WasKeyPressed( KeyCode code )
{
	return GetInputContext( m_hContext )->_keyPressed[code];
}

bool CInputWin32::IsKeyDown( KeyCode code )
{
	return GetInputContext( m_hContext )->_keyDown[code];
}

bool CInputWin32::WasKeyTyped( KeyCode code )
{
	return GetInputContext( m_hContext )->_keyTyped[code];
}

bool CInputWin32::WasKeyReleased( KeyCode code )
{
	return GetInputContext( m_hContext )->_keyReleased[code];
}

void CInputWin32::GetCursorPosition( int &x, int &y )
{
	InputContext_t *pContext = GetInputContext( m_hContext );
	x = pContext->m_nCursorX;
	y = pContext->m_nCursorY;
}

void CInputWin32::GetKeyCodeText( KeyCode code, char *buf, int buflen )
{
	if ( !buf )
		return;

	for ( int i = 0; i < buflen; i++ )
	{
		char ch = _keyTrans[code][i + 2];
		buf[i] = ch;
		if ( !ch )
			break;
	}
}

void CInputWin32::SetCursorPos( int x, int y )
{
	if ( g_pSurface->HasCursorPosFunctions() )
	{
		g_pSurface->SurfaceSetCursorPos( x, y );
	}
	else
	{
		int px, py, pw, pt;
		g_pSurface->GetAbsoluteWindowBounds( px, py, pw, pt );
	}
}

void CInputWin32::GetCursorPos( int &x, int &y )
{
	if ( g_pSurface->HasCursorPosFunctions() )
		g_pSurface->SurfaceGetCursorPos( x, y );
}

void CInputWin32::UpdateToggleButtonState()
{
	if ( m_hContext != DEFAULT_INPUT_CONTEXT )
		return;

	if ( _updateToggleButtonState )
		_updateToggleButtonState = false;
}

void CInputWin32::SetCursorOveride( HCursor cursor )
{
}

HCursor CInputWin32::GetCursorOveride()
{
	return 0;
}

void CInputWin32::InternalCursorMoved( int x, int y )
{
	InputContext_t *pContext = GetInputContext( m_hContext );

	if ( pContext->m_nCursorX == x && pContext->m_nCursorY == y )
		return;

	pContext->m_nCursorX = x;
	pContext->m_nCursorY = y;

	UpdateMouseFocus( x, y );

	if ( pContext->_mouseCapture )
	{
		if ( !IsChildOfModalPanel( (VPANEL)pContext->_mouseCapture ) )
			return;

		if ( pContext->_mouseOver && pContext->_mouseOver != pContext->_mouseCapture &&
			pContext->_mouseOver->HasParent( pContext->_mouseCapture ) )
		{
			g_pIVgui->PostMessage( (VPANEL)pContext->_mouseOver, new KeyValues( "CursorMoved", "xpos", x, "ypos", y ), 0, 0.0f );
		}

		g_pIVgui->PostMessage( (VPANEL)pContext->_mouseCapture, new KeyValues( "CursorMoved", "xpos", x, "ypos", y ), 0, 0.0f );
	}
	else if ( pContext->_mouseFocus )
	{
		g_pIVgui->PostMessage( (VPANEL)pContext->_mouseFocus, new KeyValues( "CursorMoved", "xpos", x, "ypos", y ), 0, 0.0f );
	}
}

void CInputWin32::InternalMousePressed( MouseCode code )
{
	InputContext_t *pContext = GetInputContext( m_hContext );
	pContext->_mousePressed[code] = true;
	pContext->_mouseDown[code] = true;

	if ( pContext->_mouseCapture && IsChildOfModalPanel( (VPANEL)pContext->_mouseCapture ) )
	{
		bool captureLost = true;

		if ( pContext->_mouseOver && pContext->_mouseOver != pContext->_mouseCapture &&
			pContext->_mouseOver->HasParent( pContext->_mouseCapture ) )
		{
			g_pIVgui->PostMessage( (VPANEL)pContext->_mouseOver, new KeyValues( "MousePressed", "code", code ), 0, 0.0f );
			captureLost = false;
		}

		g_pIVgui->PostMessage( (VPANEL)pContext->_mouseCapture, new KeyValues( "MousePressed", "code", code ), 0, 0.0f );

		if ( captureLost )
			SetMouseCapture( 0 );
	}
	else if ( pContext->_mouseFocus && IsChildOfModalPanel( (VPANEL)pContext->_mouseFocus ) )
	{
		g_pIVgui->PostMessage( (VPANEL)pContext->_mouseFocus, new KeyValues( "MousePressed", "code", code ), 0, 0.0f );
	}

	if ( IsChildOfModalPanel( (VPANEL)pContext->_mouseOver ) )
		g_pSurface->SetTopLevelFocus( (VPANEL)pContext->_mouseOver );

	UpdateToggleButtonState();
}

void CInputWin32::InternalMouseDoublePressed( MouseCode code )
{
	InputContext_t *pContext = GetInputContext( m_hContext );
	pContext->_mouseDoublePressed[code] = true;

	if ( pContext->_mouseCapture && IsChildOfModalPanel( (VPANEL)pContext->_mouseCapture ) )
	{
		if ( pContext->_mouseOver && pContext->_mouseOver != pContext->_mouseCapture &&
			pContext->_mouseOver->HasParent( pContext->_mouseCapture ) )
		{
			g_pIVgui->PostMessage( (VPANEL)pContext->_mouseOver, new KeyValues( "MouseDoublePressed", "code", code ), 0, 0.0f );
		}

		g_pIVgui->PostMessage( (VPANEL)pContext->_mouseCapture, new KeyValues( "MouseDoublePressed", "code", code ), 0, 0.0f );
	}
	else if ( pContext->_mouseFocus && IsChildOfModalPanel( (VPANEL)pContext->_mouseFocus ) )
	{
		g_pIVgui->PostMessage( (VPANEL)pContext->_mouseFocus, new KeyValues( "MouseDoublePressed", "code", code ), 0, 0.0f );
	}

	if ( IsChildOfModalPanel( (VPANEL)pContext->_mouseOver ) )
		g_pSurface->SetTopLevelFocus( (VPANEL)pContext->_mouseOver );
}

void CInputWin32::InternalMouseReleased( MouseCode code )
{
	InputContext_t *pContext = GetInputContext( m_hContext );
	pContext->_mouseReleased[code] = true;
	pContext->_mouseDown[code] = false;

	if ( pContext->_mouseCapture && IsChildOfModalPanel( (VPANEL)pContext->_mouseCapture ) )
	{
		if ( pContext->_mouseOver && pContext->_mouseOver != pContext->_mouseCapture &&
			pContext->_mouseOver->HasParent( pContext->_mouseCapture ) )
		{
			g_pIVgui->PostMessage( (VPANEL)pContext->_mouseOver, new KeyValues( "MouseReleased", "code", code ), 0, 0.0f );
		}

		g_pIVgui->PostMessage( (VPANEL)pContext->_mouseCapture, new KeyValues( "MouseReleased", "code", code ), 0, 0.0f );
	}
	else if ( pContext->_mouseFocus && IsChildOfModalPanel( (VPANEL)pContext->_mouseFocus ) )
	{
		g_pIVgui->PostMessage( (VPANEL)pContext->_mouseFocus, new KeyValues( "MouseReleased", "code", code ), 0, 0.0f );
	}
}

void CInputWin32::InternalMouseWheeled( int delta )
{
	InputContext_t *pContext = GetInputContext( m_hContext );
	if ( pContext->_mouseFocus && IsChildOfModalPanel( (VPANEL)pContext->_mouseFocus ) )
	{
		g_pIVgui->PostMessage( (VPANEL)pContext->_mouseFocus, new KeyValues( "MouseWheeled", "delta", delta ), 0, 0.0f );
	}
}

void CInputWin32::InternalKeyCodePressed( KeyCode code )
{
	InputContext_t *pContext = GetInputContext( m_hContext );

	if ( code < 0 || code >= KEY_LAST )
		return;

	pContext->_keyPressed[code] = true;
	pContext->_keyDown[code] = true;

	PostKeyMessage( new KeyValues( "KeyCodePressed", "code", code ) );
	UpdateToggleButtonState();
}

void CInputWin32::InternalKeyCodeTyped( KeyCode code )
{
	InputContext_t *pContext = GetInputContext( m_hContext );

	if ( code < 0 || code >= KEY_LAST )
		return;

	pContext->_keyTyped[code] = true;

	PostKeyMessage( new KeyValues( "KeyCodeTyped", "code", code ) );
}

void CInputWin32::InternalKeyTyped( wchar_t unichar )
{
	InputContext_t *pContext = GetInputContext( m_hContext );
	PostKeyMessage( new KeyValues( "KeyTyped", "unichar", unichar ) );
}

void CInputWin32::InternalKeyCodeReleased( KeyCode code )
{
	if ( code < 0 || code >= KEY_LAST )
		return;

	InputContext_t *pContext = GetInputContext( m_hContext );

	pContext->_keyReleased[code] = true;
	pContext->_keyDown[code] = false;

	PostKeyMessage( new KeyValues( "KeyCodeReleased", "code", code ) );
}

void CInputWin32::PostKeyMessage( KeyValues *message )
{
	InputContext_t *pContext = GetInputContext( m_hContext );
	if ( pContext->_keyFocus && IsChildOfModalPanel( (VPANEL)pContext->_keyFocus ) )
	{
		g_pIVgui->PostMessage( (VPANEL)pContext->_keyFocus, message, 0, 0.0f );
	}
	else
	{
		message->deleteThis();
	}
}

VPANEL CInputWin32::GetAppModalSurface()
{
	return (VPANEL)m_DefaultInputContext._appModalPanel;
}

void CInputWin32::SetAppModalSurface( VPANEL panel )
{
	m_DefaultInputContext._appModalPanel = (VPanel *)panel;
}

void CInputWin32::ReleaseAppModalSurface()
{
	m_DefaultInputContext._appModalPanel = NULL;
}
