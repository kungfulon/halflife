#include "libcef_dll/ctocpp/security_details_ctocpp.h"

bool CefSecurityDetailsCToCpp::BIsEVCert()
{
	cef_security_details_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, bis_evcert ) )
		return false;
	int result = GetStruct()->bis_evcert( GetStruct() );
	return result != 0;
}

int CefSecurityDetailsCToCpp::NCertBits()
{
	cef_security_details_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, ncert_bits ) )
		return 0;
	return GetStruct()->ncert_bits( GetStruct() );
}

CefString CefSecurityDetailsCToCpp::PchCertCommonName()
{
	cef_security_details_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, pch_cert_common_name ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->pch_cert_common_name( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefString CefSecurityDetailsCToCpp::PchCertIssuer()
{
	cef_security_details_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, pch_cert_issuer ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->pch_cert_issuer( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

int CefSecurityDetailsCToCpp::TCertExpiry()
{
	cef_security_details_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, tcert_expiry ) )
		return 0;
	return GetStruct()->tcert_expiry( GetStruct() );
}

bool CefSecurityDetailsCToCpp::BHasCertError()
{
	cef_security_details_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, bhas_cert_error ) )
		return false;
	int result = GetStruct()->bhas_cert_error( GetStruct() );
	return result != 0;
}

bool CefSecurityDetailsCToCpp::BIsSecure()
{
	cef_security_details_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, bis_secure ) )
		return false;
	int result = GetStruct()->bis_secure( GetStruct() );
	return result != 0;
}
