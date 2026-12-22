#ifndef CEF_LIBCEF_DLL_CTOCPP_DRAG_DATA_CTOCPP_H
#define CEF_LIBCEF_DLL_CTOCPP_DRAG_DATA_CTOCPP_H

#include "libcef_dll/ctocpp/ctocpp.h"
#include "include/cef_drag_data.h"
#include "include/capi/cef_drag_data_capi.h"

class CefDragDataCToCpp : public CefCToCpp<CefDragDataCToCpp, CefDragData, cef_drag_data_t>
{
public:
	explicit CefDragDataCToCpp( cef_drag_data_t *s ) : CefCToCpp<CefDragDataCToCpp, CefDragData, cef_drag_data_t>( s ) {}
	virtual ~CefDragDataCToCpp() {}

	virtual bool IsLink();
	virtual bool IsFragment();
	virtual bool IsFile();
	virtual CefString GetLinkURL();
	virtual CefString GetLinkTitle();
	virtual CefString GetLinkMetadata();
	virtual CefString GetFragmentText();
	virtual CefString GetFragmentHtml();
	virtual CefString GetFragmentBaseURL();
	virtual CefString GetFileExtension();
	virtual CefString GetFileName();
	virtual bool GetFileNames( std::vector<CefString> &names );
};

#endif // CEF_LIBCEF_DLL_CTOCPP_DRAG_DATA_CTOCPP_H
