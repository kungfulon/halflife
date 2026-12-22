#ifndef CEF_INCLUDE_CEF_DISPLAY_HANDLER_H
#define CEF_INCLUDE_CEF_DISPLAY_HANDLER_H

#include "include/cef_base.h"

class CefDisplayHandler : public virtual CefBase
{
public:
	typedef cef_handler_statustype_t StatusType;
	virtual void OnNavStateChange( CefRefPtr<CefBrowser> browser, bool canGoBack, bool canGoForward ) {}
	virtual void OnAddressChange( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString &url ) {}
	virtual void OnContentsSizeChange( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, int width, int height ) {}
	virtual void OnTitleChange( CefRefPtr<CefBrowser> browser, const CefString &title ) {}
	virtual bool OnTooltip( CefRefPtr<CefBrowser> browser, CefString &text ) { return false; }
	virtual void OnStatusMessage( CefRefPtr<CefBrowser> browser, const CefString &value, StatusType type ) {}
	virtual bool OnConsoleMessage( CefRefPtr<CefBrowser> browser, const CefString &message, const CefString &source, int line ) { return false; }
};

#endif // CEF_INCLUDE_CEF_DISPLAY_HANDLER_H
