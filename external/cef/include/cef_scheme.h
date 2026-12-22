#ifndef CEF_INCLUDE_CEF_SCHEME_H
#define CEF_INCLUDE_CEF_SCHEME_H

#include "include/cef_base.h"

class CefSchemeHandlerCallback : public virtual CefBase
{
public:
	virtual void HeadersAvailable() = 0;
	virtual void BytesAvailable() = 0;
	virtual void Cancel() = 0;
};

class CefSchemeHandlerFactory : public virtual CefBase
{
public:
	virtual CefRefPtr<CefSchemeHandler> Create( CefRefPtr<CefBrowser>, const CefString &, CefRefPtr<CefRequest> ) = 0;
};

class CefSchemeHandler : public virtual CefBase
{
public:
	virtual bool ProcessRequest( CefRefPtr<CefRequest>, CefRefPtr<CefSchemeHandlerCallback> ) = 0;
	virtual void GetResponseHeaders( CefRefPtr<CefResponse>, int64 &, CefString & ) = 0;
	virtual bool ReadResponse( void *, int, int &, CefRefPtr<CefSchemeHandlerCallback> ) = 0;
	virtual void Cancel() = 0;
};

bool CefRegisterCustomScheme( const CefString &schemeName, bool standard, bool local, bool displayIsolated );
bool CefRegisterSchemeHandlerFactory( const CefString &schemeName, const CefString &domainName, CefRefPtr<CefSchemeHandlerFactory> factory );
bool CefClearSchemeHandlerFactories();

#endif // CEF_INCLUDE_CEF_SCHEME_H
