#ifndef CEF_LIBCEF_DLL_CTOCPP_DOMDOCUMENT_CTOCPP_H
#define CEF_LIBCEF_DLL_CTOCPP_DOMDOCUMENT_CTOCPP_H

#include "libcef_dll/ctocpp/ctocpp.h"
#include "include/cef_dom.h"
#include "include/capi/cef_domdocument_capi.h"

class CefDOMDocumentCToCpp : public CefCToCpp<CefDOMDocumentCToCpp, CefDOMDocument, cef_domdocument_t>
{
public:
	explicit CefDOMDocumentCToCpp( cef_domdocument_t *s ) : CefCToCpp<CefDOMDocumentCToCpp, CefDOMDocument, cef_domdocument_t>( s ) {}
	virtual ~CefDOMDocumentCToCpp() {}

	virtual int GetType();
	virtual CefRefPtr<CefDOMNode> GetDocument();
	virtual CefRefPtr<CefDOMNode> GetBody();
	virtual CefRefPtr<CefDOMNode> GetHead();
	virtual CefString GetTitle();
	virtual CefRefPtr<CefDOMNode> GetElementById( const CefString &id );
	virtual CefRefPtr<CefDOMNode> GetFocusedNode();
	virtual bool HasSelection();
	virtual CefRefPtr<CefDOMNode> GetSelectionStartNode();
	virtual int GetSelectionStartOffset();
	virtual CefRefPtr<CefDOMNode> GetSelectionEndNode();
	virtual int GetSelectionEndOffset();
	virtual CefString GetSelectionAsMarkup();
	virtual CefString GetSelectionAsText();
	virtual CefString GetBaseURL();
	virtual CefString GetCompleteURL( const CefString &partialURL );
};

#endif // CEF_LIBCEF_DLL_CTOCPP_DOMDOCUMENT_CTOCPP_H
