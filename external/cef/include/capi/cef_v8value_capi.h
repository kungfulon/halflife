#ifndef CEF_INCLUDE_CAPI_CEF_V8VALUE_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_V8VALUE_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_v8value_t
{
	cef_base_t base;
	int (*is_undefined)( struct _cef_v8value_t *self );
	int (*is_null)( struct _cef_v8value_t *self );
	int (*is_bool)( struct _cef_v8value_t *self );
	int (*is_int)( struct _cef_v8value_t *self );
	int (*is_double)( struct _cef_v8value_t *self );
	int (*is_date)( struct _cef_v8value_t *self );
	int (*is_string)( struct _cef_v8value_t *self );
	int (*is_object)( struct _cef_v8value_t *self );
	int (*is_array)( struct _cef_v8value_t *self );
	int (*is_function)( struct _cef_v8value_t *self );
	int (*is_same)( struct _cef_v8value_t *self, struct _cef_v8value_t * );
	int (*get_bool_value)( struct _cef_v8value_t *self );
	int (*get_int_value)( struct _cef_v8value_t *self );
	double (*get_double_value)( struct _cef_v8value_t *self );
	cef_time_t (*get_date_value)( struct _cef_v8value_t *self );
	cef_string_userfree_utf8_t (*get_string_value)( struct _cef_v8value_t *self );
	int (*has_value_bykey)( struct _cef_v8value_t *self, const cef_string_t * );
	int (*has_value_byindex)( struct _cef_v8value_t *self, int );
	int (*delete_value_bykey)( struct _cef_v8value_t *self, const cef_string_t * );
	int (*delete_value_byindex)( struct _cef_v8value_t *self, int );
	struct _cef_v8value_t *(*get_value_bykey)( struct _cef_v8value_t *self, const cef_string_t * );
	struct _cef_v8value_t *(*get_value_byindex)( struct _cef_v8value_t *self, int );
	int (*set_value_bykey)( struct _cef_v8value_t *self, const cef_string_t *, struct _cef_v8value_t *, cef_v8_propertyattribute_t );
	int (*set_value_byindex)( struct _cef_v8value_t *self, int, struct _cef_v8value_t * );
	int (*set_value_byaccessor)( struct _cef_v8value_t *self, const cef_string_t *, cef_v8_accesscontrol_t, cef_v8_propertyattribute_t );
	int (*get_keys)( struct _cef_v8value_t *self, cef_string_list_t );
	struct _cef_base_t *(*get_user_data)( struct _cef_v8value_t *self );
	int (*get_array_length)( struct _cef_v8value_t *self );
	cef_string_userfree_utf8_t (*get_function_name)( struct _cef_v8value_t *self );
	struct _cef_v8handler_t *(*get_function_handler)( struct _cef_v8value_t *self );
	int (*execute_function)( struct _cef_v8value_t *self, struct _cef_v8value_t *, size_t, struct _cef_v8value_t *const *, struct _cef_v8value_t **, struct _cef_v8exception_t **, int );
	int (*execute_function_with_context)( struct _cef_v8value_t *self, struct _cef_v8context_t *, struct _cef_v8value_t *, size_t, struct _cef_v8value_t *const *, struct _cef_v8value_t **, struct _cef_v8exception_t **, int );
} cef_v8value_t;

extern "C"
{
cef_v8value_t *cef_v8value_create_undefined();
cef_v8value_t *cef_v8value_create_null();
cef_v8value_t *cef_v8value_create_bool( int );
cef_v8value_t *cef_v8value_create_int( int );
cef_v8value_t *cef_v8value_create_double( double );
cef_v8value_t *cef_v8value_create_date( const cef_time_t * );
cef_v8value_t *cef_v8value_create_string( const cef_string_t * );
cef_v8value_t *cef_v8value_create_object_with_accessor( cef_base_t *, struct _cef_v8accessor_t * );
cef_v8value_t *cef_v8value_create_array();
cef_v8value_t *cef_v8value_create_function( const cef_string_t *, struct _cef_v8handler_t * );
}

#endif // CEF_INCLUDE_CAPI_CEF_V8VALUE_CAPI_H
