#ifndef CEF_LIBCEF_DLL_CPPTOC_PROXY_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_PROXY_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_app.h"
#include "include/capi/cef_app_capi.h"

class CefProxyHandlerCppToC : public CefCppToC<CefProxyHandlerCppToC, CefProxyHandler, cef_proxy_handler_t>
{
public:
	explicit CefProxyHandlerCppToC( CefProxyHandler *handler );
	virtual ~CefProxyHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_PROXY_HANDLER_CPPTOC_H
