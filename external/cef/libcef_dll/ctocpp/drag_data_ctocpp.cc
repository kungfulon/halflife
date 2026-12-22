#include "libcef_dll/ctocpp/drag_data_ctocpp.h"
#include "libcef_dll/transfer_util.h"

bool CefDragDataCToCpp::IsFile()
{
	cef_drag_data_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_file ) )
		return false;
	int result = GetStruct()->is_file( GetStruct() );
	return result != 0;
}

bool CefDragDataCToCpp::IsFragment()
{
	cef_drag_data_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_fragment ) )
		return false;
	int result = GetStruct()->is_fragment( GetStruct() );
	return result != 0;
}

bool CefDragDataCToCpp::IsLink()
{
	cef_drag_data_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_link ) )
		return false;
	int result = GetStruct()->is_link( GetStruct() );
	return result != 0;
}

CefString CefDragDataCToCpp::GetLinkURL()
{
	cef_drag_data_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_link_url ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_link_url( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefString CefDragDataCToCpp::GetLinkTitle()
{
	cef_drag_data_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_link_title ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_link_title( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefString CefDragDataCToCpp::GetLinkMetadata()
{
	cef_drag_data_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_link_metadata ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_link_metadata( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefString CefDragDataCToCpp::GetFragmentText()
{
	cef_drag_data_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_fragment_text ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_fragment_text( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefString CefDragDataCToCpp::GetFragmentHtml()
{
	cef_drag_data_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_fragment_html ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_fragment_html( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefString CefDragDataCToCpp::GetFragmentBaseURL()
{
	cef_drag_data_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_fragment_base_url ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_fragment_base_url( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefString CefDragDataCToCpp::GetFileExtension()
{
	cef_drag_data_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_file_extension ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_file_extension( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefString CefDragDataCToCpp::GetFileName()
{
	cef_drag_data_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_file_name ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_file_name( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

bool CefDragDataCToCpp::GetFileNames( std::vector<CefString> &names )
{
	cef_drag_data_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_file_names ) )
		return false;

	cef_string_list_t list = cef_string_list_alloc();
	if ( list )
		transfer_string_list_contents( names, list );

	int result = GetStruct()->get_file_names( GetStruct(), list );

	if ( list )
	{
		names.clear();
		transfer_string_list_contents( list, names );
		cef_string_list_free( list );
	}
	return result != 0;
}
