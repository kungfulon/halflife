#ifndef CEF_INCLUDE_CAPI_CEF_DISPLAY_HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_DISPLAY_HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_display_handler_t
{
	cef_base_t base;
	void (*on_nav_state_change)( struct _cef_display_handler_t *self, struct _cef_browser_t *browser, int canGoBack, int canGoForward );
	void (*on_address_change)( struct _cef_display_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, const cef_string_t *url );
	void (*on_contents_size_change)( struct _cef_display_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, int width, int height );
	void (*on_title_change)( struct _cef_display_handler_t *self, struct _cef_browser_t *browser, const cef_string_t *title );
	int (*on_tooltip)( struct _cef_display_handler_t *self, struct _cef_browser_t *browser, cef_string_t *text );
	void (*on_status_message)( struct _cef_display_handler_t *self, struct _cef_browser_t *browser, const cef_string_t *value, cef_handler_statustype_t type );
	int (*on_console_message)( struct _cef_display_handler_t *self, struct _cef_browser_t *browser, const cef_string_t *message, const cef_string_t *source, int line );
} cef_display_handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_DISPLAY_HANDLER_CAPI_H
