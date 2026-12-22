#include "libcef_dll/ctocpp/browser_ctocpp.h"
#include "libcef_dll/cpptoc/client_cpptoc.h"
#include "libcef_dll/ctocpp/frame_ctocpp.h"
#include "libcef_dll/transfer_util.h"

bool CefBrowser::CreateBrowser( CefWindowInfo &window, CefRefPtr<CefClient> client, const CefString &url, const CefBrowserSettings &settings )
{
	if ( !client.get() )
		return false;
	int result = cef_browser_create( &window, CefClientCppToC::Wrap( client ), url.GetStruct(), &settings );
	return result != 0;
}

float CefBrowserCToCpp::pageScaleFactor()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, page_scale_factor ) )
		return 0;
	return GetStruct()->page_scale_factor( GetStruct() );
}

void CefBrowserCToCpp::ExitFullScreen()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, exit_full_screen ) )
		return;
	GetStruct()->exit_full_screen( GetStruct() );
}

float CefBrowserCToCpp::setPageScaleFactor( float scale, float x, float y )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_page_scale_factor ) )
		return 0;
	return GetStruct()->set_page_scale_factor( GetStruct(), scale, x, y );
}

float CefBrowserCToCpp::scalePageToFocusedElement( int x, int y, CefRect &element, CefRect &bounds )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, scale_page_to_focused_element ) )
		return 0;
	return GetStruct()->scale_page_to_focused_element( GetStruct(), x, y, &element, &bounds );
}

float CefBrowserCToCpp::scalePageToFitElementAt( int x, int y, CefRect &element, CefRect &bounds )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, scale_page_to_fit_element_at ) )
		return 0;
	return GetStruct()->scale_page_to_fit_element_at( GetStruct(), x, y, &element, &bounds );
}

void CefBrowserCToCpp::SetVerticalScroll( int position )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_vertical_scroll ) )
		return;
	GetStruct()->set_vertical_scroll( GetStruct(), position );
}

void CefBrowserCToCpp::SetHorizontalScroll( int position )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_horizontal_scroll ) )
		return;
	GetStruct()->set_horizontal_scroll( GetStruct(), position );
}

bool CefBrowserCToCpp::IsVeritcalScrollBarVisible()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_veritcal_scroll_bar_visible ) )
		return false;
	return GetStruct()->is_veritcal_scroll_bar_visible( GetStruct() ) != 0;
}

bool CefBrowserCToCpp::IsHorizontalScrollBarVisible()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_horizontal_scroll_bar_visible ) )
		return false;
	return GetStruct()->is_horizontal_scroll_bar_visible( GetStruct() ) != 0;
}

int CefBrowserCToCpp::VerticalScrollMax()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, vertical_scroll_max ) )
		return 0;
	return GetStruct()->vertical_scroll_max( GetStruct() );
}

int CefBrowserCToCpp::HorizontalScrollMax()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, horizontal_scroll_max ) )
		return 0;
	return GetStruct()->horizontal_scroll_max( GetStruct() );
}

GtkWidget *CefBrowserCToCpp::GetWindowHandle()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_window_handle ) )
		return NULL;
	return s->get_window_handle( s );
}

GtkWidget *CefBrowserCToCpp::GetOpenerWindowHandle()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_opener_window_handle ) )
		return NULL;
	return s->get_opener_window_handle( s );
}

int CefBrowserCToCpp::VerticalScroll()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, vertical_scroll ) )
		return 0;
	return GetStruct()->vertical_scroll( GetStruct() );
}

int CefBrowserCToCpp::HorizontalScroll()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, horizontal_scroll ) )
		return 0;
	return GetStruct()->horizontal_scroll( GetStruct() );
}

CefRefPtr<CefClient> CefBrowserCToCpp::GetClient()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_client ) )
		return NULL;

	struct _cef_client_t *result = GetStruct()->get_client( GetStruct() );
	return CefClientCppToC::Unwrap( result );
}

CefRefPtr<CefFrame> CefBrowserCToCpp::GetMainFrame()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_main_frame ) )
		return NULL;

	struct _cef_frame_t *result = GetStruct()->get_main_frame( GetStruct() );
	return CefFrameCToCpp::Wrap( result );
}

CefRefPtr<CefFrame> CefBrowserCToCpp::GetFocusedFrame()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_focused_frame ) )
		return NULL;

	struct _cef_frame_t *result = GetStruct()->get_focused_frame( GetStruct() );
	return CefFrameCToCpp::Wrap( result );
}

CefRefPtr<CefFrame> CefBrowserCToCpp::GetFrame( const CefString &name )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_frame ) )
		return NULL;

	if ( name.empty() )
		return NULL;
	struct _cef_frame_t *result = GetStruct()->get_frame( GetStruct(), name.GetStruct() );
	return CefFrameCToCpp::Wrap( result );
}

void CefBrowserCToCpp::GetFrameNames( std::vector<CefString> &names )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_frame_names ) )
		return;

	cef_string_list_t list = cef_string_list_alloc();
	if ( list )
		transfer_string_list_contents( names, list );

	GetStruct()->get_frame_names( GetStruct(), list );

	if ( list )
	{
		names.clear();
		transfer_string_list_contents( list, names );
		cef_string_list_free( list );
	}
}

void CefBrowserCToCpp::Find( int identifier, const CefString &searchText, bool forward, bool matchCase, bool findNext )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, find ) )
		return;
	if ( searchText.empty() )
		return;
	GetStruct()->find( GetStruct(), identifier, searchText.GetStruct(), forward ? 1 : 0, matchCase ? 1 : 0, findNext ? 1 : 0 );
}

void CefBrowserCToCpp::VerticalScrollBarSize( int &x, int &y, int &width, int &height )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, vertical_scroll_bar_size ) )
		return;
	GetStruct()->vertical_scroll_bar_size( GetStruct(), &x, &y, &width, &height );
}

void CefBrowserCToCpp::HorizontalScrollBarSize( int &x, int &y, int &width, int &height )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, horizontal_scroll_bar_size ) )
		return;
	GetStruct()->horizontal_scroll_bar_size( GetStruct(), &x, &y, &width, &height );
}

void CefBrowserCToCpp::SetShowScrollBars( bool show )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_show_scroll_bars ) )
		return;
	GetStruct()->set_show_scroll_bars( GetStruct(), show ? 1 : 0 );
}

bool CefBrowserCToCpp::IsVisuallyNonEmpty()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_visually_non_empty ) )
		return false;
	return GetStruct()->is_visually_non_empty( GetStruct() ) != 0;
}

void CefBrowserCToCpp::Paint()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, paint ) )
		return;
	GetStruct()->paint( GetStruct() );
}

void CefBrowserCToCpp::SendCaptureLostEvent()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, send_capture_lost_event ) )
		return;
	GetStruct()->send_capture_lost_event( GetStruct() );
}

void CefBrowserCToCpp::SendFocusEvent( bool setFocus )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, send_focus_event ) )
		return;
	GetStruct()->send_focus_event( GetStruct(), setFocus ? 1 : 0 );
}

void CefBrowserCToCpp::SendMouseWheelEvent( int x, int y, int delta )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, send_mouse_wheel_event ) )
		return;
	GetStruct()->send_mouse_wheel_event( GetStruct(), x, y, delta );
}

void CefBrowserCToCpp::SendMouseMoveEvent( int x, int y, bool mouseLeave )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, send_mouse_move_event ) )
		return;
	GetStruct()->send_mouse_move_event( GetStruct(), x, y, mouseLeave ? 1 : 0 );
}

void CefBrowserCToCpp::SendMouseClickEvent( int x, int y, cef_mouse_button_type_t button, bool mouseUp, int clickCount )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, send_mouse_click_event ) )
		return;
	GetStruct()->send_mouse_click_event( GetStruct(), x, y, button, mouseUp ? 1 : 0, clickCount );
}

void CefBrowserCToCpp::SendKeyEvent( cef_key_type_t type, int key, int modifiers, bool sysChar, bool imeChar )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, send_key_event ) )
		return;
	GetStruct()->send_key_event( GetStruct(), type, key, modifiers, sysChar ? 1 : 0, imeChar ? 1 : 0 );
}

bool CefBrowserCToCpp::GetImage( cef_paint_element_type_t type, int width, int height, void *buffer )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_image ) )
		return false;
	if ( !buffer )
		return false;
	return GetStruct()->get_image( GetStruct(), type, width, height, buffer ) != 0;
}

void CefBrowserCToCpp::Invalidate( const CefRect &dirtyRect )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, invalidate ) )
		return;
	GetStruct()->invalidate( GetStruct(), &dirtyRect );
}

void CefBrowserCToCpp::HidePopup()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, hide_popup ) )
		return;
	GetStruct()->hide_popup( GetStruct() );
}

bool CefBrowserCToCpp::IsPopupVisible()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_popup_visible ) )
		return false;
	return GetStruct()->is_popup_visible( GetStruct() ) != 0;
}

void CefBrowserCToCpp::SetSize( cef_paint_element_type_t type, int width, int height )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_size ) )
		return;
	GetStruct()->set_size( GetStruct(), type, width, height );
}

bool CefBrowserCToCpp::GetSize( cef_paint_element_type_t type, int &width, int &height )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_size ) )
		return false;
	return GetStruct()->get_size( GetStruct(), type, &width, &height ) != 0;
}

bool CefBrowserCToCpp::IsWindowRenderingDisabled()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_window_rendering_disabled ) )
		return false;
	return GetStruct()->is_window_rendering_disabled( GetStruct() ) != 0;
}

void CefBrowserCToCpp::CloseDevTools()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, close_dev_tools ) )
		return;
	GetStruct()->close_dev_tools( GetStruct() );
}

void CefBrowserCToCpp::ShowDevTools()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, show_dev_tools ) )
		return;
	GetStruct()->show_dev_tools( GetStruct() );
}

void CefBrowserCToCpp::ClearHistory()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, clear_history ) )
		return;
	GetStruct()->clear_history( GetStruct() );
}

void CefBrowserCToCpp::SetZoomLevel( double level )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_zoom_level ) )
		return;
	GetStruct()->set_zoom_level( GetStruct(), level );
}

double CefBrowserCToCpp::GetZoomLevel()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_zoom_level ) )
		return 0;
	return GetStruct()->get_zoom_level( GetStruct() );
}

void CefBrowserCToCpp::StopFinding( bool clearSelection )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, stop_finding ) )
		return;
	GetStruct()->stop_finding( GetStruct(), clearSelection ? 1 : 0 );
}

bool CefBrowserCToCpp::HasDocument()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, has_document ) )
		return false;
	return GetStruct()->has_document( GetStruct() ) != 0;
}

bool CefBrowserCToCpp::IsPopup()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_popup ) )
		return false;
	return GetStruct()->is_popup( GetStruct() ) != 0;
}

void CefBrowserCToCpp::SetFocus( bool focus )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_focus ) )
		return;
	GetStruct()->set_focus( GetStruct(), focus ? 1 : 0 );
}

void CefBrowserCToCpp::StopLoad()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, stop_load ) )
		return;
	GetStruct()->stop_load( GetStruct() );
}

void CefBrowserCToCpp::ReloadIgnoreCache()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, reload_ignore_cache ) )
		return;
	GetStruct()->reload_ignore_cache( GetStruct() );
}

void CefBrowserCToCpp::Reload()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, reload ) )
		return;
	GetStruct()->reload( GetStruct() );
}

void CefBrowserCToCpp::GoForward()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, go_forward ) )
		return;
	GetStruct()->go_forward( GetStruct() );
}

bool CefBrowserCToCpp::CanGoForward()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, can_go_forward ) )
		return false;
	return GetStruct()->can_go_forward( GetStruct() ) != 0;
}

void CefBrowserCToCpp::SetUserAgent( const CefString &userAgent )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_user_agent ) )
		return;
	if ( userAgent.empty() )
		return;
	GetStruct()->set_user_agent( GetStruct(), userAgent.GetStruct() );
}

CefString CefBrowserCToCpp::GetLinkAtPosition( int x, int y, int &liveLink, int &input )
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_link_at_position ) )
		return CefString();

	const cef_string_t *result = GetStruct()->get_link_at_position( GetStruct(), x, y, liveLink, input );
	CefString text( result );
	return text;
}

void CefBrowserCToCpp::GoBack()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, go_back ) )
		return;
	GetStruct()->go_back( GetStruct() );
}

bool CefBrowserCToCpp::CanGoBack()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, can_go_back ) )
		return false;
	return GetStruct()->can_go_back( GetStruct() ) != 0;
}

void CefBrowserCToCpp::CloseBrowser()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, close_browser ) )
		return;
	GetStruct()->close_browser( GetStruct() );
}

void CefBrowserCToCpp::ParentWindowWillClose()
{
	cef_browser_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, parent_window_will_close ) )
		return;
	GetStruct()->parent_window_will_close( GetStruct() );
}

CefRefPtr<CefBrowser> CefBrowser::CreateBrowserSync( CefWindowInfo &window, CefRefPtr<CefClient> client, const CefString &url, const CefBrowserSettings &settings )
{
	if ( !client.get() )
		return NULL;
	cef_browser_t *result = cef_browser_create_sync( &window, CefClientCppToC::Wrap( client ), url.GetStruct(), &settings );
	return CefBrowserCToCpp::Wrap( result );
}
