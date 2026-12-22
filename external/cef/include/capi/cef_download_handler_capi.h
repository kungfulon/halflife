#ifndef CEF_INCLUDE_CAPI_CEF_DOWNLOAD_HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_DOWNLOAD_HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_download_handler_t
{
	cef_base_t base;
	int (*received_data)( struct _cef_download_handler_t *self, void *data, int size );
	void (*complete)( struct _cef_download_handler_t *self );
} cef_download_handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_DOWNLOAD_HANDLER_CAPI_H
