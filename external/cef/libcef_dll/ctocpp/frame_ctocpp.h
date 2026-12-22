#ifndef CEF_LIBCEF_DLL_CTOCPP_FRAME_CTOCPP_H
#define CEF_LIBCEF_DLL_CTOCPP_FRAME_CTOCPP_H

#include "libcef_dll/ctocpp/ctocpp.h"
#include "include/cef_browser.h"
#include "include/capi/cef_frame_capi.h"

class CefFrameCToCpp : public CefCToCpp<CefFrameCToCpp, CefFrame, cef_frame_t>
{
public:
	explicit CefFrameCToCpp( cef_frame_t *s ) : CefCToCpp<CefFrameCToCpp, CefFrame, cef_frame_t>( s ) {}
	virtual ~CefFrameCToCpp() {}

	virtual void Undo();
	virtual void Redo();
	virtual void Cut();
	virtual void Copy();
	virtual void Paste();
	virtual void Delete();
	virtual void SelectAll();
	virtual void Print();
	virtual void ViewSource();
	virtual CefString GetSource();
	virtual CefString GetText();
	virtual void LoadRequest( CefRefPtr<CefRequest> request );
	virtual void LoadURL( const CefString &url );
	virtual void LoadString( const CefString &content, const CefString &url );
	virtual void LoadStream( CefRefPtr<CefStreamReader> stream, const CefString &url );
	virtual void ExecuteJavaScript( const CefString &code, const CefString &scriptUrl, int startLine );
	virtual bool IsMain();
	virtual bool IsFocused();
	virtual CefString GetName();
	virtual int64 GetIdentifier();
	virtual CefRefPtr<CefFrame> GetParent();
	virtual CefString GetURL();
	virtual CefRefPtr<CefBrowser> GetBrowser();
	virtual void VisitDOM( CefRefPtr<CefDOMVisitor> visitor );
	virtual CefRefPtr<CefV8Context> GetV8Context();
};

#endif // CEF_LIBCEF_DLL_CTOCPP_FRAME_CTOCPP_H
