#include "libcef_dll/cpptoc/menu_handler_cpptoc.h"
#include "libcef_dll/ctocpp/browser_ctocpp.h"

int menu_handler_on_before_menu( struct _cef_menu_handler_t *self, struct _cef_browser_t *browser, const struct _cef_menu_info_t *menuInfo )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !menuInfo )
		return 0;

	CefMenuInfo menuInfoValue;
	menuInfoValue.Set( *menuInfo, false );

	bool handled = CefMenuHandlerCppToC::Get( self )->OnBeforeMenu( CefBrowserCToCpp::Wrap( browser ), menuInfoValue );
	return handled ? 1 : 0;
}

void menu_handler_get_menu_label( struct _cef_menu_handler_t *self, struct _cef_browser_t *browser, cef_menu_id_t menuId, cef_string_t *label )
{
	if ( !self )
		return;
	if ( !browser )
		return;
	if ( !label )
		return;

	CefString labelValue( label );

	CefMenuHandlerCppToC::Get( self )->GetMenuLabel( CefBrowserCToCpp::Wrap( browser ), menuId, labelValue );
}

int menu_handler_on_menu_action( struct _cef_menu_handler_t *self, struct _cef_browser_t *browser, cef_menu_id_t menuId )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;

	bool handled = CefMenuHandlerCppToC::Get( self )->OnMenuAction( CefBrowserCToCpp::Wrap( browser ), menuId );
	return handled ? 1 : 0;
}

CefMenuHandlerCppToC::CefMenuHandlerCppToC( CefMenuHandler *object )
	: CefCppToC<CefMenuHandlerCppToC, CefMenuHandler, cef_menu_handler_t>( object )
{
	GetStruct()->on_before_menu = menu_handler_on_before_menu;
	GetStruct()->get_menu_label = menu_handler_get_menu_label;
	GetStruct()->on_menu_action = menu_handler_on_menu_action;
}
