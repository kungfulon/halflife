#ifndef CEF_INCLUDE_CAPI_CEF_BASE_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_BASE_CAPI_H

#include <stddef.h>
typedef struct _cef_base_t
{
	size_t size;
	int (*add_ref)( struct _cef_base_t *self );
	int (*release)( struct _cef_base_t *self );
	int (*get_refct)( struct _cef_base_t *self );
} cef_base_t;

#endif // CEF_INCLUDE_CAPI_CEF_BASE_CAPI_H
