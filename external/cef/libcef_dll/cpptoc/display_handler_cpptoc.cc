#include "libcef_dll/cpptoc/display_handler_cpptoc.h"
#include "libcef_dll/ctocpp/browser_ctocpp.h"
#include "libcef_dll/ctocpp/frame_ctocpp.h"

void display_handler_on_nav_state_change( struct _cef_display_handler_t *self, struct _cef_browser_t *browser, int canGoBack, int canGoForward )
{
	if ( !self )
		return;
	if ( !browser )
		return;

	CefDisplayHandlerCppToC::Get( self )->OnNavStateChange( CefBrowserCToCpp::Wrap( browser ), canGoBack != 0, canGoForward != 0 );
}

void display_handler_on_address_change( struct _cef_display_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, const cef_string_t *url )
{
	if ( !self )
		return;
	if ( !browser )
		return;
	if ( !frame )
		return;
	if ( !url )
		return;

	CefDisplayHandlerCppToC::Get( self )->OnAddressChange( CefBrowserCToCpp::Wrap( browser ), CefFrameCToCpp::Wrap( frame ), CefString( url ) );
}

void display_handler_on_contents_size_change( struct _cef_display_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, int width, int height )
{
	if ( !self )
		return;
	if ( !browser )
		return;
	if ( !frame )
		return;

	CefDisplayHandlerCppToC::Get( self )->OnContentsSizeChange( CefBrowserCToCpp::Wrap( browser ), CefFrameCToCpp::Wrap( frame ), width, height );
}

void display_handler_on_title_change( struct _cef_display_handler_t *self, struct _cef_browser_t *browser, const cef_string_t *title )
{
	if ( !self )
		return;
	if ( !browser )
		return;

	CefDisplayHandlerCppToC::Get( self )->OnTitleChange( CefBrowserCToCpp::Wrap( browser ), CefString( title ) );
}

int display_handler_on_tooltip( struct _cef_display_handler_t *self, struct _cef_browser_t *browser, cef_string_t *text )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;

	CefString textValue( text );

	bool handled = CefDisplayHandlerCppToC::Get( self )->OnTooltip( CefBrowserCToCpp::Wrap( browser ), textValue );
	return handled ? 1 : 0;
}

void display_handler_on_status_message( struct _cef_display_handler_t *self, struct _cef_browser_t *browser, const cef_string_t *value, cef_handler_statustype_t type )
{
	if ( !self )
		return;
	if ( !browser )
		return;

	CefDisplayHandlerCppToC::Get( self )->OnStatusMessage( CefBrowserCToCpp::Wrap( browser ), CefString( value ), type );
}

int display_handler_on_console_message( struct _cef_display_handler_t *self, struct _cef_browser_t *browser, const cef_string_t *message, const cef_string_t *source, int line )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;

	bool handled = CefDisplayHandlerCppToC::Get( self )->OnConsoleMessage( CefBrowserCToCpp::Wrap( browser ), CefString( message ), CefString( source ), line );
	return handled ? 1 : 0;
}

CefDisplayHandlerCppToC::CefDisplayHandlerCppToC( CefDisplayHandler *object )
	: CefCppToC<CefDisplayHandlerCppToC, CefDisplayHandler, cef_display_handler_t>( object )
{
	GetStruct()->on_nav_state_change = display_handler_on_nav_state_change;
	GetStruct()->on_address_change = display_handler_on_address_change;
	GetStruct()->on_contents_size_change = display_handler_on_contents_size_change;
	GetStruct()->on_title_change = display_handler_on_title_change;
	GetStruct()->on_tooltip = display_handler_on_tooltip;
	GetStruct()->on_status_message = display_handler_on_status_message;
	GetStruct()->on_console_message = display_handler_on_console_message;
}
