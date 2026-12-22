#ifndef CEF_INCLUDE_CEF_FIND_HANDLER_H
#define CEF_INCLUDE_CEF_FIND_HANDLER_H

#include "include/cef_base.h"

class CefFindHandler : public virtual CefBase
{
public:
	virtual void OnFindResult( CefRefPtr<CefBrowser> browser, int identifier, int count, const CefRect &selectionRect, int activeMatchOrdinal, bool finalUpdate ) {}
};

#endif // CEF_INCLUDE_CEF_FIND_HANDLER_H
