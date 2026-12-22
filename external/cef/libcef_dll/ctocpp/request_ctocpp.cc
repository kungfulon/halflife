#include "libcef_dll/ctocpp/request_ctocpp.h"
#include "libcef_dll/ctocpp/post_data_ctocpp.h"
#include "libcef_dll/ctocpp/security_details_ctocpp.h"
#include "libcef_dll/transfer_util.h"

CefRefPtr<CefRequest> CefRequest::CreateRequest()
{
	cef_request_t *result = cef_request_create();
	return CefRequestCToCpp::Wrap( result );
}

CefString CefRequestCToCpp::GetURL()
{
	cef_request_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_url ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_url( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

void CefRequestCToCpp::SetURL( const CefString &url )
{
	cef_request_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_url ) )
		return;
	if ( url.empty() )
		return;
	GetStruct()->set_url( GetStruct(), url.GetStruct() );
}

CefString CefRequestCToCpp::GetMethod()
{
	cef_request_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_method ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_method( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

void CefRequestCToCpp::SetMethod( const CefString &method )
{
	cef_request_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_method ) )
		return;
	if ( method.empty() )
		return;
	GetStruct()->set_method( GetStruct(), method.GetStruct() );
}

CefString CefRequestCToCpp::GetFirstPartyForCookies()
{
	cef_request_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_first_party_for_cookies ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_first_party_for_cookies( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

void CefRequestCToCpp::SetPostData( CefRefPtr<CefPostData> postData )
{
	cef_request_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_post_data ) )
		return;
	if ( !postData.get() )
		return;
	GetStruct()->set_post_data( GetStruct(), CefPostDataCToCpp::Unwrap( postData ) );
}

void CefRequestCToCpp::GetHeaderMap( HeaderMap &headerMap )
{
	cef_request_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_header_map ) )
		return;

	cef_string_multimap_t multimap = cef_string_multimap_alloc();
	if ( multimap )
		transfer_string_multimap_contents( headerMap, multimap );

	GetStruct()->get_header_map( GetStruct(), multimap );

	if ( multimap )
	{
		headerMap.clear();
		transfer_string_multimap_contents( multimap, headerMap );
		cef_string_multimap_free( multimap );
	}
}

void CefRequestCToCpp::SetHeaderMap( const HeaderMap &headerMap )
{
	cef_request_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_header_map ) )
		return;

	cef_string_multimap_t multimap = cef_string_multimap_alloc();
	if ( multimap )
		transfer_string_multimap_contents( headerMap, multimap );

	GetStruct()->set_header_map( GetStruct(), multimap );

	if ( multimap )
		cef_string_multimap_free( multimap );
}

void CefRequestCToCpp::Set( const CefString &url, const CefString &method, CefRefPtr<CefPostData> postData, const HeaderMap &headerMap )
{
	cef_request_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set ) )
		return;
	if ( url.empty() )
		return;
	if ( method.empty() )
		return;

	cef_string_multimap_t multimap = cef_string_multimap_alloc();
	if ( multimap )
		transfer_string_multimap_contents( headerMap, multimap );

	GetStruct()->set( GetStruct(), url.GetStruct(), method.GetStruct(), CefPostDataCToCpp::Unwrap( postData ), multimap );

	if ( multimap )
		cef_string_multimap_free( multimap );
}

bool CefRequestCToCpp::BIsSecureRequest()
{
	cef_request_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, bis_secure_request ) )
		return false;
	int result = GetStruct()->bis_secure_request( GetStruct() );
	return result > 0;
}

void CefRequestCToCpp::SetFlags( cef_weburlrequest_flags_t flags )
{
	cef_request_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_flags ) )
		return;
	GetStruct()->set_flags( GetStruct(), flags );
}

CefRefPtr<CefSecurityDetails> CefRequestCToCpp::SecurityDetails()
{
	cef_request_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, security_details ) )
		return CefRefPtr<CefSecurityDetails>();

	struct _cef_security_details_t *result = GetStruct()->security_details( GetStruct() );
	if ( result )
		return CefSecurityDetailsCToCpp::Wrap( result );
	return NULL;
}

void CefRequestCToCpp::SetFirstPartyForCookies( const CefString &url )
{
	cef_request_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_first_party_for_cookies ) )
		return;
	if ( url.empty() )
		return;
	GetStruct()->set_first_party_for_cookies( GetStruct(), url.GetStruct() );
}

void CefRequestCToCpp::SetSecurityDetails( CefRefPtr<CefSecurityDetails> details )
{
	cef_request_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_security_details ) )
		return;

	cef_security_details_t *value = CefSecurityDetailsCToCpp::Unwrap( details );
	GetStruct()->set_security_details( GetStruct(), value );
}

cef_weburlrequest_flags_t CefRequestCToCpp::GetFlags()
{
	cef_request_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_flags ) )
		return (cef_weburlrequest_flags_t)0;
	return GetStruct()->get_flags( GetStruct() );
}

CefRefPtr<CefPostData> CefRequestCToCpp::GetPostData()
{
	cef_request_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_post_data ) )
		return NULL;

	struct _cef_post_data_t *result = GetStruct()->get_post_data( GetStruct() );
	return CefPostDataCToCpp::Wrap( result );
}
