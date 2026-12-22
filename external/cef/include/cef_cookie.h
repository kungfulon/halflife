#ifndef CEF_INCLUDE_CEF_COOKIE_H
#define CEF_INCLUDE_CEF_COOKIE_H

#include "include/cef_base.h"

class CefCookieVisitor : public virtual CefBase
{
public:
	virtual bool Visit( const CefCookie &, int, int, bool & ) = 0;
};

bool CefSetCookie( const CefString &url, const CefCookie &cookie );
bool CefVisitUrlCookies( const CefString &url, bool includeHttpOnly, CefRefPtr<CefCookieVisitor> visitor );
bool CefVisitAllCookies( CefRefPtr<CefCookieVisitor> visitor );
bool CefDeleteCookies( const CefString &url, const CefString &cookie_name );
bool CefSetCookiePath( const CefString &path );

#endif // CEF_INCLUDE_CEF_COOKIE_H
