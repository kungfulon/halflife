#ifndef CEF_INCLUDE_CEF_BROWSER_H
#define CEF_INCLUDE_CEF_BROWSER_H

#include "include/cef_base.h"
#include "include/cef_client.h"

class CefFrame : public virtual CefBase
{
public:
	virtual void Undo() = 0;
	virtual void Redo() = 0;
	virtual void Cut() = 0;
	virtual void Copy() = 0;
	virtual void Paste() = 0;
	virtual void Delete() = 0;
	virtual void SelectAll() = 0;
	virtual void Print() = 0;
	virtual void ViewSource() = 0;
	virtual CefString GetSource() = 0;
	virtual CefString GetText() = 0;
	virtual void LoadRequest( CefRefPtr<CefRequest> ) = 0;
	virtual void LoadURL( const CefString & ) = 0;
	virtual void LoadString( const CefString &, const CefString & ) = 0;
	virtual void LoadStream( CefRefPtr<CefStreamReader>, const CefString & ) = 0;
	virtual void ExecuteJavaScript( const CefString &, const CefString &, int ) = 0;
	virtual bool IsMain() = 0;
	virtual bool IsFocused() = 0;
	virtual CefString GetName() = 0;
	virtual int64 GetIdentifier() = 0;
	virtual CefRefPtr<CefFrame> GetParent() = 0;
	virtual CefString GetURL() = 0;
	virtual CefRefPtr<CefBrowser> GetBrowser() = 0;
	virtual void VisitDOM( CefRefPtr<CefDOMVisitor> ) = 0;
	virtual CefRefPtr<CefV8Context> GetV8Context() = 0;
};

class CefBrowser : public virtual CefBase
{
public:
	typedef cef_mouse_button_type_t MouseButtonType;
	typedef cef_key_type_t KeyType;
	static bool CreateBrowser( CefWindowInfo &, CefRefPtr<CefClient>, const CefString &, const CefBrowserSettings & );
	static CefRefPtr<CefBrowser> CreateBrowserSync( CefWindowInfo &, CefRefPtr<CefClient>, const CefString &, const CefBrowserSettings & );
	virtual void ParentWindowWillClose() = 0;
	virtual void CloseBrowser() = 0;
	virtual bool CanGoBack() = 0;
	virtual void GoBack() = 0;
	virtual bool CanGoForward() = 0;
	virtual void GoForward() = 0;
	virtual void Reload() = 0;
	virtual void ReloadIgnoreCache() = 0;
	virtual void StopLoad() = 0;
	virtual void SetFocus( bool ) = 0;
	virtual GtkWidget *GetWindowHandle() = 0;
	virtual GtkWidget *GetOpenerWindowHandle() = 0;
	virtual bool IsPopup() = 0;
	virtual bool HasDocument() = 0;
	virtual CefRefPtr<CefClient> GetClient() = 0;
	virtual CefRefPtr<CefFrame> GetMainFrame() = 0;
	virtual CefRefPtr<CefFrame> GetFocusedFrame() = 0;
	virtual CefRefPtr<CefFrame> GetFrame( const CefString & ) = 0;
	virtual void GetFrameNames( std::vector<CefString> & ) = 0;
	virtual void Find( int, const CefString &, bool, bool, bool ) = 0;
	virtual void StopFinding( bool ) = 0;
	virtual double GetZoomLevel() = 0;
	virtual void SetZoomLevel( double ) = 0;
	virtual void ClearHistory() = 0;
	virtual void ShowDevTools() = 0;
	virtual void CloseDevTools() = 0;
	virtual bool IsWindowRenderingDisabled() = 0;
	virtual bool GetSize( cef_paint_element_type_t, int &, int & ) = 0;
	virtual void SetSize( cef_paint_element_type_t, int, int ) = 0;
	virtual bool IsPopupVisible() = 0;
	virtual void HidePopup() = 0;
	virtual void Invalidate( const CefRect & ) = 0;
	virtual bool GetImage( cef_paint_element_type_t, int, int, void * ) = 0;
	virtual void SendKeyEvent( cef_key_type_t, int, int, bool, bool ) = 0;
	virtual void SendMouseClickEvent( int, int, cef_mouse_button_type_t, bool, int ) = 0;
	virtual void SendMouseMoveEvent( int, int, bool ) = 0;
	virtual void SendMouseWheelEvent( int, int, int ) = 0;
	virtual void SendFocusEvent( bool ) = 0;
	virtual void SendCaptureLostEvent() = 0;
	virtual void Paint() = 0;
	virtual bool IsVisuallyNonEmpty() = 0;
	virtual void SetShowScrollBars( bool ) = 0;
	virtual void HorizontalScrollBarSize( int &, int &, int &, int & ) = 0;
	virtual void VerticalScrollBarSize( int &, int &, int &, int & ) = 0;
	virtual int HorizontalScroll() = 0;
	virtual int VerticalScroll() = 0;
	virtual int HorizontalScrollMax() = 0;
	virtual int VerticalScrollMax() = 0;
	virtual bool IsHorizontalScrollBarVisible() = 0;
	virtual bool IsVeritcalScrollBarVisible() = 0;
	virtual void SetHorizontalScroll( int ) = 0;
	virtual void SetVerticalScroll( int ) = 0;
	virtual void SetUserAgent( const CefString & ) = 0;
	virtual CefString GetLinkAtPosition( int, int, int &, int & ) = 0;
	virtual float scalePageToFitElementAt( int, int, CefRect &, CefRect & ) = 0;
	virtual float scalePageToFocusedElement( int, int, CefRect &, CefRect & ) = 0;
	virtual float setPageScaleFactor( float, float, float ) = 0;
	virtual void ExitFullScreen() = 0;
	virtual float pageScaleFactor() = 0;
};

#endif // CEF_INCLUDE_CEF_BROWSER_H
