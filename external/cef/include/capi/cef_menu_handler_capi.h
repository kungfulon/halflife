#ifndef CEF_INCLUDE_CAPI_CEF_MENU_HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_MENU_HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_menu_handler_t
{
	cef_base_t base;
	int (*on_before_menu)( struct _cef_menu_handler_t *self, struct _cef_browser_t *browser, const struct _cef_menu_info_t *menuInfo );
	void (*get_menu_label)( struct _cef_menu_handler_t *self, struct _cef_browser_t *browser, cef_menu_id_t menuId, cef_string_t *label );
	int (*on_menu_action)( struct _cef_menu_handler_t *self, struct _cef_browser_t *browser, cef_menu_id_t menuId );
} cef_menu_handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_MENU_HANDLER_CAPI_H
