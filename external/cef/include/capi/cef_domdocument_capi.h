#ifndef CEF_INCLUDE_CAPI_CEF_DOMDOCUMENT_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_DOMDOCUMENT_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_domdocument_t
{
	cef_base_t base;
	int (*get_type)( struct _cef_domdocument_t *self );
	struct _cef_domnode_t *(*get_document)( struct _cef_domdocument_t *self );
	struct _cef_domnode_t *(*get_body)( struct _cef_domdocument_t *self );
	struct _cef_domnode_t *(*get_head)( struct _cef_domdocument_t *self );
	cef_string_userfree_utf8_t (*get_title)( struct _cef_domdocument_t *self );
	struct _cef_domnode_t *(*get_element_by_id)( struct _cef_domdocument_t *self, const cef_string_t * );
	struct _cef_domnode_t *(*get_focused_node)( struct _cef_domdocument_t *self );
	int (*has_selection)( struct _cef_domdocument_t *self );
	struct _cef_domnode_t *(*get_selection_start_node)( struct _cef_domdocument_t *self );
	int (*get_selection_start_offset)( struct _cef_domdocument_t *self );
	struct _cef_domnode_t *(*get_selection_end_node)( struct _cef_domdocument_t *self );
	int (*get_selection_end_offset)( struct _cef_domdocument_t *self );
	cef_string_userfree_utf8_t (*get_selection_as_markup)( struct _cef_domdocument_t *self );
	cef_string_userfree_utf8_t (*get_selection_as_text)( struct _cef_domdocument_t *self );
	cef_string_userfree_utf8_t (*get_base_url)( struct _cef_domdocument_t *self );
	cef_string_userfree_utf8_t (*get_complete_url)( struct _cef_domdocument_t *self, const cef_string_t * );
} cef_domdocument_t;

#endif // CEF_INCLUDE_CAPI_CEF_DOMDOCUMENT_CAPI_H
