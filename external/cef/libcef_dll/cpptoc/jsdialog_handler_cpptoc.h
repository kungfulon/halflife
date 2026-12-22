#ifndef CEF_LIBCEF_DLL_CPPTOC_JSDIALOG_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_JSDIALOG_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_jsdialog_handler.h"
#include "include/capi/cef_jsdialog_handler_capi.h"

class CefJSDialogHandlerCppToC : public CefCppToC<CefJSDialogHandlerCppToC, CefJSDialogHandler, cef_jsdialog_handler_t>
{
public:
	explicit CefJSDialogHandlerCppToC( CefJSDialogHandler *object );
	virtual ~CefJSDialogHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_JSDIALOG_HANDLER_CPPTOC_H
