#ifndef CEF_INCLUDE_CEF_JSDIALOG_HANDLER_H
#define CEF_INCLUDE_CEF_JSDIALOG_HANDLER_H

#include "include/cef_base.h"

class CefJSDialogHandler : public virtual CefBase
{
public:
	virtual bool OnJSAlert( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString &message ) { return false; }
	virtual bool OnJSConfirm( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString &message, bool &retval ) { return false; }
	virtual bool OnJSPrompt( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString &message, const CefString &defaultValue, bool &retval, CefString &result ) { return false; }
};

#endif // CEF_INCLUDE_CEF_JSDIALOG_HANDLER_H
