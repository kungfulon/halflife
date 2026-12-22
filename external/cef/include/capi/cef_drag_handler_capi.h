#ifndef CEF_INCLUDE_CAPI_CEF_DRAG_HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_DRAG_HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_drag_handler_t
{
	cef_base_t base;
	int (*on_drag_start)( struct _cef_drag_handler_t *self, struct _cef_browser_t *browser, struct _cef_drag_data_t *data, cef_drag_operations_mask_t mask );
	int (*on_drag_enter)( struct _cef_drag_handler_t *self, struct _cef_browser_t *browser, struct _cef_drag_data_t *data, cef_drag_operations_mask_t mask );
} cef_drag_handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_DRAG_HANDLER_CAPI_H
