#ifndef CEF_INCLUDE_CAPI_CEF_V8CONTEXT_HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_V8CONTEXT_HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_v8context_handler_t
{
	cef_base_t base;
	void (*on_context_created)( struct _cef_v8context_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, struct _cef_v8context_t *context );
	void (*on_context_released)( struct _cef_v8context_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, struct _cef_v8context_t *context );
} cef_v8context_handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_V8CONTEXT_HANDLER_CAPI_H
