#ifndef CEF_LIBCEF_DLL_CPPTOC_READ_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_READ_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_stream.h"
#include "include/capi/cef_read_handler_capi.h"

class CefReadHandlerCppToC : public CefCppToC<CefReadHandlerCppToC, CefReadHandler, cef_read_handler_t>
{
public:
	explicit CefReadHandlerCppToC( CefReadHandler *object );
	virtual ~CefReadHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_READ_HANDLER_CPPTOC_H
