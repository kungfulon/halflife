#ifndef CEF_INCLUDE_CAPI_CEF_TASK_CAPI_H
#define CEF_INCLUDE_CAPI_CEF_TASK_CAPI_H

#include "include/capi/cef_base_capi.h"
#include "include/internal/cef_types.h"

typedef struct _cef_task_t
{
	cef_base_t base;
	void (*execute)( struct _cef_task_t *self, cef_thread_id_t threadId );
} cef_task_t;

#endif // CEF_INCLUDE_CAPI_CEF_TASK_CAPI_H
