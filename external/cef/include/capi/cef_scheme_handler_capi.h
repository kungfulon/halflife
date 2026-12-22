#ifndef CEF_INCLUDE_CAPI_CEF_SCHEME_HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_SCHEME_HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_scheme_handler_t
{
	cef_base_t base;
	int (*process_request)( struct _cef_scheme_handler_t *self, struct _cef_request_t *request, struct _cef_scheme_handler_callback_t *callback );
	void (*get_response_headers)( struct _cef_scheme_handler_t *self, struct _cef_response_t *response, int64 *responseLength, cef_string_t *redirectUrl );
	int (*read_response)( struct _cef_scheme_handler_t *self, void *dataOut, int bytesToRead, int *bytesRead, struct _cef_scheme_handler_callback_t *callback );
	void (*cancel)( struct _cef_scheme_handler_t *self );
} cef_scheme_handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_SCHEME_HANDLER_CAPI_H
