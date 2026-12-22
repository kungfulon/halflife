#ifndef CEF_LIBCEF_DLL_CTOCPP_REQUEST_CTOCPP_H
#define CEF_LIBCEF_DLL_CTOCPP_REQUEST_CTOCPP_H

#include "libcef_dll/ctocpp/ctocpp.h"
#include "include/cef_request.h"
#include "include/capi/cef_request_capi.h"

class CefRequestCToCpp : public CefCToCpp<CefRequestCToCpp, CefRequest, cef_request_t>
{
public:
	explicit CefRequestCToCpp( cef_request_t *s ) : CefCToCpp<CefRequestCToCpp, CefRequest, cef_request_t>( s ) {}
	virtual ~CefRequestCToCpp() {}

	virtual CefString GetURL();
	virtual void SetURL( const CefString &url );
	virtual CefString GetMethod();
	virtual void SetMethod( const CefString &method );
	virtual CefRefPtr<CefPostData> GetPostData();
	virtual void SetPostData( CefRefPtr<CefPostData> postData );
	virtual void GetHeaderMap( HeaderMap &headerMap );
	virtual void SetHeaderMap( const HeaderMap &headerMap );
	virtual void Set( const CefString &url, const CefString &method, CefRefPtr<CefPostData> postData, const HeaderMap &headerMap );
	virtual cef_weburlrequest_flags_t GetFlags();
	virtual void SetFlags( cef_weburlrequest_flags_t flags );
	virtual CefString GetFirstPartyForCookies();
	virtual void SetFirstPartyForCookies( const CefString &url );
	virtual void SetSecurityDetails( CefRefPtr<CefSecurityDetails> details );
	virtual bool BIsSecureRequest();
	virtual CefRefPtr<CefSecurityDetails> SecurityDetails();
};

#endif // CEF_LIBCEF_DLL_CTOCPP_REQUEST_CTOCPP_H
