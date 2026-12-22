#ifndef IHTMLSERIALIZER_HL_H
#define IHTMLSERIALIZER_HL_H
#ifdef _WIN32
#pragma once
#endif


class IHTMLResponses_HL1
{
public:
	virtual void BrowserReady(  ) = 0;
	virtual void BrowserNeedsPaint( int arg1, int arg2, int arg3, const unsigned char * arg4, int arg5, int arg6, int arg7, int arg8, int arg9, int arg10, const unsigned char * arg11 ) = 0;
	virtual void BrowserStartRequest( const char * arg1, const char * arg2, const char * arg3, bool arg4 ) = 0;
	virtual void BrowserURLChanged( const char * arg1, const char * arg2, bool arg3 ) = 0;
	virtual void BrowserFinishedRequest( const char * arg1, const char * arg2 ) = 0;
	virtual void BrowserShowPopup(  ) = 0;
	virtual void BrowserHidePopup(  ) = 0;
	virtual void BrowserSizePopup( int arg1, int arg2, int arg3, int arg4 ) = 0;
	virtual void BrowserHorizontalScrollBarSizeResponse( int arg1, int arg2, int arg3, int arg4, int arg5, int arg6, float arg7 ) = 0;
	virtual void BrowserVerticalScrollBarSizeResponse( int arg1, int arg2, int arg3, int arg4, int arg5, int arg6, float arg7 ) = 0;
	virtual void BrowserGetZoomResponse( float arg1 ) = 0;
	virtual void BrowserCanGoBackandForward( bool arg1, bool arg2 ) = 0;
	virtual void BrowserJSAlert( const char * arg1 ) = 0;
	virtual void BrowserJSConfirm( const char * arg1 ) = 0;
	virtual void BrowserPopupHTMLWindow( const char * arg1, int arg2, int arg3, int arg4, int arg5 ) = 0;
	virtual void BrowserSetHTMLTitle( const char * arg1 ) = 0;
	virtual void BrowserLoadingResource(  ) = 0;
	virtual void BrowserStatusText( const char * arg1 ) = 0;
	virtual void BrowserSetCursor( int arg1 ) = 0;
	virtual void BrowserFileLoadDialog(  ) = 0;
	virtual void BrowserShowToolTip( const char * arg1 ) = 0;
	virtual void BrowserUpdateToolTip( const char * arg1 ) = 0;
	virtual void BrowserHideToolTip(  ) = 0;
	virtual void BrowserClose(  ) = 0;
	virtual void BrowserLinkAtPositionResponse( const char * arg1, int arg2, int arg3 ) = 0;
};

class IHTMLResponses;

class IHTMLSerializer
{
public:
	virtual IHTMLResponses * GetResponseTarget(  ) = 0;
	virtual int BrowserGetIndex(  ) = 0;
	virtual void BrowserPosition( int arg0, int arg1 ) = 0;
	virtual void PostURL( const char * arg0, const char * arg1 ) = 0;
	virtual void BrowserErrorStrings( const char * arg0, const char * arg1, const char * arg2, const char * arg3, const char * arg4, const char * arg5, const char * arg6 ) = 0;
	virtual void StopLoad(  ) = 0;
	virtual void Reload(  ) = 0;
	virtual void GoBack(  ) = 0;
	virtual void GoForward(  ) = 0;
	virtual void MouseDown( int arg0 ) = 0;
	virtual void MouseUp( int arg0 ) = 0;
	virtual void MouseWheel( int arg0 ) = 0;
	virtual void MouseMove( int arg0, int arg1 ) = 0;
	virtual void MouseDoubleClick( int arg0 ) = 0;
	virtual void BrowserSize( int arg0, int arg1 ) = 0;
	virtual void KeyUp( int arg0, int arg1 ) = 0;
	virtual void KeyDown( int arg0, int arg1 ) = 0;
	virtual void KeyChar( int arg0 ) = 0;
	virtual void RunJavaScript( const char * arg0 ) = 0;
	virtual void SetHorizontalScroll( int arg0 ) = 0;
	virtual void SetVerticalScroll( int arg0 ) = 0;
	virtual void SetFocus( bool arg0 ) = 0;
	virtual void AddHeader( const char * arg0, const char * arg1 ) = 0;
	virtual void NeedsPaintResponse( int arg0 ) = 0;
	virtual void StartRequestResponse( bool arg0 ) = 0;
	virtual void RequestBrowserSizes(  ) = 0;
	virtual void JSDialogResponse( int arg0 ) = 0;
	virtual void GetLinkAtPosition( int arg0, int arg1 ) = 0;
};

#endif // IHTMLSERIALIZER_HL_H
