#ifndef CEF_LIBCEF_DLL_CPPTOC_REQUEST_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_REQUEST_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_request_handler.h"
#include "include/capi/cef_request_handler_capi.h"

class CefRequestHandlerCppToC : public CefCppToC<CefRequestHandlerCppToC, CefRequestHandler, cef_request_handler_t>
{
public:
	explicit CefRequestHandlerCppToC( CefRequestHandler *object );
	virtual ~CefRequestHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_REQUEST_HANDLER_CPPTOC_H
