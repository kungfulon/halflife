#ifndef CEF_INCLUDE_CAPI_CEF_RESPONSE_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_RESPONSE_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_response_t
{
	cef_base_t base;
	int (*get_status)( struct _cef_response_t *self );
	void (*set_status)( struct _cef_response_t *self, int );
	cef_string_userfree_utf8_t (*get_status_text)( struct _cef_response_t *self );
	void (*set_status_text)( struct _cef_response_t *self, const cef_string_t * );
	cef_string_userfree_utf8_t (*get_mime_type)( struct _cef_response_t *self );
	void (*set_mime_type)( struct _cef_response_t *self, const cef_string_t * );
	cef_string_userfree_utf8_t (*get_header)( struct _cef_response_t *self, const cef_string_t * );
	void (*get_header_map)( struct _cef_response_t *self, cef_string_multimap_t );
	void (*set_header_map)( struct _cef_response_t *self, cef_string_multimap_t );
} cef_response_t;

#endif // CEF_INCLUDE_CAPI_CEF_RESPONSE_CAPI_H
