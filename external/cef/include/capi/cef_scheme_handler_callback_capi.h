#ifndef CEF_INCLUDE_CAPI_CEF_SCHEME_HANDLER_CALLBACK_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_SCHEME_HANDLER_CALLBACK_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_scheme_handler_callback_t
{
	cef_base_t base;
	void (*headers_available)( struct _cef_scheme_handler_callback_t *self );
	void (*bytes_available)( struct _cef_scheme_handler_callback_t *self );
	void (*cancel)( struct _cef_scheme_handler_callback_t *self );
} cef_scheme_handler_callback_t;

#endif // CEF_INCLUDE_CAPI_CEF_SCHEME_HANDLER_CALLBACK_CAPI_H
