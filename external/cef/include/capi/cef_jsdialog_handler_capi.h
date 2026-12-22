#ifndef CEF_INCLUDE_CAPI_CEF_JSDIALOG_HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_JSDIALOG_HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_jsdialog_handler_t
{
	cef_base_t base;
	int (*on_jsalert)( struct _cef_jsdialog_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, const cef_string_t *message );
	int (*on_jsconfirm)( struct _cef_jsdialog_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, const cef_string_t *message, int *retval );
	int (*on_jsprompt)( struct _cef_jsdialog_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, const cef_string_t *message, const cef_string_t *defaultValue, int *retval, cef_string_t *result );
} cef_jsdialog_handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_JSDIALOG_HANDLER_CAPI_H
