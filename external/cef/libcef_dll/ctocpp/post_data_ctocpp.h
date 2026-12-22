#ifndef CEF_LIBCEF_DLL_CTOCPP_POST_DATA_CTOCPP_H
#define CEF_LIBCEF_DLL_CTOCPP_POST_DATA_CTOCPP_H

#include "libcef_dll/ctocpp/ctocpp.h"
#include "include/cef_request.h"
#include "include/capi/cef_post_data_capi.h"

class CefPostDataCToCpp : public CefCToCpp<CefPostDataCToCpp, CefPostData, cef_post_data_t>
{
public:
	explicit CefPostDataCToCpp( cef_post_data_t *s ) : CefCToCpp<CefPostDataCToCpp, CefPostData, cef_post_data_t>( s ) {}
	virtual ~CefPostDataCToCpp() {}

	virtual size_t GetElementCount();
	virtual void GetElements( ElementVector &elements );
	virtual bool RemoveElement( CefRefPtr<CefPostDataElement> element );
	virtual bool AddElement( CefRefPtr<CefPostDataElement> element );
	virtual void RemoveElements();
};

#endif // CEF_LIBCEF_DLL_CTOCPP_POST_DATA_CTOCPP_H
