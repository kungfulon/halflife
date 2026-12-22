#include "libcef_dll/ctocpp/response_ctocpp.h"
#include "libcef_dll/transfer_util.h"

void CefResponseCToCpp::SetHeaderMap( const HeaderMap &headerMap )
{
	cef_response_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_header_map ) )
		return;

	cef_string_multimap_t multimap = cef_string_multimap_alloc();
	if ( multimap )
		transfer_string_multimap_contents( headerMap, multimap );

	GetStruct()->set_header_map( GetStruct(), multimap );

	if ( multimap )
		cef_string_multimap_free( multimap );
}

void CefResponseCToCpp::SetStatus( int status )
{
	cef_response_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_status ) )
		return;
	GetStruct()->set_status( GetStruct(), status );
}

CefString CefResponseCToCpp::GetStatusText()
{
	cef_response_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_status_text ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_status_text( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

void CefResponseCToCpp::SetStatusText( const CefString &statusText )
{
	cef_response_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_status_text ) )
		return;
	if ( statusText.empty() )
		return;
	GetStruct()->set_status_text( GetStruct(), statusText.GetStruct() );
}

CefString CefResponseCToCpp::GetMimeType()
{
	cef_response_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_mime_type ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_mime_type( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

void CefResponseCToCpp::SetMimeType( const CefString &mimeType )
{
	cef_response_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_mime_type ) )
		return;
	if ( mimeType.empty() )
		return;
	GetStruct()->set_mime_type( GetStruct(), mimeType.GetStruct() );
}

CefString CefResponseCToCpp::GetHeader( const CefString &name )
{
	cef_response_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_header ) )
		return CefString();
	if ( name.empty() )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_header( GetStruct(), name.GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

void CefResponseCToCpp::GetHeaderMap( HeaderMap &headerMap )
{
	cef_response_t *s = GetStruct();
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

int CefResponseCToCpp::GetStatus()
{
	cef_response_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_status ) )
		return 0;
	return GetStruct()->get_status( GetStruct() );
}
