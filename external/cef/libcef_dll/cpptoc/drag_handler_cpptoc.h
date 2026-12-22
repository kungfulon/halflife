#ifndef CEF_LIBCEF_DLL_CPPTOC_DRAG_HANDLER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_DRAG_HANDLER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_drag_handler.h"
#include "include/capi/cef_drag_handler_capi.h"

class CefDragHandlerCppToC : public CefCppToC<CefDragHandlerCppToC, CefDragHandler, cef_drag_handler_t>
{
public:
	explicit CefDragHandlerCppToC( CefDragHandler *object );
	virtual ~CefDragHandlerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_DRAG_HANDLER_CPPTOC_H
