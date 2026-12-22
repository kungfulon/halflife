#include "libcef_dll/cpptoc/proxy_handler_cpptoc.h"

void proxy_handler_get_proxy_for_url( struct _cef_proxy_handler_t *self, const cef_string_t *url, struct _cef_proxy_info_t *proxy )
{
	if ( !self )
		return;
	if ( !url )
		return;
	if ( !proxy )
		return;

	CefProxyInfo proxyValue;
	if ( proxy )
		proxyValue.AttachTo( *proxy );

	CefProxyHandlerCppToC::Get( self )->GetProxyForUrl( CefString( url ), proxyValue );
	if ( proxy )
		proxyValue.DetachTo( *proxy );
}

CefProxyHandlerCppToC::CefProxyHandlerCppToC( CefProxyHandler *object )
	: CefCppToC<CefProxyHandlerCppToC, CefProxyHandler, cef_proxy_handler_t>( object )
{
	GetStruct()->get_proxy_for_url = proxy_handler_get_proxy_for_url;
}
