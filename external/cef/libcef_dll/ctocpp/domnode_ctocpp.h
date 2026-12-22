#ifndef CEF_LIBCEF_DLL_CTOCPP_DOMNODE_CTOCPP_H
#define CEF_LIBCEF_DLL_CTOCPP_DOMNODE_CTOCPP_H

#include "libcef_dll/ctocpp/ctocpp.h"
#include "include/cef_dom.h"
#include "include/capi/cef_domnode_capi.h"

class CefDOMNodeCToCpp : public CefCToCpp<CefDOMNodeCToCpp, CefDOMNode, cef_domnode_t>
{
public:
	explicit CefDOMNodeCToCpp( cef_domnode_t *s ) : CefCToCpp<CefDOMNodeCToCpp, CefDOMNode, cef_domnode_t>( s ) {}
	virtual ~CefDOMNodeCToCpp() {}

	virtual int GetType();
	virtual bool IsText();
	virtual bool IsElement();
	virtual bool IsFormControlElement();
	virtual CefString GetFormControlElementType();
	virtual bool IsSame( CefRefPtr<CefDOMNode> node );
	virtual CefString GetName();
	virtual CefString GetValue();
	virtual bool SetValue( const CefString &value );
	virtual CefString GetAsMarkup();
	virtual CefRefPtr<CefDOMDocument> GetDocument();
	virtual CefRefPtr<CefDOMNode> GetParent();
	virtual CefRefPtr<CefDOMNode> GetPreviousSibling();
	virtual CefRefPtr<CefDOMNode> GetNextSibling();
	virtual bool HasChildren();
	virtual CefRefPtr<CefDOMNode> GetFirstChild();
	virtual CefRefPtr<CefDOMNode> GetLastChild();
	virtual void AddEventListener( const CefString &eventType, CefRefPtr<CefDOMEventListener> listener, bool useCapture );
	virtual CefString GetElementTagName();
	virtual bool HasElementAttributes();
	virtual bool HasElementAttribute( const CefString &name );
	virtual CefString GetElementAttribute( const CefString &name );
	virtual void GetElementAttributes( std::map<CefString, CefString> &attributes );
	virtual bool SetElementAttribute( const CefString &name, const CefString &value );
	virtual CefString GetElementInnerText();
};

#endif // CEF_LIBCEF_DLL_CTOCPP_DOMNODE_CTOCPP_H
