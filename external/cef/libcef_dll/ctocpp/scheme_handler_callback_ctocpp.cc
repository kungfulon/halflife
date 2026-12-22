#include "libcef_dll/ctocpp/scheme_handler_callback_ctocpp.h"

void CefSchemeHandlerCallbackCToCpp::Cancel()
{
	cef_scheme_handler_callback_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, cancel ) )
		return;
	GetStruct()->cancel( GetStruct() );
}

void CefSchemeHandlerCallbackCToCpp::BytesAvailable()
{
	cef_scheme_handler_callback_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, bytes_available ) )
		return;
	GetStruct()->bytes_available( GetStruct() );
}

void CefSchemeHandlerCallbackCToCpp::HeadersAvailable()
{
	cef_scheme_handler_callback_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, headers_available ) )
		return;
	GetStruct()->headers_available( GetStruct() );
}
