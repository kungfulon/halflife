#ifndef CEF_LIBCEF_DLL_CPPTOC_V8CONTEXT_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_V8CONTEXT_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_v8context_handler.h"
#include "include/capi/cef_v8context_handler_capi.h"

class CefV8ContextHandlerCppToC : public CefCppToC<CefV8ContextHandlerCppToC, CefV8ContextHandler, cef_v8context_handler_t>
{
public:
	explicit CefV8ContextHandlerCppToC( CefV8ContextHandler *object );
	virtual ~CefV8ContextHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_V8CONTEXT_HANDLER_CPPTOC_H
