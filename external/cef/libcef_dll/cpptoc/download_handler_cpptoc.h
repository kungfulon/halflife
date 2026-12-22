#ifndef CEF_LIBCEF_DLL_CPPTOC_DOWNLOAD_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_DOWNLOAD_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_download_handler.h"
#include "include/capi/cef_download_handler_capi.h"

class CefDownloadHandlerCppToC : public CefCppToC<CefDownloadHandlerCppToC, CefDownloadHandler, cef_download_handler_t>
{
public:
	explicit CefDownloadHandlerCppToC( CefDownloadHandler *object );
	virtual ~CefDownloadHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_DOWNLOAD_HANDLER_CPPTOC_H
