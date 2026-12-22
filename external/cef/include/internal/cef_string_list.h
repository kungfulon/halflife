#ifndef CEF_INCLUDE_INTERNAL_CEF_STRING_LIST_H
#define CEF_INCLUDE_INTERNAL_CEF_STRING_LIST_H

#include "include/internal/cef_string_types.h"

typedef void *cef_string_list_t;


extern "C"
{
cef_string_list_t cef_string_list_alloc();
int cef_string_list_size( cef_string_list_t );
int cef_string_list_value( cef_string_list_t, int, cef_string_utf8_t * );
void cef_string_list_free( cef_string_list_t );
cef_string_list_t cef_string_list_copy( cef_string_list_t );
void cef_string_list_append( cef_string_list_t, const cef_string_utf8_t * );
}

#endif // CEF_INCLUDE_INTERNAL_CEF_STRING_LIST_H
