#ifndef CEF_LIBCEF_DLL_CPPTOC_PERMISSION_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_PERMISSION_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_permission_handler.h"
#include "include/capi/cef_permission_handler_capi.h"

class CefPermissionHandlerCppToC : public CefCppToC<CefPermissionHandlerCppToC, CefPermissionHandler, cef_permission_handler_t>
{
public:
	explicit CefPermissionHandlerCppToC( CefPermissionHandler *object );
	virtual ~CefPermissionHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_PERMISSION_HANDLER_CPPTOC_H
