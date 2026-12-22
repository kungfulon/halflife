#ifndef CEF_INCLUDE_CEF_LIFE_SPAN_HANDLER_H
#define CEF_INCLUDE_CEF_LIFE_SPAN_HANDLER_H

#include "include/cef_base.h"

class CefLifeSpanHandler : public virtual CefBase
{
public:
	virtual bool OnBeforePopup( CefRefPtr<CefBrowser> parentBrowser, const CefPopupFeatures &popupFeatures, CefWindowInfo &windowInfo, const CefString &url, CefRefPtr<CefClient> &client, CefBrowserSettings &settings ) { return false; }
	virtual void OnAfterCreated( CefRefPtr<CefBrowser> browser ) {}
	virtual bool RunModal( CefRefPtr<CefBrowser> browser ) { return false; }
	virtual bool DoClose( CefRefPtr<CefBrowser> browser ) { return false; }
	virtual void OnBeforeClose( CefRefPtr<CefBrowser> browser ) {}
	virtual bool OnNewTab( CefRefPtr<CefBrowser> parentBrowser, const CefPopupFeatures &popupFeatures, CefWindowInfo &windowInfo, const CefString &url, bool bForeground, CefRefPtr<CefClient> &client, CefBrowserSettings &settings ) { return false; }
};

#endif // CEF_INCLUDE_CEF_LIFE_SPAN_HANDLER_H
