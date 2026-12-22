#include "libcef_dll/cpptoc/scheme_handler_cpptoc.h"
#include "libcef_dll/ctocpp/request_ctocpp.h"
#include "libcef_dll/ctocpp/response_ctocpp.h"
#include "libcef_dll/ctocpp/scheme_handler_callback_ctocpp.h"

int scheme_handler_process_request( struct _cef_scheme_handler_t *self, struct _cef_request_t *request, struct _cef_scheme_handler_callback_t *callback )
{
	if ( !self )
		return 0;
	if ( !request )
		return 0;
	if ( !callback )
		return 0;

	bool handled = CefSchemeHandlerCppToC::Get( self )->ProcessRequest( CefRequestCToCpp::Wrap( request ), CefSchemeHandlerCallbackCToCpp::Wrap( callback ) );
	return handled ? 1 : 0;
}

void scheme_handler_get_response_headers( struct _cef_scheme_handler_t *self, struct _cef_response_t *response, int64 *responseLength, cef_string_t *redirectUrl )
{
	if ( !self )
		return;
	if ( !response )
		return;
	if ( !responseLength )
		return;
	if ( !redirectUrl )
		return;

	int64 responseLengthValue = *responseLength;
	CefString redirectUrlValue( redirectUrl );

	CefSchemeHandlerCppToC::Get( self )->GetResponseHeaders( CefResponseCToCpp::Wrap( response ), responseLengthValue, redirectUrlValue );
	*responseLength = responseLengthValue;
}

int scheme_handler_read_response( struct _cef_scheme_handler_t *self, void *dataOut, int bytesToRead, int *bytesRead, struct _cef_scheme_handler_callback_t *callback )
{
	if ( !self )
		return 0;
	if ( !dataOut )
		return 0;
	if ( !bytesRead )
		return 0;
	if ( !callback )
		return 0;

	int bytesReadValue = *bytesRead;

	bool handled = CefSchemeHandlerCppToC::Get( self )->ReadResponse( dataOut, bytesToRead, bytesReadValue, CefSchemeHandlerCallbackCToCpp::Wrap( callback ) );
	*bytesRead = bytesReadValue;
	return handled ? 1 : 0;
}

void scheme_handler_cancel( struct _cef_scheme_handler_t *self )
{
	if ( !self )
		return;

	CefSchemeHandlerCppToC::Get( self )->Cancel();
}

CefSchemeHandlerCppToC::CefSchemeHandlerCppToC( CefSchemeHandler *object )
	: CefCppToC<CefSchemeHandlerCppToC, CefSchemeHandler, cef_scheme_handler_t>( object )
{
	GetStruct()->process_request = scheme_handler_process_request;
	GetStruct()->get_response_headers = scheme_handler_get_response_headers;
	GetStruct()->read_response = scheme_handler_read_response;
	GetStruct()->cancel = scheme_handler_cancel;
}
