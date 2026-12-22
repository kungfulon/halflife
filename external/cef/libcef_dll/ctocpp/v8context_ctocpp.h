#ifndef CEF_LIBCEF_DLL_CTOCPP_V8CONTEXT_CTOCPP_H
#define CEF_LIBCEF_DLL_CTOCPP_V8CONTEXT_CTOCPP_H

#include "libcef_dll/ctocpp/ctocpp.h"
#include "include/cef_v8.h"
#include "include/capi/cef_v8context_capi.h"

class CefV8ContextCToCpp : public CefCToCpp<CefV8ContextCToCpp, CefV8Context, cef_v8context_t>
{
public:
	explicit CefV8ContextCToCpp( cef_v8context_t *s ) : CefCToCpp<CefV8ContextCToCpp, CefV8Context, cef_v8context_t>( s ) {}
	virtual ~CefV8ContextCToCpp() {}

	virtual CefRefPtr<CefBrowser> GetBrowser();
	virtual CefRefPtr<CefFrame> GetFrame();
	virtual CefRefPtr<CefV8Value> GetGlobal();
	virtual bool Enter();
	virtual bool Exit();
	virtual bool IsSame( CefRefPtr<CefV8Context> context );
};

#endif // CEF_LIBCEF_DLL_CTOCPP_V8CONTEXT_CTOCPP_H
