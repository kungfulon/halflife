#ifndef CEF_LIBCEF_DLL_CPPTOC_FIND_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_FIND_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_find_handler.h"
#include "include/capi/cef_find_handler_capi.h"

class CefFindHandlerCppToC : public CefCppToC<CefFindHandlerCppToC, CefFindHandler, cef_find_handler_t>
{
public:
	explicit CefFindHandlerCppToC( CefFindHandler *object );
	virtual ~CefFindHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_FIND_HANDLER_CPPTOC_H
