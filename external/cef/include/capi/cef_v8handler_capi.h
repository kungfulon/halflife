#ifndef CEF_INCLUDE_CAPI_CEF_V8HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_V8HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_v8handler_t
{
	cef_base_t base;
	int (*execute)( struct _cef_v8handler_t *self, const cef_string_t *name, struct _cef_v8value_t *object, size_t argumentsCount, struct _cef_v8value_t * const *arguments, struct _cef_v8value_t **retval, cef_string_t *exception );
} cef_v8handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_V8HANDLER_CAPI_H
