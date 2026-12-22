#ifndef CEF_INCLUDE_CAPI_CEF_PRINT_HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_PRINT_HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_print_handler_t
{
	cef_base_t base;
	int (*get_print_options)( struct _cef_print_handler_t *self, struct _cef_browser_t *browser, struct _cef_print_options_t *printOptions );
	int (*get_print_header_footer)( struct _cef_print_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, const struct _cef_print_info_t *printInfo, const cef_string_t *url, const cef_string_t *title, int currentPage, int maxPages, cef_string_t *topLeft, cef_string_t *topCenter, cef_string_t *topRight, cef_string_t *bottomLeft, cef_string_t *bottomCenter, cef_string_t *bottomRight );
} cef_print_handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_PRINT_HANDLER_CAPI_H
