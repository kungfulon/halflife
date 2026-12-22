#include "libcef_dll/cpptoc/focus_handler_cpptoc.h"
#include "libcef_dll/ctocpp/browser_ctocpp.h"
#include "libcef_dll/ctocpp/domnode_ctocpp.h"
#include "libcef_dll/ctocpp/frame_ctocpp.h"

void focus_handler_on_take_focus( struct _cef_focus_handler_t *self, struct _cef_browser_t *browser, int next )
{
	if ( !self )
		return;
	if ( !browser )
		return;

	CefFocusHandlerCppToC::Get( self )->OnTakeFocus( CefBrowserCToCpp::Wrap( browser ), next != 0 );
}

int focus_handler_on_set_focus( struct _cef_focus_handler_t *self, struct _cef_browser_t *browser, cef_handler_focus_source_t source )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;

	bool handled = CefFocusHandlerCppToC::Get( self )->OnSetFocus( CefBrowserCToCpp::Wrap( browser ), source );
	return handled ? 1 : 0;
}

void focus_handler_on_focused_node_changed( struct _cef_focus_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, struct _cef_domnode_t *node )
{
	if ( !self )
		return;
	if ( !browser )
		return;

	CefFocusHandlerCppToC::Get( self )->OnFocusedNodeChanged( CefBrowserCToCpp::Wrap( browser ), CefFrameCToCpp::Wrap( frame ), CefDOMNodeCToCpp::Wrap( node ) );
}

CefFocusHandlerCppToC::CefFocusHandlerCppToC( CefFocusHandler *object )
	: CefCppToC<CefFocusHandlerCppToC, CefFocusHandler, cef_focus_handler_t>( object )
{
	GetStruct()->on_take_focus = focus_handler_on_take_focus;
	GetStruct()->on_set_focus = focus_handler_on_set_focus;
	GetStruct()->on_focused_node_changed = focus_handler_on_focused_node_changed;
}
