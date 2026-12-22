#ifndef CEF_INCLUDE_CEF_MENU_HANDLER_H
#define CEF_INCLUDE_CEF_MENU_HANDLER_H

#include "include/cef_base.h"

class CefMenuHandler : public virtual CefBase
{
public:
	typedef cef_menu_id_t MenuId;
	virtual bool OnBeforeMenu( CefRefPtr<CefBrowser> browser, const CefMenuInfo &menuInfo ) { return false; }
	virtual void GetMenuLabel( CefRefPtr<CefBrowser> browser, MenuId menuId, CefString &label ) {}
	virtual bool OnMenuAction( CefRefPtr<CefBrowser> browser, MenuId menuId ) { return false; }
};

#endif // CEF_INCLUDE_CEF_MENU_HANDLER_H
