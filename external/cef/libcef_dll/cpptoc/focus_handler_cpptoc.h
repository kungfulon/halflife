#ifndef CEF_LIBCEF_DLL_CPPTOC_FOCUS_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_FOCUS_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_focus_handler.h"
#include "include/capi/cef_focus_handler_capi.h"

class CefFocusHandlerCppToC : public CefCppToC<CefFocusHandlerCppToC, CefFocusHandler, cef_focus_handler_t>
{
public:
	explicit CefFocusHandlerCppToC( CefFocusHandler *object );
	virtual ~CefFocusHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_FOCUS_HANDLER_CPPTOC_H
