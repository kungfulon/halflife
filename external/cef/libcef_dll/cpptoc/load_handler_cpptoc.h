#ifndef CEF_LIBCEF_DLL_CPPTOC_LOAD_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_LOAD_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_load_handler.h"
#include "include/capi/cef_load_handler_capi.h"

class CefLoadHandlerCppToC : public CefCppToC<CefLoadHandlerCppToC, CefLoadHandler, cef_load_handler_t>
{
public:
	explicit CefLoadHandlerCppToC( CefLoadHandler *object );
	virtual ~CefLoadHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_LOAD_HANDLER_CPPTOC_H
