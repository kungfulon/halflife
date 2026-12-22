#ifndef CEF_INCLUDE_CAPI_CEF_V8CONTEXT_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_V8CONTEXT_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_v8context_t
{
	cef_base_t base;
	struct _cef_browser_t *(*get_browser)( struct _cef_v8context_t *self );
	struct _cef_frame_t *(*get_frame)( struct _cef_v8context_t *self );
	struct _cef_v8value_t *(*get_global)( struct _cef_v8context_t *self );
	int (*enter)( struct _cef_v8context_t *self );
	int (*exit)( struct _cef_v8context_t *self );
	int (*is_same)( struct _cef_v8context_t *self, struct _cef_v8context_t * );
} cef_v8context_t;

extern "C"
{
cef_v8context_t *cef_v8context_get_current_context();
cef_v8context_t *cef_v8context_get_entered_context();
int cef_v8context_in_context();
}

#endif // CEF_INCLUDE_CAPI_CEF_V8CONTEXT_CAPI_H
