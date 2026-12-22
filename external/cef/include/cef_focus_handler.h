#ifndef CEF_INCLUDE_CEF_FOCUS_HANDLER_H
#define CEF_INCLUDE_CEF_FOCUS_HANDLER_H

#include "include/cef_base.h"

class CefFocusHandler : public virtual CefBase
{
public:
	typedef cef_handler_focus_source_t FocusSource;
	virtual void OnTakeFocus( CefRefPtr<CefBrowser> browser, bool next ) {}
	virtual bool OnSetFocus( CefRefPtr<CefBrowser> browser, FocusSource source ) { return false; }
	virtual void OnFocusedNodeChanged( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefDOMNode> node ) {}
};

#endif // CEF_INCLUDE_CEF_FOCUS_HANDLER_H
