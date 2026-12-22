#ifndef CEF_LIBCEF_DLL_CTOCPP_SECURITY_DETAILS_CTOCPP_H
#define CEF_LIBCEF_DLL_CTOCPP_SECURITY_DETAILS_CTOCPP_H

#include "libcef_dll/ctocpp/ctocpp.h"
#include "include/cef_request.h"
#include "include/capi/cef_security_details_capi.h"

class CefSecurityDetailsCToCpp : public CefCToCpp<CefSecurityDetailsCToCpp, CefSecurityDetails, cef_security_details_t>
{
public:
	explicit CefSecurityDetailsCToCpp( cef_security_details_t *s ) : CefCToCpp<CefSecurityDetailsCToCpp, CefSecurityDetails, cef_security_details_t>( s ) {}
	virtual ~CefSecurityDetailsCToCpp() {}

	virtual bool BIsSecure();
	virtual bool BHasCertError();
	virtual CefString PchCertCommonName();
	virtual CefString PchCertIssuer();
	virtual int TCertExpiry();
	virtual int NCertBits();
	virtual bool BIsEVCert();
};

#endif // CEF_LIBCEF_DLL_CTOCPP_SECURITY_DETAILS_CTOCPP_H
