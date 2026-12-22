#include "libcef_dll/cpptoc/request_handler_cpptoc.h"
#include "libcef_dll/ctocpp/browser_ctocpp.h"
#include "libcef_dll/cpptoc/content_filter_cpptoc.h"
#include "libcef_dll/cpptoc/download_handler_cpptoc.h"
#include "libcef_dll/ctocpp/frame_ctocpp.h"
#include "libcef_dll/ctocpp/request_ctocpp.h"
#include "libcef_dll/ctocpp/response_ctocpp.h"
#include "libcef_dll/ctocpp/stream_reader_ctocpp.h"

int request_handler_on_before_browse( struct _cef_request_handler_t *self, struct _cef_browser_t *browser, struct _cef_frame_t *frame, struct _cef_request_t *request, cef_handler_navtype_t navType, int isRedirect, int isNewTabRequest )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !frame )
		return 0;
	if ( !request )
		return 0;

	bool handled = CefRequestHandlerCppToC::Get( self )->OnBeforeBrowse( CefBrowserCToCpp::Wrap( browser ), CefFrameCToCpp::Wrap( frame ), CefRequestCToCpp::Wrap( request ), navType, isRedirect != 0, isNewTabRequest != 0 );
	return handled ? 1 : 0;
}

int request_handler_on_before_resource_load( struct _cef_request_handler_t *self, struct _cef_browser_t *browser, struct _cef_request_t *request, cef_string_t *redirectUrl, struct _cef_stream_reader_t **resourceStream, struct _cef_response_t *response, int loadFlags )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !request )
		return 0;
	if ( !redirectUrl )
		return 0;
	if ( !resourceStream )
		return 0;
	if ( !response )
		return 0;

	CefString redirectUrlValue( redirectUrl );
	CefRefPtr<CefStreamReader> resourceStreamValue;
	if ( resourceStream && *resourceStream )
		resourceStreamValue = CefStreamReaderCToCpp::Wrap( *resourceStream );
	CefStreamReader *resourceStreamOriginal = resourceStreamValue.get();

	bool handled = CefRequestHandlerCppToC::Get( self )->OnBeforeResourceLoad( CefBrowserCToCpp::Wrap( browser ), CefRequestCToCpp::Wrap( request ), redirectUrlValue, resourceStreamValue, CefResponseCToCpp::Wrap( response ), loadFlags );
	if ( resourceStream )
	{
		if ( resourceStreamValue.get() )
		{
			if ( resourceStreamValue.get() != resourceStreamOriginal )
				*resourceStream = CefStreamReaderCToCpp::Unwrap( resourceStreamValue );
		}
		else
		{
			*resourceStream = NULL;
		}
	}
	return handled ? 1 : 0;
}

void request_handler_on_resource_redirect( struct _cef_request_handler_t *self, struct _cef_browser_t *browser, const cef_string_t *old_url, cef_string_t *new_url )
{
	if ( !self )
		return;
	if ( !browser )
		return;
	if ( !old_url )
		return;
	if ( !new_url )
		return;

	CefString new_urlValue( new_url );

	CefRequestHandlerCppToC::Get( self )->OnResourceRedirect( CefBrowserCToCpp::Wrap( browser ), CefString( old_url ), new_urlValue );
}

void request_handler_on_resource_response( struct _cef_request_handler_t *self, struct _cef_browser_t *browser, const cef_string_t *url, struct _cef_response_t *response, struct _cef_content_filter_t **filter )
{
	if ( !self )
		return;
	if ( !browser )
		return;
	if ( !url )
		return;
	if ( !response )
		return;
	if ( !filter )
		return;

	CefRefPtr<CefContentFilter> filterValue;
	if ( *filter )
		filterValue = CefContentFilterCppToC::Unwrap( *filter );
	CefContentFilter *filterOriginal = filterValue.get();

	CefRequestHandlerCppToC::Get( self )->OnResourceResponse( CefBrowserCToCpp::Wrap( browser ), CefString( url ), CefResponseCToCpp::Wrap( response ), filterValue );
	if ( filterValue.get() )
	{
		if ( filterValue.get() != filterOriginal )
			*filter = CefContentFilterCppToC::Wrap( filterValue );
	}
	else
	{
		*filter = NULL;
	}
}

int request_handler_on_protocol_execution( struct _cef_request_handler_t *self, struct _cef_browser_t *browser, const cef_string_t *url, int *allowOSExecution )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !url )
		return 0;
	if ( !allowOSExecution )
		return 0;

	bool allowOSExecutionValue = *allowOSExecution != 0;

	bool handled = CefRequestHandlerCppToC::Get( self )->OnProtocolExecution( CefBrowserCToCpp::Wrap( browser ), CefString( url ), allowOSExecutionValue );
	*allowOSExecution = allowOSExecutionValue ? 1 : 0;
	return handled ? 1 : 0;
}

int request_handler_get_download_handler( struct _cef_request_handler_t *self, struct _cef_browser_t *browser, const cef_string_t *mimeType, const cef_string_t *fileName, int64 contentLength, struct _cef_download_handler_t **handler )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !mimeType )
		return 0;
	if ( !fileName )
		return 0;
	if ( !handler )
		return 0;

	CefRefPtr<CefDownloadHandler> handlerValue;
	if ( *handler )
		handlerValue = CefDownloadHandlerCppToC::Unwrap( *handler );
	CefDownloadHandler *handlerOriginal = handlerValue.get();

	bool handled = CefRequestHandlerCppToC::Get( self )->GetDownloadHandler( CefBrowserCToCpp::Wrap( browser ), CefString( mimeType ), CefString( fileName ), contentLength, handlerValue );
	if ( handlerValue.get() )
	{
		if ( handlerValue.get() != handlerOriginal )
			*handler = CefDownloadHandlerCppToC::Wrap( handlerValue );
	}
	else
	{
		*handler = NULL;
	}
	return handled ? 1 : 0;
}

int request_handler_get_auth_credentials( struct _cef_request_handler_t *self, struct _cef_browser_t *browser, int isProxy, const cef_string_t *host, int port, const cef_string_t *realm, const cef_string_t *scheme, cef_string_t *username, cef_string_t *password )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;
	if ( !host )
		return 0;
	if ( !scheme )
		return 0;
	if ( !username )
		return 0;
	if ( !password )
		return 0;

	CefString usernameValue( username );
	CefString passwordValue( password );

	bool handled = CefRequestHandlerCppToC::Get( self )->GetAuthCredentials( CefBrowserCToCpp::Wrap( browser ), isProxy != 0, CefString( host ), port, CefString( realm ), CefString( scheme ), usernameValue, passwordValue );
	return handled ? 1 : 0;
}

CefRequestHandlerCppToC::CefRequestHandlerCppToC( CefRequestHandler *object )
	: CefCppToC<CefRequestHandlerCppToC, CefRequestHandler, cef_request_handler_t>( object )
{
	GetStruct()->on_before_browse = request_handler_on_before_browse;
	GetStruct()->on_before_resource_load = request_handler_on_before_resource_load;
	GetStruct()->on_resource_redirect = request_handler_on_resource_redirect;
	GetStruct()->on_resource_response = request_handler_on_resource_response;
	GetStruct()->on_protocol_execution = request_handler_on_protocol_execution;
	GetStruct()->get_download_handler = request_handler_get_download_handler;
	GetStruct()->get_auth_credentials = request_handler_get_auth_credentials;
}
