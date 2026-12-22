#ifndef CEF_INCLUDE_CAPI_CEF_DOMVISITOR_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_DOMVISITOR_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_domvisitor_t
{
	cef_base_t base;
	void (*visit)( struct _cef_domvisitor_t *self, struct _cef_domdocument_t *document );
} cef_domvisitor_t;

#endif // CEF_INCLUDE_CAPI_CEF_DOMVISITOR_CAPI_H
