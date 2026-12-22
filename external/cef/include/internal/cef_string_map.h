#ifndef CEF_INCLUDE_INTERNAL_CEF_STRING_MAP_H
#define CEF_INCLUDE_INTERNAL_CEF_STRING_MAP_H

#include "include/internal/cef_string_types.h"

typedef void *cef_string_map_t;

extern "C"
{
cef_string_map_t cef_string_map_alloc();
int cef_string_map_size( cef_string_map_t );
int cef_string_map_key( cef_string_map_t, int, cef_string_utf8_t * );
int cef_string_map_value( cef_string_map_t, int, cef_string_utf8_t * );
void cef_string_map_free( cef_string_map_t );
int cef_string_map_append( cef_string_map_t, const cef_string_utf8_t *, const cef_string_utf8_t * );
}

#endif // CEF_INCLUDE_INTERNAL_CEF_STRING_MAP_H
