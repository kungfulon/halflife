#include "libcef_dll/cpptoc/cookie_visitor_cpptoc.h"

int cookie_visitor_visit( struct _cef_cookie_visitor_t *self, const struct _cef_cookie_t *cookie, int count, int total, int *deleteCookie )
{
	if ( !self )
		return 0;
	if ( !cookie )
		return 0;
	if ( !deleteCookie )
		return 0;

	CefCookie cookieValue;
	cookieValue.Set( *cookie, false );
	bool deleteCookieValue = *deleteCookie != 0;

	bool handled = CefCookieVisitorCppToC::Get( self )->Visit( cookieValue, count, total, deleteCookieValue );
	*deleteCookie = deleteCookieValue ? 1 : 0;
	return handled ? 1 : 0;
}

CefCookieVisitorCppToC::CefCookieVisitorCppToC( CefCookieVisitor *object )
	: CefCppToC<CefCookieVisitorCppToC, CefCookieVisitor, cef_cookie_visitor_t>( object )
{
	GetStruct()->visit = cookie_visitor_visit;
}
