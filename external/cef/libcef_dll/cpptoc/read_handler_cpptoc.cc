#include "libcef_dll/cpptoc/read_handler_cpptoc.h"

size_t read_handler_read( struct _cef_read_handler_t *self, void *ptr, size_t size, size_t n )
{
	if ( !self )
		return 0;
	if ( !ptr )
		return 0;

	return CefReadHandlerCppToC::Get( self )->Read( ptr, size, n );
}

int read_handler_seek( struct _cef_read_handler_t *self, int64 offset, int whence )
{
	if ( !self )
		return 0;

	return CefReadHandlerCppToC::Get( self )->Seek( offset, whence );
}

int64 read_handler_tell( struct _cef_read_handler_t *self )
{
	if ( !self )
		return 0;

	return CefReadHandlerCppToC::Get( self )->Tell();
}

int read_handler_eof( struct _cef_read_handler_t *self )
{
	if ( !self )
		return 0;

	return CefReadHandlerCppToC::Get( self )->Eof();
}

CefReadHandlerCppToC::CefReadHandlerCppToC( CefReadHandler *object )
	: CefCppToC<CefReadHandlerCppToC, CefReadHandler, cef_read_handler_t>( object )
{
	GetStruct()->read = read_handler_read;
	GetStruct()->seek = read_handler_seek;
	GetStruct()->tell = read_handler_tell;
	GetStruct()->eof = read_handler_eof;
}
