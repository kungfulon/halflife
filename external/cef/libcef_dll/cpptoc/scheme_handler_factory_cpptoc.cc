#include "libcef_dll/cpptoc/scheme_handler_factory_cpptoc.h"
#include "libcef_dll/ctocpp/browser_ctocpp.h"
#include "libcef_dll/ctocpp/request_ctocpp.h"
#include "libcef_dll/cpptoc/scheme_handler_cpptoc.h"

struct _cef_scheme_handler_t *scheme_handler_factory_create( struct _cef_scheme_handler_factory_t *self, struct _cef_browser_t *browser, const cef_string_t *schemeName, struct _cef_request_t *request )
{
	if ( !self )
		return NULL;
	if ( !browser )
		return NULL;
	if ( !schemeName )
		return NULL;
	if ( !request )
		return NULL;

	CefRefPtr<CefSchemeHandler> result = CefSchemeHandlerFactoryCppToC::Get( self )->Create( CefBrowserCToCpp::Wrap( browser ), CefString( schemeName ), CefRequestCToCpp::Wrap( request ) );
	return CefSchemeHandlerCppToC::Wrap( result );
}

CefSchemeHandlerFactoryCppToC::CefSchemeHandlerFactoryCppToC( CefSchemeHandlerFactory *object )
	: CefCppToC<CefSchemeHandlerFactoryCppToC, CefSchemeHandlerFactory, cef_scheme_handler_factory_t>( object )
{
	GetStruct()->create = scheme_handler_factory_create;
}
