#include "libcef_dll/cpptoc/download_handler_cpptoc.h"

int download_handler_received_data( struct _cef_download_handler_t *self, void *data, int size )
{
	if ( !self )
		return 0;
	if ( !data )
		return 0;

	bool result = CefDownloadHandlerCppToC::Get( self )->ReceivedData( data, size );
	return result ? 1 : 0;
}

void download_handler_complete( struct _cef_download_handler_t *self )
{
	if ( !self )
		return;

	CefDownloadHandlerCppToC::Get( self )->Complete();
}

CefDownloadHandlerCppToC::CefDownloadHandlerCppToC( CefDownloadHandler *object )
	: CefCppToC<CefDownloadHandlerCppToC, CefDownloadHandler, cef_download_handler_t>( object )
{
	GetStruct()->received_data = download_handler_received_data;
	GetStruct()->complete = download_handler_complete;
}
