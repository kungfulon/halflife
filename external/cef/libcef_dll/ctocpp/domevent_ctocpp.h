#ifndef CEF_LIBCEF_DLL_CTOCPP_DOMEVENT_CTOCPP_H
#define CEF_LIBCEF_DLL_CTOCPP_DOMEVENT_CTOCPP_H

#include "libcef_dll/ctocpp/ctocpp.h"
#include "include/cef_dom.h"
#include "include/capi/cef_domevent_capi.h"

class CefDOMEventCToCpp : public CefCToCpp<CefDOMEventCToCpp, CefDOMEvent, cef_domevent_t>
{
public:
	explicit CefDOMEventCToCpp( cef_domevent_t *s ) : CefCToCpp<CefDOMEventCToCpp, CefDOMEvent, cef_domevent_t>( s ) {}
	virtual ~CefDOMEventCToCpp() {}

	virtual CefString GetType();
	virtual int GetCategory();
	virtual int GetPhase();
	virtual bool CanBubble();
	virtual bool CanCancel();
	virtual CefRefPtr<CefDOMDocument> GetDocument();
	virtual CefRefPtr<CefDOMNode> GetTarget();
	virtual CefRefPtr<CefDOMNode> GetCurrentTarget();
};

#endif // CEF_LIBCEF_DLL_CTOCPP_DOMEVENT_CTOCPP_H
