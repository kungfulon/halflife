#ifndef CEF_INCLUDE_CAPI_CEF_SECURITY_DETAILS_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_SECURITY_DETAILS_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_security_details_t
{
	cef_base_t base;
	int (*bis_secure)( struct _cef_security_details_t *self );
	int (*bhas_cert_error)( struct _cef_security_details_t *self );
	cef_string_userfree_utf8_t (*pch_cert_common_name)( struct _cef_security_details_t *self );
	cef_string_userfree_utf8_t (*pch_cert_issuer)( struct _cef_security_details_t *self );
	int (*tcert_expiry)( struct _cef_security_details_t *self );
	int (*ncert_bits)( struct _cef_security_details_t *self );
	int (*bis_evcert)( struct _cef_security_details_t *self );
} cef_security_details_t;

#endif // CEF_INCLUDE_CAPI_CEF_SECURITY_DETAILS_CAPI_H
