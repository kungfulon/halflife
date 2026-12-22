#include "libcef_dll/ctocpp/v8exception_ctocpp.h"

CefString CefV8ExceptionCToCpp::GetMessage()
{
	cef_v8exception_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_message ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_message( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefString CefV8ExceptionCToCpp::GetSourceLine()
{
	cef_v8exception_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_source_line ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_source_line( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefString CefV8ExceptionCToCpp::GetScriptResourceName()
{
	cef_v8exception_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_script_resource_name ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_script_resource_name( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

int CefV8ExceptionCToCpp::GetEndColumn()
{
	cef_v8exception_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_end_column ) )
		return 0;
	return GetStruct()->get_end_column( GetStruct() );
}

int CefV8ExceptionCToCpp::GetStartColumn()
{
	cef_v8exception_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_start_column ) )
		return 0;
	return GetStruct()->get_start_column( GetStruct() );
}

int CefV8ExceptionCToCpp::GetEndPosition()
{
	cef_v8exception_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_end_position ) )
		return 0;
	return GetStruct()->get_end_position( GetStruct() );
}

int CefV8ExceptionCToCpp::GetStartPosition()
{
	cef_v8exception_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_start_position ) )
		return 0;
	return GetStruct()->get_start_position( GetStruct() );
}

int CefV8ExceptionCToCpp::GetLineNumber()
{
	cef_v8exception_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_line_number ) )
		return 0;
	return GetStruct()->get_line_number( GetStruct() );
}
