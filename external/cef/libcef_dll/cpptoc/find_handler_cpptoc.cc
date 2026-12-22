#include "libcef_dll/cpptoc/find_handler_cpptoc.h"
#include "libcef_dll/ctocpp/browser_ctocpp.h"

void find_handler_on_find_result( struct _cef_find_handler_t *self, struct _cef_browser_t *browser, int identifier, int count, const struct _cef_rect_t *selectionRect, int activeMatchOrdinal, int finalUpdate )
{
	if ( !self )
		return;
	if ( !browser )
		return;
	if ( !selectionRect )
		return;

	CefRect selectionRectValue = selectionRect ? *selectionRect : cef_rect_t();

	CefFindHandlerCppToC::Get( self )->OnFindResult( CefBrowserCToCpp::Wrap( browser ), identifier, count, selectionRectValue, activeMatchOrdinal, finalUpdate != 0 );
}

CefFindHandlerCppToC::CefFindHandlerCppToC( CefFindHandler *object )
	: CefCppToC<CefFindHandlerCppToC, CefFindHandler, cef_find_handler_t>( object )
{
	GetStruct()->on_find_result = find_handler_on_find_result;
}
