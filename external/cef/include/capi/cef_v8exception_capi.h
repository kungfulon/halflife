#ifndef CEF_INCLUDE_CAPI_CEF_V8EXCEPTION_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_V8EXCEPTION_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_v8exception_t
{
	cef_base_t base;
	cef_string_userfree_utf8_t (*get_message)( struct _cef_v8exception_t *self );
	cef_string_userfree_utf8_t (*get_source_line)( struct _cef_v8exception_t *self );
	cef_string_userfree_utf8_t (*get_script_resource_name)( struct _cef_v8exception_t *self );
	int (*get_line_number)( struct _cef_v8exception_t *self );
	int (*get_start_position)( struct _cef_v8exception_t *self );
	int (*get_end_position)( struct _cef_v8exception_t *self );
	int (*get_start_column)( struct _cef_v8exception_t *self );
	int (*get_end_column)( struct _cef_v8exception_t *self );
} cef_v8exception_t;

#endif // CEF_INCLUDE_CAPI_CEF_V8EXCEPTION_CAPI_H
