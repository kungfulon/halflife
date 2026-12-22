#ifndef CEF_INCLUDE_INTERNAL_CEF_STRING_TYPES_H
#define CEF_INCLUDE_INTERNAL_CEF_STRING_TYPES_H

#include <stddef.h>
struct _cef_string_wide_t
{
	wchar_t *str;
	size_t length;
	void (*dtor)(wchar_t *);
};

typedef _cef_string_wide_t cef_string_wide_t;

struct _cef_string_utf8_t
{
	char *str;
	size_t length;
	void (*dtor)(char *);
};

typedef _cef_string_utf8_t cef_string_utf8_t;

typedef cef_string_utf8_t *cef_string_userfree_utf8_t;


extern "C"
{
int cef_string_utf8_set( const char *, size_t, cef_string_utf8_t *, int );
void cef_string_utf8_clear( cef_string_utf8_t * );
int cef_string_utf8_cmp( const cef_string_utf8_t *, const cef_string_utf8_t * );
void cef_string_userfree_utf8_free( cef_string_userfree_utf8_t );
void cef_string_wide_clear( cef_string_wide_t * );
int cef_string_wide_to_utf8( const wchar_t *, size_t, cef_string_utf8_t * );
int cef_string_utf8_to_wide( const char *, size_t, cef_string_wide_t * );
}

#endif // CEF_INCLUDE_INTERNAL_CEF_STRING_TYPES_H
