#ifndef CEF_LIBCEF_DLL_CPPTOC_SCHEME_HANDLER_FACTORY_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_SCHEME_HANDLER_FACTORY_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_scheme.h"
#include "include/capi/cef_scheme_handler_factory_capi.h"

class CefSchemeHandlerFactoryCppToC : public CefCppToC<CefSchemeHandlerFactoryCppToC, CefSchemeHandlerFactory, cef_scheme_handler_factory_t>
{
public:
	explicit CefSchemeHandlerFactoryCppToC( CefSchemeHandlerFactory *object );
	virtual ~CefSchemeHandlerFactoryCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_SCHEME_HANDLER_FACTORY_CPPTOC_H
