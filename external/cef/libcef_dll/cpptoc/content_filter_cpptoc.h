#ifndef CEF_LIBCEF_DLL_CPPTOC_CONTENT_FILTER_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_CONTENT_FILTER_CPPTOC_H

#include "libcef_dll/cpptoc/cpptoc.h"
#include "include/cef_content_filter.h"
#include "include/capi/cef_content_filter_capi.h"

class CefContentFilterCppToC : public CefCppToC<CefContentFilterCppToC, CefContentFilter, cef_content_filter_t>
{
public:
	explicit CefContentFilterCppToC( CefContentFilter *object );
	virtual ~CefContentFilterCppToC() {}
};

#endif // CEF_LIBCEF_DLL_CPPTOC_CONTENT_FILTER_CPPTOC_H
