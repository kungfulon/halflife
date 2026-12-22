#ifndef CEF_LIBCEF_DLL_CPPTOC_KEYBOARD_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_KEYBOARD_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_keyboard_handler.h"
#include "include/capi/cef_keyboard_handler_capi.h"

class CefKeyboardHandlerCppToC : public CefCppToC<CefKeyboardHandlerCppToC, CefKeyboardHandler, cef_keyboard_handler_t>
{
public:
	explicit CefKeyboardHandlerCppToC( CefKeyboardHandler *object );
	virtual ~CefKeyboardHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_KEYBOARD_HANDLER_CPPTOC_H
