#include "libcef_dll/cpptoc/print_handler_cpptoc.h"
#include "libcef_dll/ctocpp/browser_ctocpp.h"
#include "libcef_dll/ctocpp/frame_ctocpp.h"

int print_handler_get_print_options( struct _cef_print_handler_t *self, struct _cef_browser_t *browser, struct _cef_print_options_t *printOptions )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !printOptions )
		return 0;

	CefPrintOptions printOptionsValue;
	printOptionsValue.AttachTo( *printOptions );

	bool handled = CefPrintHandlerCppToC::Get( self )->GetPrintOptions( CefBrowserCToCpp::Wrap( browser ), printOptionsValue );
	printOptionsValue.DetachTo( *printOptions );
	return handled ? 1 : 0;
}

int print_handler_get_print_header_footer( struct _cef_print_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, const struct _cef_print_info_t *printInfo, const cef_string_t *url, const cef_string_t *title, int currentPage, int maxPages, cef_string_t *topLeft, cef_string_t *topCenter, cef_string_t *topRight, cef_string_t *bottomLeft, cef_string_t *bottomCenter, cef_string_t *bottomRight )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !frame )
		return 0;
	if ( !printInfo )
		return 0;
	if ( !url )
		return 0;
	if ( !title )
		return 0;
	if ( !topLeft )
		return 0;
	if ( !topCenter )
		return 0;
	if ( !topRight )
		return 0;
	if ( !bottomLeft )
		return 0;
	if ( !bottomCenter )
		return 0;
	if ( !bottomRight )
		return 0;

	CefPrintInfo printInfoValue;
	printInfoValue.Set( *printInfo, false );

	CefString topLeftValue( topLeft );
	CefString topCenterValue( topCenter );
	CefString topRightValue( topRight );
	CefString bottomLeftValue( bottomLeft );
	CefString bottomCenterValue( bottomCenter );
	CefString bottomRightValue( bottomRight );

	bool handled = CefPrintHandlerCppToC::Get( self )->GetPrintHeaderFooter( CefBrowserCToCpp::Wrap( browser ), CefFrameCToCpp::Wrap( frame ), printInfoValue, CefString( url ), CefString( title ), currentPage, maxPages, topLeftValue, topCenterValue, topRightValue, bottomLeftValue, bottomCenterValue, bottomRightValue );
	return handled ? 1 : 0;
}

CefPrintHandlerCppToC::CefPrintHandlerCppToC( CefPrintHandler *object )
	: CefCppToC<CefPrintHandlerCppToC, CefPrintHandler, cef_print_handler_t>( object )
{
	GetStruct()->get_print_options = print_handler_get_print_options;
	GetStruct()->get_print_header_footer = print_handler_get_print_header_footer;
}
