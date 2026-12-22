#ifndef CEF_INCLUDE_CAPI_CEF_POST_DATA_ELEMENT_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_POST_DATA_ELEMENT_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_post_data_element_t
{
	cef_base_t base;
	void (*set_to_empty)( struct _cef_post_data_element_t *self );
	void (*set_to_file)( struct _cef_post_data_element_t *self, const cef_string_t * );
	void (*set_to_bytes)( struct _cef_post_data_element_t *self, unsigned int, const void * );
	cef_postdataelement_type_t (*get_type)( struct _cef_post_data_element_t *self );
	cef_string_userfree_utf8_t (*get_file)( struct _cef_post_data_element_t *self );
	size_t (*get_bytes_count)( struct _cef_post_data_element_t *self );
	size_t (*get_bytes)( struct _cef_post_data_element_t *self, unsigned int, void * );
} cef_post_data_element_t;

extern "C"
{
cef_post_data_element_t *cef_post_data_element_create();
}

#endif // CEF_INCLUDE_CAPI_CEF_POST_DATA_ELEMENT_CAPI_H
