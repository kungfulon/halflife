#ifndef CEF_INCLUDE_CEF_ORIGIN_WHITELIST_H
#define CEF_INCLUDE_CEF_ORIGIN_WHITELIST_H

#include "include/cef_base.h"

bool CefAddCrossOriginWhitelistEntry( const CefString &sourceOrigin, const CefString &targetProtocol, const CefString &targetDomain, bool allowTargetSubdomains );
bool CefRemoveCrossOriginWhitelistEntry( const CefString &sourceOrigin, const CefString &targetProtocol, const CefString &targetDomain, bool allowTargetSubdomains );
bool CefClearCrossOriginWhitelist();

#endif // CEF_INCLUDE_CEF_ORIGIN_WHITELIST_H
