#include "libcef_dll/cpptoc/drag_handler_cpptoc.h"
#include "libcef_dll/ctocpp/browser_ctocpp.h"
#include "libcef_dll/ctocpp/drag_data_ctocpp.h"

int drag_handler_on_drag_start( struct _cef_drag_handler_t *self, struct _cef_browser_t *browser, struct _cef_drag_data_t *data, cef_drag_operations_mask_t mask )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !data )
		return 0;

	bool result = CefDragHandlerCppToC::Get( self )->OnDragStart( CefBrowserCToCpp::Wrap( browser ), CefDragDataCToCpp::Wrap( data ), mask );
	return result ? 1 : 0;
}

int drag_handler_on_drag_enter( struct _cef_drag_handler_t *self, struct _cef_browser_t *browser, struct _cef_drag_data_t *data, cef_drag_operations_mask_t mask )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !data )
		return 0;

	bool result = CefDragHandlerCppToC::Get( self )->OnDragEnter( CefBrowserCToCpp::Wrap( browser ), CefDragDataCToCpp::Wrap( data ), mask );
	return result ? 1 : 0;
}

CefDragHandlerCppToC::CefDragHandlerCppToC( CefDragHandler *object )
	: CefCppToC<CefDragHandlerCppToC, CefDragHandler, cef_drag_handler_t>( object )
{
	GetStruct()->on_drag_start = drag_handler_on_drag_start;
	GetStruct()->on_drag_enter = drag_handler_on_drag_enter;
}
