#ifndef HTML_CHROME_H
#define HTML_CHROME_H
#ifdef _WIN32
#pragma once
#endif

#include "html/ichromehtmlwrapper.h"
#include "html/ihtmlchrome.h"
#include "html/htmlprotobuf.h"
#include "tier1/utlstring.h"
#include "tier0/tslist.h"
#include "tier1/utllinkedlist.h"
#include "tier1/utlvector.h"
#include "tier1/utlmap.h"

class CClientHandler;
class CefApp;
class CefSettingsTraits;
template <class T> class CefRefPtr;
template <class T> class CefStructBase;
typedef CefStructBase<CefSettingsTraits> CefSettings;

class CMsgBrowserCreate;
class CMsgBrowserRemove;
class CMsgBrowserSize;
class CMsgBrowserPosition;
class CMsgPostURL;
class CMsgStopLoad;
class CMsgReload;
class CMsgGoForward;
class CMsgGoBack;
class CMsgCopy;
class CMsgPaste;
class CMsgExecuteJavaScript;
class CMsgSetFocus;
class CMsgHorizontalScrollBarSize;
class CMsgVerticalScrollBarSize;
class CMsgFind;
class CMsgStopFind;
class CMsgSetHorizontalScroll;
class CMsgSetVerticalScroll;
class CMsgSetZoomLevel;
class CMsgViewSource;
class CMsgNeedsPaintResponse;
class CMsgBrowserErrorStrings;
class CMsgAddHeader;
class CMsgGetZoom;
class CMsgHidePopup;
class CMsgGetCookiesForURL;
class CMsgKeyDown;
class CMsgKeyUp;
class CMsgKeyChar;
class CMsgMouseDown;
class CMsgMouseUp;
class CMsgMouseDblClick;
class CMsgMouseWheel;
class CMsgMouseMove;
class CMsgMouseLeave;
class CMsgLinkAtPosition;
class CMsgZoomToElementAtPosition;
class CMsgZoomToFocusedElement;
class CMsgSavePageToJPEG;
class CMsgSetCookie;
class CMsgSetTargetFrameRate;
class CMsgFullRepaint;
class CMsgScalePageToValue;
class CMsgExitFullScreen;
class CMsgCloseFullScreenFlashIfOpen;
class CMsgPauseFullScreenFlashMovieIfOpen;
class CMsgFocusedNodeText;

#ifdef CEF_INCLUDE_CEF_CLIENT_H
#include "vstdlib/strtools.h"

class CChromePainter : public CefRenderHandler
{
public:
	CChromePainter( CClientHandler *pParent );
	virtual ~CChromePainter();
	virtual bool GetViewRect( CefRefPtr<CefBrowser> browser, CefRect &rect ) { return false; }
	virtual bool GetScreenRect( CefRefPtr<CefBrowser> browser, CefRect &rect ) { return false; }
	virtual bool GetScreenPoint( CefRefPtr<CefBrowser> browser, int viewX, int viewY, int &screenX, int &screenY ) { return false; }
	virtual void OnPopupShow( CefRefPtr<CefBrowser> browser, bool show );
	virtual void OnPopupSize( CefRefPtr<CefBrowser> browser, const CefRect &rect );
	virtual void OnPaint( CefRefPtr<CefBrowser> browser, CefRenderHandler::PaintElementType type, const CefRenderHandler::RectList &dirtyRects, const void *buffer );
	virtual void OnCursorChange( CefRefPtr<CefBrowser> browser, void *cursor ) {}
	virtual bool OnSetCursor( CefRefPtr<CefBrowser> browser, const CefRenderHandler::CursorType type, const void *pchIconData, int iWide, int iTall, int xHotSpot, int yHotSpot );
	virtual bool OnFileOpenDialog( CefRefPtr<CefBrowser> browser, bool bMultiSelect, const CefString &default_title, const CefString &default_file, CefRenderHandler::CefWebFileChooserCallback *pCallback );
	virtual bool OnEnterFullScreen( CefRefPtr<CefBrowser> browser );
	virtual bool OnExitFullScreen( CefRefPtr<CefBrowser> browser );
	bool BUpdated();
	void SetUpdated( bool state );
	void SetSize( int wide, int tall ) { m_nWide = wide; m_nTall = tall; }
	int GetTall() const { return m_nTall; }
	int GetWide() const { return m_nWide; }
	int GetMainTextureSize() const { return m_nWide * m_nTall * 4; }
	byte *PTextureData( uint32 iTexture );
	int GetPopupTall() const { return m_nPopupTall; }
	int GetPopupWide() const { return m_nPopupWide; }
	int GetPopupX() const { return m_nPopupX; }
	int GetPopupY() const { return m_nPopupY; }
	const byte *PPopupTextureData() { return m_PopupTexture.Base(); }
	const byte *PMainTextureData() { return m_MainTexture.Base(); }
	uint32 FlipTexture();
	void SetTextureUploaded( uint32 id );
	bool BPaintBufferAvailable();
	int GetUpdateX() const { return m_nUpdateX; }
	int GetUpdateY() const { return m_nUpdateY; }
	int GetUpdateWide() const { return m_nUpdateWide; }
	int GetUpdateTall() const { return m_nUpdateTall; }
	void ClearUpdateRect();
	void FullUpdateRect();
	const byte *PPopupTextureDataCached();
	bool BPopupVisible() const { return m_bPopupVisible; }
	bool BPopupVisibleAndPainted() const { return m_bPopupVisible && m_nPopupWide && m_nPopupTall && m_PopupTexture.Count() >= m_nPopupWide * m_nPopupTall * 4; }
	void PopupRect( int &x, int &y, int &wide, int &tall ) const
	{
		x = m_nPopupX;
		y = m_nPopupY;
		wide = m_nPopupWide;
		tall = m_nPopupTall;
	}

	IMPLEMENT_REFCOUNTING( CChromePainter );

private:
	uint32 m_iCurTexture;
	uint32 m_iTextureInFlight;
	int m_nWide;
	int m_nTall;
	int m_nPopupWide;
	int m_nPopupTall;
	int m_nUpdateX;
	int m_nUpdateY;
	int m_nUpdateWide;
	int m_nUpdateTall;
	CUtlVector<byte> m_Texture[2];
	CUtlVector<byte> m_PopupTextureCache;
	CUtlVector<byte> m_PopupTexture;
	CUtlVector<byte> m_MainTexture;
	bool m_bUpdated;
	CClientHandler *m_pParent;
	bool m_bPopupVisible;
	int m_nPopupX;
	int m_nPopupY;
};

class CClientHandler : public CefClient,
	public CefLifeSpanHandler,
	public CefLoadHandler,
	public CefRequestHandler,
	public CefDisplayHandler,
	public CefJSDialogHandler,
	public CefFindHandler,
	public CefMenuHandler,
	public CefFocusHandler,
	public CefPermissionHandler
{
public:
	CClientHandler( int iBrowser, const char *pchUserAgent, uint16 nSerial );
	virtual ~CClientHandler();
	virtual CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() { return this; }
	virtual CefRefPtr<CefLoadHandler> GetLoadHandler() { return this; }
	virtual CefRefPtr<CefRequestHandler> GetRequestHandler() { return this; }
	virtual CefRefPtr<CefDisplayHandler> GetDisplayHandler() { return this; }
	virtual CefRefPtr<CefRenderHandler> GetRenderHandler() { return &m_Painter; }
	virtual CefRefPtr<CefFocusHandler> GetFocusHandler() { return this; }
	virtual CefRefPtr<CefMenuHandler> GetMenuHandler() { return this; }
	virtual CefRefPtr<CefPermissionHandler> GetPermissionHandler() { return this; }
	virtual CefRefPtr<CefFindHandler> GetFindHandler() { return this; }
	virtual CefRefPtr<CefJSDialogHandler> GetJSDialogHandler() { return this; }
	virtual bool OnBeforePopup( CefRefPtr<CefBrowser> parentBrowser, const CefPopupFeatures &popupFeatures, CefWindowInfo &windowInfo, const CefString &url, CefRefPtr<CefClient> &client, CefBrowserSettings &settings );
	virtual void OnAfterCreated( CefRefPtr<CefBrowser> browser );
	virtual void OnBeforeClose( CefRefPtr<CefBrowser> browser );
	virtual bool DoClose( CefRefPtr<CefBrowser> browser ) { return false; }
	virtual bool OnNewTab( CefRefPtr<CefBrowser> parentBrowser, const CefPopupFeatures &popupFeatures, CefWindowInfo &windowInfo, const CefString &url, bool bForeground, CefRefPtr<CefClient> &client, CefBrowserSettings &settings );
	virtual void OnLoadStart( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, bool bIsNewNavigation );
	virtual void OnLoadEnd( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, int httpStatusCode, CefRefPtr<CefRequest> request );
	virtual bool OnLoadError( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefLoadHandler::ErrorCode errorCode, const CefString &failedUrl, CefString &errorText );
	virtual bool OnBeforeBrowse( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefRequest> request, CefRequestHandler::NavType navType, bool isRedirect, bool isNewTabRequest );
	virtual bool OnBeforeResourceLoad( CefRefPtr<CefBrowser> browser, CefRefPtr<CefRequest> request, CefString &redirectUrl, CefRefPtr<CefStreamReader> &resourceStream, CefRefPtr<CefResponse> response, int loadFlags );
	virtual void OnNavStateChange( CefRefPtr<CefBrowser> browser, bool canGoBack, bool canGoForward ) {}
	virtual void OnAddressChange( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString &url ) {}
	virtual void OnTitleChange( CefRefPtr<CefBrowser> browser, const CefString &title );
	virtual bool OnTooltip( CefRefPtr<CefBrowser> browser, CefString &text );
	virtual void OnStatusMessage( CefRefPtr<CefBrowser> browser, const CefString &value, CefDisplayHandler::StatusType type );
	virtual bool OnConsoleMessage( CefRefPtr<CefBrowser> browser, const CefString &message, const CefString &source, int line );
	virtual void OnTakeFocus( CefRefPtr<CefBrowser> browser, bool next ) {}
	virtual bool OnSetFocus( CefRefPtr<CefBrowser> browser, CefFocusHandler::FocusSource source ) { return true; }
	virtual void OnFocusedNodeChanged( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefDOMNode> node );
	virtual bool OnBeforeMenu( CefRefPtr<CefBrowser> browser, const CefMenuInfo &menuInfo ) { return true; }
	virtual void GetMenuLabel( CefRefPtr<CefBrowser> browser, CefMenuHandler::MenuId menuId, CefString &label ) {}
	virtual bool OnMenuAction( CefRefPtr<CefBrowser> browser, CefMenuHandler::MenuId menuId ) { return true; }
	virtual bool OnBeforeScriptExtensionLoad( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString &extensionName ) { return false; }
	virtual void OnFindResult( CefRefPtr<CefBrowser> browser, int identifier, int count, const CefRect &selectionRect, int activeMatchOrdinal, bool finalUpdate );
	virtual bool OnJSAlert( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString &message );
	virtual bool OnJSConfirm( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString &message, bool &retval );
	virtual bool OnJSPrompt( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString &message, const CefString &defaultValue, bool &retval, CefString &result );
	void FileOpenDialogResult( const char * );
	void Paint();
	bool BNeedsPaint();
	int GetTall() const { return m_Painter.GetTall(); }
	int GetWide() const { return m_Painter.GetWide(); }
	int GetUpdateX() const { return m_Painter.GetUpdateX(); }
	int GetUpdateY() const { return m_Painter.GetUpdateY(); }
	int GetUpdateWide() const { return m_Painter.GetUpdateWide(); }
	int GetUpdateTall() const { return m_Painter.GetUpdateTall(); }
	void ClearUpdateRect() { m_Painter.ClearUpdateRect(); }
	void FullUpdateRect() { m_Painter.FullUpdateRect(); m_Painter.SetUpdated( true ); }
	const byte *PPopupTextureDataCached() { return m_Painter.PPopupTextureDataCached(); }
	bool BPopupVisible() const { return m_Painter.BPopupVisible(); }
	bool BPopupVisibleAndPainted() const { return m_Painter.BPopupVisibleAndPainted(); }
	void PopupRect( int &x, int &y, int &wide, int &tall ) const { m_Painter.PopupRect( x, y, wide, tall ); }
	const byte *PTextureData( uint32 iTexture );
	uint32 FlipTexture() { return m_Painter.FlipTexture(); }
	void SetTextureUploaded( uint32 iTexture ) { m_Painter.SetTextureUploaded( iTexture ); }
	bool BPaintBufferReady() { return m_Painter.BPaintBufferAvailable(); }
	CefRefPtr<CefBrowser> GetBrowser();
	void CloseBrowser();
	// Keep these three serial accessors inline, including NSerial below.
	// This preserves the private GCC clone names in the browser unit.
	__attribute__((always_inline)) uint32 GetPageSerial() { return m_nPageSerial; }
	__attribute__((always_inline)) void SetPendingPageSerial( uint32 nPageSerial ) { m_nPendingPageSerial = nPageSerial; }
	void SetUserAgent( const char * );
	const char *PchCurrentURL() { return m_strCurrentUrl.String(); }
	bool IsVisuallyNonEmpty();
	void SetErrorStrings( const char *pchTitle, const char *pchHeader, const char *pchCacheMiss, const char *pchBadURL, const char *pchConnectionProblem, const char *pchProxyProblem, const char *pchUnknown );
	void SetMouseLocation( int nMouseX, int nMouseY );
	void GetMouseLocation( int &x, int &y ) { x = m_nMouseX; y = m_nMouseY; }
	void SetSize( int wide, int tall ) { m_nExpectedWide = wide; m_nExpectedTall = tall; }
	void GetExpectedSize( int &wide, int &tall ) { wide = m_nExpectedWide; tall = m_nExpectedTall; }
	void AddHeader( const char *pchHeader, const char *pchValue )
	{
		wchar_t header[256];
		Q_UTF8ToUnicode( pchHeader, header, sizeof( header ) );
		wchar_t value[256];
		Q_UTF8ToUnicode( pchValue, value, sizeof( value ) );
		m_vecHeaders.AddToTail( std::make_pair( header, value ) );
	}
	void RequestScreenShot( const CHTMLProtoBufMsg<CMsgSavePageToJPEG> &cmd );
	void SavePageToJPEGIfNeeded( CefRefPtr<CefBrowser> browser, const byte *pRGBA );
	bool BPendingScreenShot() { return m_Snapshot.m_flRequestTimeout > 0.0f && m_Snapshot.m_sURLSnapshot.IsValid() && m_Snapshot.m_flRequestTimeout < Plat_FloatTime(); }
	void SetUserAgentIdentifier( const char *pchIdent ) { m_strUserAgentIdentifier = pchIdent; }
	__attribute__((always_inline)) uint16 NSerial() { return m_nSerial; }
	bool BNeedsSizeChangeResponse() { return m_bSizeChangePending; }
	void SetSizeChangePending( bool pending ) { m_bSizeChangePending = pending; }
	void SetBrowserAgent( CefRefPtr<CefBrowser> browser );

	IMPLEMENT_REFCOUNTING( CClientHandler );
	CefCriticalSection critsec_;

public:
	void Lock() { critsec_.Lock(); }
	void Unlock() { critsec_.Unlock(); }

private:
	friend class CCEFThread;
	friend class CChromePainter;
	CefRefPtr<CefBrowser> m_Browser;
	CefRenderHandler::CefWebFileChooserCallback *m_pOpenFileCallback;
	uint16 m_nSerial;
	char m_szUserAgentExtras[256];
	CUtlString m_strCurrentUrl;
	CUtlString m_strPostData;
	CUtlString m_strLastRedirectURL;
	CUtlString m_strUserAgent;
	CUtlString m_strUserAgentIdentifier;
	CUtlString m_strToolTip;
	bool m_bShowingToolTip;
	CChromePainter m_Painter;
	bool m_bPendingPaint;
	CUtlVector<std::pair<std::wstring, std::wstring> > m_vecHeaders;
	int m_iBrowser;
	int m_nExpectedWide;
	int m_nExpectedTall;
	bool m_bBrowserClosing;
	uint32 m_nPageSerial;
	uint32 m_nPendingPageSerial;
	CUtlString m_sErrorTitle;
	CUtlString m_sErrorHeader;
	CUtlString m_sErrorCacheMiss;
	CUtlString m_sErrorBadURL;
	CUtlString m_sErrorConnectionProblem;
	CUtlString m_sErrorProxyProblem;
	CUtlString m_sErrorUnknown;
	int m_nMouseX;
	int m_nMouseY;

	struct SnapshotData_t
	{
		CUtlString m_sURLSnapshot;
		CUtlString m_sFileNameSnapshot;
		int m_nWide;
		int m_nTall;
		float m_flRequestTimeout;
	};
	SnapshotData_t m_Snapshot;

	struct CachedScrollBarState_t
	{
		int m_nX;
		int m_nY;
		int m_nWide;
		int m_nTall;
		int m_nMax;
		int m_nScroll;
		int m_bVisible;
	};
	CachedScrollBarState_t m_CachedVScroll;
	CachedScrollBarState_t m_CachedHScroll;
	bool m_bSizeChangePending;
};

#endif

class CCEFThread : public CThread
{
public:
	CCEFThread();
	virtual ~CCEFThread();
	void SetCEFPaths( const char *pchHTMLCacheDir, const char *pchCookiePath );
	void TriggerShutdown();
	void WakeThread();
	virtual int Run();
	void RunFrame();
	bool BHasPendingMessages() { return m_tslResponseBuffers.Count() > 0; }
	HTMLCommandBuffer_t *GetFreeCommandBuffer( EHTMLCommands eCmd, int iBrowser );
	void ReleaseCommandBuffer( HTMLCommandBuffer_t *pCmd );
	void PushCommand( HTMLCommandBuffer_t *pCmd );
	void PushResponse( HTMLCommandBuffer_t *pCmd );
	bool GetMainThreadCommand( HTMLCommandBuffer_t **ppCmd );
	HTMLCommandBuffer_t *BWaitForCommand( EHTMLCommands eCmd, int iBrowser );
	HTMLCommandBuffer_t *BWaitForResponse( EHTMLCommands eCmd, int iBrowser );
	bool GetCEFThreadCommand( HTMLCommandBuffer_t **ppCmd );
	void RunCurrentCommands();
	const char *PchWebkitUserAgent();

private:
	void AppGetSettings( CefSettings &settings, CefRefPtr<CefApp> &app );
	void CleanupTempFolders();
	void ThreadCreateBrowser( const CHTMLProtoBufMsg<CMsgBrowserCreate> & );
	void ThreadRemoveBrowser( const CHTMLProtoBufMsg<CMsgBrowserRemove> & );
	void ThreadBrowserSize( const CHTMLProtoBufMsg<CMsgBrowserSize> & );
	void ThreadBrowserPosition( const CHTMLProtoBufMsg<CMsgBrowserPosition> & );
	void ThreadBrowserPostURL( const CHTMLProtoBufMsg<CMsgPostURL> & );
	void ThreadBrowserStopLoad( const CHTMLProtoBufMsg<CMsgStopLoad> & );
	void ThreadBrowserReload( const CHTMLProtoBufMsg<CMsgReload> & );
	void ThreadBrowserGoForward( const CHTMLProtoBufMsg<CMsgGoForward> & );
	void ThreadBrowserGoBack( const CHTMLProtoBufMsg<CMsgGoBack> & );
	void ThreadBrowserCopy( const CHTMLProtoBufMsg<CMsgCopy> & );
	void ThreadBrowserPaste( const CHTMLProtoBufMsg<CMsgPaste> & );
	void ThreadBrowserExecuteJavascript( const CHTMLProtoBufMsg<CMsgExecuteJavaScript> & );
	void ThreadBrowserSetFocus( const CHTMLProtoBufMsg<CMsgSetFocus> & );
	void ThreadBrowserHorizontalScrollBarSize( const CHTMLProtoBufMsg<CMsgHorizontalScrollBarSize> & );
	void ThreadBrowserVerticalScrollBarSize( const CHTMLProtoBufMsg<CMsgVerticalScrollBarSize> & );
	void ThreadBrowserFind( const CHTMLProtoBufMsg<CMsgFind> & );
	void ThreadBrowserStopFind( const CHTMLProtoBufMsg<CMsgStopFind> & );
	void ThreadBrowserSetHorizontalScroll( const CHTMLProtoBufMsg<CMsgSetHorizontalScroll> & );
	void ThreadBrowserSetVerticalScroll( const CHTMLProtoBufMsg<CMsgSetVerticalScroll> & );
	void ThreadBrowserSetZoomLevel( const CHTMLProtoBufMsg<CMsgSetZoomLevel> & );
	void ThreadBrowserViewSource( const CHTMLProtoBufMsg<CMsgViewSource> & );
	void ThreadNeedsPaintResponse( const CHTMLProtoBufMsg<CMsgNeedsPaintResponse> & );
	void ThreadBrowserErrorStrings( const CHTMLProtoBufMsg<CMsgBrowserErrorStrings> & );
	void ThreadAddHeader( const CHTMLProtoBufMsg<CMsgAddHeader> & );
	void ThreadGetZoom( const CHTMLProtoBufMsg<CMsgGetZoom> & );
	void ThreadHidePopup( const CHTMLProtoBufMsg<CMsgHidePopup> & );
	void ThreadGetCookiesForURL( const CHTMLProtoBufMsg<CMsgGetCookiesForURL> & );
	void ThreadKeyDown( const CHTMLProtoBufMsg<CMsgKeyDown> & );
	void ThreadKeyUp( const CHTMLProtoBufMsg<CMsgKeyUp> & );
	void ThreadKeyTyped( const CHTMLProtoBufMsg<CMsgKeyChar> & );
	void ThreadMouseButtonDown( const CHTMLProtoBufMsg<CMsgMouseDown> & );
	void ThreadMouseButtonUp( const CHTMLProtoBufMsg<CMsgMouseUp> & );
	void ThreadMouseButtonDlbClick( const CHTMLProtoBufMsg<CMsgMouseDblClick> & );
	void ThreadMouseWheel( const CHTMLProtoBufMsg<CMsgMouseWheel> & );
	void ThreadMouseMove( const CHTMLProtoBufMsg<CMsgMouseMove> & );
	void ThreadMouseLeave( const CHTMLProtoBufMsg<CMsgMouseLeave> & );
	void ThreadLinkAtPosition( const CHTMLProtoBufMsg<CMsgLinkAtPosition> & );
	void ThreadZoomToElementAtPosition( const CHTMLProtoBufMsg<CMsgZoomToElementAtPosition> & );
	void ThreadZoomToFocusedElement( const CHTMLProtoBufMsg<CMsgZoomToFocusedElement> & );
	void ThreadSavePageToJPEG( const CHTMLProtoBufMsg<CMsgSavePageToJPEG> & );
	void ThreadSetCookie( const CHTMLProtoBufMsg<CMsgSetCookie> & );
	void ThreadSetTargetFrameRate( const CHTMLProtoBufMsg<CMsgSetTargetFrameRate> & );
	void ThreadFullRepaint( const CHTMLProtoBufMsg<CMsgFullRepaint> & );
	void ThreadSetPageScale( const CHTMLProtoBufMsg<CMsgScalePageToValue> & );
	void ThreadExitFullScreen( const CHTMLProtoBufMsg<CMsgExitFullScreen> & );
	void ThreadCloseFullScreenFlashIfOpen( const CHTMLProtoBufMsg<CMsgCloseFullScreenFlashIfOpen> & );
	void ThreadPauseFullScreenFlashMovieIfOpen( const CHTMLProtoBufMsg<CMsgPauseFullScreenFlashMovieIfOpen> & );
	void ThreadGetFocusedNodeText( const CHTMLProtoBufMsg<CMsgFocusedNodeText> & );
	void ThreadBrowserVerticalScrollBarSizeHelper( int, bool );
	void ThreadBrowserHorizontalScrollBarSizeHelper( int, bool );
	bool BIsValidBrowserHandle( uint32, int & );
	void SendSizeChangeEvents();
	void CheckForFullScreenFlashControl();

	CThreadEvent m_WakeEvent;
	CUtlString m_sHTMLCacheDir;
	CUtlString m_sCookiePath;
	bool m_bExit;
	CThreadEvent m_eventDidExit;

	CUtlLinkedList<CClientHandler *, int> m_listClientHandlers;
	CTSQueue<HTMLCommandBuffer_t *, false> m_tslCommandBuffers;
	CUtlVector<HTMLCommandBuffer_t *, CUtlMemory<HTMLCommandBuffer_t *> > m_vecQueueCommands;
	CTSQueue<HTMLCommandBuffer_t *, false> m_tslResponseBuffers;
	CUtlVector<HTMLCommandBuffer_t *, CUtlMemory<HTMLCommandBuffer_t *> > m_vecQueueResponses;
	CTSList<HTMLCommandBuffer_t *> m_tslUnsedBuffers;
	CThreadEvent m_evWaitingForCommand;
	CThreadEvent m_evWaitingForResponse;
	int m_nTargetFrameRate;
	uint16 m_nBrowserSerial;
	bool m_bFullScreenFlashVisible;
	bool m_bSawUserInputThisFrame;

	struct SizeChange_t
	{
		int iBrowser;
		int nBeforeWidth;
		int nBeforeHeight;
		float flNewZoom;
	};
	CUtlMap<int, SizeChange_t, int> m_mapSizeChangesPending;
};

CCEFThread &AccessHTMLWrapper();
void ChromeInit( const char *, const char * );
void ChromeShutdown();
bool ChromeSetWebCookie( const char *, const char *, const char *, const char *, int );
bool ChromeGetWebCookiesForURL( CUtlString *, const char *, const char * );
void ChromeSetClientBuildID( uint64 );
extern "C" IHTMLSerializer *CreateHTMLSerializer( IHTMLResponses_HL1 *, IHTMLChromeController * );

#endif // HTML_CHROME_H
