#ifndef CEF_INCLUDE_CEF_LOAD_HANDLER_H
#define CEF_INCLUDE_CEF_LOAD_HANDLER_H

#include "include/cef_base.h"

class CefLoadHandler : public virtual CefBase
{
public:
	typedef cef_handler_errorcode_t ErrorCode;
	virtual void OnLoadStart( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, bool bIsNewNavigation ) {}
	virtual void OnLoadEnd( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, int httpStatusCode, CefRefPtr<CefRequest> req ) {}
	virtual bool OnLoadError( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, ErrorCode errorCode, const CefString &failedUrl, CefString &errorText ) { return false; }
};

#endif // CEF_INCLUDE_CEF_LOAD_HANDLER_H
