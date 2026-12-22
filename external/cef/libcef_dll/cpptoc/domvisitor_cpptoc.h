#ifndef CEF_LIBCEF_DLL_CPPTOC_DOMVISITOR_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_DOMVISITOR_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_dom.h"
#include "include/capi/cef_domvisitor_capi.h"

class CefDOMVisitorCppToC : public CefCppToC<CefDOMVisitorCppToC, CefDOMVisitor, cef_domvisitor_t>
{
public:
	explicit CefDOMVisitorCppToC( CefDOMVisitor *object );
	virtual ~CefDOMVisitorCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_DOMVISITOR_CPPTOC_H
