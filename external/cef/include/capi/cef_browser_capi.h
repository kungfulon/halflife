#ifndef CEF_INCLUDE_CAPI_CEF_BROWSER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_BROWSER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_browser_t
{
	cef_base_t base;
	void (*parent_window_will_close)( struct _cef_browser_t *self );
	void (*close_browser)( struct _cef_browser_t *self );
	int (*can_go_back)( struct _cef_browser_t *self );
	void (*go_back)( struct _cef_browser_t *self );
	int (*can_go_forward)( struct _cef_browser_t *self );
	void (*go_forward)( struct _cef_browser_t *self );
	void (*reload)( struct _cef_browser_t *self );
	void (*reload_ignore_cache)( struct _cef_browser_t *self );
	void (*stop_load)( struct _cef_browser_t *self );
	void (*set_focus)( struct _cef_browser_t *self, int );
	GtkWidget *(*get_window_handle)( struct _cef_browser_t *self );
	GtkWidget *(*get_opener_window_handle)( struct _cef_browser_t *self );
	int (*is_popup)( struct _cef_browser_t *self );
	int (*has_document)( struct _cef_browser_t *self );
	struct _cef_client_t *(*get_client)( struct _cef_browser_t *self );
	struct _cef_frame_t *(*get_main_frame)( struct _cef_browser_t *self );
	struct _cef_frame_t *(*get_focused_frame)( struct _cef_browser_t *self );
	struct _cef_frame_t *(*get_frame)( struct _cef_browser_t *self, const cef_string_t * );
	void (*get_frame_names)( struct _cef_browser_t *self, cef_string_list_t );
	void (*find)( struct _cef_browser_t *self, int, const cef_string_t *, int, int, int );
	void (*stop_finding)( struct _cef_browser_t *self, int );
	double (*get_zoom_level)( struct _cef_browser_t *self );
	void (*set_zoom_level)( struct _cef_browser_t *self, double );
	void (*clear_history)( struct _cef_browser_t *self );
	void (*show_dev_tools)( struct _cef_browser_t *self );
	void (*close_dev_tools)( struct _cef_browser_t *self );
	int (*is_window_rendering_disabled)( struct _cef_browser_t *self );
	int (*get_size)( struct _cef_browser_t *self, cef_paint_element_type_t, int *, int * );
	void (*set_size)( struct _cef_browser_t *self, cef_paint_element_type_t, int, int );
	int (*is_popup_visible)( struct _cef_browser_t *self );
	void (*hide_popup)( struct _cef_browser_t *self );
	void (*invalidate)( struct _cef_browser_t *self, const cef_rect_t * );
	int (*get_image)( struct _cef_browser_t *self, cef_paint_element_type_t, int, int, void * );
	void (*send_key_event)( struct _cef_browser_t *self, cef_key_type_t, int, int, int, int );
	void (*send_mouse_click_event)( struct _cef_browser_t *self, int, int, cef_mouse_button_type_t, int, int );
	void (*send_mouse_move_event)( struct _cef_browser_t *self, int, int, int );
	void (*send_mouse_wheel_event)( struct _cef_browser_t *self, int, int, int );
	void (*send_focus_event)( struct _cef_browser_t *self, int );
	void (*send_capture_lost_event)( struct _cef_browser_t *self );
	void (*paint)( struct _cef_browser_t *self );
	int (*is_visually_non_empty)( struct _cef_browser_t *self );
	void (*set_show_scroll_bars)( struct _cef_browser_t *self, int );
	void (*horizontal_scroll_bar_size)( struct _cef_browser_t *self, int *, int *, int *, int * );
	void (*vertical_scroll_bar_size)( struct _cef_browser_t *self, int *, int *, int *, int * );
	int (*horizontal_scroll)( struct _cef_browser_t *self );
	int (*vertical_scroll)( struct _cef_browser_t *self );
	int (*horizontal_scroll_max)( struct _cef_browser_t *self );
	int (*vertical_scroll_max)( struct _cef_browser_t *self );
	int (*is_horizontal_scroll_bar_visible)( struct _cef_browser_t *self );
	int (*is_veritcal_scroll_bar_visible)( struct _cef_browser_t *self );
	void (*set_horizontal_scroll)( struct _cef_browser_t *self, int );
	void (*set_vertical_scroll)( struct _cef_browser_t *self, int );
	void (*set_user_agent)( struct _cef_browser_t *self, const cef_string_t * );
	cef_string_userfree_utf8_t (*get_link_at_position)( struct _cef_browser_t *self, int, int, int &, int & );
	float (*scale_page_to_fit_element_at)( struct _cef_browser_t *self, int, int, cef_rect_t *, cef_rect_t * );
	float (*scale_page_to_focused_element)( struct _cef_browser_t *self, int, int, cef_rect_t *, cef_rect_t * );
	float (*set_page_scale_factor)( struct _cef_browser_t *self, float, float, float );
	void (*exit_full_screen)( struct _cef_browser_t *self );
	float (*page_scale_factor)( struct _cef_browser_t *self );
} cef_browser_t;

extern "C"
{
int cef_browser_create( _cef_window_info_t *, struct _cef_client_t *, const cef_string_t *, const cef_browser_settings_t * );
cef_browser_t *cef_browser_create_sync( _cef_window_info_t *, struct _cef_client_t *, const cef_string_t *, const cef_browser_settings_t * );
}

#endif // CEF_INCLUDE_CAPI_CEF_BROWSER_CAPI_H
