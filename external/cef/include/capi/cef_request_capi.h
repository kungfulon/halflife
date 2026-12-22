#ifndef CEF_INCLUDE_CAPI_CEF_REQUEST_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_REQUEST_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_request_t
{
	cef_base_t base;
	cef_string_userfree_utf8_t (*get_url)( struct _cef_request_t *self );
	void (*set_url)( struct _cef_request_t *self, const cef_string_t * );
	cef_string_userfree_utf8_t (*get_method)( struct _cef_request_t *self );
	void (*set_method)( struct _cef_request_t *self, const cef_string_t * );
	struct _cef_post_data_t *(*get_post_data)( struct _cef_request_t *self );
	void (*set_post_data)( struct _cef_request_t *self, struct _cef_post_data_t * );
	void (*get_header_map)( struct _cef_request_t *self, cef_string_multimap_t );
	void (*set_header_map)( struct _cef_request_t *self, cef_string_multimap_t );
	void (*set)( struct _cef_request_t *self, const cef_string_t *, const cef_string_t *, struct _cef_post_data_t *, cef_string_multimap_t );
	cef_weburlrequest_flags_t (*get_flags)( struct _cef_request_t *self );
	void (*set_flags)( struct _cef_request_t *self, cef_weburlrequest_flags_t );
	cef_string_userfree_utf8_t (*get_first_party_for_cookies)( struct _cef_request_t *self );
	void (*set_first_party_for_cookies)( struct _cef_request_t *self, const cef_string_t * );
	void (*set_security_details)( struct _cef_request_t *self, struct _cef_security_details_t * );
	int (*bis_secure_request)( struct _cef_request_t *self );
	struct _cef_security_details_t *(*security_details)( struct _cef_request_t *self );
} cef_request_t;

extern "C"
{
cef_request_t *cef_request_create();
}

#endif // CEF_INCLUDE_CAPI_CEF_REQUEST_CAPI_H
