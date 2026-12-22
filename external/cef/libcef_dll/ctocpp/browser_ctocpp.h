#ifndef CEF_LIBCEF_DLL_CTOCPP_BROWSER_CTOCPP_H
#define CEF_LIBCEF_DLL_CTOCPP_BROWSER_CTOCPP_H

#include "libcef_dll/ctocpp/ctocpp.h"
#include "include/cef_browser.h"
#include "include/capi/cef_browser_capi.h"

class CefBrowserCToCpp : public CefCToCpp<CefBrowserCToCpp, CefBrowser, cef_browser_t>
{
public:
	explicit CefBrowserCToCpp( cef_browser_t *s ) : CefCToCpp<CefBrowserCToCpp, CefBrowser, cef_browser_t>( s ) {}
	virtual ~CefBrowserCToCpp() {}

	virtual void ParentWindowWillClose();
	virtual void CloseBrowser();
	virtual bool CanGoBack();
	virtual void GoBack();
	virtual bool CanGoForward();
	virtual void GoForward();
	virtual void Reload();
	virtual void ReloadIgnoreCache();
	virtual void StopLoad();
	virtual void SetFocus( bool focus );
	virtual GtkWidget *GetWindowHandle();
	virtual GtkWidget *GetOpenerWindowHandle();
	virtual bool IsPopup();
	virtual bool HasDocument();
	virtual CefRefPtr<CefClient> GetClient();
	virtual CefRefPtr<CefFrame> GetMainFrame();
	virtual CefRefPtr<CefFrame> GetFocusedFrame();
	virtual CefRefPtr<CefFrame> GetFrame( const CefString &name );
	virtual void GetFrameNames( std::vector<CefString> &names );
	virtual void Find( int identifier, const CefString &searchText, bool forward, bool matchCase, bool findNext );
	virtual void StopFinding( bool clearSelection );
	virtual double GetZoomLevel();
	virtual void SetZoomLevel( double level );
	virtual void ClearHistory();
	virtual void ShowDevTools();
	virtual void CloseDevTools();
	virtual bool IsWindowRenderingDisabled();
	virtual bool GetSize( cef_paint_element_type_t type, int &width, int &height );
	virtual void SetSize( cef_paint_element_type_t type, int width, int height );
	virtual bool IsPopupVisible();
	virtual void HidePopup();
	virtual void Invalidate( const CefRect &dirtyRect );
	virtual bool GetImage( cef_paint_element_type_t type, int width, int height, void *buffer );
	virtual void SendKeyEvent( cef_key_type_t type, int key, int modifiers, bool sysChar, bool imeChar );
	virtual void SendMouseClickEvent( int x, int y, cef_mouse_button_type_t button, bool mouseUp, int clickCount );
	virtual void SendMouseMoveEvent( int x, int y, bool mouseLeave );
	virtual void SendMouseWheelEvent( int x, int y, int delta );
	virtual void SendFocusEvent( bool setFocus );
	virtual void SendCaptureLostEvent();
	virtual void Paint();
	virtual bool IsVisuallyNonEmpty();
	virtual void SetShowScrollBars( bool show );
	virtual void HorizontalScrollBarSize( int &x, int &y, int &width, int &height );
	virtual void VerticalScrollBarSize( int &x, int &y, int &width, int &height );
	virtual int HorizontalScroll();
	virtual int VerticalScroll();
	virtual int HorizontalScrollMax();
	virtual int VerticalScrollMax();
	virtual bool IsHorizontalScrollBarVisible();
	virtual bool IsVeritcalScrollBarVisible();
	virtual void SetHorizontalScroll( int position );
	virtual void SetVerticalScroll( int position );
	virtual void SetUserAgent( const CefString &userAgent );
	virtual CefString GetLinkAtPosition( int x, int y, int &liveLink, int &input );
	virtual float scalePageToFitElementAt( int x, int y, CefRect &element, CefRect &bounds );
	virtual float scalePageToFocusedElement( int x, int y, CefRect &element, CefRect &bounds );
	virtual float setPageScaleFactor( float scale, float x, float y );
	virtual void ExitFullScreen();
	virtual float pageScaleFactor();
};

#endif // CEF_LIBCEF_DLL_CTOCPP_BROWSER_CTOCPP_H
