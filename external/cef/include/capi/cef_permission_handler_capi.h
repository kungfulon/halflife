#ifndef CEF_INCLUDE_CAPI_CEF_PERMISSION_HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_PERMISSION_HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_permission_handler_t
{
	cef_base_t base;
	int (*on_before_script_extension_load)( struct _cef_permission_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, const cef_string_t *extensionName );
} cef_permission_handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_PERMISSION_HANDLER_CAPI_H
