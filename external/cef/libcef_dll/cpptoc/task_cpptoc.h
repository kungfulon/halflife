#ifndef CEF_LIBCEF_DLL_CPPTOC_TASK_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_TASK_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_task.h"
#include "include/capi/cef_task_capi.h"

class CefTaskCppToC : public CefCppToC<CefTaskCppToC, CefTask, cef_task_t>
{
public:
	explicit CefTaskCppToC( CefTask *object );
	virtual ~CefTaskCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_TASK_CPPTOC_H
