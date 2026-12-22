#include "libcef_dll/cpptoc/app_cpptoc.h"
#include "libcef_dll/cpptoc/proxy_handler_cpptoc.h"

cef_proxy_handler_t *app_get_proxy_handler( cef_app_t *self )
{
	if ( !self )
		return NULL;

	CefRefPtr<CefProxyHandler> result = CefAppCppToC::Get( self )->GetProxyHandler();
	return CefProxyHandlerCppToC::Wrap( result );
}

CefAppCppToC::CefAppCppToC( CefApp *app )
	: CefCppToC<CefAppCppToC, CefApp, cef_app_t>( app )
{
	GetStruct()->get_proxy_handler = app_get_proxy_handler;
}
