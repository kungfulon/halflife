#include "libcef_dll/ctocpp/stream_reader_ctocpp.h"
#include "libcef_dll/cpptoc/read_handler_cpptoc.h"

CefRefPtr<CefStreamReader> CefStreamReader::CreateForFile( const CefString &fileName )
{
	if ( fileName.empty() )
		return NULL;
	cef_stream_reader_t *result = cef_stream_reader_create_for_file( fileName.GetStruct() );
	return CefStreamReaderCToCpp::Wrap( result );
}

CefRefPtr<CefStreamReader> CefStreamReader::CreateForData( void *data, unsigned int size )
{
	if ( !data )
		return NULL;
	cef_stream_reader_t *result = cef_stream_reader_create_for_data( data, size );
	return CefStreamReaderCToCpp::Wrap( result );
}

CefRefPtr<CefStreamReader> CefStreamReader::CreateForHandler( CefRefPtr<CefReadHandler> handler )
{
	if ( !handler.get() )
		return NULL;
	cef_stream_reader_t *result = cef_stream_reader_create_for_handler( CefReadHandlerCppToC::Wrap( handler ) );
	return CefStreamReaderCToCpp::Wrap( result );
}

int CefStreamReaderCToCpp::Eof()
{
	cef_stream_reader_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, eof ) )
		return 0;
	return GetStruct()->eof( GetStruct() );
}

int64 CefStreamReaderCToCpp::Tell()
{
	cef_stream_reader_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, tell ) )
		return 0;
	return GetStruct()->tell( GetStruct() );
}

int CefStreamReaderCToCpp::Seek( long long offset, int whence )
{
	cef_stream_reader_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, seek ) )
		return 0;
	return GetStruct()->seek( GetStruct(), offset, whence );
}

size_t CefStreamReaderCToCpp::Read( void *ptr, unsigned int size, unsigned int n )
{
	cef_stream_reader_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, read ) )
		return 0;
	if ( !ptr )
		return 0;
	return GetStruct()->read( GetStruct(), ptr, size, n );
}
