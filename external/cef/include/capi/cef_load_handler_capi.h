#ifndef CEF_INCLUDE_CAPI_CEF_LOAD_HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_LOAD_HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_load_handler_t
{
	cef_base_t base;
	void (*on_load_start)( struct _cef_load_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, int bIsNewNavigation );
	void (*on_load_end)( struct _cef_load_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, int httpStatusCode, struct _cef_request_t *req );
	int (*on_load_error)( struct _cef_load_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, cef_handler_errorcode_t errorCode, const cef_string_t *failedUrl, cef_string_t *errorText );
} cef_load_handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_LOAD_HANDLER_CAPI_H
