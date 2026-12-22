#ifndef CEF_LIBCEF_DLL_CTOCPP_V8EXCEPTION_CTOCPP_H
#define CEF_LIBCEF_DLL_CTOCPP_V8EXCEPTION_CTOCPP_H

#include "libcef_dll/ctocpp/ctocpp.h"
#include "include/cef_v8.h"
#include "include/capi/cef_v8exception_capi.h"

class CefV8ExceptionCToCpp : public CefCToCpp<CefV8ExceptionCToCpp, CefV8Exception, cef_v8exception_t>
{
public:
	explicit CefV8ExceptionCToCpp( cef_v8exception_t *s ) : CefCToCpp<CefV8ExceptionCToCpp, CefV8Exception, cef_v8exception_t>( s ) {}
	virtual ~CefV8ExceptionCToCpp() {}

	virtual CefString GetMessage();
	virtual CefString GetSourceLine();
	virtual CefString GetScriptResourceName();
	virtual int GetLineNumber();
	virtual int GetStartPosition();
	virtual int GetEndPosition();
	virtual int GetStartColumn();
	virtual int GetEndColumn();
};

#endif // CEF_LIBCEF_DLL_CTOCPP_V8EXCEPTION_CTOCPP_H
