#ifndef CEF_INCLUDE_CAPI_CEF_FIND_HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_FIND_HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_find_handler_t
{
	cef_base_t base;
	void (*on_find_result)( struct _cef_find_handler_t *self, struct _cef_browser_t *browser, int identifier, int count, const struct _cef_rect_t *selectionRect, int activeMatchOrdinal, int finalUpdate );
} cef_find_handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_FIND_HANDLER_CAPI_H
