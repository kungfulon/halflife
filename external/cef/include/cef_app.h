#ifndef CEF_INCLUDE_CEF_APP_H
#define CEF_INCLUDE_CEF_APP_H

#include "include/cef_base.h"

class CefProxyInfoTraits
{
public:
	typedef cef_proxy_info_t struct_type;
	static void init( struct_type *s ) {}
	static void clear( struct_type *s )
	{
		cef_string_utf8_clear( &s->proxyList );
	}
	static void set( const struct_type *src, struct_type *dst, bool copy )
	{
		dst->proxyType = src->proxyType;
		cef_string_utf8_set( src->proxyList.str, src->proxyList.length, &dst->proxyList, copy );
	}
};

class CefProxyInfo : public CefStructBase<CefProxyInfoTraits>
{
public:
	// Inferred list accessor. The bridge only exports GetProxyForUrl.
	CefString GetProxyList() const { return CefString( &proxyList ); }
};

class CefProxyHandler : public virtual CefBase
{
public:
	virtual void GetProxyForUrl( const CefString &url, CefProxyInfo &proxy ) = 0;
};

class CefApp : public virtual CefBase
{
public:
	virtual CefRefPtr<CefProxyHandler> GetProxyHandler() { return NULL; }
};

bool CefInitialize( const CefSettings &settings, CefRefPtr<CefApp> application, CefString cookiePath );
void CefDoMessageLoopWork();
void CefRunMessageLoop();
void CefQuitMessageLoop();
void CefShutdown();

#endif // CEF_INCLUDE_CEF_APP_H
