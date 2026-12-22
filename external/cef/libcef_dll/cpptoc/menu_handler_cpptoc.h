#ifndef CEF_LIBCEF_DLL_CPPTOC_MENU_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_MENU_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_menu_handler.h"
#include "include/capi/cef_menu_handler_capi.h"

class CefMenuHandlerCppToC : public CefCppToC<CefMenuHandlerCppToC, CefMenuHandler, cef_menu_handler_t>
{
public:
	explicit CefMenuHandlerCppToC( CefMenuHandler *object );
	virtual ~CefMenuHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_MENU_HANDLER_CPPTOC_H
