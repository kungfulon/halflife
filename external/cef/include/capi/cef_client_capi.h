#ifndef CEF_INCLUDE_CAPI_CEF_CLIENT_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_CLIENT_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_client_t
{
	cef_base_t base;
	struct _cef_life_span_handler_t *(*get_life_span_handler)( struct _cef_client_t *self );
	struct _cef_load_handler_t *(*get_load_handler)( struct _cef_client_t *self );
	struct _cef_request_handler_t *(*get_request_handler)( struct _cef_client_t *self );
	struct _cef_display_handler_t *(*get_display_handler)( struct _cef_client_t *self );
	struct _cef_focus_handler_t *(*get_focus_handler)( struct _cef_client_t *self );
	struct _cef_keyboard_handler_t *(*get_keyboard_handler)( struct _cef_client_t *self );
	struct _cef_menu_handler_t *(*get_menu_handler)( struct _cef_client_t *self );
	struct _cef_permission_handler_t *(*get_permission_handler)( struct _cef_client_t *self );
	struct _cef_print_handler_t *(*get_print_handler)( struct _cef_client_t *self );
	struct _cef_find_handler_t *(*get_find_handler)( struct _cef_client_t *self );
	struct _cef_jsdialog_handler_t *(*get_jsdialog_handler)( struct _cef_client_t *self );
	struct _cef_v8context_handler_t *(*get_v8context_handler)( struct _cef_client_t *self );
	struct _cef_render_handler_t *(*get_render_handler)( struct _cef_client_t *self );
	struct _cef_drag_handler_t *(*get_drag_handler)( struct _cef_client_t *self );
} cef_client_t;

#endif // CEF_INCLUDE_CAPI_CEF_CLIENT_CAPI_H
