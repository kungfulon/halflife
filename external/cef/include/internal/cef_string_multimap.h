#ifndef CEF_INCLUDE_INTERNAL_CEF_STRING_MULTIMAP_H
#define CEF_INCLUDE_INTERNAL_CEF_STRING_MULTIMAP_H

#include "include/internal/cef_string_types.h"

typedef void *cef_string_multimap_t;

extern "C"
{
cef_string_multimap_t cef_string_multimap_alloc();
int cef_string_multimap_size( cef_string_multimap_t );
int cef_string_multimap_key( cef_string_multimap_t, int, cef_string_utf8_t * );
int cef_string_multimap_value( cef_string_multimap_t, int, cef_string_utf8_t * );
void cef_string_multimap_free( cef_string_multimap_t );
int cef_string_multimap_append( cef_string_multimap_t, const cef_string_utf8_t *, const cef_string_utf8_t * );
}

#endif // CEF_INCLUDE_INTERNAL_CEF_STRING_MULTIMAP_H
