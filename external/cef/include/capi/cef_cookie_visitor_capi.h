#ifndef CEF_INCLUDE_CAPI_CEF_COOKIE_VISITOR_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_COOKIE_VISITOR_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_cookie_visitor_t
{
	cef_base_t base;
	int (*visit)( struct _cef_cookie_visitor_t *self, const struct _cef_cookie_t *cookie, int count, int total, int *deleteCookie );
} cef_cookie_visitor_t;

#endif // CEF_INCLUDE_CAPI_CEF_COOKIE_VISITOR_CAPI_H
