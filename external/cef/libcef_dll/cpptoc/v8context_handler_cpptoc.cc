#include "libcef_dll/cpptoc/v8context_handler_cpptoc.h"
#include "libcef_dll/ctocpp/browser_ctocpp.h"
#include "libcef_dll/ctocpp/frame_ctocpp.h"
#include "libcef_dll/ctocpp/v8context_ctocpp.h"

void v8context_handler_on_context_created( struct _cef_v8context_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, struct _cef_v8context_t *context )
{
	if ( !self )
		return;
	if ( !browser )
		return;
	if ( !frame )
		return;
	if ( !context )
		return;

	CefV8ContextHandlerCppToC::Get( self )->OnContextCreated( CefBrowserCToCpp::Wrap( browser ), CefFrameCToCpp::Wrap( frame ), CefV8ContextCToCpp::Wrap( context ) );
}

void v8context_handler_on_context_released( struct _cef_v8context_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, struct _cef_v8context_t *context )
{
	if ( !self )
		return;
	if ( !browser )
		return;
	if ( !frame )
		return;
	if ( !context )
		return;

	CefV8ContextHandlerCppToC::Get( self )->OnContextReleased( CefBrowserCToCpp::Wrap( browser ), CefFrameCToCpp::Wrap( frame ), CefV8ContextCToCpp::Wrap( context ) );
}

CefV8ContextHandlerCppToC::CefV8ContextHandlerCppToC( CefV8ContextHandler *object )
	: CefCppToC<CefV8ContextHandlerCppToC, CefV8ContextHandler, cef_v8context_handler_t>( object )
{
	GetStruct()->on_context_created = v8context_handler_on_context_created;
	GetStruct()->on_context_released = v8context_handler_on_context_released;
}
