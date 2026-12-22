#ifndef CEF_LIBCEF_DLL_CTOCPP_RESPONSE_CTOCPP_H
#define CEF_LIBCEF_DLL_CTOCPP_RESPONSE_CTOCPP_H

#include "libcef_dll/ctocpp/ctocpp.h"
#include "include/cef_response.h"
#include "include/capi/cef_response_capi.h"

class CefResponseCToCpp : public CefCToCpp<CefResponseCToCpp, CefResponse, cef_response_t>
{
public:
	explicit CefResponseCToCpp( cef_response_t *s ) : CefCToCpp<CefResponseCToCpp, CefResponse, cef_response_t>( s ) {}
	virtual ~CefResponseCToCpp() {}

	virtual int GetStatus();
	virtual void SetStatus( int status );
	virtual CefString GetStatusText();
	virtual void SetStatusText( const CefString &statusText );
	virtual CefString GetMimeType();
	virtual void SetMimeType( const CefString &mimeType );
	virtual CefString GetHeader( const CefString &name );
	virtual void GetHeaderMap( HeaderMap &headerMap );
	virtual void SetHeaderMap( const HeaderMap &headerMap );
};

#endif // CEF_LIBCEF_DLL_CTOCPP_RESPONSE_CTOCPP_H
