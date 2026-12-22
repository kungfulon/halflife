#include "libcef_dll/cpptoc/content_filter_cpptoc.h"
#include "libcef_dll/ctocpp/stream_reader_ctocpp.h"

void content_filter_process_data( struct _cef_content_filter_t *self, const void *data, int size, struct _cef_stream_reader_t **substituteData )
{
	if ( !self )
		return;
	if ( !data )
		return;
	if ( !substituteData )
		return;

	CefRefPtr<CefStreamReader> substituteDataValue;
	if ( substituteData && *substituteData )
		substituteDataValue = CefStreamReaderCToCpp::Wrap( *substituteData );
	CefStreamReader *substituteDataOriginal = substituteDataValue.get();

	CefContentFilterCppToC::Get( self )->ProcessData( data, size, substituteDataValue );
	if ( substituteData )
	{
		if ( substituteDataValue.get() )
		{
			if ( substituteDataValue.get() != substituteDataOriginal )
				*substituteData = CefStreamReaderCToCpp::Unwrap( substituteDataValue );
		}
		else
		{
			*substituteData = NULL;
		}
	}
}

void content_filter_drain( struct _cef_content_filter_t *self, struct _cef_stream_reader_t **remainder )
{
	if ( !self )
		return;
	if ( !remainder )
		return;

	CefRefPtr<CefStreamReader> remainderValue;
	if ( *remainder )
		remainderValue = CefStreamReaderCToCpp::Wrap( *remainder );
	CefStreamReader *remainderOriginal = remainderValue.get();

	CefContentFilterCppToC::Get( self )->Drain( remainderValue );
	if ( remainderValue.get() )
	{
		if ( remainderValue.get() != remainderOriginal )
			*remainder = CefStreamReaderCToCpp::Unwrap( remainderValue );
	}
	else
	{
		*remainder = NULL;
	}
}

CefContentFilterCppToC::CefContentFilterCppToC( CefContentFilter *object )
	: CefCppToC<CefContentFilterCppToC, CefContentFilter, cef_content_filter_t>( object )
{
	GetStruct()->process_data = content_filter_process_data;
	GetStruct()->drain = content_filter_drain;
}
