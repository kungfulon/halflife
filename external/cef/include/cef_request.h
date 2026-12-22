#ifndef CEF_INCLUDE_CEF_REQUEST_H
#define CEF_INCLUDE_CEF_REQUEST_H

#include "include/cef_base.h"

class CefRequest : public virtual CefBase
{
public:
	static CefRefPtr<CefRequest> CreateRequest();
	typedef std::multimap<CefString, CefString> HeaderMap;
	virtual CefString GetURL() = 0;
	virtual void SetURL( const CefString & ) = 0;
	virtual CefString GetMethod() = 0;
	virtual void SetMethod( const CefString & ) = 0;
	virtual CefRefPtr<CefPostData> GetPostData() = 0;
	virtual void SetPostData( CefRefPtr<CefPostData> ) = 0;
	virtual void GetHeaderMap( HeaderMap & ) = 0;
	virtual void SetHeaderMap( const HeaderMap & ) = 0;
	virtual void Set( const CefString &, const CefString &, CefRefPtr<CefPostData>, const HeaderMap & ) = 0;
	virtual cef_weburlrequest_flags_t GetFlags() = 0;
	virtual void SetFlags( cef_weburlrequest_flags_t ) = 0;
	virtual CefString GetFirstPartyForCookies() = 0;
	virtual void SetFirstPartyForCookies( const CefString & ) = 0;
	virtual void SetSecurityDetails( CefRefPtr<CefSecurityDetails> ) = 0;
	virtual bool BIsSecureRequest() = 0;
	virtual CefRefPtr<CefSecurityDetails> SecurityDetails() = 0;
};

class CefPostData : public virtual CefBase
{
public:
	static CefRefPtr<CefPostData> CreatePostData();
	typedef std::vector<CefRefPtr<CefPostDataElement> > ElementVector;
	virtual size_t GetElementCount() = 0;
	virtual void GetElements( ElementVector & ) = 0;
	virtual bool RemoveElement( CefRefPtr<CefPostDataElement> ) = 0;
	virtual bool AddElement( CefRefPtr<CefPostDataElement> ) = 0;
	virtual void RemoveElements() = 0;
};

class CefPostDataElement : public virtual CefBase
{
public:
	static CefRefPtr<CefPostDataElement> CreatePostDataElement();
	virtual void SetToEmpty() = 0;
	virtual void SetToFile( const CefString & ) = 0;
	virtual void SetToBytes( unsigned int, const void * ) = 0;
	virtual cef_postdataelement_type_t GetType() = 0;
	virtual CefString GetFile() = 0;
	virtual size_t GetBytesCount() = 0;
	virtual size_t GetBytes( unsigned int, void * ) = 0;
};

class CefSecurityDetails : public virtual CefBase
{
public:
	virtual bool BIsSecure() = 0;
	virtual bool BHasCertError() = 0;
	virtual CefString PchCertCommonName() = 0;
	virtual CefString PchCertIssuer() = 0;
	virtual int TCertExpiry() = 0;
	virtual int NCertBits() = 0;
	virtual bool BIsEVCert() = 0;
};

#endif // CEF_INCLUDE_CEF_REQUEST_H
