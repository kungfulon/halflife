#ifndef CEF_INCLUDE_CEF_STORAGE_H
#define CEF_INCLUDE_CEF_STORAGE_H

#include "include/cef_base.h"

class CefStorageVisitor : public virtual CefBase
{
public:
	virtual bool Visit( cef_storage_type_t, const CefString &, const CefString &, const CefString &, int, int, bool & ) = 0;
};

bool CefVisitStorage( cef_storage_type_t type, const CefString &origin, const CefString &key, CefRefPtr<CefStorageVisitor> visitor );
bool CefSetStorage( cef_storage_type_t type, const CefString &origin, const CefString &key, const CefString &value );
bool CefDeleteStorage( cef_storage_type_t type, const CefString &origin, const CefString &key );
bool CefSetStoragePath( cef_storage_type_t type, const CefString &path );

#endif // CEF_INCLUDE_CEF_STORAGE_H
