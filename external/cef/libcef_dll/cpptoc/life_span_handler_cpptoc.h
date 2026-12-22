#ifndef CEF_LIBCEF_DLL_CPPTOC_LIFE_SPAN_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_LIFE_SPAN_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_life_span_handler.h"
#include "include/capi/cef_life_span_handler_capi.h"

class CefLifeSpanHandlerCppToC : public CefCppToC<CefLifeSpanHandlerCppToC, CefLifeSpanHandler, cef_life_span_handler_t>
{
public:
	explicit CefLifeSpanHandlerCppToC( CefLifeSpanHandler *object );
	virtual ~CefLifeSpanHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_LIFE_SPAN_HANDLER_CPPTOC_H
