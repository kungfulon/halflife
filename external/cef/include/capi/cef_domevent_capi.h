#ifndef CEF_INCLUDE_CAPI_CEF_DOMEVENT_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_DOMEVENT_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_domevent_t
{
	cef_base_t base;
	cef_string_userfree_utf8_t (*get_type)( struct _cef_domevent_t *self );
	int (*get_category)( struct _cef_domevent_t *self );
	int (*get_phase)( struct _cef_domevent_t *self );
	int (*can_bubble)( struct _cef_domevent_t *self );
	int (*can_cancel)( struct _cef_domevent_t *self );
	struct _cef_domdocument_t *(*get_document)( struct _cef_domevent_t *self );
	struct _cef_domnode_t *(*get_target)( struct _cef_domevent_t *self );
	struct _cef_domnode_t *(*get_current_target)( struct _cef_domevent_t *self );
} cef_domevent_t;

#endif // CEF_INCLUDE_CAPI_CEF_DOMEVENT_CAPI_H
