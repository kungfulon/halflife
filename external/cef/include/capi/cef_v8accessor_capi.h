#ifndef CEF_INCLUDE_CAPI_CEF_V8ACCESSOR_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_V8ACCESSOR_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_v8accessor_t
{
	cef_base_t base;
	int (*get)( struct _cef_v8accessor_t *self, const cef_string_t *name, struct _cef_v8value_t *object, struct _cef_v8value_t **retval, cef_string_t *exception );
	int (*set)( struct _cef_v8accessor_t *self, const cef_string_t *name, struct _cef_v8value_t *object, struct _cef_v8value_t *value, cef_string_t *exception );
} cef_v8accessor_t;

#endif // CEF_INCLUDE_CAPI_CEF_V8ACCESSOR_CAPI_H
