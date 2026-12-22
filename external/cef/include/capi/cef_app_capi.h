#ifndef CEF_INCLUDE_CAPI_CEF_APP_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_APP_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_string.h"

struct _cef_proxy_info_t;
typedef struct _cef_proxy_handler_t
{
	cef_base_t base;
	void (*get_proxy_for_url)( struct _cef_proxy_handler_t *self, const cef_string_t *url, struct _cef_proxy_info_t *proxy );
} cef_proxy_handler_t;

typedef struct _cef_app_t
{
	cef_base_t base;
	cef_proxy_handler_t *(*get_proxy_handler)( struct _cef_app_t *self );
} cef_app_t;

#endif // CEF_INCLUDE_CAPI_CEF_APP_CAPI_H
