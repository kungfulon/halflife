#include "libcef_dll/cpptoc/render_handler_cpptoc.h"
#include "libcef_dll/ctocpp/browser_ctocpp.h"

int render_handler_get_view_rect( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, struct _cef_rect_t *rect )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !rect )
		return 0;

	CefRect rectValue = rect ? *rect : cef_rect_t();

	bool handled = CefRenderHandlerCppToC::Get( self )->GetViewRect( CefBrowserCToCpp::Wrap( browser ), rectValue );
	*rect = rectValue;
	return handled ? 1 : 0;
}

int render_handler_get_screen_rect( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, struct _cef_rect_t *rect )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !rect )
		return 0;

	CefRect rectValue = rect ? *rect : cef_rect_t();

	bool handled = CefRenderHandlerCppToC::Get( self )->GetScreenRect( CefBrowserCToCpp::Wrap( browser ), rectValue );
	*rect = rectValue;
	return handled ? 1 : 0;
}

int render_handler_get_screen_point( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, int viewX, int viewY, int *screenX, int *screenY )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !screenX )
		return 0;
	if ( !screenY )
		return 0;

	int screenXValue = 0;
	if ( screenX )
		screenXValue = *screenX;
	int screenYValue = 0;
	if ( screenY )
		screenYValue = *screenY;

	bool handled = CefRenderHandlerCppToC::Get( self )->GetScreenPoint( CefBrowserCToCpp::Wrap( browser ), viewX, viewY, screenXValue, screenYValue );
	if ( screenX )
		*screenX = screenXValue;
	if ( screenY )
		*screenY = screenYValue;
	return handled ? 1 : 0;
}

void render_handler_on_popup_show( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, int show )
{
	if ( !self )
		return;
	if ( !browser )
		return;

	CefRenderHandlerCppToC::Get( self )->OnPopupShow( CefBrowserCToCpp::Wrap( browser ), show != 0 );
}

void render_handler_on_popup_size( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, const struct _cef_rect_t *rect )
{
	if ( !self )
		return;
	if ( !browser )
		return;
	if ( !rect )
		return;

	CefRect rectValue = rect ? *rect : cef_rect_t();

	CefRenderHandlerCppToC::Get( self )->OnPopupSize( CefBrowserCToCpp::Wrap( browser ), rectValue );
}

void render_handler_on_paint( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, cef_paint_element_type_t type, size_t dirtyRectsCount, const struct _cef_rect_t *dirtyRects, const void *buffer )
{
	if ( !self )
		return;
	if ( !browser )
		return;
	if ( dirtyRectsCount && !dirtyRects )
		return;
	if ( !buffer )
		return;

	CefRenderHandler::RectList dirtyRectsValue;
	if ( dirtyRectsCount > 0 )
	{
		for ( size_t i = 0; i < dirtyRectsCount; ++i )
			dirtyRectsValue.push_back( CefRect( dirtyRects[i] ) );
	}

	CefRenderHandlerCppToC::Get( self )->OnPaint( CefBrowserCToCpp::Wrap( browser ), type, dirtyRectsValue, buffer );
}

void render_handler_on_cursor_change( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, void *cursor )
{
	if ( !self )
		return;
	if ( !browser )
		return;

	CefRenderHandlerCppToC::Get( self )->OnCursorChange( CefBrowserCToCpp::Wrap( browser ), cursor );
}

int render_handler_on_set_cursor( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, cef_handler_cursortype_t type, const void *pchIconData, int iWide, int iTall, int xHotSpot, int yHotSpot )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;

	bool handled = CefRenderHandlerCppToC::Get( self )->OnSetCursor( CefBrowserCToCpp::Wrap( browser ), type, pchIconData, iWide, iTall, xHotSpot, yHotSpot );
	return handled ? 1 : 0;
}

int render_handler_on_file_open_dialog( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, int bMultiSelect, const cef_string_t *default_title, const cef_string_t *default_file, void *pCallback )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;

	bool handled = CefRenderHandlerCppToC::Get( self )->OnFileOpenDialog( CefBrowserCToCpp::Wrap( browser ), bMultiSelect > 0, CefString( default_title ), CefString( default_file ), static_cast<cef_web_file_chooser_callback *>( pCallback ) );
	return handled ? 1 : 0;
}

int render_handler_on_enter_full_screen( struct _cef_render_handler_t *self, struct _cef_browser_t *browser )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;

	bool handled = CefRenderHandlerCppToC::Get( self )->OnEnterFullScreen( CefBrowserCToCpp::Wrap( browser ) );
	return handled ? 1 : 0;
}

int render_handler_on_exit_full_screen( struct _cef_render_handler_t *self, struct _cef_browser_t *browser )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;

	bool handled = CefRenderHandlerCppToC::Get( self )->OnExitFullScreen( CefBrowserCToCpp::Wrap( browser ) );
	return handled ? 1 : 0;
}

CefRenderHandlerCppToC::CefRenderHandlerCppToC( CefRenderHandler *object )
	: CefCppToC<CefRenderHandlerCppToC, CefRenderHandler, cef_render_handler_t>( object )
{
	GetStruct()->get_view_rect = render_handler_get_view_rect;
	GetStruct()->get_screen_rect = render_handler_get_screen_rect;
	GetStruct()->get_screen_point = render_handler_get_screen_point;
	GetStruct()->on_popup_show = render_handler_on_popup_show;
	GetStruct()->on_popup_size = render_handler_on_popup_size;
	GetStruct()->on_paint = render_handler_on_paint;
	GetStruct()->on_cursor_change = render_handler_on_cursor_change;
	GetStruct()->on_set_cursor = render_handler_on_set_cursor;
	GetStruct()->on_file_open_dialog = render_handler_on_file_open_dialog;
	GetStruct()->on_enter_full_screen = render_handler_on_enter_full_screen;
	GetStruct()->on_exit_full_screen = render_handler_on_exit_full_screen;
}
