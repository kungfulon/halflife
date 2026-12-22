#ifndef CEF_INCLUDE_CEF_PERMISSION_HANDLER_H
#define CEF_INCLUDE_CEF_PERMISSION_HANDLER_H

#include "include/cef_base.h"

class CefPermissionHandler : public virtual CefBase
{
public:
	virtual bool OnBeforeScriptExtensionLoad( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString &extensionName ) { return false; }
};

#endif // CEF_INCLUDE_CEF_PERMISSION_HANDLER_H
