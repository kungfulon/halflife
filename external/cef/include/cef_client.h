#ifndef CEF_INCLUDE_CEF_CLIENT_H
#define CEF_INCLUDE_CEF_CLIENT_H

#include "include/cef_base.h"
#include "include/cef_life_span_handler.h"
#include "include/cef_load_handler.h"
#include "include/cef_request_handler.h"
#include "include/cef_display_handler.h"
#include "include/cef_focus_handler.h"
#include "include/cef_keyboard_handler.h"
#include "include/cef_menu_handler.h"
#include "include/cef_permission_handler.h"
#include "include/cef_print_handler.h"
#include "include/cef_find_handler.h"
#include "include/cef_jsdialog_handler.h"
#include "include/cef_v8context_handler.h"
#include "include/cef_render_handler.h"
#include "include/cef_drag_handler.h"

class CefClient : public virtual CefBase
{
public:
	virtual CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() { return NULL; }
	virtual CefRefPtr<CefLoadHandler> GetLoadHandler() { return NULL; }
	virtual CefRefPtr<CefRequestHandler> GetRequestHandler() { return NULL; }
	virtual CefRefPtr<CefDisplayHandler> GetDisplayHandler() { return NULL; }
	virtual CefRefPtr<CefFocusHandler> GetFocusHandler() { return NULL; }
	virtual CefRefPtr<CefKeyboardHandler> GetKeyboardHandler() { return NULL; }
	virtual CefRefPtr<CefMenuHandler> GetMenuHandler() { return NULL; }
	virtual CefRefPtr<CefPermissionHandler> GetPermissionHandler() { return NULL; }
	virtual CefRefPtr<CefPrintHandler> GetPrintHandler() { return NULL; }
	virtual CefRefPtr<CefFindHandler> GetFindHandler() { return NULL; }
	virtual CefRefPtr<CefJSDialogHandler> GetJSDialogHandler() { return NULL; }
	virtual CefRefPtr<CefV8ContextHandler> GetV8ContextHandler() { return NULL; }
	virtual CefRefPtr<CefRenderHandler> GetRenderHandler() { return NULL; }
	virtual CefRefPtr<CefDragHandler> GetDragHandler() { return NULL; }
};

#endif // CEF_INCLUDE_CEF_CLIENT_H
