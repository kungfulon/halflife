#ifndef CEF_INCLUDE_CAPI_CEF_REQUEST_HANDLER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_REQUEST_HANDLER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_request_handler_t
{
	cef_base_t base;
	int (*on_before_browse)( struct _cef_request_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, struct _cef_request_t *request, cef_handler_navtype_t navType, int isRedirect, int isNewTabRequest );
	int (*on_before_resource_load)( struct _cef_request_handler_t *self, struct _cef_browser_t *browser, struct _cef_request_t *request, cef_string_t *redirectUrl, struct _cef_stream_reader_t **resourceStream, struct _cef_response_t *response, int loadFlags );
	void (*on_resource_redirect)( struct _cef_request_handler_t *self, struct _cef_browser_t *browser, const cef_string_t *old_url, cef_string_t *new_url );
	void (*on_resource_response)( struct _cef_request_handler_t *self, struct _cef_browser_t *browser, const cef_string_t *url, struct _cef_response_t *response, struct _cef_content_filter_t **filter );
	int (*on_protocol_execution)( struct _cef_request_handler_t *self, struct _cef_browser_t *browser, const cef_string_t *url, int *allowOSExecution );
	int (*get_download_handler)( struct _cef_request_handler_t *self, struct _cef_browser_t *browser, const cef_string_t *mimeType, const cef_string_t *fileName, int64 contentLength, struct _cef_download_handler_t **handler );
	int (*get_auth_credentials)( struct _cef_request_handler_t *self, struct _cef_browser_t *browser, int isProxy, const cef_string_t *host, int port, const cef_string_t *realm, const cef_string_t *scheme, cef_string_t *username, cef_string_t *password );
} cef_request_handler_t;

#endif // CEF_INCLUDE_CAPI_CEF_REQUEST_HANDLER_CAPI_H
