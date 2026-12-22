#ifndef CEF_LIBCEF_DLL_CPPTOC_CLIENT_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_CLIENT_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_client.h"
#include "include/capi/cef_client_capi.h"

class CefClientCppToC : public CefCppToC<CefClientCppToC, CefClient, cef_client_t>
{
public:
	explicit CefClientCppToC( CefClient *object );
	virtual ~CefClientCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_CLIENT_CPPTOC_H
