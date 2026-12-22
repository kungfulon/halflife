#include "libcef_dll/ctocpp/post_data_element_ctocpp.h"

CefRefPtr<CefPostDataElement> CefPostDataElement::CreatePostDataElement()
{
	cef_post_data_element_t *result = cef_post_data_element_create();
	return CefPostDataElementCToCpp::Wrap( result );
}

size_t CefPostDataElementCToCpp::GetBytes( unsigned int size, void *bytes )
{
	cef_post_data_element_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_bytes ) )
		return 0;
	if ( !bytes )
		return 0;
	return GetStruct()->get_bytes( GetStruct(), size, bytes );
}

void CefPostDataElementCToCpp::SetToFile( const CefString &fileName )
{
	cef_post_data_element_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_to_file ) )
		return;
	if ( fileName.empty() )
		return;
	GetStruct()->set_to_file( GetStruct(), fileName.GetStruct() );
}

size_t CefPostDataElementCToCpp::GetBytesCount()
{
	cef_post_data_element_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_bytes_count ) )
		return 0;
	return GetStruct()->get_bytes_count( GetStruct() );
}

cef_postdataelement_type_t CefPostDataElementCToCpp::GetType()
{
	cef_post_data_element_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_type ) )
		return (cef_postdataelement_type_t)0;
	return GetStruct()->get_type( GetStruct() );
}

CefString CefPostDataElementCToCpp::GetFile()
{
	cef_post_data_element_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_file ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_file( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

void CefPostDataElementCToCpp::SetToBytes( unsigned int size, const void *bytes )
{
	cef_post_data_element_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_to_bytes ) )
		return;
	if ( !bytes )
		return;
	GetStruct()->set_to_bytes( GetStruct(), size, bytes );
}

void CefPostDataElementCToCpp::SetToEmpty()
{
	cef_post_data_element_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_to_empty ) )
		return;
	GetStruct()->set_to_empty( GetStruct() );
}
