#include "libcef_dll/cpptoc/permission_handler_cpptoc.h"
#include "libcef_dll/ctocpp/browser_ctocpp.h"
#include "libcef_dll/ctocpp/frame_ctocpp.h"

int permission_handler_on_before_script_extension_load( struct _cef_permission_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, const cef_string_t *extensionName )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !frame )
		return 0;
	if ( !extensionName )
		return 0;

	bool result = CefPermissionHandlerCppToC::Get( self )->OnBeforeScriptExtensionLoad( CefBrowserCToCpp::Wrap( browser ), CefFrameCToCpp::Wrap( frame ), CefString( extensionName ) );
	return result ? 1 : 0;
}

CefPermissionHandlerCppToC::CefPermissionHandlerCppToC( CefPermissionHandler *object )
	: CefCppToC<CefPermissionHandlerCppToC, CefPermissionHandler, cef_permission_handler_t>( object )
{
	GetStruct()->on_before_script_extension_load = permission_handler_on_before_script_extension_load;
}
