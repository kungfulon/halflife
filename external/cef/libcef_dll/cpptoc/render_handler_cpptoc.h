#ifndef CEF_LIBCEF_DLL_CPPTOC_RENDER_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_RENDER_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_render_handler.h"
#include "include/capi/cef_render_handler_capi.h"

class CefRenderHandlerCppToC : public CefCppToC<CefRenderHandlerCppToC, CefRenderHandler, cef_render_handler_t>
{
public:
	explicit CefRenderHandlerCppToC( CefRenderHandler *object );
	virtual ~CefRenderHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_RENDER_HANDLER_CPPTOC_H
