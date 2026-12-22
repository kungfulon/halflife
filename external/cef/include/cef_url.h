#ifndef CEF_INCLUDE_CEF_URL_H
#define CEF_INCLUDE_CEF_URL_H

#include "include/cef_base.h"

bool CefParseURL( const CefString &url, CefURLParts &parts );
bool CefCreateURL( const CefURLParts &parts, CefString &url );

#endif // CEF_INCLUDE_CEF_URL_H
