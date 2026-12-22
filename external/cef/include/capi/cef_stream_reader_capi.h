#ifndef CEF_INCLUDE_CAPI_CEF_STREAM_READER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_STREAM_READER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_stream_reader_t
{
	cef_base_t base;
	size_t (*read)( struct _cef_stream_reader_t *self, void *, unsigned int, unsigned int );
	int (*seek)( struct _cef_stream_reader_t *self, long long, int );
	int64 (*tell)( struct _cef_stream_reader_t *self );
	int (*eof)( struct _cef_stream_reader_t *self );
} cef_stream_reader_t;

extern "C"
{
cef_stream_reader_t *cef_stream_reader_create_for_file( const cef_string_t * );
cef_stream_reader_t *cef_stream_reader_create_for_data( void *, size_t );
cef_stream_reader_t *cef_stream_reader_create_for_handler( struct _cef_read_handler_t * );
}

#endif // CEF_INCLUDE_CAPI_CEF_STREAM_READER_CAPI_H
