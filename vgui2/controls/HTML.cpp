#include "vgui/ILocalize.h"
#include "vgui_controls/HTML.h"
#include "vgui_controls/ScrollBar.h"
#include "vgui_controls/Menu.h"
#include "vgui_controls/Frame.h"
#include "vgui_controls/MessageBox.h"
#include "vgui_controls/QueryBox.h"
#include "vgui_controls/Controls.h"
#include "vgui/IInput.h"
#include "vgui/IPanel.h"
#include "vgui/IVGui.h"
#include "vgui/ISystem.h"
#include "vgui/ISurface.h"
#include "vgui/IBorder.h"
#include "vgui/IScheme.h"
#include "vgui/KeyValues.h"
#include "vgui/Cursor.h"
#include "html/ichromehtmlwrapper.h"
#include <stdlib.h>

using namespace vgui2;

const int k_nMaxCustomCursors = 2;

class HTMLInterior : public Panel
{
public:
	class HTMLInterior_RegisterMap
	{
	public:
		HTMLInterior_RegisterMap() { HTMLInterior::ChainToMap(); }
	};
	HTMLInterior_RegisterMap m_RegisterClass;
private:
	HTML * m_pHTML;
public:
	static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "HTMLInterior" );
			MessageMapItem_t entry;
			entry.name = scriptname;
			entry.func = function;
			entry.numParams = paramCount;
			entry.firstParamType = (DataType_t)p1type;
			entry.firstParamName = p1name;
			entry.secondParamType = (DataType_t)p2type;
			entry.secondParamName = p2name;
			entry.nameSymbol = entry.firstParamSymbol = entry.secondParamSymbol = 0;
			map->entries.AddToTail( entry );
		}
	static void ChainToMap()
		{
			static bool chained = false;
			PanelMessageMap *map;
			if ( !chained )
			{
				chained = true;
				map = FindOrAddPanelMessageMap( "HTMLInterior" );
				map->pfnClassName = GetPanelClassName;
				if ( map ) map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
			}
		}
	virtual PanelMessageMap *GetMessageMap()
	{
		static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "HTMLInterior" );
		return s_pMap;
	}
	static const char *GetPanelClassName() { return "HTMLInterior"; }
	static const char *GetPanelBaseClassName() { return "Panel"; }
	HTMLInterior( HTML *parent ) : Panel( parent, "HTMLInterior" )
	{
		m_pHTML = parent;
		SetPaintBackgroundEnabled( false );
		SetKeyBoardInputEnabled( false );
		SetMouseInputEnabled( false );
	}
};

class HTMLComboBoxHost : public EditablePanel
{
public:
	class HTMLComboBoxHost_RegisterMap
	{
	public:
		HTMLComboBoxHost_RegisterMap() { HTMLComboBoxHost::ChainToMap(); }
	};
	HTMLComboBoxHost_RegisterMap m_RegisterClass;
private:
	HTML * m_pParent;
public:
	static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "HTMLComboBoxHost" );
			MessageMapItem_t entry;
			entry.name = scriptname;
			entry.func = function;
			entry.numParams = paramCount;
			entry.firstParamType = (DataType_t)p1type;
			entry.firstParamName = p1name;
			entry.secondParamType = (DataType_t)p2type;
			entry.secondParamName = p2name;
			entry.nameSymbol = entry.firstParamSymbol = entry.secondParamSymbol = 0;
			map->entries.AddToTail( entry );
		}
	static void ChainToMap()
		{
			static bool chained = false;
			PanelMessageMap *map;
			if ( !chained )
			{
				chained = true;
				map = FindOrAddPanelMessageMap( "HTMLComboBoxHost" );
				map->pfnClassName = GetPanelClassName;
				if ( map ) map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
			}
		}
	virtual PanelMessageMap *GetMessageMap()
	{
		static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "HTMLComboBoxHost" );
		return s_pMap;
	}
	static const char *GetPanelClassName() { return "HTMLComboBoxHost"; }
	static const char *GetPanelBaseClassName() { return "EditablePanel"; }
	HTMLComboBoxHost( HTML *parent, const char *panelName ) : EditablePanel( parent, panelName )
	{
		m_pParent = parent;
		MakePopup( false, false );
	}
	virtual ~HTMLComboBoxHost()
	{
	}
	virtual void PaintBackground(  );
	virtual void OnMousePressed( MouseCode arg1 );
	virtual void OnMouseReleased( MouseCode arg1 );
	virtual void OnCursorMoved( int arg1, int arg2 );
	virtual void OnMouseDoublePressed( MouseCode arg1 );
	virtual void OnKeyTyped( wchar_t arg1 );
	virtual void OnKeyCodeTyped( KeyCode arg1 );
	virtual void OnKeyCodeReleased( KeyCode arg1 );
	virtual void OnMouseWheeled( int arg1 );
	virtual void OnKillFocus()
	{
		if ( input()->GetFocus() != m_pParent->GetVPanel() )
		{
			Panel::OnKillFocus();
			if ( m_pParent )
				m_pParent->HidePopup();
		}
	}
	virtual void PerformLayout()
	{
	}
};

HTML::HTML( Panel *parent, const char *name, bool allowJavaScript, bool bPopupWindow ) : Panel( parent, name )
{
	m_iHTMLTextureID = 0;
	m_iComboBoxTextureID = 0;
	m_bCanGoBack = false;
	m_bCanGoForward = false;
	m_bInFind = false;
	m_bRequestingDragURL = false;
	m_bRequestingCopyLink = false;
	m_flZoom = 100.0f;
	m_pInteriorPanel = new HTMLInterior( this );
	SetPostChildPaintEnabled( true );
	if ( surface() && surface()->AccessChromeHTMLController() )
	{
		m_Serializer = surface()->AccessChromeHTMLController()->CreateSerializer( this );
		surface()->AccessChromeHTMLController()->CreateBrowser( m_Serializer->GetResponseTarget(), bPopupWindow, "Valve Half-Life" );
	}
	m_iScrollBorderX = m_iScrollBorderY = 0;
	m_bScrollBarEnabled = true;
	m_bContextMenuEnabled = true;
	m_bNewWindowsOnly = false;
	m_iMouseX = m_iMouseY = 0;
	m_iDragStartX = m_iDragStartY = 0;
	m_nViewSourceAllowedIndex = -1;
	m_iWideLastHTMLSize = m_iTalLastHTMLSize = 0;
	_hbar = new ScrollBar( this, "HorizScrollBar", false );
	_hbar->Panel::SetVisible( false );
	_hbar->AddActionSignalTarget( this );
	_vbar = new ScrollBar( this, "VertScrollBar", true );
	_vbar->Panel::SetVisible( false );
	_vbar->AddActionSignalTarget( this );
	m_pFindBar = new CHTMLFindBar( this );
	m_pFindBar->SetZPos( 2 );
	m_pFindBar->SetVisible( false );
	m_pComboBoxHost = new HTMLComboBoxHost( this, "ComboBoxHost" );
	m_pComboBoxHost->SetPaintBackgroundEnabled( true );
	m_pComboBoxHost->SetVisible( false );
	m_pContextMenu = new Menu( this, "contextmenu" );
	m_pContextMenu->AddMenuItem( "#vgui_HTMLBack", new KeyValues( "Command", "command", "back" ), this, NULL );
	m_pContextMenu->AddMenuItem( "#vgui_HTMLForward", new KeyValues( "Command", "command", "forward" ), this, NULL );
	m_pContextMenu->AddMenuItem( "#vgui_HTMLReload", new KeyValues( "Command", "command", "reload" ), this, NULL );
	m_pContextMenu->AddMenuItem( "#vgui_HTMLStop", new KeyValues( "Command", "command", "stop" ), this, NULL );
	m_pContextMenu->AddMenuItem( "#vgui_HTMLCopyUrl", new KeyValues( "Command", "command", "copyurl" ), this, NULL );
	m_iCopyLinkMenuItemID = m_pContextMenu->AddMenuItem( "#vgui_HTMLCopyLink", new KeyValues( "Command", "command", "copylink" ), this, NULL );
	m_pContextMenu->SetItemVisible( m_iCopyLinkMenuItemID, false );
}

HTML::~HTML()
{
	m_pContextMenu->MarkForDeletion();
	if ( surface()->AccessChromeHTMLController() )
	{
		surface()->AccessChromeHTMLController()->RemoveBrowser( m_Serializer->GetResponseTarget() );
		m_Serializer = NULL;
	}
}

void HTML::OnSetCursorVGUI( int cursor )
{
	SetCursor( cursor );
}

void HTML::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	BrowserResize();
}

void HTML::Paint()
{
	Panel::Paint();
	if ( m_iHTMLTextureID )
	{
		int tw = 0, tt = 0;
		GetSize( tw, tt );
		surface()->DrawSetColor( Color( 255, 255, 255, 255 ) );
		surface()->DrawFilledRect( 0, 0, tw, tt );
		surface()->DrawSetTexture( m_iHTMLTextureID );
		surface()->DrawTexturedRect( 0, 0, tw, tt );
	}
	if ( m_iScrollBorderX > 0 || m_iScrollBorderY > 0 )
	{
		int w, h;
		GetSize( w, h );
		IBorder *border = GetBorder();
		int left = 0, top = 0, right = 0, bottom = 0;
		if ( border )
			border->GetInset( left, top, right, bottom );
		surface()->DrawSetColor( GetBgColor() );
		if ( m_iScrollBorderX )
			surface()->DrawFilledRect( w - m_iScrollBorderX - right, top, w, h - bottom );
		if ( m_iScrollBorderY )
			surface()->DrawFilledRect( left, h - m_iScrollBorderY - bottom,
				w - m_iScrollBorderX - right, h );
	}
}

void HTML::PaintComboBox()
{
	Panel::Paint();
	if ( m_iComboBoxTextureID )
	{
		surface()->DrawSetTexture( m_iComboBoxTextureID );
		surface()->DrawSetColor( Color( 255, 255, 255, 255 ) );
		int tw = m_allocedComboBoxWidth;
		int tt = m_allocedComboBoxHeight;
		surface()->DrawTexturedRect( 0, 0, tw, tt );
	}
}

void HTMLComboBoxHost::PaintBackground()
{
	EditablePanel::PaintBackground();
	m_pParent->PaintComboBox();
}

void HTML::PerformLayout()
{
	Panel::PerformLayout();
	Repaint();

	int vbarInset = _vbar->IsVisible() ? _vbar->GetWide() : 0;
	int maxw = GetWide() - vbarInset;
	m_pInteriorPanel->SetBounds( 0, 0, maxw, GetTall() );

	IScheme *pClientScheme = scheme()->GetIScheme( scheme()->GetScheme( "ClientScheme" ) );
	int iSearchInsetY = 5;
	int iSearchInsetX = 5;
	int iSearchTall = 24;
	int iSearchWide = 150;
	const char *resourceString = pClientScheme->GetResourceString( "HTML.SearchInsetY" );
	if ( resourceString )
		iSearchInsetY = atoi( resourceString );
	resourceString = pClientScheme->GetResourceString( "HTML.SearchInsetX" );
	if ( resourceString )
		iSearchInsetX = atoi( resourceString );
	resourceString = pClientScheme->GetResourceString( "HTML.SearchTall" );
	if ( resourceString )
		iSearchTall = atoi( resourceString );
	resourceString = pClientScheme->GetResourceString( "HTML.SearchWide" );
	if ( resourceString )
		iSearchWide = atoi( resourceString );

	m_pFindBar->SetBounds( GetWide() - iSearchWide - iSearchInsetX - vbarInset,
		m_pFindBar->BIsHidden() ? -5 - iSearchTall : iSearchInsetY, iSearchWide, iSearchTall );
}

void HTML::OnMove()
{
	Panel::OnMove();
	int nPanelAbsX, nPanelAbsY;
	ipanel()->GetAbsPos( GetVPanel(), nPanelAbsX, nPanelAbsY );
	m_Serializer->BrowserPosition( nPanelAbsX, nPanelAbsY );
	if ( m_pComboBoxHost && m_pComboBoxHost->IsVisible() )
		m_pComboBoxHost->SetVisible( false );
}

void HTML::CalcScrollBars( int w, int h )
{
	bool bScrollbarVisible = _vbar->IsVisible();
	if ( m_bScrollBarEnabled )
	{
		for ( int i = 0; i < 2; i++ )
		{
			int scrollx, scrolly, scrollwide, scrolltall;
			bool bVisible;
			if ( i == 0 )
			{
				scrollx = m_scrollHorizontal.m_nX;
				scrolly = m_scrollHorizontal.m_nY;
				scrollwide = m_scrollHorizontal.m_nWide + 14;
				scrolltall = m_scrollHorizontal.m_nTall + 5;
				bVisible = m_scrollHorizontal.m_bVisible;
			}
			else
			{
				scrollx = m_scrollVertical.m_nX;
				scrolly = m_scrollVertical.m_nY;
				scrollwide = m_scrollVertical.m_nWide + 5;
				scrolltall = m_scrollVertical.m_nTall + 16;
				if ( !m_scrollHorizontal.m_bVisible )
					scrolltall -= 18;
				bVisible = m_scrollVertical.m_bVisible;
			}
			if ( scrolltall && scrollwide && bVisible )
			{
				int panelWide, panelTall;
				GetSize( panelWide, panelTall );
				ScrollBar *bar = i == 0 ? _hbar : _vbar;
				if ( !bar->IsVisible() )
				{
					bar->SetVisible( true );
					PostMessage( this, new KeyValues( "OnSliderMoved" ), 0.02f );
				}

				int rangeWindow = panelTall - scrollwide;
				if ( i == 0 ) rangeWindow = panelWide - scrolltall;
				int range = m_scrollVertical.m_nMax + m_scrollVertical.m_nTall;
				if ( i == 0 ) range = m_scrollHorizontal.m_nMax + m_scrollVertical.m_nWide;
				int curValue = m_scrollVertical.m_nScroll;
				if ( i == 0 ) curValue = m_scrollHorizontal.m_nScroll;
				bar->SetEnabled( false );
				bar->SetRangeWindow( rangeWindow );
				bar->SetRange( 0, range );
				bar->SetButtonPressedScrollValue( 5 );
				if ( curValue > bar->GetValue() + 5 || curValue < bar->GetValue() - 5 )
					bar->SetValue( curValue );

				if ( i == 0 )
				{
					bar->SetPos( 0, h - scrolltall - 1 );
					bar->SetWide( scrollwide );
					bar->SetTall( scrolltall );
					m_iScrollBorderY = scrolltall;
				}
				else
				{
					bar->SetPos( w - scrollwide, 0 );
					bar->SetTall( scrolltall );
					bar->SetWide( scrollwide );
					m_iScrollBorderX = scrollwide;
				}
			}
			else if ( i == 0 )
			{
				m_iScrollBorderY = 0;
				_hbar->SetVisible( false );
			}
			else
			{
				m_iScrollBorderX = 0;
				_vbar->SetVisible( false );
			}
		}
	}
	else
	{
		m_iScrollBorderX = 0;
		m_iScrollBorderY = 0;
		_vbar->SetVisible( false );
		_hbar->SetVisible( false );
	}
	if ( bScrollbarVisible != _vbar->IsVisible() )
		InvalidateLayout( false, false );
}

void HTML::OpenURL( const char *URL, const char *postData, bool force )
{
	PostURL( URL, postData, force );
}

void HTML::PostURL( const char *URL, const char *pchPostData, bool force )
{
	if ( m_Serializer->BrowserGetIndex() < 0 )
	{
		m_sPendingURLLoad = URL;
		m_sPendingPostData = pchPostData;
	}
	else if ( pchPostData && *pchPostData )
		m_Serializer->PostURL( URL, pchPostData );
	else
		m_Serializer->PostURL( URL, NULL );
}

bool HTML::StopLoading()
{
	m_Serializer->StopLoad();
	return true;
}

bool HTML::Refresh()
{
	m_Serializer->Reload();
	return true;
}

void HTML::GoBack()
{
	m_Serializer->GoBack();
}

void HTML::GoForward()
{
	m_Serializer->GoForward();
}

bool HTML::BCanGoBack()
{
	return m_bCanGoBack;
}

bool HTML::BCanGoFoward()
{
	return m_bCanGoForward;
}

void HTML::OnSizeChanged( int wide, int tall )
{
	Panel::OnSizeChanged( wide, tall );
	UpdateSizeAndScrollBars();
	UpdateCachedHTMLValues();
}

void HTML::RunJavascript( const char *pchScript )
{
	m_Serializer->RunJavaScript( pchScript );
}

int ConvertMouseCodeToCEFCode( MouseCode code )
{
	switch ( code )
	{
	case MOUSE_LEFT:
		return 0;
	case MOUSE_RIGHT:
		return 2;
	case MOUSE_MIDDLE:
		return 1;
	default:
		return 0;
	}
}

void HTML::OnMousePressed( MouseCode code )
{
	m_sDragURL = NULL;
	if ( code == MOUSE_4 )
	{
		PostActionSignal( new KeyValues( "HTMLBackRequested" ) );
		return;
	}
	if ( code == MOUSE_5 )
	{
		PostActionSignal( new KeyValues( "HTMLForwardRequested" ) );
		return;
	}
	if ( code == MOUSE_RIGHT && m_bContextMenuEnabled )
	{
		GetLinkAtPosition( m_iMouseX, m_iMouseY );
		Menu::PlaceContextMenu( this, m_pContextMenu );
		return;
	}
	RequestFocus( 0 );
	if ( code != MOUSE_RIGHT )
	{
		m_Serializer->MouseDown( ConvertMouseCodeToCEFCode( code ) );
	}
	if ( code == MOUSE_LEFT )
	{
		input()->GetCursorPos( m_iDragStartX, m_iDragStartY );
		int htmlx, htmly;
		ipanel()->GetAbsPos( GetVPanel(), htmlx, htmly );
		GetLinkAtPosition( m_iDragStartX - htmlx, m_iDragStartY - htmly );
		m_bRequestingDragURL = true;
		if ( m_sDragURL.IsValid() )
			input()->SetMouseCapture( GetVPanel() );
	}
}

void HTML::OnMouseReleased( MouseCode code )
{
	if ( code == MOUSE_LEFT )
	{
		input()->SetMouseCapture( 0 );
		input()->SetCursorOveride( 0 );
		if ( m_sDragURL.IsValid() && input()->GetMouseOver() != GetVPanel() && input()->GetMouseOver() )
		{
			KeyValues *pkv = new KeyValues( "DragDrop" );
			if ( ipanel()->RequestInfo( input()->GetMouseOver(), pkv )
				&& pkv->GetPtr( "AcceptPanel", NULL ) )
			{
				VPANEL vpanel = (VPANEL)pkv->GetPtr( "AcceptPanel", NULL );
				ivgui()->PostMessage( vpanel, new KeyValues( "DragDrop", "text", m_sDragURL.Get() ), GetVPanel(), 0.0f );
			}
			pkv->deleteThis();
		}
		m_sDragURL = NULL;
	}
	m_Serializer->MouseUp( ConvertMouseCodeToCEFCode( code ) );
}

void HTML::OnCursorMoved( int x, int y )
{
	if ( input()->GetMouseOver() == GetVPanel() )
	{
		m_iMouseX = x;
		m_iMouseY = y;
		m_Serializer->MouseMove( x, y );
	}
	else
	{
		if ( !m_sDragURL.IsValid() )
			return;
		if ( !input()->GetMouseOver() )
		{
			m_sDragURL = NULL;
			return;
		}
	}
	if ( m_sDragURL.IsValid() && !input()->GetCursorOveride() )
	{
		int gx, gy;
		input()->GetCursorPos( gx, gy );
	}
}

void HTML::OnMouseDoublePressed( MouseCode code )
{
	m_Serializer->MouseDoubleClick( ConvertMouseCodeToCEFCode( code ) );
}

void HTML::OnKeyTyped( wchar_t unichar )
{
	m_Serializer->KeyChar( unichar );
}

void HTML::ShowFindDialog()
{
	IScheme *pClientScheme = scheme()->GetIScheme( scheme()->GetScheme( "ClientScheme" ) );
	if ( !pClientScheme ) return;
	m_pFindBar->SetVisible( true );
	m_pFindBar->RequestFocus( 0 );
	m_pFindBar->SetText( "" );
	m_pFindBar->HideCountLabel();
	m_pFindBar->SetHidden( false );

	int x = 0, y = 0, h = 0, w = 0;
	m_pFindBar->GetBounds( x, y, w, h );
	m_pFindBar->SetPos( x, -h );

	int iSearchInsetY = 0;
	const char *resourceString = pClientScheme->GetResourceString( "HTML.SearchInsetY" );
	if ( resourceString )
		iSearchInsetY = atoi( resourceString );

	float flAnimationTime = 0.0f;
	resourceString = pClientScheme->GetResourceString( "HTML.SearchAnimationTime" );
	if ( resourceString )
		flAnimationTime = atof( resourceString );
}

void HTML::HideFindDialog()
{
	IScheme *pClientScheme = scheme()->GetIScheme( scheme()->GetScheme( "ClientScheme" ) );
	if ( !pClientScheme ) return;
	int x = 0, y = 0, h = 0, w = 0;
	m_pFindBar->GetBounds( x, y, w, h );

	float flAnimationTime = 0.0f;
	const char *resourceString = pClientScheme->GetResourceString( "HTML.SearchAnimationTime" );
	if ( resourceString )
		flAnimationTime = atof( resourceString );

	m_pFindBar->SetHidden( true );
	StopFind();
}

bool HTML::FindDialogVisible()
{
	return m_pFindBar->IsVisible() && !m_pFindBar->BIsHidden();
}

int GetKeyModifiers()
{
	int nModifierCodes = 0;
	if ( input()->IsKeyDown( KEY_LCONTROL ) || input()->IsKeyDown( KEY_RCONTROL ) )
		nModifierCodes |= 2;
	if ( input()->IsKeyDown( KEY_LALT ) || input()->IsKeyDown( KEY_RALT ) )
		nModifierCodes |= 1;
	if ( input()->IsKeyDown( KEY_LSHIFT ) || input()->IsKeyDown( KEY_RSHIFT ) )
		nModifierCodes |= 4;
	return nModifierCodes;
}

void HTML::OnKeyCodeTyped( KeyCode code )
{
	switch ( code )
	{
	case KEY_PAGEUP:
	{
		int val = _vbar->GetValue();
		_vbar->SetValue( val - 200 );
		break;
	}
	case KEY_PAGEDOWN:
	{
		int val = _vbar->GetValue();
		_vbar->SetValue( val + 200 );
		break;
	}
	case KEY_F5:
		Refresh();
		break;
	case KEY_F:
		if ( input()->IsKeyDown( KEY_LCONTROL ) || input()->IsKeyDown( KEY_RCONTROL ) )
		{
			if ( FindDialogVisible() )
				HideFindDialog();
			else
				ShowFindDialog();
			break;
		}
		// Fall through to the find-dialog dismissal and parent keyboard handling.
	case KEY_ESCAPE:
		if ( FindDialogVisible() )
		{
			HideFindDialog();
			break;
		}
	case KEY_TAB:
		if ( input()->IsKeyDown( KEY_LCONTROL ) || input()->IsKeyDown( KEY_RCONTROL ) )
		{
			Panel::OnKeyTyped( code );
			return;
		}
		break;
	default:
		break;
	}

	m_Serializer->KeyDown( system()->KeyCode_VGUIToVirtualKey( code ), GetKeyModifiers() );
}

void HTML::OnKeyCodeReleased( KeyCode code )
{
	m_Serializer->KeyUp( system()->KeyCode_VGUIToVirtualKey( code ), GetKeyModifiers() );
}

void HTML::OnMouseWheeled( int delta )
{
	if ( _vbar && m_pComboBoxHost && !m_pComboBoxHost->IsVisible() )
	{
		int val = _vbar->GetValue();
		val -= delta * 100.0 / 3.0;
		_vbar->SetValue( val );
	}
	m_Serializer->MouseWheel( delta );
}

void HTML::AddCustomURLHandler( const char *customProtocolName, Panel *target )
{
	int index = m_CustomURLHandlers.AddToTail();
	m_CustomURLHandlers[index].hPanel = target;
	strncpy( m_CustomURLHandlers[index].url, customProtocolName, sizeof( m_CustomURLHandlers[index].url ) );
}

void HTML::BrowserResize()
{
	int w, h;
	GetSize( w, h );
	int right = 0;
	int bottom = 0;
	if ( m_iWideLastHTMLSize != w - m_iScrollBorderX - right || m_iTalLastHTMLSize != h - m_iScrollBorderY - bottom )
	{
		m_iWideLastHTMLSize = w - m_iScrollBorderX - right;
		m_iTalLastHTMLSize = h - m_iScrollBorderY - bottom;
		if ( m_iTalLastHTMLSize <= 0 )
		{
			SetTall( 64 );
			m_iTalLastHTMLSize = 64;
		}
		m_Serializer->BrowserSize( m_iWideLastHTMLSize, m_iTalLastHTMLSize );
		int scrollV = _vbar->GetValue();
		int scrollH = _hbar->GetValue();
		m_Serializer->SetHorizontalScroll( scrollH );
		m_Serializer->SetVerticalScroll( scrollV );
	}
}

void HTML::OnSliderMoved()
{
	if ( _hbar->IsVisible() )
	{
		int scrollX = _hbar->GetValue();
		m_Serializer->SetHorizontalScroll( scrollX );
	}
	if ( _vbar->IsVisible() )
	{
		int scrollY = _vbar->GetValue();
		m_Serializer->SetVerticalScroll( scrollY );
	}
	PostActionSignal( new KeyValues( "HTMLSliderMoved" ) );
}

bool HTML::IsScrolledToBottom()
{
	if ( _vbar->IsVisible() )
		return m_scrollVertical.m_nScroll >= m_scrollVertical.m_nMax;
	return true;
}

bool HTML::IsScrollbarVisible()
{
	return _vbar->IsVisible();
}

void HTML::SetScrollbarsEnabled( bool state )
{
	m_bScrollBarEnabled = state;
}

void HTML::SetContextMenuEnabled( bool state )
{
	m_bContextMenuEnabled = state;
}

void HTML::SetViewSourceEnabled( bool state )
{
	m_pContextMenu->SetItemVisible( m_nViewSourceAllowedIndex, state );
}

void HTML::NewWindowsOnly( bool state )
{
	m_bNewWindowsOnly = state;
}

void HTML::PostChildPaint()
{
	Panel::PostChildPaint();
}

void HTML::AddHeader( const char *pchHeader, const char *pchValue )
{
	m_Serializer->AddHeader( pchHeader, pchValue );
}

void HTML::OnSetFocus()
{
	Panel::OnSetFocus();
	m_Serializer->SetFocus( true );
}

void HTML::OnKillFocus()
{
	if ( input()->GetFocus() != m_pComboBoxHost->GetVPanel() )
		Panel::OnKillFocus();
	if ( !m_pContextMenu->HasFocus() && !m_pComboBoxHost->HasFocus() )
		m_Serializer->SetFocus( false );
}

void HTML::OnCommand( const char *pchCommand )
{
	if ( !strcasecmp( pchCommand, "back" ) )
		GoBack();
	else if ( !strcasecmp( pchCommand, "forward" ) )
		GoForward();
	else if ( !strcasecmp( pchCommand, "reload" ) )
		Refresh();
	else if ( !strcasecmp( pchCommand, "stop" ) )
		StopLoading();
	else if ( !strcasecmp( pchCommand, "viewsource" ) )
	{
	}
	else if ( !strcasecmp( pchCommand, "copy" ) )
	{
	}
	else if ( !strcasecmp( pchCommand, "paste" ) )
	{
	}
	else if ( !strcasecmp( pchCommand, "copyurl" ) )
	{
		system()->SetClipboardText( m_sCurrentURL.String(), strlen( m_sCurrentURL.String() ) );
	}
	else if ( !strcasecmp( pchCommand, "copylink" ) )
	{
		int x, y;
		m_pContextMenu->GetPos( x, y );
		int htmlx, htmly;
		ipanel()->GetAbsPos( GetVPanel(), htmlx, htmly );
		m_bRequestingCopyLink = true;
		GetLinkAtPosition( x - htmlx, y - htmly );
	}
	else
		Panel::OnCommand( pchCommand );
}

void HTML::OnFileSelected( const char *pchSelectedFile )
{
	// The supplied dialog type is opaque; the binary calls the Frame close slot.
	reinterpret_cast<Frame *>( m_hFileOpenDialog.operator->() )->Close();
}

void HTML::OnFileSelectionCancelled()
{
	reinterpret_cast<Frame *>( m_hFileOpenDialog.operator->() )->Close();
}

void HTML::Find( const char *pchSubStr )
{
	m_bInFind = false;
	if ( m_sLastSearchString == pchSubStr )
		m_bInFind = true;
	m_sLastSearchString = pchSubStr;
}

void HTML::FindPrevious()
{
}

void HTML::FindNext()
{
	Find( m_sLastSearchString.String() );
}

void HTML::StopFind()
{
	m_bInFind = false;
}

void HTML::OnEditNewLine( Panel *pPanel )
{
	OnTextChanged( pPanel );
}

void HTML::OnTextChanged( Panel *pPanel )
{
	char rgchText[2048];
	m_pFindBar->GetText( rgchText, sizeof( rgchText ) );
	Find( rgchText );
}

void HTMLComboBoxHost::OnMousePressed( MouseCode code )
{
	m_pParent->OnMousePressed( code );
}

void HTMLComboBoxHost::OnMouseReleased( MouseCode code )
{
	m_pParent->OnMouseReleased( code );
}

void HTMLComboBoxHost::OnCursorMoved( int x, int y )
{
	if ( input()->GetMouseOver() == GetVPanel() )
		m_pParent->m_Serializer->MouseMove( x, y );
}

void HTMLComboBoxHost::OnMouseDoublePressed( MouseCode code )
{
	m_pParent->OnMouseDoublePressed( code );
}

void HTMLComboBoxHost::OnKeyTyped( wchar_t unichar )
{
	m_pParent->OnKeyTyped( unichar );
}

void HTMLComboBoxHost::OnKeyCodeTyped( KeyCode code )
{
	m_pParent->OnKeyCodeTyped( code );
}

void HTMLComboBoxHost::OnKeyCodeReleased( KeyCode code )
{
	m_pParent->OnKeyCodeReleased( code );
}

void HTMLComboBoxHost::OnMouseWheeled( int delta )
{
	m_pParent->OnMouseWheeled( delta );
}

HTML::CHTMLFindBar::CHTMLFindBar( HTML *parent ) : EditablePanel( parent, "FindBar" )
{
	m_pParent = parent;
	m_bHidden = false;
	m_pFindBar = new TextEntry( this, "FindEntry" );
	m_pFindBar->Panel::AddActionSignalTarget( parent );
	m_pFindBar->SendNewLine( true );
	m_pFindCountLabel = new Label( this, "FindCount", "" );
	m_pFindCountLabel->Panel::SetVisible( false );
	LoadControlSettings( "resource/layout/htmlfindbar.layout", NULL );
}

void HTML::CHTMLFindBar::OnCommand( const char *pchCmd )
{
	if ( !strcasecmp( pchCmd, "close" ) )
		m_pParent->HideFindDialog();
	else if ( !strcasecmp( pchCmd, "previous" ) )
		m_pParent->FindPrevious();
	else if ( !strcasecmp( pchCmd, "next" ) )
		m_pParent->FindNext();
	else
		Panel::OnCommand( pchCmd );
}

void HTML::BrowserReady()
{
	if ( m_sPendingURLLoad.IsValid() )
	{
		PostURL( m_sPendingURLLoad.String(), m_sPendingPostData.String(), false );
		m_sPendingURLLoad = "";
	}
}

void HTML::BrowserNeedsPaint( int textureid, int wide, int tall, const unsigned char *rgba,
	int updatex, int updatey, int updatewide, int updatetall,
	int combobox_wide, int combobox_tall, const unsigned char *combobox_rgba )
{
	int tw = 0, tt = 0;
	if ( m_iHTMLTextureID )
	{
		tw = m_allocedTextureWidth;
		tt = m_allocedTextureHeight;
	}
	if ( !m_iHTMLTextureID || tw != wide || tt != tall )
	{
		if ( m_iHTMLTextureID )
			surface()->DeleteTextureByID( m_iHTMLTextureID );
		m_iHTMLTextureID = surface()->CreateNewTextureID( true );
		surface()->DrawSetTextureBGRA( m_iHTMLTextureID, rgba, wide, tall );
		m_allocedTextureWidth = wide;
		m_allocedTextureHeight = tall;
	}
	else
		surface()->DrawUpdateRegionTextureBGRA( m_iHTMLTextureID, updatex, updatey,
			rgba, updatewide, updatetall );

	if ( m_pComboBoxHost->IsVisible() )
	{
		if ( m_iComboBoxTextureID )
		{
			tw = m_allocedComboBoxWidth;
			tt = m_allocedComboBoxHeight;
		}
		if ( !m_iComboBoxTextureID || tw != combobox_wide || tt != combobox_tall )
		{
			if ( m_iComboBoxTextureID )
				surface()->DeleteTextureByID( m_iComboBoxTextureID );
			m_iComboBoxTextureID = surface()->CreateNewTextureID( true );
			surface()->DrawSetTextureBGRA( m_iComboBoxTextureID, combobox_rgba,
				combobox_wide, combobox_tall );
			m_allocedComboBoxWidth = combobox_wide;
			m_allocedComboBoxHeight = combobox_tall;
		}
		else
			surface()->DrawUpdateRegionTextureBGRA( m_iComboBoxTextureID, 0, 0,
				combobox_rgba, combobox_wide, combobox_tall );
	}
	Repaint();
	m_Serializer->NeedsPaintResponse( textureid );
}

bool HTML::OnStartRequest( const char *url, const char *target, const char *pchPostData, bool bIsRedirect )
{
	if ( !url || !strcasecmp( url, "about:blank" ) )
		return true;
	HideFindDialog();
	bool bURLHandled = false;
	for ( int i = 0; i < m_CustomURLHandlers.Count(); i++ )
	{
		if ( !strncasecmp( m_CustomURLHandlers[i].url, url, strlen( m_CustomURLHandlers[i].url ) ) )
		{
			Panel *targetPanel = m_CustomURLHandlers[i].hPanel;
			if ( targetPanel )
			{
				PostMessage( targetPanel, new KeyValues( "CustomURL", "url", m_CustomURLHandlers[i].url ), 0.0f );
			}
			bURLHandled = true;
		}
	}
	if ( bURLHandled )
		return false;
	if ( m_bNewWindowsOnly && bIsRedirect )
		return target && ( !strcasecmp( target, "_blank" ) || !strcasecmp( target, "_new" ) );
	if ( target && !*target )
	{
		m_sCurrentURL = url;
		KeyValues *pMessage = new KeyValues( "OnURLChanged" );
		pMessage->SetString( "url", url );
		pMessage->SetString( "postdata", pchPostData );
		pMessage->SetInt( "isredirect", bIsRedirect );
		PostActionSignal( pMessage );
	}
	return true;
}

void HTML::BrowserStartRequest( const char *url, const char *target, const char *postdata, bool isredirect )
{
	bool bRes = OnStartRequest( url, target, postdata, isredirect );
	m_Serializer->StartRequestResponse( bRes );
	UpdateCachedHTMLValues();
}

void HTML::BrowserURLChanged( const char *url, const char *postdata, bool isredirect )
{
	m_sCurrentURL = url;
	KeyValues *pMessage = new KeyValues( "OnURLChanged" );
	pMessage->SetString( "url", url );
	pMessage->SetString( "postdata", postdata );
	pMessage->SetInt( "isredirect", isredirect );
	PostActionSignal( pMessage );
	OnURLChanged( m_sCurrentURL.String(), postdata, isredirect );
}

void HTML::BrowserFinishedRequest( const char *url, const char *pagetitle )
{
	PostActionSignal( new KeyValues( "OnFinishRequest", "url", url ) );
	if ( pagetitle )
		PostActionSignal( new KeyValues( "PageTitleChange", "title", pagetitle ) );
	OnFinishRequest( url, pagetitle );
	UpdateCachedHTMLValues();
}

void HTML::BrowserShowPopup()
{
	m_pComboBoxHost->SetVisible( true );
}

void HTML::HidePopup()
{
	m_pComboBoxHost->SetVisible( false );
}

void HTML::BrowserHidePopup()
{
	HidePopup();
}

void HTML::BrowserSizePopup( int x, int y, int wide, int tall )
{
	int nAbsX, nAbsY;
	ipanel()->GetAbsPos( GetVPanel(), nAbsX, nAbsY );
	m_pComboBoxHost->SetBounds( x + 1 + nAbsX, y + nAbsY, wide, tall );
}

void HTML::BrowserPopupHTMLWindow( const char *url, int wide, int tall, int x, int y )
{
}

void HTML::BrowserSetHTMLTitle( const char *title )
{
	PostMessage( GetParent(), new KeyValues( "OnSetHTMLTitle", "title", title ), 0.0f );
	( this->*&HTML::OnSetHTMLTitle )( title );
}

void HTML::BrowserLoadingResource()
{
	UpdateCachedHTMLValues();
}

void HTML::BrowserStatusText( const char *text )
{
	PostActionSignal( new KeyValues( "OnSetStatusText", "status", text ) );
}

void HTML::BrowserSetCursor( int in_cursor )
{
	CursorCode cursor = dc_arrow;
	uint32 msgCursor = in_cursor;
	if ( msgCursor < dc_last )
		cursor = (CursorCode)msgCursor;
	SetCursor( cursor );
}

void HTML::BrowserFileLoadDialog()
{
}

void HTML::BrowserShowToolTip( const char *pchText )
{
}

void HTML::BrowserUpdateToolTip( const char *text )
{
}

void HTML::BrowserHideToolTip()
{
}

void HTML::BrowserClose()
{
	PostActionSignal( new KeyValues( "OnCloseWindow" ) );
}

void HTML::BrowserHorizontalScrollBarSizeResponse( int x, int y, int wide, int tall,
	int scroll, int scroll_max, float zoom )
{
	ScrollData_t scrollHorizontal;
	scrollHorizontal.m_nX = x;
	scrollHorizontal.m_nY = y;
	scrollHorizontal.m_nWide = wide;
	scrollHorizontal.m_nTall = tall;
	scrollHorizontal.m_nMax = scroll_max;
	scrollHorizontal.m_nScroll = scroll;
	scrollHorizontal.m_bVisible = m_scrollHorizontal.m_nTall > 0;
	scrollHorizontal.m_flZoom = zoom;
	if ( scrollHorizontal != m_scrollHorizontal )
	{
		m_scrollHorizontal = scrollHorizontal;
		UpdateSizeAndScrollBars();
	}
	else
		m_scrollHorizontal = scrollHorizontal;
}

void HTML::BrowserVerticalScrollBarSizeResponse( int x, int y, int wide, int tall,
	int scroll, int scroll_max, float zoom )
{
	ScrollData_t scrollVertical;
	scrollVertical.m_nX = x;
	scrollVertical.m_nY = y;
	scrollVertical.m_nWide = wide;
	scrollVertical.m_nTall = tall;
	scrollVertical.m_nMax = scroll_max;
	scrollVertical.m_nScroll = scroll;
	scrollVertical.m_bVisible = m_scrollVertical.m_nTall > 0;
	scrollVertical.m_flZoom = zoom;
	if ( scrollVertical != m_scrollVertical )
	{
		m_scrollVertical = scrollVertical;
		UpdateSizeAndScrollBars();
	}
	else
		m_scrollVertical = scrollVertical;
}

void HTML::BrowserGetZoomResponse( float flZoom )
{
	if ( flZoom == 0.0f ) flZoom = 100.0f;
	m_flZoom = flZoom / 100.0f;
}

void HTML::BrowserLinkAtPositionResponse( const char *url, int x, int y )
{
	m_LinkAtPos.m_sURL = url;
	m_LinkAtPos.m_nX = x;
	m_LinkAtPos.m_nY = y;
	m_pContextMenu->SetItemVisible( m_iCopyLinkMenuItemID, m_LinkAtPos.m_sURL.IsValid() );
	if ( m_bRequestingDragURL )
	{
		m_bRequestingDragURL = false;
		m_sDragURL = m_LinkAtPos.m_sURL;
		if ( m_sDragURL.IsValid() )
			input()->SetMouseCapture( GetVPanel() );
	}
	if ( m_bRequestingCopyLink )
	{
		m_bRequestingCopyLink = false;
		if ( m_LinkAtPos.m_sURL.IsValid() )
		{
			system()->SetClipboardText( m_LinkAtPos.m_sURL.String(), strlen( m_LinkAtPos.m_sURL.String() ) );
		}
		else
			system()->SetClipboardText( "", 1 );
	}
	OnLinkAtPosition( m_LinkAtPos.m_sURL.String() );
}

void HTML::BrowserJSAlert( const char *message )
{
	MessageBox *pDlg = new MessageBox( m_sCurrentURL.String(), message, this );
	pDlg->AddActionSignalTarget( this );
	pDlg->SetCommand( new KeyValues( "DismissJSDialog", "result", 0 ) );
	pDlg->DoModal( NULL );
}

void HTML::BrowserJSConfirm( const char *message )
{
	QueryBox *pDlg = new QueryBox( m_sCurrentURL.String(), message, this );
	pDlg->AddActionSignalTarget( this );
	pDlg->SetOKCommand( new KeyValues( "DismissJSDialog", "result", 1 ) );
	pDlg->SetCancelCommand( new KeyValues( "DismissJSDialog", "result", 0 ) );
	pDlg->DoModal( NULL );
}

void HTML::DismissJSDialog( int bResult )
{
	m_Serializer->JSDialogResponse( bResult );
}

void HTML::BrowserCanGoBackandForward( bool bgoback, bool bgoforward )
{
	m_bCanGoBack = bgoback;
	m_bCanGoForward = bgoforward;
}

void HTML::UpdateCachedHTMLValues()
{
	m_Serializer->RequestBrowserSizes();
}

void HTML::GetLinkAtPosition( int x, int y )
{
	m_Serializer->GetLinkAtPosition( x, y );
}







void HTML::UpdateSizeAndScrollBars()
{
	BrowserResize();
	int w, h;
	GetSize( w, h );
	CalcScrollBars( w, h );
	InvalidateLayout( false, false );
}


