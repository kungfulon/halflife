#ifndef CEF_INCLUDE_CEF_RESPONSE_H
#define CEF_INCLUDE_CEF_RESPONSE_H

#include "include/cef_base.h"

class CefResponse : public virtual CefBase
{
public:
	typedef std::multimap<CefString, CefString> HeaderMap;
	virtual int GetStatus() = 0;
	virtual void SetStatus( int ) = 0;
	virtual CefString GetStatusText() = 0;
	virtual void SetStatusText( const CefString & ) = 0;
	virtual CefString GetMimeType() = 0;
	virtual void SetMimeType( const CefString & ) = 0;
	virtual CefString GetHeader( const CefString & ) = 0;
	virtual void GetHeaderMap( HeaderMap & ) = 0;
	virtual void SetHeaderMap( const HeaderMap & ) = 0;
};

#endif // CEF_INCLUDE_CEF_RESPONSE_H
