#include "libcef_dll/cpptoc/task_cpptoc.h"

void task_execute( struct _cef_task_t *self, cef_thread_id_t threadId )
{
	if ( !self )
		return;

	CefTaskCppToC::Get( self )->Execute( threadId );
}

CefTaskCppToC::CefTaskCppToC( CefTask *object )
	: CefCppToC<CefTaskCppToC, CefTask, cef_task_t>( object )
{
	GetStruct()->execute = task_execute;
}
