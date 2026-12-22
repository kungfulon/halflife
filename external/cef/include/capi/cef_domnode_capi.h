#ifndef CEF_INCLUDE_CAPI_CEF_DOMNODE_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_DOMNODE_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_domnode_t
{
	cef_base_t base;
	int (*get_type)( struct _cef_domnode_t *self );
	int (*is_text)( struct _cef_domnode_t *self );
	int (*is_element)( struct _cef_domnode_t *self );
	int (*is_form_control_element)( struct _cef_domnode_t *self );
	cef_string_userfree_utf8_t (*get_form_control_element_type)( struct _cef_domnode_t *self );
	int (*is_same)( struct _cef_domnode_t *self, struct _cef_domnode_t * );
	cef_string_userfree_utf8_t (*get_name)( struct _cef_domnode_t *self );
	cef_string_userfree_utf8_t (*get_value)( struct _cef_domnode_t *self );
	int (*set_value)( struct _cef_domnode_t *self, const cef_string_t * );
	cef_string_userfree_utf8_t (*get_as_markup)( struct _cef_domnode_t *self );
	struct _cef_domdocument_t *(*get_document)( struct _cef_domnode_t *self );
	struct _cef_domnode_t *(*get_parent)( struct _cef_domnode_t *self );
	struct _cef_domnode_t *(*get_previous_sibling)( struct _cef_domnode_t *self );
	struct _cef_domnode_t *(*get_next_sibling)( struct _cef_domnode_t *self );
	int (*has_children)( struct _cef_domnode_t *self );
	struct _cef_domnode_t *(*get_first_child)( struct _cef_domnode_t *self );
	struct _cef_domnode_t *(*get_last_child)( struct _cef_domnode_t *self );
	void (*add_event_listener)( struct _cef_domnode_t *self, const cef_string_t *, struct _cef_domevent_listener_t *, int );
	cef_string_userfree_utf8_t (*get_element_tag_name)( struct _cef_domnode_t *self );
	int (*has_element_attributes)( struct _cef_domnode_t *self );
	int (*has_element_attribute)( struct _cef_domnode_t *self, const cef_string_t * );
	cef_string_userfree_utf8_t (*get_element_attribute)( struct _cef_domnode_t *self, const cef_string_t * );
	void (*get_element_attributes)( struct _cef_domnode_t *self, cef_string_map_t );
	int (*set_element_attribute)( struct _cef_domnode_t *self, const cef_string_t *, const cef_string_t * );
	cef_string_userfree_utf8_t (*get_element_inner_text)( struct _cef_domnode_t *self );
} cef_domnode_t;

#endif // CEF_INCLUDE_CAPI_CEF_DOMNODE_CAPI_H
