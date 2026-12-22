#ifndef CEF_INCLUDE_CEF_RENDER_HANDLER_H
#define CEF_INCLUDE_CEF_RENDER_HANDLER_H

#include "include/cef_base.h"

// The Linux build of the file chooser invokes slot zero with a file vector.
class cef_web_file_chooser_callback
{
public:
	virtual void DidChooseFile( const std::vector<std::wstring> &files ) = 0;
};

class CefRenderHandler : public virtual CefBase
{
public:
	typedef cef_web_file_chooser_callback CefWebFileChooserCallback;
	typedef cef_paint_element_type_t PaintElementType;
	typedef std::vector<CefRect> RectList;
	typedef cef_handler_cursortype_t CursorType;
	virtual bool GetViewRect( CefRefPtr<CefBrowser> browser, CefRect &rect ) { return false; }
	virtual bool GetScreenRect( CefRefPtr<CefBrowser> browser, CefRect &rect ) { return false; }
	virtual bool GetScreenPoint( CefRefPtr<CefBrowser> browser, int viewX, int viewY, int &screenX, int &screenY ) { return false; }
	virtual void OnPopupShow( CefRefPtr<CefBrowser> browser, bool show ) {}
	virtual void OnPopupSize( CefRefPtr<CefBrowser> browser, const CefRect &rect ) {}
	virtual void OnPaint( CefRefPtr<CefBrowser> browser, PaintElementType type, const RectList &dirtyRects, const void *buffer ) {}
	virtual void OnCursorChange( CefRefPtr<CefBrowser> browser, void *cursor ) {}
	virtual bool OnSetCursor( CefRefPtr<CefBrowser> browser, const CursorType type, const void *pchIconData, int iWide, int iTall, int xHotSpot, int yHotSpot ) { return false; }
	virtual bool OnFileOpenDialog( CefRefPtr<CefBrowser> browser, bool bMultiSelect, const CefString &default_title, const CefString &default_file, CefWebFileChooserCallback *pCallback ) { return false; }
	virtual bool OnEnterFullScreen( CefRefPtr<CefBrowser> browser ) { return false; }
	virtual bool OnExitFullScreen( CefRefPtr<CefBrowser> browser ) { return false; }
};

#endif // CEF_INCLUDE_CEF_RENDER_HANDLER_H
