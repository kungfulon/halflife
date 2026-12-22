#ifndef CEF_INCLUDE_CAPI_CEF_FRAME_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_FRAME_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_frame_t
{
	cef_base_t base;
	void (*undo)( struct _cef_frame_t *self );
	void (*redo)( struct _cef_frame_t *self );
	void (*cut)( struct _cef_frame_t *self );
	void (*copy)( struct _cef_frame_t *self );
	void (*paste)( struct _cef_frame_t *self );
	void (*del)( struct _cef_frame_t *self );
	void (*select_all)( struct _cef_frame_t *self );
	void (*print)( struct _cef_frame_t *self );
	void (*view_source)( struct _cef_frame_t *self );
	cef_string_userfree_utf8_t (*get_source)( struct _cef_frame_t *self );
	cef_string_userfree_utf8_t (*get_text)( struct _cef_frame_t *self );
	void (*load_request)( struct _cef_frame_t *self, struct _cef_request_t * );
	void (*load_url)( struct _cef_frame_t *self, const cef_string_t * );
	void (*load_string)( struct _cef_frame_t *self, const cef_string_t *, const cef_string_t * );
	void (*load_stream)( struct _cef_frame_t *self, struct _cef_stream_reader_t *, const cef_string_t * );
	void (*execute_java_script)( struct _cef_frame_t *self, const cef_string_t *, const cef_string_t *, int );
	int (*is_main)( struct _cef_frame_t *self );
	int (*is_focused)( struct _cef_frame_t *self );
	cef_string_userfree_utf8_t (*get_name)( struct _cef_frame_t *self );
	int64 (*get_identifier)( struct _cef_frame_t *self );
	struct _cef_frame_t *(*get_parent)( struct _cef_frame_t *self );
	cef_string_userfree_utf8_t (*get_url)( struct _cef_frame_t *self );
	struct _cef_browser_t *(*get_browser)( struct _cef_frame_t *self );
	void (*visit_dom)( struct _cef_frame_t *self, struct _cef_domvisitor_t * );
	struct _cef_v8context_t *(*get_v8context)( struct _cef_frame_t *self );
} cef_frame_t;

#endif // CEF_INCLUDE_CAPI_CEF_FRAME_CAPI_H
