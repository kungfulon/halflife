#ifndef CEF_INCLUDE_CAPI_CEF_LIFE_SPAN_HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_LIFE_SPAN_HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_life_span_handler_t
{
	cef_base_t base;
	int (*on_before_popup)( struct _cef_life_span_handler_t *self, struct _cef_browser_t *parentBrowser, const struct _cef_popup_features_t *popupFeatures, struct _cef_window_info_t *windowInfo, const cef_string_t *url, struct _cef_client_t **client, struct _cef_browser_settings_t *settings );
	void (*on_after_created)( struct _cef_life_span_handler_t *self, struct _cef_browser_t *browser );
	int (*run_modal)( struct _cef_life_span_handler_t *self, struct _cef_browser_t *browser );
	int (*do_close)( struct _cef_life_span_handler_t *self, struct _cef_browser_t *browser );
	void (*on_before_close)( struct _cef_life_span_handler_t *self, struct _cef_browser_t *browser );
	int (*on_new_tab)( struct _cef_life_span_handler_t *self, struct _cef_browser_t *parentBrowser, const struct _cef_popup_features_t *popupFeatures, struct _cef_window_info_t *windowInfo, const cef_string_t *url, int bForeground, struct _cef_client_t **client, struct _cef_browser_settings_t *settings );
} cef_life_span_handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_LIFE_SPAN_HANDLER_CAPI_H
