#ifndef CEF_LIBCEF_DLL_CPPTOC_DISPLAY_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_DISPLAY_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_display_handler.h"
#include "include/capi/cef_display_handler_capi.h"

class CefDisplayHandlerCppToC : public CefCppToC<CefDisplayHandlerCppToC, CefDisplayHandler, cef_display_handler_t>
{
public:
	explicit CefDisplayHandlerCppToC( CefDisplayHandler *object );
	virtual ~CefDisplayHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_DISPLAY_HANDLER_CPPTOC_H
