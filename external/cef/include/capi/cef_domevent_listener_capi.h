#ifndef CEF_INCLUDE_CAPI_CEF_DOMEVENT_LISTENER_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_DOMEVENT_LISTENER_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_domevent_listener_t
{
	cef_base_t base;
	void (*handle_event)( struct _cef_domevent_listener_t *self, struct _cef_domevent_t *event );
} cef_domevent_listener_t;

#endif // CEF_INCLUDE_CAPI_CEF_DOMEVENT_LISTENER_CAPI_H
