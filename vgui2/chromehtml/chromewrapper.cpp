#include "html/htmlmessages.pb.h"
#include "html_chrome.h"
#include "tier0/vprof.h"
#include "tier1/interface.h"

class CHTMLController : public IHTMLChromeController
{
public:
	CHTMLController()
	{
		m_BrowserSerial = 0;
		m_nCefTargetFrameRate = 0;
		SetDefLessFunc( m_mapBrowserRequests );
		SetDefLessFunc( m_mapBrowsers );
	}
	virtual ~CHTMLController() {}

	virtual bool Init( const char *pchHTMLCacheDir, const char *pchCookiePath );
	virtual void Shutdown();
	virtual void SetWebCookie( const char *pchHostname, const char *pchKey, const char *pchValue, const char *pchPath, int nExpires );
	virtual void GetWebCookiesForURL( CUtlString *pstrValue, const char *pchURL, const char *pchName );
	virtual void SetClientBuildID( uint64 ulBuildID );
	virtual bool BHasPendingMessages();
	virtual void CreateBrowser( IHTMLResponses *pBrowser, bool bPopupWindow, const char *pchUserAgentIdentifier );
	virtual void RemoveBrowser( IHTMLResponses *pBrowser );
	virtual bool RunFrame();
	virtual void WakeThread() { AccessHTMLWrapper().WakeThread(); }
	virtual HTMLCommandBuffer_t *GetFreeCommandBuffer( EHTMLCommands eCmd, int iBrowser )
	{
		return AccessHTMLWrapper().GetFreeCommandBuffer( eCmd, iBrowser );
	}
	virtual void PushCommand( HTMLCommandBuffer_t *pCmd ) { AccessHTMLWrapper().PushCommand( pCmd ); }

	bool GetMainThreadCommand( HTMLCommandBuffer_t **ppCmd ) { return AccessHTMLWrapper().GetMainThreadCommand( ppCmd ); }
	void ReleaseCommandBuffer( HTMLCommandBuffer_t *pCmd ) { AccessHTMLWrapper().ReleaseCommandBuffer( pCmd ); }
	virtual void SetCefThreadTargetFrameRate( uint32 nFPS );
	virtual IHTMLSerializer *CreateSerializer( IHTMLResponses_HL1 *pResponseTarget );

private:
	CUtlMap<uint32, IHTMLResponses *, int> m_mapBrowserRequests;
	uint32 m_BrowserSerial;
	CUtlMap<uint32, IHTMLResponses *, int> m_mapBrowsers;
	int m_nCefTargetFrameRate;
};

static CHTMLController s_HTMLController;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CHTMLController, IHTMLChromeController, "ChromeHTML_Controller_001", s_HTMLController );

void CHTMLController::CreateBrowser( IHTMLResponses *pBrowser, bool bPopupWindow, const char *pchUserAgentIdentifier )
{
	m_mapBrowserRequests.Insert( ++m_BrowserSerial, pBrowser );

	CHTMLProtoBufMsg<CMsgBrowserCreate> cmd( eHTMLCommands_BrowserCreate );
	cmd.Body().set_request_id( m_BrowserSerial );
	cmd.Body().set_popup( bPopupWindow );
	cmd.Body().set_useragent( pchUserAgentIdentifier );

	HTMLCommandBuffer_t *pBuf = AccessHTMLWrapper().GetFreeCommandBuffer( eHTMLCommands_BrowserCreate, -1 );
	cmd.SerializeCrossProc( &pBuf->m_Buffer );
	AccessHTMLWrapper().PushCommand( pBuf );
}

void CHTMLController::RemoveBrowser( IHTMLResponses *pBrowser )
{
	for ( int i = 0; i < m_mapBrowsers.MaxElement(); ++i )
	{
		if ( !m_mapBrowsers.IsValidIndex( i ) )
			continue;
		if ( m_mapBrowsers[i] == pBrowser )
		{
			CHTMLProtoBufMsg<CMsgBrowserRemove> cmd( eHTMLCommands_BrowserRemove );
			cmd.Body().set_browser_handle( pBrowser->BrowserGetIndex() );
			HTMLCommandBuffer_t *pBuf = AccessHTMLWrapper().GetFreeCommandBuffer( eHTMLCommands_BrowserRemove, pBrowser->BrowserGetIndex() );
			cmd.SerializeCrossProc( &pBuf->m_Buffer );
			AccessHTMLWrapper().PushCommand( pBuf );
			m_mapBrowsers.RemoveAt( i );
		}
	}

	for ( int i = 0; i < m_mapBrowserRequests.MaxElement(); ++i )
	{
		if ( !m_mapBrowserRequests.IsValidIndex( i ) )
			continue;
		if ( m_mapBrowserRequests[i] == pBrowser )
			m_mapBrowserRequests.RemoveAt( i );
	}
}

bool CHTMLController::Init( const char *pchHTMLCacheDir, const char *pchCookiePath )
{
	ChromeInit( pchHTMLCacheDir, pchCookiePath );
	return true;
}

void CHTMLController::Shutdown()
{
	ChromeShutdown();
}

#define HANDLE_RESPONSE( command, type, callback ) \
	case eHTMLCommands_##command: \
	{ \
		CHTMLProtoBufMsg<CMsg##type> cmd( eHTMLCommands_##command ); \
		if ( !cmd.BDeserializeCrossProc( &pCmd->m_Buffer ) ) \
		{ \
			bError = true; \
			break; \
		} \
		int idx = m_mapBrowsers.Find( cmd.Body().browser_handle() ); \
		if ( idx != m_mapBrowsers.InvalidIndex() ) \
		{ \
			if ( m_mapBrowsers[idx] ) \
				m_mapBrowsers[idx]->callback( &cmd.Body() ); \
		} \
		break; \
	}

bool CHTMLController::RunFrame()
{
	VPROF( "CHTMLController::RunFrame" );
	HTMLCommandBuffer_t *pCmd;
	bool bError = false;
	bool bDidwork = false;
	while ( GetMainThreadCommand( &pCmd ) )
	{
		bDidwork = true;
		switch ( pCmd->m_eCmd )
		{
		case eHTMLCommands_BrowserCreateResponse:
		{
			CHTMLProtoBufMsg<CMsgBrowserCreateResponse> cmd( eHTMLCommands_BrowserCreateResponse );
			if ( !cmd.BDeserializeCrossProc( &pCmd->m_Buffer ) )
			{
				bError = true;
				break;
			}

			int idx = m_mapBrowserRequests.Find( cmd.Body().request_id() );
			if ( idx != m_mapBrowserRequests.InvalidIndex() )
			{
				m_mapBrowsers.Insert( cmd.Body().browser_handle(), m_mapBrowserRequests[idx] );
				m_mapBrowserRequests[idx]->BrowserSetIndex( cmd.Body().browser_handle() );
				m_mapBrowserRequests.RemoveAt( idx );
			}
			break;
		}
		HANDLE_RESPONSE( BrowserReady, BrowserReady, BrowserReady )
		HANDLE_RESPONSE( NeedsPaint, NeedsPaint, BrowserNeedsPaint )
		HANDLE_RESPONSE( StartRequest, StartRequest, BrowserStartRequest )
		HANDLE_RESPONSE( URLChanged, URLChanged, BrowserURLChanged )
		HANDLE_RESPONSE( FinishedRequest, FinishedRequest, BrowserFinishedRequest )
		HANDLE_RESPONSE( ShowPopup, ShowPopup, BrowserShowPopup )
		HANDLE_RESPONSE( HidePopup, HidePopup, BrowserHidePopup )
		HANDLE_RESPONSE( OpenNewTab, OpenNewTab, BrowserOpenNewTab )
		HANDLE_RESPONSE( PopupHTMLWindow, PopupHTMLWindow, BrowserPopupHTMLWindow )
		HANDLE_RESPONSE( SetHTMLTitle, SetHTMLTitle, BrowserSetHTMLTitle )
		HANDLE_RESPONSE( LoadingResource, LoadingResource, BrowserLoadingResource )
		HANDLE_RESPONSE( StatusText, StatusText, BrowserStatusText )
		HANDLE_RESPONSE( SetCursor, SetCursor, BrowserSetCursor )
		HANDLE_RESPONSE( FileLoadDialog, FileLoadDialog, BrowserFileLoadDialog )
		HANDLE_RESPONSE( ShowToolTip, ShowToolTip, BrowserShowToolTip )
		HANDLE_RESPONSE( UpdateToolTip, UpdateToolTip, BrowserUpdateToolTip )
		HANDLE_RESPONSE( HideToolTip, HideToolTip, BrowserHideToolTip )
		HANDLE_RESPONSE( SearchResults, SearchResults, BrowserSearchResults )
		HANDLE_RESPONSE( Close, Close, BrowserClose )
		HANDLE_RESPONSE( GetZoomResponse, GetZoomResponse, BrowserGetZoomResponse )
		HANDLE_RESPONSE( HorizontalScrollBarSizeResponse, HorizontalScrollBarSizeResponse, BrowserHorizontalScrollBarSizeResponse )
		HANDLE_RESPONSE( VerticalScrollBarSizeResponse, VerticalScrollBarSizeResponse, BrowserVerticalScrollBarSizeResponse )
		HANDLE_RESPONSE( LinkAtPositionResponse, LinkAtPositionResponse, BrowserLinkAtPositionResponse )
		HANDLE_RESPONSE( ZoomToElementAtPositionResponse, ZoomToElementAtPositionResponse, BrowserZoomToElementAtPositionResponse )
		HANDLE_RESPONSE( JSAlert, JSAlert, BrowserJSAlert )
		HANDLE_RESPONSE( JSConfirm, JSConfirm, BrowserJSConfirm )
		HANDLE_RESPONSE( OpenSteamURL, OpenSteamURL, BrowserOpenSteamURL )
		HANDLE_RESPONSE( CanGoBackandForward, CanGoBackAndForward, BrowserCanGoBackandForward )
		HANDLE_RESPONSE( SizePopup, SizePopup, BrowserSizePopup )
		HANDLE_RESPONSE( ScaleToValueResponse, ScalePageToValueResponse, BrowserScalePageToValueResponse )
		HANDLE_RESPONSE( RequestFullScreen, RequestFullScreen, BrowserRequestFullScreen )
		HANDLE_RESPONSE( ExitFullScreen, ExitFullScreen, BrowserExitFullScreen )
		HANDLE_RESPONSE( GetCookiesForURLResponse, GetCookiesForURLResponse, BrowserGetCookiesForURLResponse )
		HANDLE_RESPONSE( NodeGotFocus, NodeHasFocus, BrowserNodeGotFocus )
		HANDLE_RESPONSE( SavePageToJPEGResponse, SavePageToJPEGResponse, BrowserSavePageToJPEGResponse )
		HANDLE_RESPONSE( GetFocusedNodeValueResponse, FocusedNodeTextResponse, BrowserFocusedNodeValueResponse )
		}

		if ( bError )
			Warning( "Failed to parse command %d", pCmd->m_eCmd );
		ReleaseCommandBuffer( pCmd );
	}
	return bDidwork;
}

void CHTMLController::SetWebCookie( const char *pchHostname, const char *pchKey, const char *pchValue, const char *pchPath, int nExpires )
{
	ChromeSetWebCookie( pchHostname, pchKey, pchValue, pchPath, nExpires );
}

void CHTMLController::SetClientBuildID( uint64 ulBuildID )
{
	ChromeSetClientBuildID( ulBuildID );
}

void CHTMLController::GetWebCookiesForURL( CUtlString *pstrValue, const char *pchURL, const char *pchName )
{
	ChromeGetWebCookiesForURL( pstrValue, pchURL, pchName );
}

bool CHTMLController::BHasPendingMessages()
{
	return AccessHTMLWrapper().BHasPendingMessages();
}

void CHTMLController::SetCefThreadTargetFrameRate( uint32 nFPS )
{
	if ( m_nCefTargetFrameRate == nFPS )
		return;
	m_nCefTargetFrameRate = nFPS;

	CHTMLProtoBufMsg<CMsgSetTargetFrameRate> cmd( eHTMLCommands_SetTargetFrameRate );
	cmd.Body().set_ntargetframerate( nFPS );
	HTMLCommandBuffer_t *pBuf = AccessHTMLWrapper().GetFreeCommandBuffer( eHTMLCommands_SetTargetFrameRate, -1 );
	cmd.SerializeCrossProc( &pBuf->m_Buffer );
	AccessHTMLWrapper().PushCommand( pBuf );
}

IHTMLSerializer *CHTMLController::CreateSerializer( IHTMLResponses_HL1 *pResponseTarget )
{
	return CreateHTMLSerializer( pResponseTarget, this );
}

static_assert( sizeof( CHTMLController ) == 84 && sizeof( CCEFThread ) == 632, "Chrome controller ABI" );
