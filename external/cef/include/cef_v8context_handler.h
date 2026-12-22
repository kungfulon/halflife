#ifndef CEF_INCLUDE_CEF_V8CONTEXT_HANDLER_H
#define CEF_INCLUDE_CEF_V8CONTEXT_HANDLER_H

#include "include/cef_base.h"

class CefV8ContextHandler : public virtual CefBase
{
public:
	virtual void OnContextCreated( CefRefPtr<CefBrowser>, CefRefPtr<CefFrame>, CefRefPtr<CefV8Context> ) = 0;
	virtual void OnContextReleased( CefRefPtr<CefBrowser>, CefRefPtr<CefFrame>, CefRefPtr<CefV8Context> ) = 0;
};

#endif // CEF_INCLUDE_CEF_V8CONTEXT_HANDLER_H
