#ifndef CEF_LIBCEF_DLL_CTOCPP_POST_DATA_ELEMENT_CTOCPP_H
#define CEF_LIBCEF_DLL_CTOCPP_POST_DATA_ELEMENT_CTOCPP_H

#include "libcef_dll/ctocpp/ctocpp.h"
#include "include/cef_request.h"
#include "include/capi/cef_post_data_element_capi.h"

class CefPostDataElementCToCpp : public CefCToCpp<CefPostDataElementCToCpp, CefPostDataElement, cef_post_data_element_t>
{
public:
	explicit CefPostDataElementCToCpp( cef_post_data_element_t *s ) : CefCToCpp<CefPostDataElementCToCpp, CefPostDataElement, cef_post_data_element_t>( s ) {}
	virtual ~CefPostDataElementCToCpp() {}

	virtual void SetToEmpty();
	virtual void SetToFile( const CefString &fileName );
	virtual void SetToBytes( unsigned int size, const void *bytes );
	virtual cef_postdataelement_type_t GetType();
	virtual CefString GetFile();
	virtual size_t GetBytesCount();
	virtual size_t GetBytes( unsigned int size, void *bytes );
};

#endif // CEF_LIBCEF_DLL_CTOCPP_POST_DATA_ELEMENT_CTOCPP_H
