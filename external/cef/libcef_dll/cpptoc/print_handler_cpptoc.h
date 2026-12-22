#ifndef CEF_LIBCEF_DLL_CPPTOC_PRINT_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_PRINT_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_print_handler.h"
#include "include/capi/cef_print_handler_capi.h"

class CefPrintHandlerCppToC : public CefCppToC<CefPrintHandlerCppToC, CefPrintHandler, cef_print_handler_t>
{
public:
	explicit CefPrintHandlerCppToC( CefPrintHandler *object );
	virtual ~CefPrintHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_PRINT_HANDLER_CPPTOC_H
