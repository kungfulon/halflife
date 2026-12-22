#ifndef CEF_INCLUDE_CAPI_CEF_STORAGE_VISITOR_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_STORAGE_VISITOR_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_storage_visitor_t
{
	cef_base_t base;
	int (*visit)( struct _cef_storage_visitor_t *self, cef_storage_type_t type, const cef_string_t *origin, const cef_string_t *key, const cef_string_t *value, int count, int total, int *deleteData );
} cef_storage_visitor_t;

#endif // CEF_INCLUDE_CAPI_CEF_STORAGE_VISITOR_CAPI_H
