#ifndef CEF_LIBCEF_DLL_CPPTOC_COOKIE_VISITOR_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_COOKIE_VISITOR_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_cookie.h"
#include "include/capi/cef_cookie_visitor_capi.h"

class CefCookieVisitorCppToC : public CefCppToC<CefCookieVisitorCppToC, CefCookieVisitor, cef_cookie_visitor_t>
{
public:
	explicit CefCookieVisitorCppToC( CefCookieVisitor *object );
	virtual ~CefCookieVisitorCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_COOKIE_VISITOR_CPPTOC_H
