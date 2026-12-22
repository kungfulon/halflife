#ifndef CEF_INCLUDE_CAPI_CEF_DRAG_DATA_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_DRAG_DATA_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_drag_data_t
{
	cef_base_t base;
	int (*is_link)( struct _cef_drag_data_t *self );
	int (*is_fragment)( struct _cef_drag_data_t *self );
	int (*is_file)( struct _cef_drag_data_t *self );
	cef_string_userfree_utf8_t (*get_link_url)( struct _cef_drag_data_t *self );
	cef_string_userfree_utf8_t (*get_link_title)( struct _cef_drag_data_t *self );
	cef_string_userfree_utf8_t (*get_link_metadata)( struct _cef_drag_data_t *self );
	cef_string_userfree_utf8_t (*get_fragment_text)( struct _cef_drag_data_t *self );
	cef_string_userfree_utf8_t (*get_fragment_html)( struct _cef_drag_data_t *self );
	cef_string_userfree_utf8_t (*get_fragment_base_url)( struct _cef_drag_data_t *self );
	cef_string_userfree_utf8_t (*get_file_extension)( struct _cef_drag_data_t *self );
	cef_string_userfree_utf8_t (*get_file_name)( struct _cef_drag_data_t *self );
	int (*get_file_names)( struct _cef_drag_data_t *self, cef_string_list_t );
} cef_drag_data_t;

#endif // CEF_INCLUDE_CAPI_CEF_DRAG_DATA_CAPI_H
