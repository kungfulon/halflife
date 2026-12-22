#include "libcef_dll/cpptoc/client_cpptoc.h"
#include "libcef_dll/cpptoc/display_handler_cpptoc.h"
#include "libcef_dll/cpptoc/drag_handler_cpptoc.h"
#include "libcef_dll/cpptoc/find_handler_cpptoc.h"
#include "libcef_dll/cpptoc/focus_handler_cpptoc.h"
#include "libcef_dll/cpptoc/jsdialog_handler_cpptoc.h"
#include "libcef_dll/cpptoc/keyboard_handler_cpptoc.h"
#include "libcef_dll/cpptoc/life_span_handler_cpptoc.h"
#include "libcef_dll/cpptoc/load_handler_cpptoc.h"
#include "libcef_dll/cpptoc/menu_handler_cpptoc.h"
#include "libcef_dll/cpptoc/permission_handler_cpptoc.h"
#include "libcef_dll/cpptoc/print_handler_cpptoc.h"
#include "libcef_dll/cpptoc/render_handler_cpptoc.h"
#include "libcef_dll/cpptoc/request_handler_cpptoc.h"
#include "libcef_dll/cpptoc/v8context_handler_cpptoc.h"

struct _cef_life_span_handler_t *client_get_life_span_handler( struct _cef_client_t *self )
{
	if ( !self )
		return NULL;

	CefRefPtr<CefLifeSpanHandler> result = CefClientCppToC::Get( self )->GetLifeSpanHandler();
	return CefLifeSpanHandlerCppToC::Wrap( result );
}

struct _cef_load_handler_t *client_get_load_handler( struct _cef_client_t *self )
{
	if ( !self )
		return NULL;

	CefRefPtr<CefLoadHandler> result = CefClientCppToC::Get( self )->GetLoadHandler();
	return CefLoadHandlerCppToC::Wrap( result );
}

struct _cef_request_handler_t *client_get_request_handler( struct _cef_client_t *self )
{
	if ( !self )
		return NULL;

	CefRefPtr<CefRequestHandler> result = CefClientCppToC::Get( self )->GetRequestHandler();
	return CefRequestHandlerCppToC::Wrap( result );
}

struct _cef_display_handler_t *client_get_display_handler( struct _cef_client_t *self )
{
	if ( !self )
		return NULL;

	CefRefPtr<CefDisplayHandler> result = CefClientCppToC::Get( self )->GetDisplayHandler();
	return CefDisplayHandlerCppToC::Wrap( result );
}

struct _cef_focus_handler_t *client_get_focus_handler( struct _cef_client_t *self )
{
	if ( !self )
		return NULL;

	CefRefPtr<CefFocusHandler> result = CefClientCppToC::Get( self )->GetFocusHandler();
	return CefFocusHandlerCppToC::Wrap( result );
}

struct _cef_keyboard_handler_t *client_get_keyboard_handler( struct _cef_client_t *self )
{
	if ( !self )
		return NULL;

	CefRefPtr<CefKeyboardHandler> result = CefClientCppToC::Get( self )->GetKeyboardHandler();
	return CefKeyboardHandlerCppToC::Wrap( result );
}

struct _cef_menu_handler_t *client_get_menu_handler( struct _cef_client_t *self )
{
	if ( !self )
		return NULL;

	CefRefPtr<CefMenuHandler> result = CefClientCppToC::Get( self )->GetMenuHandler();
	return CefMenuHandlerCppToC::Wrap( result );
}

struct _cef_permission_handler_t *client_get_permission_handler( struct _cef_client_t *self )
{
	if ( !self )
		return NULL;

	CefRefPtr<CefPermissionHandler> result = CefClientCppToC::Get( self )->GetPermissionHandler();
	return CefPermissionHandlerCppToC::Wrap( result );
}

struct _cef_print_handler_t *client_get_print_handler( struct _cef_client_t *self )
{
	if ( !self )
		return NULL;

	CefRefPtr<CefPrintHandler> result = CefClientCppToC::Get( self )->GetPrintHandler();
	return CefPrintHandlerCppToC::Wrap( result );
}

struct _cef_find_handler_t *client_get_find_handler( struct _cef_client_t *self )
{
	if ( !self )
		return NULL;

	CefRefPtr<CefFindHandler> result = CefClientCppToC::Get( self )->GetFindHandler();
	return CefFindHandlerCppToC::Wrap( result );
}

struct _cef_jsdialog_handler_t *client_get_jsdialog_handler( struct _cef_client_t *self )
{
	if ( !self )
		return NULL;

	CefRefPtr<CefJSDialogHandler> result = CefClientCppToC::Get( self )->GetJSDialogHandler();
	return CefJSDialogHandlerCppToC::Wrap( result );
}

struct _cef_v8context_handler_t *client_get_v8context_handler( struct _cef_client_t *self )
{
	if ( !self )
		return NULL;

	CefRefPtr<CefV8ContextHandler> result = CefClientCppToC::Get( self )->GetV8ContextHandler();
	return CefV8ContextHandlerCppToC::Wrap( result );
}

struct _cef_render_handler_t *client_get_render_handler( struct _cef_client_t *self )
{
	if ( !self )
		return NULL;

	CefRefPtr<CefRenderHandler> result = CefClientCppToC::Get( self )->GetRenderHandler();
	return CefRenderHandlerCppToC::Wrap( result );
}

struct _cef_drag_handler_t *client_get_drag_handler( struct _cef_client_t *self )
{
	if ( !self )
		return NULL;

	CefRefPtr<CefDragHandler> result = CefClientCppToC::Get( self )->GetDragHandler();
	return CefDragHandlerCppToC::Wrap( result );
}

CefClientCppToC::CefClientCppToC( CefClient *object )
	: CefCppToC<CefClientCppToC, CefClient, cef_client_t>( object )
{
	GetStruct()->get_life_span_handler = client_get_life_span_handler;
	GetStruct()->get_load_handler = client_get_load_handler;
	GetStruct()->get_request_handler = client_get_request_handler;
	GetStruct()->get_display_handler = client_get_display_handler;
	GetStruct()->get_focus_handler = client_get_focus_handler;
	GetStruct()->get_keyboard_handler = client_get_keyboard_handler;
	GetStruct()->get_menu_handler = client_get_menu_handler;
	GetStruct()->get_permission_handler = client_get_permission_handler;
	GetStruct()->get_print_handler = client_get_print_handler;
	GetStruct()->get_find_handler = client_get_find_handler;
	GetStruct()->get_jsdialog_handler = client_get_jsdialog_handler;
	GetStruct()->get_v8context_handler = client_get_v8context_handler;
	GetStruct()->get_render_handler = client_get_render_handler;
	GetStruct()->get_drag_handler = client_get_drag_handler;
}
