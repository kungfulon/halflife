#ifndef CEF_LIBCEF_DLL_CPPTOC_APP_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_APP_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_app.h"
#include "include/capi/cef_app_capi.h"

class CefAppCppToC : public CefCppToC<CefAppCppToC, CefApp, cef_app_t>
{
public:
	explicit CefAppCppToC( CefApp *app );
	virtual ~CefAppCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_APP_CPPTOC_H
