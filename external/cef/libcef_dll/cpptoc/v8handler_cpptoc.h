#ifndef CEF_LIBCEF_DLL_CPPTOC_V8HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_V8HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_v8.h"
#include "include/capi/cef_v8handler_capi.h"

class CefV8HandlerCppToC : public CefCppToC<CefV8HandlerCppToC, CefV8Handler, cef_v8handler_t>
{
public:
	explicit CefV8HandlerCppToC( CefV8Handler *object );
	virtual ~CefV8HandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_V8HANDLER_CPPTOC_H
