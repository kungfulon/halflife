#ifndef HTML_IHTMLCHROME_H
#define HTML_IHTMLCHROME_H
#ifdef _WIN32
#pragma once
#endif

#include "htmlmessages.h"
#include "tier1/utlbuffer.h"

class CMsgBrowserReady;
class CMsgNeedsPaint;
class CMsgStartRequest;
class CMsgURLChanged;
class CMsgFinishedRequest;
class CMsgShowPopup;
class CMsgHidePopup;
class CMsgOpenNewTab;
class CMsgPopupHTMLWindow;
class CMsgSetHTMLTitle;
class CMsgLoadingResource;
class CMsgStatusText;
class CMsgSetCursor;
class CMsgFileLoadDialog;
class CMsgShowToolTip;
class CMsgUpdateToolTip;
class CMsgHideToolTip;
class CMsgSearchResults;
class CMsgClose;
class CMsgHorizontalScrollBarSizeResponse;
class CMsgVerticalScrollBarSizeResponse;
class CMsgGetZoomResponse;
class CMsgLinkAtPositionResponse;
class CMsgZoomToElementAtPositionResponse;
class CMsgJSAlert;
class CMsgJSConfirm;
class CMsgCanGoBackAndForward;
class CMsgOpenSteamURL;
class CMsgSizePopup;
class CMsgScalePageToValueResponse;
class CMsgRequestFullScreen;
class CMsgExitFullScreen;
class CMsgGetCookiesForURLResponse;
class CMsgNodeHasFocus;
class CMsgSavePageToJPEGResponse;
class CMsgFocusedNodeTextResponse;

struct HTMLCommandBuffer_t
{
	EHTMLCommands m_eCmd;
	int m_iBrowser;
	CUtlBuffer m_Buffer;
};

class IHTMLResponses
{
public:
	virtual ~IHTMLResponses() {}
	virtual void BrowserSetIndex( int ) = 0;
	virtual int BrowserGetIndex() = 0;
	virtual void BrowserReady( const CMsgBrowserReady * ) = 0;
	virtual void BrowserNeedsPaint( const CMsgNeedsPaint * ) = 0;
	virtual void BrowserStartRequest( const CMsgStartRequest * ) = 0;
	virtual void BrowserURLChanged( const CMsgURLChanged * ) = 0;
	virtual void BrowserFinishedRequest( const CMsgFinishedRequest * ) = 0;
	virtual void BrowserShowPopup( const CMsgShowPopup * ) = 0;
	virtual void BrowserHidePopup( const CMsgHidePopup * ) = 0;
	virtual void BrowserOpenNewTab( const CMsgOpenNewTab * ) = 0;
	virtual void BrowserPopupHTMLWindow( const CMsgPopupHTMLWindow * ) = 0;
	virtual void BrowserSetHTMLTitle( const CMsgSetHTMLTitle * ) = 0;
	virtual void BrowserLoadingResource( const CMsgLoadingResource * ) = 0;
	virtual void BrowserStatusText( const CMsgStatusText * ) = 0;
	virtual void BrowserSetCursor( const CMsgSetCursor * ) = 0;
	virtual void BrowserFileLoadDialog( const CMsgFileLoadDialog * ) = 0;
	virtual void BrowserShowToolTip( const CMsgShowToolTip * ) = 0;
	virtual void BrowserUpdateToolTip( const CMsgUpdateToolTip * ) = 0;
	virtual void BrowserHideToolTip( const CMsgHideToolTip * ) = 0;
	virtual void BrowserSearchResults( const CMsgSearchResults * ) = 0;
	virtual void BrowserClose( const CMsgClose * ) = 0;
	virtual void BrowserHorizontalScrollBarSizeResponse( const CMsgHorizontalScrollBarSizeResponse * ) = 0;
	virtual void BrowserVerticalScrollBarSizeResponse( const CMsgVerticalScrollBarSizeResponse * ) = 0;
	virtual void BrowserGetZoomResponse( const CMsgGetZoomResponse * ) = 0;
	virtual void BrowserLinkAtPositionResponse( const CMsgLinkAtPositionResponse * ) = 0;
	virtual void BrowserZoomToElementAtPositionResponse( const CMsgZoomToElementAtPositionResponse * ) = 0;
	virtual void BrowserJSAlert( const CMsgJSAlert * ) = 0;
	virtual void BrowserJSConfirm( const CMsgJSConfirm * ) = 0;
	virtual void BrowserCanGoBackandForward( const CMsgCanGoBackAndForward * ) = 0;
	virtual void BrowserOpenSteamURL( const CMsgOpenSteamURL * ) = 0;
	virtual void BrowserSizePopup( const CMsgSizePopup * ) = 0;
	virtual void BrowserScalePageToValueResponse( const CMsgScalePageToValueResponse * ) = 0;
	virtual void BrowserRequestFullScreen( const CMsgRequestFullScreen * ) = 0;
	virtual void BrowserExitFullScreen( const CMsgExitFullScreen * ) = 0;
	virtual void BrowserGetCookiesForURLResponse( const CMsgGetCookiesForURLResponse * ) = 0;
	virtual void BrowserNodeGotFocus( const CMsgNodeHasFocus * ) = 0;
	virtual void BrowserSavePageToJPEGResponse( const CMsgSavePageToJPEGResponse * ) = 0;
	virtual void BrowserFocusedNodeValueResponse( const CMsgFocusedNodeTextResponse * ) = 0;
};

#endif // HTML_IHTMLCHROME_H
