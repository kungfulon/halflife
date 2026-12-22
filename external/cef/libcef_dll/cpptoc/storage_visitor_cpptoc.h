#ifndef CEF_LIBCEF_DLL_CPPTOC_STORAGE_VISITOR_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_STORAGE_VISITOR_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_storage.h"
#include "include/capi/cef_storage_visitor_capi.h"

class CefStorageVisitorCppToC : public CefCppToC<CefStorageVisitorCppToC, CefStorageVisitor, cef_storage_visitor_t>
{
public:
	explicit CefStorageVisitorCppToC( CefStorageVisitor *object );
	virtual ~CefStorageVisitorCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_STORAGE_VISITOR_CPPTOC_H
