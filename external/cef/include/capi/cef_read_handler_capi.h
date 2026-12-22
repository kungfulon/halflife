#ifndef CEF_INCLUDE_CAPI_CEF_READ_HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_READ_HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_read_handler_t
{
	cef_base_t base;
	size_t (*read)( struct _cef_read_handler_t *self, void *ptr, size_t size, size_t n );
	int (*seek)( struct _cef_read_handler_t *self, int64 offset, int whence );
	int64 (*tell)( struct _cef_read_handler_t *self );
	int (*eof)( struct _cef_read_handler_t *self );
} cef_read_handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_READ_HANDLER_CAPI_H
