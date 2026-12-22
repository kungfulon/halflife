#ifndef CEF_INCLUDE_CAPI_CEF_POST_DATA_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_POST_DATA_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_post_data_t
{
	cef_base_t base;
	size_t (*get_element_count)( struct _cef_post_data_t *self );
	void (*get_elements)( struct _cef_post_data_t *self, size_t *, struct _cef_post_data_element_t ** );
	int (*remove_element)( struct _cef_post_data_t *self, struct _cef_post_data_element_t * );
	int (*add_element)( struct _cef_post_data_t *self, struct _cef_post_data_element_t * );
	void (*remove_elements)( struct _cef_post_data_t *self );
} cef_post_data_t;

extern "C"
{
cef_post_data_t *cef_post_data_create();
}

#endif // CEF_INCLUDE_CAPI_CEF_POST_DATA_CAPI_H
