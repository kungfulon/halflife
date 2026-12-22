#include "libcef_dll/cpptoc/jsdialog_handler_cpptoc.h"
#include "libcef_dll/ctocpp/browser_ctocpp.h"
#include "libcef_dll/ctocpp/frame_ctocpp.h"

int jsdialog_handler_on_jsalert( struct _cef_jsdialog_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, const cef_string_t *message )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !frame )
		return 0;
	if ( !message )
		return 0;

	bool handled = CefJSDialogHandlerCppToC::Get( self )->OnJSAlert( CefBrowserCToCpp::Wrap( browser ), CefFrameCToCpp::Wrap( frame ), CefString( message ) );
	return handled ? 1 : 0;
}

int jsdialog_handler_on_jsconfirm( struct _cef_jsdialog_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, const cef_string_t *message, int *retval )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !frame )
		return 0;
	if ( !message )
		return 0;
	if ( !retval )
		return 0;

	bool retvalValue = *retval != 0;

	bool handled = CefJSDialogHandlerCppToC::Get( self )->OnJSConfirm( CefBrowserCToCpp::Wrap( browser ), CefFrameCToCpp::Wrap( frame ), CefString( message ), retvalValue );
	*retval = retvalValue ? 1 : 0;
	return handled ? 1 : 0;
}

int jsdialog_handler_on_jsprompt( struct _cef_jsdialog_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, const cef_string_t *message, const cef_string_t *defaultValue, int *retval, cef_string_t *result )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !frame )
		return 0;
	if ( !message )
		return 0;
	if ( !defaultValue )
		return 0;
	if ( !retval )
		return 0;
	if ( !result )
		return 0;

	bool retvalValue = *retval != 0;
	CefString resultValue;
	if ( result )
		resultValue.Attach( result, false );

	bool handled = CefJSDialogHandlerCppToC::Get( self )->OnJSPrompt( CefBrowserCToCpp::Wrap( browser ), CefFrameCToCpp::Wrap( frame ), CefString( message ), CefString( defaultValue ), retvalValue, resultValue );
	*retval = retvalValue ? 1 : 0;
	return handled ? 1 : 0;
}

CefJSDialogHandlerCppToC::CefJSDialogHandlerCppToC( CefJSDialogHandler *object )
	: CefCppToC<CefJSDialogHandlerCppToC, CefJSDialogHandler, cef_jsdialog_handler_t>( object )
{
	GetStruct()->on_jsalert = jsdialog_handler_on_jsalert;
	GetStruct()->on_jsconfirm = jsdialog_handler_on_jsconfirm;
	GetStruct()->on_jsprompt = jsdialog_handler_on_jsprompt;
}
