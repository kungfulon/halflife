#ifndef CEF_INCLUDE_CEF_CONTENT_FILTER_H
#define CEF_INCLUDE_CEF_CONTENT_FILTER_H

#include "include/cef_base.h"

class CefContentFilter : public virtual CefBase
{
public:
	virtual void ProcessData( const void *, int, CefRefPtr<CefStreamReader> & ) = 0;
	virtual void Drain( CefRefPtr<CefStreamReader> & ) = 0;
};

#endif // CEF_INCLUDE_CEF_CONTENT_FILTER_H
