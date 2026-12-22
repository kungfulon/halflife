#ifndef CEF_INCLUDE_CAPI_CEF_CONTENT_FILTER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_CONTENT_FILTER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_content_filter_t
{
	cef_base_t base;
	void (*process_data)( struct _cef_content_filter_t *self, const void *data, int size, struct _cef_stream_reader_t **substituteData );
	void (*drain)( struct _cef_content_filter_t *self, struct _cef_stream_reader_t **remainder );
} cef_content_filter_t;

#endif // CEF_INCLUDE_CAPI_CEF_CONTENT_FILTER_CAPI_H
