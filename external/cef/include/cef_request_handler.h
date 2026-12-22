#ifndef CEF_INCLUDE_CEF_REQUEST_HANDLER_H
#define CEF_INCLUDE_CEF_REQUEST_HANDLER_H

#include "include/cef_base.h"

class CefRequestHandler : public virtual CefBase
{
public:
	typedef cef_handler_navtype_t NavType;
	virtual bool OnBeforeBrowse( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefRequest> request, NavType navType, bool isRedirect, bool isNewTabRequest ) { return false; }
	virtual bool OnBeforeResourceLoad( CefRefPtr<CefBrowser> browser, CefRefPtr<CefRequest> request, CefString &redirectUrl, CefRefPtr<CefStreamReader> &resourceStream, CefRefPtr<CefResponse> response, int loadFlags ) { return false; }
	virtual void OnResourceRedirect( CefRefPtr<CefBrowser> browser, const CefString &old_url, CefString &new_url ) {}
	virtual void OnResourceResponse( CefRefPtr<CefBrowser> browser, const CefString &url, CefRefPtr<CefResponse> response, CefRefPtr<CefContentFilter> &filter ) {}
	virtual bool OnProtocolExecution( CefRefPtr<CefBrowser> browser, const CefString &url, bool &allowOSExecution ) { return false; }
	virtual bool GetDownloadHandler( CefRefPtr<CefBrowser> browser, const CefString &mimeType, const CefString &fileName, int64 contentLength, CefRefPtr<CefDownloadHandler> &handler ) { return false; }
	virtual bool GetAuthCredentials( CefRefPtr<CefBrowser> browser, bool isProxy, const CefString &host, int port, const CefString &realm, const CefString &scheme, CefString &username, CefString &password ) { return false; }
};

#endif // CEF_INCLUDE_CEF_REQUEST_HANDLER_H
