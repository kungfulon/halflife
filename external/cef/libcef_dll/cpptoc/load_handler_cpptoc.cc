#include "libcef_dll/cpptoc/load_handler_cpptoc.h"
#include "libcef_dll/ctocpp/browser_ctocpp.h"
#include "libcef_dll/ctocpp/frame_ctocpp.h"
#include "libcef_dll/ctocpp/request_ctocpp.h"

void load_handler_on_load_start( struct _cef_load_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, int bIsNewNavigation )
{
	if ( !self )
		return;
	if ( !browser )
		return;
	if ( !frame )
		return;

	CefLoadHandlerCppToC::Get( self )->OnLoadStart( CefBrowserCToCpp::Wrap( browser ), CefFrameCToCpp::Wrap( frame ), bIsNewNavigation != 0 );
}

void load_handler_on_load_end( struct _cef_load_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, int httpStatusCode, struct _cef_request_t *req )
{
	if ( !self )
		return;
	if ( !browser )
		return;
	if ( !frame )
		return;
	if ( !req )
		return;

	CefLoadHandlerCppToC::Get( self )->OnLoadEnd( CefBrowserCToCpp::Wrap( browser ), CefFrameCToCpp::Wrap( frame ), httpStatusCode, CefRequestCToCpp::Wrap( req ) );
}

int load_handler_on_load_error( struct _cef_load_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, cef_handler_errorcode_t errorCode, const cef_string_t *failedUrl, cef_string_t *errorText )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !frame )
		return 0;
	if ( !failedUrl )
		return 0;
	if ( !errorText )
		return 0;

	CefString errorTextValue( errorText );

	bool handled = CefLoadHandlerCppToC::Get( self )->OnLoadError( CefBrowserCToCpp::Wrap( browser ), CefFrameCToCpp::Wrap( frame ), errorCode, CefString( failedUrl ), errorTextValue );
	return handled ? 1 : 0;
}

CefLoadHandlerCppToC::CefLoadHandlerCppToC( CefLoadHandler *object )
	: CefCppToC<CefLoadHandlerCppToC, CefLoadHandler, cef_load_handler_t>( object )
{
	GetStruct()->on_load_start = load_handler_on_load_start;
	GetStruct()->on_load_end = load_handler_on_load_end;
	GetStruct()->on_load_error = load_handler_on_load_error;
}
