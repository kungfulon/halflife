#ifndef CEF_LIBCEF_DLL_CPPTOC_SCHEME_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_SCHEME_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_scheme.h"
#include "include/capi/cef_scheme_handler_capi.h"

class CefSchemeHandlerCppToC : public CefCppToC<CefSchemeHandlerCppToC, CefSchemeHandler, cef_scheme_handler_t>
{
public:
	explicit CefSchemeHandlerCppToC( CefSchemeHandler *object );
	virtual ~CefSchemeHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_SCHEME_HANDLER_CPPTOC_H
