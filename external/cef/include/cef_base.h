#ifndef CEF_INCLUDE_CEF_BASE_H
#define CEF_INCLUDE_CEF_BASE_H

#include "include/internal/cef_ptr.h"
#include "include/internal/cef_types_wrappers.h"
#include "include/internal/cef_linux.h"
#include <vector>
#include <map>

class CefBase
{
public:
	virtual int AddRef() = 0;
	virtual int Release() = 0;
	virtual int GetRefCt() = 0;

protected:
	virtual ~CefBase() {}
};

inline int CefAtomicIncrement( volatile long *p )
{
	return __sync_add_and_fetch( p, 1 );
}

inline int CefAtomicDecrement( volatile long *p )
{
	return __sync_sub_and_fetch( p, 1 );
}

class CefRefCount
{
public:
	CefRefCount() : refct_( 0 ) {}
	int AddRef() { return CefAtomicIncrement( &refct_ ); }
	int Release() { return CefAtomicDecrement( &refct_ ); }
	int GetRefCt() { return refct_; }

private:
	long refct_;
};

#define IMPLEMENT_REFCOUNTING( ClassName )                            \
public:                                                                \
	virtual int AddRef() { return refct_.AddRef(); }                  \
	virtual int Release()                                             \
	{                                                                 \
		int retval = refct_.Release();                                 \
		if ( retval == 0 )                                            \
			delete this;                                              \
		return retval;                                                 \
	}                                                                 \
	virtual int GetRefCt() { return refct_.GetRefCt(); }              \
private:                                                               \
	CefRefCount refct_

class CefApp;
class CefBrowser;
class CefClient;
class CefTask;
class CefContentFilter;
class CefCookieVisitor;
class CefDOMDocument;
class CefDOMEvent;
class CefDOMEventListener;
class CefDOMNode;
class CefDOMVisitor;
class CefDisplayHandler;
class CefDownloadHandler;
class CefDragData;
class CefDragHandler;
class CefFindHandler;
class CefFocusHandler;
class CefFrame;
class CefJSDialogHandler;
class CefKeyboardHandler;
class CefLifeSpanHandler;
class CefLoadHandler;
class CefMenuHandler;
class CefPermissionHandler;
class CefPostData;
class CefPostDataElement;
class CefPrintHandler;
class CefReadHandler;
class CefRenderHandler;
class CefRequest;
class CefRequestHandler;
class CefResponse;
class CefSchemeHandler;
class CefSchemeHandlerFactory;
class CefStorageVisitor;

class CefSchemeHandlerCallback;
class CefSecurityDetails;
class CefStreamReader;
class CefV8Accessor;
class CefV8Context;
class CefV8ContextHandler;
class CefV8Exception;
class CefV8Handler;
class CefV8Value;
class cef_web_file_chooser_callback;

#endif // CEF_INCLUDE_CEF_BASE_H
