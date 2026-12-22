#ifndef CEF_INCLUDE_CEF_KEYBOARD_HANDLER_H
#define CEF_INCLUDE_CEF_KEYBOARD_HANDLER_H

#include "include/cef_base.h"

class CefKeyboardHandler : public virtual CefBase
{
public:
	virtual bool OnKeyEvent( CefRefPtr<CefBrowser>, cef_handler_keyevent_type_t, int, int, bool, bool ) = 0;
};

#endif // CEF_INCLUDE_CEF_KEYBOARD_HANDLER_H
