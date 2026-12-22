#ifndef CEF_LIBCEF_DLL_CPPTOC_DOMEVENT_LISTENER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_DOMEVENT_LISTENER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_dom.h"
#include "include/capi/cef_domevent_listener_capi.h"

class CefDOMEventListenerCppToC : public CefCppToC<CefDOMEventListenerCppToC, CefDOMEventListener, cef_domevent_listener_t>
{
public:
	explicit CefDOMEventListenerCppToC( CefDOMEventListener *object );
	virtual ~CefDOMEventListenerCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_DOMEVENT_LISTENER_CPPTOC_H
