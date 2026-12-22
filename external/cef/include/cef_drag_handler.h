#ifndef CEF_INCLUDE_CEF_DRAG_HANDLER_H
#define CEF_INCLUDE_CEF_DRAG_HANDLER_H

#include "include/cef_base.h"

class CefDragHandler : public virtual CefBase
{
public:
	virtual bool OnDragStart( CefRefPtr<CefBrowser>, CefRefPtr<CefDragData>, cef_drag_operations_mask_t ) = 0;
	virtual bool OnDragEnter( CefRefPtr<CefBrowser>, CefRefPtr<CefDragData>, cef_drag_operations_mask_t ) = 0;
};

#endif // CEF_INCLUDE_CEF_DRAG_HANDLER_H
