#ifndef CEF_INCLUDE_CEF_STREAM_H
#define CEF_INCLUDE_CEF_STREAM_H

#include "include/cef_base.h"

class CefStreamReader : public virtual CefBase
{
public:
	static CefRefPtr<CefStreamReader> CreateForFile( const CefString &fileName );
	static CefRefPtr<CefStreamReader> CreateForData( void *data, unsigned int size );
	static CefRefPtr<CefStreamReader> CreateForHandler( CefRefPtr<CefReadHandler> handler );

	virtual size_t Read( void *, unsigned int, unsigned int ) = 0;
	virtual int Seek( long long, int ) = 0;
	virtual int64 Tell() = 0;
	virtual int Eof() = 0;
};

class CefReadHandler : public virtual CefBase
{
public:
	virtual size_t Read( void *, unsigned int, unsigned int ) = 0;
	virtual int Seek( long long, int ) = 0;
	virtual int64 Tell() = 0;
	virtual int Eof() = 0;
};

#endif // CEF_INCLUDE_CEF_STREAM_H
