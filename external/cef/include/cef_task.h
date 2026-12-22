#ifndef CEF_INCLUDE_CEF_TASK_H
#define CEF_INCLUDE_CEF_TASK_H

#include "include/cef_base.h"

typedef cef_thread_id_t CefThreadId;

class CefTask : public virtual CefBase
{
public:
	virtual void Execute( CefThreadId ) = 0;
};

bool CefPostTask( CefThreadId threadId, CefRefPtr<CefTask> task );
bool CefPostDelayedTask( CefThreadId threadId, CefRefPtr<CefTask> task, int64 delay_ms );
bool CefCurrentlyOn( CefThreadId threadId );

#endif // CEF_INCLUDE_CEF_TASK_H
