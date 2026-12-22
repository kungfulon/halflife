#ifndef CEF_LIBCEF_DLL_CPPTOC_V8ACCESSOR_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_V8ACCESSOR_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_v8.h"
#include "include/capi/cef_v8accessor_capi.h"

class CefV8AccessorCppToC : public CefCppToC<CefV8AccessorCppToC, CefV8Accessor, cef_v8accessor_t>
{
public:
	explicit CefV8AccessorCppToC( CefV8Accessor *object );
	virtual ~CefV8AccessorCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_V8ACCESSOR_CPPTOC_H
