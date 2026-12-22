#include "libcef_dll/cpptoc/keyboard_handler_cpptoc.h"
#include "libcef_dll/ctocpp/browser_ctocpp.h"

int keyboard_handler_on_key_event( struct _cef_keyboard_handler_t *self, struct _cef_browser_t *browser, cef_handler_keyevent_type_t type, int code, int modifiers, int isSystemKey, int isAfterJavaScript )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;

	bool result = CefKeyboardHandlerCppToC::Get( self )->OnKeyEvent( CefBrowserCToCpp::Wrap( browser ), type, code, modifiers, isSystemKey != 0, isAfterJavaScript != 0 );
	return result ? 1 : 0;
}

CefKeyboardHandlerCppToC::CefKeyboardHandlerCppToC( CefKeyboardHandler *object )
	: CefCppToC<CefKeyboardHandlerCppToC, CefKeyboardHandler, cef_keyboard_handler_t>( object )
{
	GetStruct()->on_key_event = keyboard_handler_on_key_event;
}
