#include "libcef_dll/cpptoc/domevent_listener_cpptoc.h"
#include "libcef_dll/ctocpp/domevent_ctocpp.h"

void domevent_listener_handle_event( struct _cef_domevent_listener_t *self, struct _cef_domevent_t *event )
{
	if ( !self )
		return;
	if ( !event )
		return;

	CefDOMEventListenerCppToC::Get( self )->HandleEvent( CefDOMEventCToCpp::Wrap( event ) );
}

CefDOMEventListenerCppToC::CefDOMEventListenerCppToC( CefDOMEventListener *object )
	: CefCppToC<CefDOMEventListenerCppToC, CefDOMEventListener, cef_domevent_listener_t>( object )
{
	GetStruct()->handle_event = domevent_listener_handle_event;
}
