#ifndef CEF_INCLUDE_CAPI_CEF_KEYBOARD_HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_KEYBOARD_HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_keyboard_handler_t
{
	cef_base_t base;
	int (*on_key_event)( struct _cef_keyboard_handler_t *self, struct _cef_browser_t *browser, cef_handler_keyevent_type_t type, int code, int modifiers, int isSystemKey, int isAfterJavaScript );
} cef_keyboard_handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_KEYBOARD_HANDLER_CAPI_H
