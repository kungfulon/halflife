#ifndef CEF_LIBCEF_DLL_CTOCPP_STREAM_READER_CTOCPP_H
#define CEF_LIBCEF_DLL_CTOCPP_STREAM_READER_CTOCPP_H

#include "libcef_dll/ctocpp/ctocpp.h"
#include "include/cef_stream.h"
#include "include/capi/cef_stream_reader_capi.h"

class CefStreamReaderCToCpp : public CefCToCpp<CefStreamReaderCToCpp, CefStreamReader, cef_stream_reader_t>
{
public:
	explicit CefStreamReaderCToCpp( cef_stream_reader_t *s ) : CefCToCpp<CefStreamReaderCToCpp, CefStreamReader, cef_stream_reader_t>( s ) {}
	virtual ~CefStreamReaderCToCpp() {}

	virtual size_t Read( void *ptr, unsigned int size, unsigned int n );
	virtual int Seek( long long offset, int whence );
	virtual int64 Tell();
	virtual int Eof();
};

#endif // CEF_LIBCEF_DLL_CTOCPP_STREAM_READER_CTOCPP_H
