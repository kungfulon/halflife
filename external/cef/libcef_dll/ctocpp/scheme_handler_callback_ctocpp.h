#ifndef CEF_LIBCEF_DLL_CTOCPP_SCHEME_HANDLER_CALLBACK_CTOCPP_H
#define CEF_LIBCEF_DLL_CTOCPP_SCHEME_HANDLER_CALLBACK_CTOCPP_H

#include "libcef_dll/ctocpp/ctocpp.h"
#include "include/cef_scheme.h"
#include "include/capi/cef_scheme_handler_callback_capi.h"

class CefSchemeHandlerCallbackCToCpp : public CefCToCpp<CefSchemeHandlerCallbackCToCpp, CefSchemeHandlerCallback, cef_scheme_handler_callback_t>
{
public:
	explicit CefSchemeHandlerCallbackCToCpp( cef_scheme_handler_callback_t *s ) : CefCToCpp<CefSchemeHandlerCallbackCToCpp, CefSchemeHandlerCallback, cef_scheme_handler_callback_t>( s ) {}
	virtual ~CefSchemeHandlerCallbackCToCpp() {}

	virtual void HeadersAvailable();
	virtual void BytesAvailable();
	virtual void Cancel();
};

#endif // CEF_LIBCEF_DLL_CTOCPP_SCHEME_HANDLER_CALLBACK_CTOCPP_H
