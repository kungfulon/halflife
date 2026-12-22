#ifndef CEF_INCLUDE_CAPI_CEF_SCHEME_HANDLER_FACTORY_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_SCHEME_HANDLER_FACTORY_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_scheme_handler_factory_t
{
	cef_base_t base;
	struct _cef_scheme_handler_t *(*create)( struct _cef_scheme_handler_factory_t *self, struct _cef_browser_t *browser, const cef_string_t *schemeName, struct _cef_request_t *request );
} cef_scheme_handler_factory_t;

#endif // CEF_INCLUDE_CAPI_CEF_SCHEME_HANDLER_FACTORY_CAPI_H
