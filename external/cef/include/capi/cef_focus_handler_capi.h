#ifndef CEF_INCLUDE_CAPI_CEF_FOCUS_HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_FOCUS_HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_focus_handler_t
{
	cef_base_t base;
	void (*on_take_focus)( struct _cef_focus_handler_t *self, struct _cef_browser_t *browser, int next );
	int (*on_set_focus)( struct _cef_focus_handler_t *self, struct _cef_browser_t *browser, cef_handler_focus_source_t source );
	void (*on_focused_node_changed)( struct _cef_focus_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, struct _cef_domnode_t *node );
} cef_focus_handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_FOCUS_HANDLER_CAPI_H
