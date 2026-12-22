#ifndef CEF_INCLUDE_CAPI_CEF_RENDER_HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_RENDER_HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_render_handler_t
{
	cef_base_t base;
	int (*get_view_rect)( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, struct _cef_rect_t *rect );
	int (*get_screen_rect)( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, struct _cef_rect_t *rect );
	int (*get_screen_point)( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, int viewX, int viewY, int *screenX, int *screenY );
	void (*on_popup_show)( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, int show );
	void (*on_popup_size)( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, const struct _cef_rect_t *rect );
	void (*on_paint)( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, cef_paint_element_type_t type, size_t dirtyRectsCount, const struct _cef_rect_t *dirtyRects, const void *buffer );
	void (*on_cursor_change)( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, void *cursor );
	int (*on_set_cursor)( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, cef_handler_cursortype_t type, const void *pchIconData, int iWide, int iTall, int xHotSpot, int yHotSpot );
	int (*on_file_open_dialog)( struct _cef_render_handler_t *self, struct _cef_browser_t *browser, int bMultiSelect, const cef_string_t *default_title, const cef_string_t *default_file, void *pCallback );
	int (*on_enter_full_screen)( struct _cef_render_handler_t *self, struct _cef_browser_t *browser );
	int (*on_exit_full_screen)( struct _cef_render_handler_t *self, struct _cef_browser_t *browser );
} cef_render_handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_RENDER_HANDLER_CAPI_H
