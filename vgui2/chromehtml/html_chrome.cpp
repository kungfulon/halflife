#include "include/internal/cef_types_wrappers.h"
#include "../../common/compiler.h"
static_assert( sizeof( CefString ) == 12, "CefString" );
#include "include/cef_render_handler.h"
#include "include/cef_display_handler.h"
#include "include/cef_find_handler.h"
#include "include/cef_dom.h"
#include "include/cef_focus_handler.h"
#include "include/cef_jsdialog_handler.h"
#include "include/cef_life_span_handler.h"
#include "include/cef_load_handler.h"
#include "include/cef_menu_handler.h"
#include "include/cef_permission_handler.h"
#include "include/cef_request_handler.h"
#include "include/cef_client.h"
#include "include/cef_browser.h"
#include "include/cef_request.h"
#include "include/cef_response.h"
#include "include/cef_runnable.h"
#include "include/cef_task.h"
#include "include/cef_app.h"
#include "html/htmlmessages.pb.h"
#include "html_chrome.h"
#include "include/cef_cookie.h"
#include "tier0/fasttimer.h"
#include "tier0/vprof.h"

static_assert( sizeof( CCEFThread ) == 632, "CCEFThread" );
static_assert( sizeof( CClientHandler ) == 704, "CClientHandler" );
static_assert( sizeof( CChromePainter ) == 168, "CChromePainter" );

static uint64 sm_ulBuildID;
static CCEFThread g_CEFThread;

CCEFThread &AccessHTMLWrapper()
{
	return g_CEFThread;
}

bool ThreadInterlockedAssignIf64( volatile int64 *pDest, int64 value, int64 comperand )
{
	return __sync_bool_compare_and_swap( pDest, comperand, value );
}


class CStrAutoEncode
{
public:
	CStrAutoEncode( const char *pString ) : m_pString( pString ), m_pWString( NULL ) {}
	CStrAutoEncode( const wchar_t *pString ) : m_pString( NULL ), m_pWString( pString ) {}

	const wchar_t *ToWString()
	{
		if ( !m_pWString )
		{
			Q_UTF8ToUnicode( m_pString, m_wbuffer, sizeof( m_wbuffer ) );
			return m_wbuffer;
		}
		return m_pWString;
	}
	const char *ToString()
	{
		if ( !m_pString )
		{
			Q_UnicodeToUTF8( m_pWString, (char *)m_wbuffer, sizeof( m_wbuffer ) );
			return (char *)m_wbuffer;
		}
		return m_pString;
	}

private:
	wchar_t m_wbuffer[1024];
	const char *m_pString;
	const wchar_t *m_pWString;
};

#define SEND_HTML_RESPONSE( command ) \
	cmd.Body().set_browser_handle( m_iBrowser ); \
	HTMLCommandBuffer_t *pBuf = g_CEFThread.GetFreeCommandBuffer( command, m_iBrowser ); \
	cmd.SerializeCrossProc( &pBuf->m_Buffer ); \
	g_CEFThread.PushResponse( pBuf )

CCEFThread::CCEFThread()
	: m_WakeEvent( false ), m_eventDidExit( false ),
	  m_evWaitingForCommand( false ), m_evWaitingForResponse( false )
{
	m_nTargetFrameRate = 60;
	m_nBrowserSerial = 0;
	m_bExit = false;
	m_bFullScreenFlashVisible = false;
	m_bSawUserInputThisFrame = false;
	SetDefLessFunc( m_mapSizeChangesPending );
}

CCEFThread::~CCEFThread()
{
	if ( !m_bExit )
	{
		TriggerShutdown();
		Join( 20000 );
	}
}

void CCEFThread::SetCEFPaths( const char *pchHTMLCacheDir, const char *pchCookiePath )
{
	m_sHTMLCacheDir = pchHTMLCacheDir;
	m_sCookiePath = pchCookiePath;
}

void CCEFThread::TriggerShutdown()
{
	m_bExit = true;
	m_WakeEvent.Set();
	m_evWaitingForCommand.Set();
	m_eventDidExit.Wait( 1000 );
}

void CCEFThread::WakeThread()
{
	m_WakeEvent.Set();
}

#define HANDLE_COMMAND( command, type, method ) \
	case eHTMLCommands_##command: \
	{ \
		CHTMLProtoBufMsg<CMsg##type> cmd( eHTMLCommands_##command ); \
		if ( !cmd.BDeserializeCrossProc( &pCmd->m_Buffer ) ) \
		{ \
			bError = true; \
			break; \
		} \
		cmd.Body().set_browser_handle( pCmd->m_iBrowser ); \
		g_CEFThread.method( cmd ); \
		break; \
	}
#define HANDLE_GLOBAL_COMMAND( command, type, method ) \
	case eHTMLCommands_##command: \
	{ \
		CHTMLProtoBufMsg<CMsg##type> cmd( eHTMLCommands_##command ); \
		if ( !cmd.BDeserializeCrossProc( &pCmd->m_Buffer ) ) \
		{ \
			bError = true; \
			break; \
		} \
		g_CEFThread.method( cmd ); \
		break; \
	}

void CCEFThread::RunCurrentCommands()
{
	bool bError = false;
	HTMLCommandBuffer_t *pCmd = NULL;
	while ( GetCEFThreadCommand( &pCmd ) )
	{
		switch ( pCmd->m_eCmd )
		{
		HANDLE_GLOBAL_COMMAND( BrowserCreate, BrowserCreate, ThreadCreateBrowser )
		HANDLE_COMMAND( BrowserRemove, BrowserRemove, ThreadRemoveBrowser )
		HANDLE_COMMAND( BrowserSize, BrowserSize, ThreadBrowserSize )
		HANDLE_COMMAND( BrowserPosition, BrowserPosition, ThreadBrowserPosition )
		HANDLE_COMMAND( PostURL, PostURL, ThreadBrowserPostURL )
		HANDLE_COMMAND( StopLoad, StopLoad, ThreadBrowserStopLoad )
		HANDLE_COMMAND( Reload, Reload, ThreadBrowserReload )
		HANDLE_COMMAND( GoForward, GoForward, ThreadBrowserGoForward )
		HANDLE_COMMAND( GoBack, GoBack, ThreadBrowserGoBack )
		HANDLE_COMMAND( Copy, Copy, ThreadBrowserCopy )
		HANDLE_COMMAND( Paste, Paste, ThreadBrowserPaste )
		HANDLE_COMMAND( ExecuteJavaScript, ExecuteJavaScript, ThreadBrowserExecuteJavascript )
		HANDLE_COMMAND( SetFocus, SetFocus, ThreadBrowserSetFocus )
		HANDLE_COMMAND( HorizontalScrollBarSize, HorizontalScrollBarSize, ThreadBrowserHorizontalScrollBarSize )
		HANDLE_COMMAND( VerticalScrollBarSize, VerticalScrollBarSize, ThreadBrowserVerticalScrollBarSize )
		HANDLE_COMMAND( Find, Find, ThreadBrowserFind )
		HANDLE_COMMAND( StopFind, StopFind, ThreadBrowserStopFind )
		HANDLE_COMMAND( SetHorizontalScroll, SetHorizontalScroll, ThreadBrowserSetHorizontalScroll )
		HANDLE_COMMAND( SetVerticalScroll, SetVerticalScroll, ThreadBrowserSetVerticalScroll )
		HANDLE_COMMAND( SetZoomLevel, SetZoomLevel, ThreadBrowserSetZoomLevel )
		HANDLE_COMMAND( ViewSource, ViewSource, ThreadBrowserViewSource )
		HANDLE_COMMAND( NeedsPaintResponse, NeedsPaintResponse, ThreadNeedsPaintResponse )
		HANDLE_COMMAND( BrowserErrorStrings, BrowserErrorStrings, ThreadBrowserErrorStrings )
		HANDLE_COMMAND( AddHeader, AddHeader, ThreadAddHeader )
		HANDLE_COMMAND( GetZoom, GetZoom, ThreadGetZoom )
		HANDLE_GLOBAL_COMMAND( SetCookie, SetCookie, ThreadSetCookie )
		HANDLE_GLOBAL_COMMAND( SetTargetFrameRate, SetTargetFrameRate, ThreadSetTargetFrameRate )
		HANDLE_COMMAND( HidePopup, HidePopup, ThreadHidePopup )
		HANDLE_COMMAND( FullRepaint, FullRepaint, ThreadFullRepaint )
		HANDLE_COMMAND( GetCookiesForURL, GetCookiesForURL, ThreadGetCookiesForURL )
		HANDLE_COMMAND( ZoomToCurrentlyFocusedNode, ZoomToFocusedElement, ThreadZoomToFocusedElement )
		HANDLE_COMMAND( GetFocusedNodeValue, FocusedNodeText, ThreadGetFocusedNodeText )
		HANDLE_COMMAND( MouseDown, MouseDown, ThreadMouseButtonDown )
		HANDLE_COMMAND( MouseUp, MouseUp, ThreadMouseButtonUp )
		HANDLE_COMMAND( MouseDblClick, MouseDblClick, ThreadMouseButtonDlbClick )
		HANDLE_COMMAND( MouseWheel, MouseWheel, ThreadMouseWheel )
		HANDLE_COMMAND( KeyDown, KeyDown, ThreadKeyDown )
		HANDLE_COMMAND( KeyUp, KeyUp, ThreadKeyUp )
		HANDLE_COMMAND( KeyChar, KeyChar, ThreadKeyTyped )
		HANDLE_COMMAND( MouseMove, MouseMove, ThreadMouseMove )
		HANDLE_COMMAND( MouseLeave, MouseLeave, ThreadMouseLeave )
		HANDLE_COMMAND( LinkAtPosition, LinkAtPosition, ThreadLinkAtPosition )
		HANDLE_COMMAND( ZoomToElementAtPosition, ZoomToElementAtPosition, ThreadZoomToElementAtPosition )
		HANDLE_COMMAND( SavePageToJPEG, SavePageToJPEG, ThreadSavePageToJPEG )
		HANDLE_COMMAND( SetPageScale, ScalePageToValue, ThreadSetPageScale )
		HANDLE_COMMAND( ExitFullScreen, ExitFullScreen, ThreadExitFullScreen )
		HANDLE_COMMAND( CloseFullScreenFlashIfOpen, CloseFullScreenFlashIfOpen, ThreadCloseFullScreenFlashIfOpen )
		HANDLE_COMMAND( PauseFullScreenFlashMovieIfOpen, PauseFullScreenFlashMovieIfOpen, ThreadPauseFullScreenFlashMovieIfOpen )

		default:
			break;
		}

		if ( pCmd->m_eCmd == eHTMLCommands_KeyDown || pCmd->m_eCmd == eHTMLCommands_MouseDown ||
		     pCmd->m_eCmd == eHTMLCommands_MouseDblClick )
			m_bSawUserInputThisFrame = true;

		ReleaseCommandBuffer( pCmd );
	}
}

#undef HANDLE_COMMAND
#undef HANDLE_GLOBAL_COMMAND

void CCEFThread::ReleaseCommandBuffer( HTMLCommandBuffer_t *pBuf )
{
	pBuf->m_eCmd = eHTMLCommands_None;
	pBuf->m_iBrowser = -1;
	pBuf->m_Buffer.Clear();
	m_tslUnsedBuffers.PushItem( pBuf );
}

HTMLCommandBuffer_t *CCEFThread::GetFreeCommandBuffer( EHTMLCommands eCmd, int iBrowser )
{
	HTMLCommandBuffer_t *pBuf;
	if ( !m_tslUnsedBuffers.PopItem( &pBuf ) )
		pBuf = new HTMLCommandBuffer_t;
	pBuf->m_eCmd = eCmd;
	pBuf->m_iBrowser = iBrowser;
	return pBuf;
}

HTMLCommandBuffer_t *CCEFThread::BWaitForCommand( EHTMLCommands eCmd, int iBrowser )
{
	while ( !m_bExit )
	{
		HTMLCommandBuffer_t *pBuf = NULL;
		while ( m_tslCommandBuffers.PopItem( &pBuf ) && pBuf )
		{
			if ( pBuf->m_iBrowser == iBrowser )
			{
				if ( pBuf->m_eCmd == eCmd )
					return pBuf;
				if ( pBuf->m_eCmd == eHTMLCommands_BrowserRemove )
					return NULL;
			}
			m_vecQueueCommands.AddToTail( pBuf );
			pBuf = NULL;
		}
		m_evWaitingForCommand.Wait( TT_INFINITE );
	}
	return NULL;
}

HTMLCommandBuffer_t *CCEFThread::BWaitForResponse( EHTMLCommands eCmd, int iBrowser )
{
	while ( !m_bExit )
	{
		HTMLCommandBuffer_t *pBuf = NULL;
		while ( m_tslResponseBuffers.PopItem( &pBuf ) && pBuf )
		{
			if ( pBuf->m_iBrowser == iBrowser )
			{
				if ( pBuf->m_eCmd == eCmd )
					return pBuf;
				if ( pBuf->m_eCmd == eHTMLCommands_BrowserRemove )
					return NULL;
			}
			m_vecQueueResponses.AddToTail( pBuf );
			pBuf = NULL;
		}
		m_evWaitingForResponse.Wait( TT_INFINITE );
	}
	return NULL;
}

void CCEFThread::PushCommand( HTMLCommandBuffer_t *pBuf )
{
	m_tslCommandBuffers.PushItem( pBuf );
	m_evWaitingForCommand.Set();
}

void CCEFThread::PushResponse( HTMLCommandBuffer_t *pBuf )
{
	m_tslResponseBuffers.PushItem( pBuf );
	m_evWaitingForResponse.Set();
}

bool CCEFThread::GetMainThreadCommand( HTMLCommandBuffer_t **pBuf )
{
	if ( m_vecQueueResponses.Count() )
	{
		*pBuf = m_vecQueueResponses[0];
		m_vecQueueResponses.Remove( 0 );
		return true;
	}
	return m_tslResponseBuffers.PopItem( pBuf );
}


bool CCEFThread::GetCEFThreadCommand( HTMLCommandBuffer_t **pBuf )
{
	if ( m_vecQueueCommands.Count() )
	{
		*pBuf = m_vecQueueCommands[0];
		m_vecQueueCommands.Remove( 0 );
		return true;
	}
	return m_tslCommandBuffers.PopItem( pBuf );
}
const char *CCEFThread::PchWebkitUserAgent()
{
	return "Mozilla/5.0 (%s; U; %s; en-US; %s/%llu; %s) AppleWebKit/535.15 (KHTML, like Gecko) Chrome/18.0.989.0 Safari/535.11";
}

void CCEFThread::ThreadCreateBrowser( const CHTMLProtoBufMsg<CMsgBrowserCreate> &htmlCommand )
{
	int idx = m_listClientHandlers.AddToTail();
	++m_nBrowserSerial;
	CClientHandler *pBrowser = new CClientHandler( idx + ( m_nBrowserSerial << 16 ), PchWebkitUserAgent(), m_nBrowserSerial );
	pBrowser->SetUserAgentIdentifier( htmlCommand.BodyConst().useragent().c_str() );

	CHTMLProtoBufMsg<CMsgBrowserCreateResponse> cmd( eHTMLCommands_BrowserCreateResponse );
	cmd.Body().set_browser_handle( idx + ( m_nBrowserSerial << 16 ) );
	cmd.Body().set_request_id( htmlCommand.BodyConst().request_id() );
	HTMLCommandBuffer_t *pBuf = GetFreeCommandBuffer( eHTMLCommands_BrowserCreateResponse, idx );
	cmd.SerializeCrossProc( &pBuf->m_Buffer );
	PushResponse( pBuf );

	m_listClientHandlers[idx] = pBrowser;
	pBrowser->AddRef();

	CefWindowInfo info;
	info.SetAsOffScreen( NULL );
	info.m_bPopupWindow = htmlCommand.BodyConst().popup();

	CefBrowserSettings settings;
	settings.threaded_compositing_enabled = true;
	settings.fullscreen_enabled = true;
	settings.java_disabled = true;
	settings.local_storage_disabled = true;
	settings.databases_disabled = true;
	settings.application_cache_disabled = true;
	settings.developer_tools_disabled = true;
	settings.drag_drop_disabled = true;
	settings.webgl_disabled = true;

	CefBrowser::CreateBrowserSync( info, pBrowser, "", settings );
	CefDoMessageLoopWork();
}

bool CCEFThread::BIsValidBrowserHandle( uint32 nHandle, int &iClient )
{
	iClient = nHandle & 0xffff;
	if ( m_listClientHandlers.IsValidIndex( iClient ) )
	{
		if ( m_listClientHandlers[iClient]->NSerial() == ( nHandle >> 16 ) )
			return true;
	}

	iClient = -1;
	return false;
}

#define BROWSER_COMMAND( command ) \
	int iClient; \
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) ) \
		if ( m_listClientHandlers[iClient]->GetBrowser() ) \
			m_listClientHandlers[iClient]->GetBrowser()->command

void CCEFThread::ThreadRemoveBrowser( const CHTMLProtoBufMsg<CMsgBrowserRemove> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
	{
		m_listClientHandlers[iClient]->CloseBrowser();
		m_listClientHandlers[iClient]->Release();
		m_listClientHandlers[iClient] = NULL;
		m_listClientHandlers.Remove( iClient );
	}
}

void CCEFThread::ThreadBrowserSize( const CHTMLProtoBufMsg<CMsgBrowserSize> &htmlCommand )
{
	BROWSER_COMMAND( SetSize( PET_VIEW, htmlCommand.BodyConst().width(), htmlCommand.BodyConst().height() ) );
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
		m_listClientHandlers[iClient]->SetSize( htmlCommand.BodyConst().width(), htmlCommand.BodyConst().height() );
}

void CCEFThread::ThreadBrowserPosition( const CHTMLProtoBufMsg<CMsgBrowserPosition> &htmlCommand )
{

}

void CCEFThread::ThreadBrowserPostURL( const CHTMLProtoBufMsg<CMsgPostURL> &htmlCommand )
{
	if ( htmlCommand.BodyConst().url().empty() )
		return;

	const char *pchPostData = htmlCommand.BodyConst().post().c_str();
	if ( !pchPostData || !*pchPostData )
	{
		BROWSER_COMMAND( GetMainFrame()->LoadURL( std::wstring( CStrAutoEncode( htmlCommand.BodyConst().url().c_str() ).ToWString() ) ) );
	}
	else
	{
		CefRefPtr<CefRequest> request = CefRequest::CreateRequest();
		request->SetURL( CStrAutoEncode( htmlCommand.BodyConst().url().c_str() ).ToWString() );

		CefRefPtr<CefPostDataElement> postDataElement = CefPostDataElement::CreatePostDataElement();
		std::string data = pchPostData;
		postDataElement->SetToBytes( data.size(), data.c_str() );

		CefRefPtr<CefPostData> postData = CefPostData::CreatePostData();
		postData->AddElement( postDataElement );
		request->SetPostData( postData );

		BROWSER_COMMAND( GetMainFrame()->LoadRequest( request ) );
	}

	int iClient;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
		m_listClientHandlers[iClient]->SetPendingPageSerial( htmlCommand.BodyConst().pageserial() );

	CefDoMessageLoopWork();
}

void CCEFThread::ThreadBrowserStopLoad( const CHTMLProtoBufMsg<CMsgStopLoad> &htmlCommand )
{
	BROWSER_COMMAND( StopLoad() );
}

void CCEFThread::ThreadBrowserReload( const CHTMLProtoBufMsg<CMsgReload> &htmlCommand )
{
	BROWSER_COMMAND( Reload() );
}

void CCEFThread::ThreadBrowserGoForward( const CHTMLProtoBufMsg<CMsgGoForward> &htmlCommand )
{
	BROWSER_COMMAND( GoForward() );
}

void CCEFThread::ThreadBrowserGoBack( const CHTMLProtoBufMsg<CMsgGoBack> &htmlCommand )
{
	BROWSER_COMMAND( GoBack() );
}

void CCEFThread::ThreadBrowserCopy( const CHTMLProtoBufMsg<CMsgCopy> &htmlCommand )
{
	BROWSER_COMMAND( GetMainFrame()->Copy() );
}

void CCEFThread::ThreadBrowserPaste( const CHTMLProtoBufMsg<CMsgPaste> &htmlCommand )
{
	BROWSER_COMMAND( GetMainFrame()->Paste() );
}

void CCEFThread::ThreadBrowserExecuteJavascript( const CHTMLProtoBufMsg<CMsgExecuteJavaScript> &htmlCommand )
{
	BROWSER_COMMAND( GetMainFrame()->ExecuteJavaScript( CStrAutoEncode( htmlCommand.BodyConst().script().c_str() ).ToWString(), L"", 0 ) );
}

void CCEFThread::ThreadBrowserSetFocus( const CHTMLProtoBufMsg<CMsgSetFocus> &htmlCommand )
{
	BROWSER_COMMAND( SetFocus( htmlCommand.BodyConst().focus() ) );
}

void CCEFThread::ThreadBrowserHorizontalScrollBarSize( const CHTMLProtoBufMsg<CMsgHorizontalScrollBarSize> &htmlCommand )
{
	ThreadBrowserHorizontalScrollBarSizeHelper( htmlCommand.BodyConst().browser_handle(), true );
}

void CCEFThread::ThreadBrowserHorizontalScrollBarSizeHelper( int iBrowser, bool bForceSendUpdate )
{
	CClientHandler::CachedScrollBarState_t scroll = {};
	float flZoom = 0.0f;
	int iClient = 0;
	if ( BIsValidBrowserHandle( iBrowser, iClient ) )
	{
		CClientHandler *pHandler = m_listClientHandlers[iClient];

		if ( pHandler->GetBrowser() )
		{
			scroll.m_nMax = pHandler->GetBrowser()->HorizontalScrollMax();
			scroll.m_nScroll = pHandler->GetBrowser()->HorizontalScroll();
			scroll.m_bVisible = pHandler->GetBrowser()->IsHorizontalScrollBarVisible();
			pHandler->GetBrowser()->HorizontalScrollBarSize( scroll.m_nX, scroll.m_nY, scroll.m_nWide, scroll.m_nTall );
			flZoom = pHandler->GetBrowser()->GetZoomLevel();

			if ( scroll.m_nMax < 0 )
				scroll.m_nMax = 0;
			if ( flZoom == 0.0f )
				flZoom = 1.0f;
		}

		if ( bForceSendUpdate || memcmp( &pHandler->m_CachedHScroll, &scroll, sizeof( scroll ) ) )
		{
			pHandler->m_CachedHScroll = scroll;
			CHTMLProtoBufMsg<CMsgHorizontalScrollBarSizeResponse> cmd( eHTMLCommands_HorizontalScrollBarSizeResponse );
			cmd.Body().set_x( scroll.m_nX );
			cmd.Body().set_y( scroll.m_nY );
			cmd.Body().set_wide( scroll.m_nWide );
			cmd.Body().set_tall( scroll.m_nTall );
			cmd.Body().set_scroll_max( scroll.m_nMax );
			cmd.Body().set_scroll( scroll.m_nScroll );
			cmd.Body().set_visible( scroll.m_bVisible );
			cmd.Body().set_zoom( flZoom );
			int m_iBrowser = iBrowser;
			SEND_HTML_RESPONSE( eHTMLCommands_HorizontalScrollBarSizeResponse );
		}
	}
}

void CCEFThread::ThreadBrowserVerticalScrollBarSize( const CHTMLProtoBufMsg<CMsgVerticalScrollBarSize> &htmlCommand )
{
	ThreadBrowserVerticalScrollBarSizeHelper( htmlCommand.BodyConst().browser_handle(), true );
}

void CCEFThread::ThreadBrowserVerticalScrollBarSizeHelper( int iBrowser, bool bForceSendUpdate )
{
	CClientHandler::CachedScrollBarState_t scroll = {};
	float flZoom = 0.0f;
	int iClient = 0;
	if ( BIsValidBrowserHandle( iBrowser, iClient ) )
	{
		CClientHandler *pHandler = m_listClientHandlers[iClient];

		if ( pHandler->GetBrowser() )
		{
			scroll.m_nMax = pHandler->GetBrowser()->VerticalScrollMax();
			scroll.m_nScroll = pHandler->GetBrowser()->VerticalScroll();
			scroll.m_bVisible = pHandler->GetBrowser()->IsVeritcalScrollBarVisible();
			pHandler->GetBrowser()->VerticalScrollBarSize( scroll.m_nX, scroll.m_nY, scroll.m_nWide, scroll.m_nTall );
			flZoom = pHandler->GetBrowser()->GetZoomLevel();

			if ( scroll.m_nMax < 0 )
				scroll.m_nMax = 0;
			if ( flZoom == 0.0f )
				flZoom = 1.0f;
		}

		if ( bForceSendUpdate || memcmp( &pHandler->m_CachedVScroll, &scroll, sizeof( scroll ) ) )
		{
			pHandler->m_CachedVScroll = scroll;
			CHTMLProtoBufMsg<CMsgVerticalScrollBarSizeResponse> cmd( eHTMLCommands_VerticalScrollBarSizeResponse );
			cmd.Body().set_x( scroll.m_nX );
			cmd.Body().set_y( scroll.m_nY );
			cmd.Body().set_wide( scroll.m_nWide );
			cmd.Body().set_tall( scroll.m_nTall );
			cmd.Body().set_scroll_max( scroll.m_nMax );
			cmd.Body().set_scroll( scroll.m_nScroll );
			cmd.Body().set_visible( scroll.m_bVisible );
			cmd.Body().set_zoom( flZoom );
			int m_iBrowser = iBrowser;
			SEND_HTML_RESPONSE( eHTMLCommands_VerticalScrollBarSizeResponse );
		}
	}
}

void CCEFThread::ThreadBrowserFind( const CHTMLProtoBufMsg<CMsgFind> &htmlCommand )
{
	BROWSER_COMMAND( Find( 1, htmlCommand.BodyConst().find().c_str(), !htmlCommand.BodyConst().reverse(), false, htmlCommand.BodyConst().infind() ) );
}

void CCEFThread::ThreadBrowserStopFind( const CHTMLProtoBufMsg<CMsgStopFind> &htmlCommand )
{
	BROWSER_COMMAND( StopFinding( true ) );
}

void CCEFThread::ThreadBrowserSetHorizontalScroll( const CHTMLProtoBufMsg<CMsgSetHorizontalScroll> &htmlCommand )
{
	BROWSER_COMMAND( SetHorizontalScroll( htmlCommand.BodyConst().scroll() ) );
	ThreadBrowserHorizontalScrollBarSizeHelper( htmlCommand.BodyConst().browser_handle(), true );
}

void CCEFThread::ThreadBrowserSetVerticalScroll( const CHTMLProtoBufMsg<CMsgSetVerticalScroll> &htmlCommand )
{
	BROWSER_COMMAND( SetVerticalScroll( htmlCommand.BodyConst().scroll() ) );
	ThreadBrowserVerticalScrollBarSizeHelper( htmlCommand.BodyConst().browser_handle(), true );
}

void CCEFThread::ThreadBrowserSetZoomLevel( const CHTMLProtoBufMsg<CMsgSetZoomLevel> &htmlCommand )
{
	BROWSER_COMMAND( SetZoomLevel( htmlCommand.BodyConst().zoom() ) );
	CefDoMessageLoopWork();
	ThreadBrowserHorizontalScrollBarSizeHelper( htmlCommand.BodyConst().browser_handle(), true );
	ThreadBrowserVerticalScrollBarSizeHelper( htmlCommand.BodyConst().browser_handle(), true );
}

void CCEFThread::ThreadBrowserViewSource( const CHTMLProtoBufMsg<CMsgViewSource> &htmlCommand )
{
	BROWSER_COMMAND( GetMainFrame()->ViewSource() );
}

void CCEFThread::ThreadAddHeader( const CHTMLProtoBufMsg<CMsgAddHeader> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
		m_listClientHandlers[iClient]->AddHeader( htmlCommand.BodyConst().key().c_str(), htmlCommand.BodyConst().value().c_str() );
}

void CCEFThread::ThreadNeedsPaintResponse( const CHTMLProtoBufMsg<CMsgNeedsPaintResponse> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
		m_listClientHandlers[iClient]->SetTextureUploaded( htmlCommand.BodyConst().textureid() );
}

void CCEFThread::ThreadBrowserErrorStrings( const CHTMLProtoBufMsg<CMsgBrowserErrorStrings> &cmd )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( cmd.BodyConst().browser_handle(), iClient ) )
	{
		m_listClientHandlers[iClient]->SetErrorStrings( cmd.BodyConst().title().c_str(), cmd.BodyConst().header().c_str(),
		    cmd.BodyConst().cache_miss().c_str(), cmd.BodyConst().bad_url().c_str(), cmd.BodyConst().connection_problem().c_str(),
		    cmd.BodyConst().proxy_problem().c_str(), cmd.BodyConst().unknown().c_str() );
	}
}

void CCEFThread::ThreadGetZoom( const CHTMLProtoBufMsg<CMsgGetZoom> &htmlCmd )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCmd.BodyConst().browser_handle(), iClient ) )
	{
		float flZoom = 0.0f;
		if ( m_listClientHandlers[iClient]->GetBrowser() )
			flZoom = m_listClientHandlers[iClient]->GetBrowser()->GetZoomLevel();
		if ( flZoom == 0.0f )
			flZoom = 1.0f;
		if ( flZoom > 100.0f )
			flZoom /= 100.0f;

		CHTMLProtoBufMsg<CMsgGetZoomResponse> cmd( eHTMLCommands_GetZoomResponse );
		cmd.Body().set_zoom( flZoom );
		int m_iBrowser = htmlCmd.BodyConst().browser_handle();
		SEND_HTML_RESPONSE( eHTMLCommands_GetZoomResponse );
	}
}

void IOT_SetCookie( const CefString &url, CefCookie *cookie, CThreadEvent *pEvent )
{
	CefSetCookie( url, *cookie );
	pEvent->Set();
}

void CCEFThread::ThreadSetCookie( const CHTMLProtoBufMsg<CMsgSetCookie> &htmlCommand )
{
	CefCookie cookie;
	cef_string_utf8_set( htmlCommand.BodyConst().key().c_str(), htmlCommand.BodyConst().key().size(), &cookie.name, true );
	cef_string_utf8_set( htmlCommand.BodyConst().value().c_str(), htmlCommand.BodyConst().value().size(), &cookie.value, true );
	cef_string_utf8_set( htmlCommand.BodyConst().path().c_str(), htmlCommand.BodyConst().path().size(), &cookie.path, true );

	// The Linux worker receives the expiration field but does not apply it.
	CThreadEvent event( false );
	CefPostTask( TID_IO, NewCefRunnableFunction( IOT_SetCookie, htmlCommand.BodyConst().host().c_str(), &cookie, &event ) );
	event.Wait( 0xffffffff );
}

class CCefCookie
{
public:
	CUtlString sValue;
	CUtlString sName;
	CUtlString sDomain;
	CUtlString sPath;
};

class CookieVisitor : public CefCookieVisitor
{
public:
	CookieVisitor( CUtlVector<CCefCookie> *pVecCookies, CThreadEvent *pEvent )
		: m_pVecCookies( pVecCookies ), m_pEvent( pEvent ) {}

	virtual ~CookieVisitor()
	{
		m_pEvent->Set();
	}

	virtual bool Visit( const CefCookie &cookie, int count, int total, bool &deleteCookie )
	{
		CCefCookie cookieCopy;
		cookieCopy.sValue = cookie.value.str;
		cookieCopy.sName = cookie.name.str;
		cookieCopy.sDomain = cookie.domain.str;
		cookieCopy.sPath = cookie.path.str;
		m_pVecCookies->AddToTail( cookieCopy );
		return true;
	}

private:
	CUtlVector<CCefCookie> *m_pVecCookies;
	CThreadEvent *m_pEvent;

	IMPLEMENT_REFCOUNTING( CookieVisitor );
};

void IOT_CookiesForURL( const CefString &url, CThreadEvent *pEvent, CUtlVector<CCefCookie> *pVecCookies )
{
	CefVisitUrlCookies( url, false, new CookieVisitor( pVecCookies, pEvent ) );
}

void CCEFThread::ThreadGetCookiesForURL( const CHTMLProtoBufMsg<CMsgGetCookiesForURL> &htmlCommand )
{
	CUtlVector<CCefCookie> vecCookies;
	CThreadEvent event( false );
	CefPostTask( TID_IO, NewCefRunnableFunction( IOT_CookiesForURL, htmlCommand.BodyConst().url().c_str(), &event, &vecCookies ) );
	event.Wait( 0xffffffff );

	CHTMLProtoBufMsg<CMsgGetCookiesForURLResponse> cmd( eHTMLCommands_GetCookiesForURLResponse );
	int m_iBrowser = htmlCommand.BodyConst().browser_handle();
	cmd.Body().set_url( htmlCommand.BodyConst().url() );

	for ( int i = 0; i < vecCookies.Count(); ++i )
	{
		CCookie *pCookie = cmd.Body().add_cookies();
		pCookie->set_name( vecCookies[i].sName.String() );
		pCookie->set_value( vecCookies[i].sValue.String() );
		pCookie->set_domain( vecCookies[i].sDomain.String() );
		pCookie->set_path( vecCookies[i].sPath.String() );
	}

	SEND_HTML_RESPONSE( eHTMLCommands_GetCookiesForURLResponse );
}

void CCEFThread::ThreadSetTargetFrameRate( const CHTMLProtoBufMsg<CMsgSetTargetFrameRate> &htmlCommand )
{
	m_nTargetFrameRate = htmlCommand.BodyConst().ntargetframerate();
}

void CCEFThread::ThreadHidePopup( const CHTMLProtoBufMsg<CMsgHidePopup> &htmlCommand )
{
	BROWSER_COMMAND( HidePopup() );

	iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
		m_listClientHandlers[iClient]->FullUpdateRect();
}

#undef BROWSER_COMMAND

void CCEFThread::ThreadFullRepaint( const CHTMLProtoBufMsg<CMsgFullRepaint> &htmlCommand )
{
	int iClient;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
	{
		if ( m_listClientHandlers[iClient]->GetBrowser()->IsVisuallyNonEmpty() )
		{
			int wide, tall;
			m_listClientHandlers[iClient]->GetExpectedSize( wide, tall );
			CefRect rect;
			rect.width = wide;
			rect.height = tall;
			m_listClientHandlers[iClient]->GetBrowser()->Invalidate( rect );
		}
		else
		{
			m_listClientHandlers[iClient]->GetBrowser()->Reload();
		}
	}
}

void CCEFThread::AppGetSettings( CefSettings &settings, CefRefPtr<CefApp> &app )
{
	settings.multi_threaded_message_loop = false;
	CefString( &settings.cache_path ) = m_sHTMLCacheDir.String();
	CefString( &settings.product_version ) = "Steam";
	settings.graphics_implementation = DESKTOP_IN_PROCESS_COMMAND_BUFFER;
}

void CCEFThread::CleanupTempFolders()
{
}

int CCEFThread::Run()
{
	{
		CefSettings settings;
		CefRefPtr<CefApp> app;
		AppGetSettings( settings, app );
		CefInitialize( settings, app, "" );

		CLimitTimer timer;
		CLimitTimer timerLastCefThink;
		timerLastCefThink.SetLimit( 1000000 );

		while ( !m_bExit )
		{
			m_bSawUserInputThisFrame = false;
			timer.SetLimit( 1000000 / m_nTargetFrameRate );
			{
				VPROF( "CCEFThread - RunCurrentCommands()" );
				RunCurrentCommands();
			}

			if ( m_listClientHandlers.Count() || timerLastCefThink.BLimitReached() )
			{
				VPROF( "CCEFThread - CefDoMessageLoopWork()" );
				CefDoMessageLoopWork();
				timerLastCefThink.SetLimit( 1000000 );
			}

			CheckForFullScreenFlashControl();

			{
				VPROF( "CCEFThread - Scroll" );
				for ( int i = m_listClientHandlers.Head(); i != m_listClientHandlers.InvalidIndex(); i = m_listClientHandlers.Next( i ) )
				{
					int nBrowser = i + ( m_listClientHandlers[i]->NSerial() << 16 );
					ThreadBrowserHorizontalScrollBarSizeHelper( nBrowser, false );
					ThreadBrowserVerticalScrollBarSizeHelper( nBrowser, false );
				}
			}

			{
				VPROF( "CCEFThread - SendSizeChangeEvents" );
				SendSizeChangeEvents();
			}

			{
				VPROF( "CCEFThread - Paint" );
				for ( int i = m_listClientHandlers.Head(); i != m_listClientHandlers.InvalidIndex(); i = m_listClientHandlers.Next( i ) )
				{
					m_listClientHandlers[i]->Paint();
					if ( m_listClientHandlers[i]->BPaintBufferReady() && m_listClientHandlers[i]->BNeedsPaint() && m_listClientHandlers[i]->GetBrowser() )
					{
						uint32 textureID = m_listClientHandlers[i]->FlipTexture();
						const byte *pRGBA = m_listClientHandlers[i]->PTextureData( textureID );
						if ( pRGBA )
						{
							if ( m_listClientHandlers[i]->BPendingScreenShot() )
								m_listClientHandlers[i]->SavePageToJPEGIfNeeded( m_listClientHandlers[i]->GetBrowser(), pRGBA );

							m_listClientHandlers[i]->Lock();
							CHTMLProtoBufMsg<CMsgNeedsPaint> cmd( eHTMLCommands_NeedsPaint );
							cmd.Body().set_browser_handle( i + ( m_listClientHandlers[i]->NSerial() << 16 ) );
							cmd.Body().set_wide( m_listClientHandlers[i]->GetWide() );
							cmd.Body().set_tall( m_listClientHandlers[i]->GetTall() );
							cmd.Body().set_rgba( (intp)pRGBA );
							cmd.Body().set_pageserial( m_listClientHandlers[i]->GetPageSerial() );
							cmd.Body().set_textureid( textureID );
							cmd.Body().set_updatex( m_listClientHandlers[i]->GetUpdateX() );
							cmd.Body().set_updatey( m_listClientHandlers[i]->GetUpdateY() );
							cmd.Body().set_updatewide( m_listClientHandlers[i]->GetUpdateWide() );
							cmd.Body().set_updatetall( m_listClientHandlers[i]->GetUpdateTall() );
							cmd.Body().set_scrollx( m_listClientHandlers[i]->GetBrowser()->HorizontalScroll() );
							cmd.Body().set_scrolly( m_listClientHandlers[i]->GetBrowser()->VerticalScroll() );

							if ( m_listClientHandlers[i]->BPopupVisibleAndPainted() )
							{
								int x, y, wide, tall;
								m_listClientHandlers[i]->PopupRect( x, y, wide, tall );
								cmd.Body().set_combobox_rgba( (intp)m_listClientHandlers[i]->PPopupTextureDataCached() );
								cmd.Body().set_combobox_wide( wide );
								cmd.Body().set_combobox_tall( tall );
							}

							m_listClientHandlers[i]->ClearUpdateRect();
							HTMLCommandBuffer_t *pBuf = g_CEFThread.GetFreeCommandBuffer( eHTMLCommands_NeedsPaint, i );
							cmd.SerializeCrossProc( &pBuf->m_Buffer );
							m_listClientHandlers[i]->Unlock();

							g_CEFThread.PushResponse( pBuf );
						}
						else
						{
							m_listClientHandlers[i]->SetTextureUploaded( textureID );
						}
					}
				}
			}

			{
				VPROF( "Sleep - FPS Limiting" );
				if ( timer.BLimitReached() )
					ThreadSleep( 1 );
				else
					m_WakeEvent.Wait( timer.CMicroSecLeft() / 1000 );
			}
		}

		for ( int i = m_listClientHandlers.Head(); i != m_listClientHandlers.InvalidIndex(); i = m_listClientHandlers.Next( i ) )
		{
			if ( m_listClientHandlers[i] )
				m_listClientHandlers[i]->CloseBrowser();
			m_listClientHandlers[i] = NULL;
		}
		m_listClientHandlers.RemoveAll();
		CefDoMessageLoopWork();
		CefShutdown();
		CleanupTempFolders();
	}

	m_eventDidExit.Set();
	return 0;
}

void CCEFThread::CheckForFullScreenFlashControl()
{
}

void ChromeInit( const char *pchHTMLCacheDir, const char *pchCookiePath )
{
	g_CEFThread.SetCEFPaths( pchHTMLCacheDir, pchCookiePath );
	g_CEFThread.SetName( "UICEFThread" );
	g_CEFThread.Start( 0 );
}

void ChromeShutdown()
{
	g_CEFThread.TriggerShutdown();
	g_CEFThread.Join( 20000 );
}

bool ChromeSetWebCookie( const char *pchHostname, const char *pchName, const char *pchValue, const char *pchPath, int nExpires )
{
	CHTMLProtoBufMsg<CMsgSetCookie> cmd( eHTMLCommands_SetCookie );
	cmd.Body().set_value( pchValue );
	cmd.Body().set_key( pchName );
	cmd.Body().set_path( pchPath );
	cmd.Body().set_host( pchHostname );
	if ( nExpires )
		cmd.Body().set_expires( nExpires );

	HTMLCommandBuffer_t *pBuf = g_CEFThread.GetFreeCommandBuffer( eHTMLCommands_SetCookie, -1 );
	cmd.SerializeCrossProc( &pBuf->m_Buffer );
	g_CEFThread.PushCommand( pBuf );
	g_CEFThread.WakeThread();
	return true;
}

bool ChromeGetWebCookiesForURL( CUtlString *pstrValue, const char *pchURL, const char *pchName )
{
	*pstrValue = "";
	{
		CHTMLProtoBufMsg<CMsgGetCookiesForURL> cmd( eHTMLCommands_GetCookiesForURL );
		cmd.Body().set_url( pchURL );

		HTMLCommandBuffer_t *pCmd = g_CEFThread.GetFreeCommandBuffer( eHTMLCommands_GetCookiesForURL, -1 );
		cmd.SerializeCrossProc( &pCmd->m_Buffer );
		g_CEFThread.PushCommand( pCmd );
	}

	HTMLCommandBuffer_t *pBuf = g_CEFThread.BWaitForResponse( eHTMLCommands_GetCookiesForURLResponse, -1 );
	if ( pBuf )
	{
		CHTMLProtoBufMsg<CMsgGetCookiesForURLResponse> cmdResponse( eHTMLCommands_GetCookiesForURLResponse );
		if ( cmdResponse.BDeserializeCrossProc( &pBuf->m_Buffer ) )
		{
			for ( int i = 0; i < cmdResponse.BodyConst().cookies_size(); ++i )
			{
				const CCookie &cookie = cmdResponse.BodyConst().cookies( i );
				if ( cookie.name() == pchName )
					*pstrValue = cookie.value().c_str();
			}
		}
		g_CEFThread.ReleaseCommandBuffer( pBuf );
	}
	return true;
}

void ChromeSetClientBuildID( uint64 ulBuildID )
{
	sm_ulBuildID = ulBuildID;
}

CChromePainter::CChromePainter( CClientHandler *pParent )
{
	m_iCurTexture = 0;
	m_iTextureInFlight = 2;
	m_pParent = pParent;
	m_bUpdated = false;
	m_nWide = m_nTall = 0;
	m_bPopupVisible = false;
	ClearUpdateRect();
}

CChromePainter::~CChromePainter()
{
}

#define CLAMP( x, lo, hi ) ( (x) > (hi) ? (hi) : (x) < (lo) ? (lo) : (x) )

void CChromePainter::OnPaint( CefRefPtr<CefBrowser> browser, CefRenderHandler::PaintElementType type, const CefRenderHandler::RectList &dirtyRects, const void *buffer )
{
	VPROF( "CChromePainter::DrawSubTextureRGBA" );

	int wide, tall;
	browser->GetSize( type, wide, tall );
	if ( type == PET_VIEW )
	{
		m_nWide = wide;
		m_nTall = tall;
	}
	else if ( type == PET_POPUP )
	{
		m_nPopupWide = wide;
		m_nPopupTall = tall;
	}

	if ( type == PET_POPUP && m_nPopupWide * m_nPopupTall == 0 )
		return;

	if ( type == PET_VIEW && m_nWide * m_nTall == 0 )
		return;

	if ( !m_pParent->IsVisuallyNonEmpty() )
		return;

	if ( type == PET_POPUP )
	{
		m_PopupTexture.EnsureCount( m_nPopupTall * m_nPopupWide * 4 );
		memcpy( m_PopupTexture.Base(), buffer, m_nPopupTall * m_nPopupWide * 4 );
		m_bUpdated = true;
	}
	else
	{
		m_MainTexture.EnsureCount( m_nTall * m_nWide * 4 );
		memcpy( m_MainTexture.Base(), buffer, m_nTall * m_nWide * 4 );

		RectList::const_iterator iter = dirtyRects.begin();
		if ( iter == dirtyRects.end() )
		{
			m_nUpdateX = 0;
			m_nUpdateY = 0;
			m_nUpdateWide = m_nWide;
			m_nUpdateTall = m_nTall;
			m_bUpdated = true;
		}
		else
		{
			for ( ; iter != dirtyRects.end(); iter++ )
			{
				if ( m_nUpdateX < 0 || m_nUpdateY < 0 || m_nUpdateWide < 0 || m_nUpdateTall < 0 )
				{
					m_nUpdateX = iter->x;
					m_nUpdateY = iter->y;
					m_nUpdateWide = iter->width;
					m_nUpdateTall = iter->height;
				}
				else
				{
					int nNewX = m_nUpdateX < iter->x ? m_nUpdateX : iter->x;
					int nNewY = m_nUpdateY < iter->y ? m_nUpdateY : iter->y;

					if ( m_nUpdateX + m_nUpdateWide < iter->x + iter->width )
						m_nUpdateWide = iter->x + iter->width - nNewX;
					else if ( nNewX < m_nUpdateX )
						m_nUpdateWide += m_nUpdateX - nNewX;

					if ( m_nUpdateY + m_nUpdateTall < iter->y + iter->height )
						m_nUpdateTall = iter->y + iter->height - nNewY;
					else if ( nNewY < m_nUpdateY )
						m_nUpdateWide += m_nUpdateY - nNewY; // Original expands the width here.

					m_nUpdateX = nNewX;
					m_nUpdateY = nNewY;
				}
			}

			m_nUpdateX = CLAMP( m_nUpdateX, 0, m_nWide );
			m_nUpdateY = CLAMP( m_nUpdateY, 0, m_nTall );

			if ( m_nUpdateX + m_nUpdateWide > m_nWide )
				m_nUpdateWide = CLAMP( m_nWide - m_nUpdateX, 0, m_nWide );
			if ( m_nUpdateY + m_nUpdateTall > m_nTall )
				m_nUpdateTall = CLAMP( m_nTall - m_nUpdateY, 0, m_nTall );
		}

		if ( m_nUpdateX >= 0 && m_nUpdateY >= 0 && m_nUpdateWide > 0 && m_nUpdateTall > 0 )
			m_bUpdated = true;
	}
}

#undef CLAMP

bool CChromePainter::BUpdated()
{
	return m_bUpdated;
}

void CChromePainter::SetUpdated( bool state )
{
	m_bUpdated = state;
}

uint32 CChromePainter::FlipTexture()
{
	uint32 iTextureInFlight = m_iCurTexture;
	m_iCurTexture = ( m_iCurTexture + 1 ) % 2;
	return iTextureInFlight;
}

void CChromePainter::SetTextureUploaded( uint32 id )
{
	m_iTextureInFlight = id;
}

byte *CChromePainter::PTextureData( uint32 iTexture )
{
	m_Texture[iTexture].EnsureCapacity( GetMainTextureSize() );
	return m_Texture[iTexture].Base();
}

bool CChromePainter::BPaintBufferAvailable()
{
	return m_nWide > 0 && m_nTall > 0 && m_iTextureInFlight != m_iCurTexture;
}

void CChromePainter::ClearUpdateRect()
{
	m_nUpdateX = m_nUpdateY = m_nUpdateWide = m_nUpdateTall = -1;
}

void CChromePainter::FullUpdateRect()
{
	m_nUpdateX = m_nUpdateY = 0;
	m_nUpdateWide = m_nWide;
	m_nUpdateTall = m_nTall;
}

const byte *CChromePainter::PPopupTextureDataCached()
{
	m_PopupTextureCache.EnsureCount( m_PopupTexture.Count() );
	memcpy( m_PopupTextureCache.Base(), m_PopupTexture.Base(), m_PopupTexture.Count() );
	return m_PopupTextureCache.Base();
}

CClientHandler::CClientHandler( int iBrowser, const char *pchUserAgent, uint16 nSerial ) : m_Painter( this )
{
	m_nSerial = nSerial;
	m_iBrowser = iBrowser;
	m_nExpectedWide = m_nExpectedTall = 0;
	m_szUserAgentExtras[0] = 0;
	// Inferred from the constructor gap and the vector cleanup generated by Scout.
	m_Browser = NULL;
	m_bShowingToolTip = false;
	m_strUserAgent = pchUserAgent;
	m_bPendingPaint = false;
	m_nMouseX = 0;
	m_nMouseY = 0;
	m_bBrowserClosing = false;
	m_nPageSerial = 0;
	m_nPendingPageSerial = 0;
	m_bSizeChangePending = false;

	m_Painter.AddRef();
	memset( &m_CachedHScroll, 0, sizeof( m_CachedHScroll ) );
	memset( &m_CachedVScroll, 0, sizeof( m_CachedVScroll ) );
}

CClientHandler::~CClientHandler()
{
}

bool CClientHandler::OnBeforePopup( CefRefPtr<CefBrowser> parentBrowser, const CefPopupFeatures &popupFeatures, CefWindowInfo &windowInfo, const CefString &url, CefRefPtr<CefClient> &client, CefBrowserSettings &settings )
{
	if ( url.size() && ( Q_stristr( url.c_str(), "steam://" ) || Q_stristr( url.c_str(), "steambeta://" ) ) && !Q_stristr( url.c_str(), "/close" ) )
	{
		CStrAutoEncode urlString( url.c_str() );
		CHTMLProtoBufMsg<CMsgOpenSteamURL> cmd( eHTMLCommands_OpenSteamURL );
		cmd.Body().set_url( urlString.ToString() );
		SEND_HTML_RESPONSE( eHTMLCommands_OpenSteamURL );
		return true;
	}

	CStrAutoEncode urlString( url.c_str() );
	static bool bInPopup = false;
	if ( urlString.ToString() && *urlString.ToString() )
	{
		if ( !bInPopup )
		{
			bInPopup = true;

			CHTMLProtoBufMsg<CMsgPopupHTMLWindow> cmd( eHTMLCommands_PopupHTMLWindow );
			cmd.Body().set_url( urlString.ToString() );
			if ( popupFeatures.xSet )
				cmd.Body().set_x( popupFeatures.x );
			if ( popupFeatures.ySet )
				cmd.Body().set_y( popupFeatures.y );
			if ( popupFeatures.widthSet )
				cmd.Body().set_wide( popupFeatures.width );
			if ( popupFeatures.heightSet )
				cmd.Body().set_tall( popupFeatures.height );

			SEND_HTML_RESPONSE( eHTMLCommands_PopupHTMLWindow );
			bInPopup = false;
			return true;
		}
	}

	return !bInPopup;
}

bool CClientHandler::OnNewTab( CefRefPtr<CefBrowser> parentBrowser, const CefPopupFeatures &popupFeatures, CefWindowInfo &windowInfo, const CefString &url, bool bForeground, CefRefPtr<CefClient> &client, CefBrowserSettings &settings )
{
	CHTMLProtoBufMsg<CMsgOpenNewTab> cmd( eHTMLCommands_OpenNewTab );
	cmd.Body().set_url( url.c_str() );
	cmd.Body().set_bforeground( bForeground );
	SEND_HTML_RESPONSE( eHTMLCommands_OpenNewTab );
	return true;
}

void CClientHandler::OnAfterCreated( CefRefPtr<CefBrowser> browser )
{
	Lock();
	if ( !m_Browser )
	{
		m_Browser = browser;
		browser->SetShowScrollBars( false );
		SetBrowserAgent( browser );
		if ( m_nExpectedWide > 0 && m_nExpectedTall > 0 )
			browser->SetSize( PET_VIEW, m_nExpectedWide, m_nExpectedTall );

		CHTMLProtoBufMsg<CMsgBrowserReady> cmd( eHTMLCommands_BrowserReady );
		SEND_HTML_RESPONSE( eHTMLCommands_BrowserReady );
	}
	Unlock();
}

bool CClientHandler::OnBeforeBrowse( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefRequest> request, CefRequestHandler::NavType navType, bool isRedirect, bool isNewTabRequest )
{
	std::string sURL = request->GetURL();
	if ( sURL.size() && ( sURL.find( "steam://" ) == 0 || sURL.find( "steambeta://" ) == 0 ) && sURL.find( "/close" ) == std::string::npos )
	{
		CHTMLProtoBufMsg<CMsgOpenSteamURL> cmd( eHTMLCommands_OpenSteamURL );
		cmd.Body().set_url( CStrAutoEncode( request->GetURL().c_str() ).ToString() );
		SEND_HTML_RESPONSE( eHTMLCommands_OpenSteamURL );
		return true;
	}

	if ( isNewTabRequest )
		return false;

	if ( !frame.get() || !frame->IsMain() )
		return false;

	if ( request->GetPostData() )
	{
		CefPostData::ElementVector elements;
		request->GetPostData()->GetElements( elements );
		CefPostData::ElementVector::const_iterator it = elements.begin();
		m_strPostData = "";
		CUtlVector<char> vecPostBytes;
		for ( ; it != elements.end(); it++ )
		{
			if ( it->get()->GetType() == PDE_TYPE_BYTES )
			{
				size_t nBytes = it->get()->GetBytesCount();
				int curInsertPos = vecPostBytes.Count();
				vecPostBytes.EnsureCount( curInsertPos + nBytes + 1 );
				it->get()->GetBytes( nBytes, vecPostBytes.Base() + curInsertPos );
				vecPostBytes[curInsertPos + nBytes] = 0;
			}
		}

		m_strPostData = vecPostBytes.Base();
	}
	else
	{
		m_strPostData = "";
	}

	CStrAutoEncode strURL( sURL.c_str() );
	if ( isRedirect )
		m_strLastRedirectURL = strURL.ToString();

	bool rv = false;
	{
		CHTMLProtoBufMsg<CMsgStartRequest> cmd( eHTMLCommands_StartRequest );
		cmd.Body().set_url( strURL.ToString() );
		CefString frameName = frame->GetName();
		if ( !frameName.empty() )
			cmd.Body().set_target( frameName.c_str() );
		cmd.Body().set_postdata( m_strPostData.String() );
		cmd.Body().set_bisredirect( isRedirect );
		SEND_HTML_RESPONSE( eHTMLCommands_StartRequest );
	}

	HTMLCommandBuffer_t *pBuf = g_CEFThread.BWaitForCommand( eHTMLCommands_StartRequestResponse, m_iBrowser );
	if ( pBuf )
	{
		CHTMLProtoBufMsg<CMsgStartRequestResponse> cmd( eHTMLCommands_StartRequestResponse );
		if ( cmd.BDeserializeCrossProc( &pBuf->m_Buffer ) )
			rv = !cmd.BodyConst().ballow();
		g_CEFThread.ReleaseCommandBuffer( pBuf );
	}

	if ( m_Snapshot.m_sURLSnapshot.IsValid() )
		m_Snapshot.m_flRequestTimeout = Plat_FloatTime();
	return rv;
}

void CClientHandler::OnLoadStart( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, bool bIsNewNavigation )
{
	if ( !frame.get() )
		return;

	if ( frame->IsMain() )
	{
		{
			std::wstring sURL = frame->GetURL();
			if ( sURL.empty() )
				return;

			CStrAutoEncode url( sURL.c_str() );
			m_strCurrentUrl = url.ToString();

			if ( !*m_strCurrentUrl.String() )
				return;

			bool bIsRedirect = ( m_strCurrentUrl == m_strLastRedirectURL );

			CHTMLProtoBufMsg<CMsgURLChanged> cmd( eHTMLCommands_URLChanged );
			cmd.Body().set_url( url.ToString() );
			cmd.Body().set_bnewnavigation( bIsNewNavigation );

			if ( *m_strPostData.String() )
				cmd.Body().set_postdata( m_strPostData.String() );

			cmd.Body().set_bisredirect( bIsRedirect );
			CefString frameName = frame->GetName();
			if ( !frameName.empty() )
				cmd.Body().set_pagetitle( frameName.c_str() );

			SEND_HTML_RESPONSE( eHTMLCommands_URLChanged );
		}

		{
			CHTMLProtoBufMsg<CMsgCanGoBackAndForward> cmd( eHTMLCommands_CanGoBackandForward );
			cmd.Body().set_bgoback( browser->CanGoBack() );
			cmd.Body().set_bgoforward( browser->CanGoForward() );
			SEND_HTML_RESPONSE( eHTMLCommands_CanGoBackandForward );
		}

		m_nPageSerial = m_nPendingPageSerial;
	}
}

void CClientHandler::OnLoadEnd( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, int httpStatusCode, CefRefPtr<CefRequest> request )
{
	if ( !frame.get() || !frame->IsMain() )
		return;

	{
		CHTMLProtoBufMsg<CMsgFinishedRequest> cmd( eHTMLCommands_FinishedRequest );
		cmd.Body().set_url( CStrAutoEncode( browser->GetMainFrame()->GetURL().c_str() ).ToString() );
		CefString frameName = browser->GetMainFrame()->GetName();
		if ( !frameName.empty() )
			cmd.Body().set_pagetitle( frameName.c_str() );

		if ( request.get() )
		{
			CefRequest::HeaderMap headerMap;
			request.get()->GetHeaderMap( headerMap );

			CefRequest::HeaderMap::const_iterator it;
			for ( it = headerMap.begin(); it != headerMap.end(); ++it )
			{
				CHTMLHeader *pHeader = cmd.Body().add_headers();
				if ( !it->first.empty() )
					pHeader->set_key( it->first.c_str() );
				if ( !it->second.empty() )
					pHeader->set_value( it->second.c_str() );
			}

			CefRefPtr<CefSecurityDetails> pRefSecurityDetails = request->SecurityDetails();
			CHTMLPageSecurityInfo *pSecurityInfo = cmd.Body().mutable_security_info();
			if ( pRefSecurityDetails.get() )
			{
				pSecurityInfo->set_bissecure( pRefSecurityDetails->BIsSecure() );
				pSecurityInfo->set_bhascerterror( pRefSecurityDetails->BHasCertError() );
				pSecurityInfo->set_issuername( pRefSecurityDetails->PchCertIssuer() );
				pSecurityInfo->set_certname( pRefSecurityDetails->PchCertCommonName() );
				pSecurityInfo->set_certexpiry( pRefSecurityDetails->TCertExpiry() );
				pSecurityInfo->set_bisevcert( pRefSecurityDetails->BIsEVCert() );
				pSecurityInfo->set_ncertbits( pRefSecurityDetails->NCertBits() );
			}
			else
			{
				pSecurityInfo->set_bissecure( false );
			}
		}

		SEND_HTML_RESPONSE( eHTMLCommands_FinishedRequest );
	}

	{
		CHTMLProtoBufMsg<CMsgCanGoBackAndForward> cmd( eHTMLCommands_CanGoBackandForward );
		cmd.Body().set_bgoback( browser->CanGoBack() );
		cmd.Body().set_bgoforward( browser->CanGoForward() );
		SEND_HTML_RESPONSE( eHTMLCommands_CanGoBackandForward );
	}

	if ( m_Snapshot.m_sURLSnapshot.IsValid() )
		m_Snapshot.m_flRequestTimeout = Plat_FloatTime();
}

bool CClientHandler::OnLoadError( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefLoadHandler::ErrorCode errorCode, const CefString &failedUrl, CefString &errorText )
{
	if ( failedUrl.size() && ( Q_stristr( failedUrl.c_str(), "steam://" ) || Q_stristr( failedUrl.c_str(), "steambeta://" ) ) )
		return false;

	const char *pchDetail;
	switch ( errorCode )
	{
	case ERR_ABORTED:
		return false;
	case ERR_CACHE_MISS:
		pchDetail = m_sErrorCacheMiss.String();
		break;
	case ERR_INVALID_URL:
	case ERR_UNKNOWN_URL_SCHEME:
		pchDetail = m_sErrorBadURL.String();
		break;
	case ERR_CONNECTION_CLOSED:
	case ERR_CONNECTION_RESET:
	case ERR_CONNECTION_REFUSED:
	case ERR_CONNECTION_ABORTED:
	case ERR_CONNECTION_FAILED:
	case ERR_NAME_NOT_RESOLVED:
	case ERR_INTERNET_DISCONNECTED:
	case ERR_CONNECTION_TIMED_OUT:
		pchDetail = m_sErrorConnectionProblem.String();
		break;
	case ERR_UNEXPECTED_PROXY_AUTH:
	case ERR_EMPTY_PROXY_LIST:
		pchDetail = m_sErrorProxyProblem.String();
		break;
	default:
		pchDetail = m_sErrorUnknown.String();
		break;
	}

	char rgchError[4096];
	Q_snprintf( rgchError, sizeof( rgchError ),
		"<html><head><title>%s</title></head><body style=\"background-color:#2D2D2B; color=#939393; font-family: Arial,Helvetica; margin:20px;\">"
		"<h1 style=\"color: #E1E1E1; font-size: 26px; font-weight: normal\">%s%d</h1>"
		"<p style=\"line-height: 17px; margin-top:10px; color: #939393;\">%s</p></body></html>",
		m_sErrorTitle.String(), m_sErrorHeader.String(), errorCode, pchDetail );
	errorText = rgchError;
	return true;
}

bool CClientHandler::OnBeforeResourceLoad( CefRefPtr<CefBrowser> browser, CefRefPtr<CefRequest> request, CefString &redirectUrl, CefRefPtr<CefStreamReader> &resourceStream, CefRefPtr<CefResponse> response, int loadFlags )
{
	CHTMLProtoBufMsg<CMsgLoadingResource> cmd( eHTMLCommands_LoadingResource );
	cmd.Body().set_url( CStrAutoEncode( request->GetURL().c_str() ).ToString() );
	SEND_HTML_RESPONSE( eHTMLCommands_LoadingResource );

	CefRequest::HeaderMap headerMap;
	request->GetHeaderMap( headerMap );
	for ( int i = 0; i < m_vecHeaders.Count(); ++i )
	{
		headerMap.insert( m_vecHeaders[i] );
	}

	request->SetHeaderMap( headerMap );
	return false;
}

void CClientHandler::OnTitleChange( CefRefPtr<CefBrowser> browser, const CefString &title )
{
	if ( !title.empty() )
	{
		CHTMLProtoBufMsg<CMsgSetHTMLTitle> cmd( eHTMLCommands_SetHTMLTitle );
		cmd.Body().set_title( title );
		SEND_HTML_RESPONSE( eHTMLCommands_SetHTMLTitle );
	}
}

bool CClientHandler::OnJSAlert( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString &message )
{
	{
		CHTMLProtoBufMsg<CMsgJSAlert> cmd( eHTMLCommands_JSAlert );
		cmd.Body().set_message( message.c_str() );
		SEND_HTML_RESPONSE( eHTMLCommands_JSAlert );
	}

	HTMLCommandBuffer_t *pBuf = g_CEFThread.BWaitForCommand( eHTMLCommands_JSDialogResponse, m_iBrowser );
	if ( HLSDK_LIKELY( pBuf != NULL ) )
	{
		CHTMLProtoBufMsg<CMsgJSDialogResponse> cmd( eHTMLCommands_JSDialogResponse );
		g_CEFThread.ReleaseCommandBuffer( pBuf );
	}
	return true;
}

bool CClientHandler::OnJSConfirm( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString &message, bool &retval )
{
	{
		CHTMLProtoBufMsg<CMsgJSConfirm> cmd( eHTMLCommands_JSConfirm );
		cmd.Body().set_message( message.c_str() );
		SEND_HTML_RESPONSE( eHTMLCommands_JSConfirm );
	}

	retval = false;
	HTMLCommandBuffer_t *pBuf = g_CEFThread.BWaitForCommand( eHTMLCommands_JSDialogResponse, m_iBrowser );
	if ( pBuf )
	{
		CHTMLProtoBufMsg<CMsgJSDialogResponse> cmd( eHTMLCommands_JSDialogResponse );
		if ( cmd.BDeserializeCrossProc( &pBuf->m_Buffer ) )
		{
			if ( cmd.BodyConst().result() )
				retval = true;
		}
		g_CEFThread.ReleaseCommandBuffer( pBuf );
	}
	return true;
}

bool CClientHandler::OnJSPrompt( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString &message, const CefString &defaultValue, bool &retval, CefString &result )
{
	retval = false;
	result = defaultValue;
	return true;
}

void CClientHandler::OnBeforeClose( CefRefPtr<CefBrowser> browser )
{
	Lock();
	if ( m_Browser )
	{
		m_Browser = NULL;
		if ( !m_bBrowserClosing )
		{
			CHTMLProtoBufMsg<CMsgClose> cmd( eHTMLCommands_Close );
			SEND_HTML_RESPONSE( eHTMLCommands_Close );
		}
	}
	Unlock();
}

void CChromePainter::OnPopupShow( CefRefPtr<CefBrowser> browser, bool show )
{
	m_bPopupVisible = show;
	int m_iBrowser = m_pParent->m_iBrowser;
	if ( show )
	{
		CHTMLProtoBufMsg<CMsgShowPopup> cmd( eHTMLCommands_ShowPopup );
		SEND_HTML_RESPONSE( eHTMLCommands_ShowPopup );
	}
	else
	{
		CHTMLProtoBufMsg<CMsgHidePopup> cmd( eHTMLCommands_HidePopup );
		SEND_HTML_RESPONSE( eHTMLCommands_HidePopup );
		FullUpdateRect();
	}
}

void CChromePainter::OnPopupSize( CefRefPtr<CefBrowser> browser, const CefRect &rect )
{
	m_bPopupVisible = true;
	m_nPopupX = rect.x;
	m_nPopupWide = rect.width;
	m_nPopupY = rect.y;
	m_nPopupTall = rect.height;

	int m_iBrowser = m_pParent->m_iBrowser;
	CHTMLProtoBufMsg<CMsgSizePopup> cmd( eHTMLCommands_SizePopup );
	cmd.Body().set_x( m_nPopupX );
	cmd.Body().set_y( m_nPopupY );
	cmd.Body().set_wide( m_nPopupWide );
	cmd.Body().set_tall( m_nPopupTall );
	SEND_HTML_RESPONSE( eHTMLCommands_SizePopup );
}

void CClientHandler::OnStatusMessage( CefRefPtr<CefBrowser> browser, const CefString &value, CefDisplayHandler::StatusType type )
{
	if ( !value.empty() )
	{
		CHTMLProtoBufMsg<CMsgStatusText> cmd( eHTMLCommands_StatusText );
		cmd.Body().set_text( value.c_str() );
		SEND_HTML_RESPONSE( eHTMLCommands_StatusText );
	}
}

bool CClientHandler::OnTooltip( CefRefPtr<CefBrowser> browser, CefString &text )
{
	if ( !m_bShowingToolTip && !text.empty() )
	{
		m_bShowingToolTip = true;
		m_strToolTip = text.c_str();

		CHTMLProtoBufMsg<CMsgShowToolTip> cmd( eHTMLCommands_ShowToolTip );
		cmd.Body().set_text( m_strToolTip.String() );
		SEND_HTML_RESPONSE( eHTMLCommands_ShowToolTip );
	}
	else if ( m_bShowingToolTip && !text.empty() )
	{
		if ( m_strToolTip != text.c_str() )
		{
			m_strToolTip = text.c_str();

			CHTMLProtoBufMsg<CMsgUpdateToolTip> cmd( eHTMLCommands_UpdateToolTip );
			cmd.Body().set_text( m_strToolTip.String() );
			SEND_HTML_RESPONSE( eHTMLCommands_UpdateToolTip );
		}
	}
	else if ( m_bShowingToolTip )
	{
		CHTMLProtoBufMsg<CMsgHideToolTip> cmd( eHTMLCommands_HideToolTip );
		SEND_HTML_RESPONSE( eHTMLCommands_HideToolTip );

		m_bShowingToolTip = false;
		// The original has a distinct null string here.
		m_strToolTip = "\0";
	}
	return true;
}

bool CChromePainter::OnSetCursor( CefRefPtr<CefBrowser> browser, const CefRenderHandler::CursorType type, const void *pchIconData, int iWide, int iTall, int xHotSpot, int yHotSpot )
{
	int m_iBrowser = m_pParent->m_iBrowser;
	CHTMLProtoBufMsg<CMsgSetCursor> cmd( eHTMLCommands_SetCursor );
	return true;
}

bool CChromePainter::OnFileOpenDialog( CefRefPtr<CefBrowser> browser, bool bMultiSelect, const CefString &default_title, const CefString &default_file, CefRenderHandler::CefWebFileChooserCallback *pCallback )
{
	if ( pCallback )
	{
		int m_iBrowser = m_pParent->m_iBrowser;

		{
			CHTMLProtoBufMsg<CMsgFileLoadDialog> cmd( eHTMLCommands_FileLoadDialog );
			if ( !default_title.empty() )
				cmd.Body().set_title( default_title );
			if ( !default_file.empty() )
				cmd.Body().set_initialfile( default_file );
			SEND_HTML_RESPONSE( eHTMLCommands_FileLoadDialog );
		}

		HTMLCommandBuffer_t *pBuf = g_CEFThread.BWaitForCommand( eHTMLCommands_FileLoadDialogResponse, m_iBrowser );
		if ( pBuf )
		{
			CHTMLProtoBufMsg<CMsgFileLoadDialogResponse> cmd( eHTMLCommands_FileLoadDialogResponse );
			if ( cmd.BDeserializeCrossProc( &pBuf->m_Buffer ) )
			{
				// Linux leaves the selected file list empty.
				std::vector<std::wstring> files;
				// Accessors are recorded, but this build never appends any paths.
				for ( int i = 0; i < cmd.BodyConst().files_size(); ++i )
					(void)cmd.BodyConst().files( i );
				pCallback->DidChooseFile( files );
			}
			g_CEFThread.ReleaseCommandBuffer( pBuf );
		}
	}
	return true;
}

bool CChromePainter::OnEnterFullScreen( CefRefPtr<CefBrowser> browser )
{
	int m_iBrowser = m_pParent->m_iBrowser;
	{
		CHTMLProtoBufMsg<CMsgRequestFullScreen> cmd( eHTMLCommands_RequestFullScreen );
		SEND_HTML_RESPONSE( eHTMLCommands_RequestFullScreen );
	}

	HTMLCommandBuffer_t *pBuf = g_CEFThread.BWaitForCommand( eHTMLCommands_RequestFullScreenResponse, m_iBrowser );
	if ( pBuf )
	{
		CHTMLProtoBufMsg<CMsgRequestFullScreenResponse> cmd( eHTMLCommands_RequestFullScreenResponse );
		if ( cmd.BDeserializeCrossProc( &pBuf->m_Buffer ) )
			return cmd.BodyConst().ballow();

		g_CEFThread.ReleaseCommandBuffer( pBuf );
	}
	return false;
}

bool CChromePainter::OnExitFullScreen( CefRefPtr<CefBrowser> browser )
{
	int m_iBrowser = m_pParent->m_iBrowser;
	CHTMLProtoBufMsg<CMsgExitFullScreen> cmd( eHTMLCommands_ExitFullScreen );
	SEND_HTML_RESPONSE( eHTMLCommands_ExitFullScreen );
	return true;
}

bool CClientHandler::OnConsoleMessage( CefRefPtr<CefBrowser> browser, const CefString &message, const CefString &source, int line )
{
	return true;
}

void SearchForInputButtonAndOtherInputs_R( CefRefPtr<CefDOMNode> root, CefRefPtr<CefDOMNode> focusNode,
	bool &bHasMultipleTextInputNodes, CUtlString &sSearchButtonName, int nMaxRecurse )
{
	CefRefPtr<CefDOMNode> nodeChildren = root->GetFirstChild();
	while ( nodeChildren.get() )
	{
		if ( !nodeChildren->IsSame( focusNode ) && nodeChildren->IsElement() )
		{
			CUtlString sElementType( nodeChildren->GetElementTagName().c_str() );
			if ( !Q_stricmp( "input", sElementType.String() ) )
			{
				CUtlString sChildControlType( nodeChildren->GetFormControlElementType().c_str() );
				if ( !*sSearchButtonName.String() && !Q_stricmp( sChildControlType.String(), "submit" ) )
				{
					if ( nodeChildren->HasElementAttribute( "value" ) )
						sSearchButtonName = nodeChildren->GetElementAttribute( "value" ).c_str();
				}
				else if ( !Q_stricmp( "text", sChildControlType.String() ) ||
					!Q_stricmp( "password", sChildControlType.String() ) ||
					!Q_stricmp( "email", sChildControlType.String() ) )
				{
					if ( !nodeChildren->HasElementAttribute( "disabled" ) )
						bHasMultipleTextInputNodes = true;
				}
			}
			else if ( !Q_stricmp( "textarea", sElementType.String() ) )
			{
				if ( !nodeChildren->HasElementAttribute( "disabled" ) )
					bHasMultipleTextInputNodes = true;
			}
			else if ( nMaxRecurse > 0 )
			{
				SearchForInputButtonAndOtherInputs_R( nodeChildren, focusNode, bHasMultipleTextInputNodes, sSearchButtonName, nMaxRecurse - 1 );
			}
		}
		nodeChildren = nodeChildren->GetNextSibling();

		if ( bHasMultipleTextInputNodes && *sSearchButtonName.String() )
			break;
	}
}

void CClientHandler::OnFocusedNodeChanged( CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefDOMNode> node )
{
	VPROF( "CCEFThread - CClientHandler::OnFocusedNodeChanged()" );

	bool bIsInputNode = false;
	CUtlString sElementType;
	if ( node.get() )
		sElementType = node.get()->GetElementTagName().c_str();

	CUtlString sName;
	if ( node.get() )
		sName = node.get()->GetName().c_str();

	CUtlString sSearchButtonName;
	CUtlString sControlType;
	bool bInputNode = !Q_stricmp( "input", sElementType.String() );
	bool bHasMultipleInputNodes = false;
	if ( sElementType.IsValid() && ( bInputNode || !Q_stricmp( "textarea", sElementType.String() ) ) )
	{
		sControlType = node->GetFormControlElementType().c_str();
		bIsInputNode = true;

		CefRefPtr<CefDOMNode> nodeParent = node->GetParent();
		while ( nodeParent.get() )
		{
			CUtlString sParentElementType( nodeParent.get()->GetElementTagName().c_str() );
			if ( !Q_stricmp( "form", sParentElementType.String() ) )
				break;
			nodeParent = nodeParent->GetParent();
		}

		if ( nodeParent.get() )
			SearchForInputButtonAndOtherInputs_R( nodeParent, node, bHasMultipleInputNodes, sSearchButtonName, 32 );
	}

	if ( sElementType.IsValid() && !Q_stricmp( "div", sElementType.String() ) )
	{
		if ( node->HasElementAttribute( "contenteditable" ) )
			bIsInputNode = true;
	}

	if ( !*sSearchButtonName.String() )
		sSearchButtonName = "#Web_FormSubmit";

	CHTMLProtoBufMsg<CMsgNodeHasFocus> cmd( eHTMLCommands_NodeGotFocus );
	cmd.Body().set_binput( bIsInputNode );
	if ( sName.IsValid() )
		cmd.Body().set_name( sName.String() );
	if ( sElementType.IsValid() )
		cmd.Body().set_elementtagname( sElementType.String() );
	if ( sSearchButtonName.IsValid() )
		cmd.Body().set_searchbuttontext( sSearchButtonName.String() );
	cmd.Body().set_bhasmultipleinputs( bHasMultipleInputNodes );
	if ( sControlType.IsValid() )
		cmd.Body().set_input_type( sControlType.String() );

	SEND_HTML_RESPONSE( eHTMLCommands_NodeGotFocus );
}

void CClientHandler::OnFindResult( CefRefPtr<CefBrowser> browser, int identifier, int count, const CefRect &selectionRect, int activeMatchOrdinal, bool finalUpdate )
{
	CHTMLProtoBufMsg<CMsgSearchResults> cmd( eHTMLCommands_SearchResults );
	cmd.Body().set_activematch( activeMatchOrdinal );
	cmd.Body().set_results( count );
	SEND_HTML_RESPONSE( eHTMLCommands_SearchResults );
}

CefRefPtr<CefBrowser> CClientHandler::GetBrowser()
{
	return m_Browser;
}

void CClientHandler::CloseBrowser()
{
	if ( m_Browser )
	{
		m_bBrowserClosing = true;
		m_Browser->CloseBrowser();
	}
}

void CClientHandler::SetMouseLocation( int nMouseX, int nMouseY )
{
	m_nMouseX = nMouseX;
	m_nMouseY = nMouseY;
	if ( m_Browser.get() )
		m_Browser->SendMouseMoveEvent( nMouseX, nMouseY, false );
}

void CClientHandler::SetBrowserAgent( CefRefPtr<CefBrowser> browser )
{
	static bool bGotIEVersion = false;
	static char rgchWindowsVersion[64] = "Windows NT 5.1";
	static char *rgchOS = (char *)"";
	if ( !bGotIEVersion )
	{
		Q_snprintf( rgchWindowsVersion, sizeof( rgchWindowsVersion ), "X11" );
		rgchOS = (char *)"Linux";
	}

	char szAgent[2048];
	Q_snprintf( szAgent, sizeof( szAgent ), m_strUserAgent.String(), rgchOS, rgchWindowsVersion,
	            m_strUserAgentIdentifier.String(), sm_ulBuildID, m_szUserAgentExtras );
	browser->SetUserAgent( szAgent );
}

void CClientHandler::Paint()
{
	Lock();
	if ( m_Browser )
	{
		m_bPendingPaint |= m_Painter.BUpdated();
		m_Painter.SetUpdated( false );
	}
	Unlock();
}

bool CClientHandler::BNeedsPaint()
{
	bool bVal = m_bPendingPaint;
	m_bPendingPaint = false;
	return bVal;
}

const byte *CClientHandler::PTextureData( uint32 iTexture )
{
	VPROF( "CClientHandler::PTextureData" );

	byte *pTexture = m_Painter.PTextureData( iTexture );
	memcpy( pTexture, m_Painter.PMainTextureData(), m_Painter.GetMainTextureSize() );

	if ( m_Painter.BPopupVisibleAndPainted() )
	{
		int nPopupTall = m_Painter.GetPopupTall();
		if ( nPopupTall > m_Painter.GetTall() - m_Painter.GetPopupY() )
			nPopupTall = m_Painter.GetTall() - m_Painter.GetPopupY();

		byte *pCurTextureByte = pTexture + ( m_Painter.GetPopupY() * m_Painter.GetWide() + m_Painter.GetPopupX() ) * 4;
		const byte *pPopupTexture = m_Painter.PPopupTextureData();
		for ( int iRow = 0; iRow < nPopupTall; iRow++ )
		{
			memcpy( pCurTextureByte, pPopupTexture, m_Painter.GetPopupWide() * 4 );
			pCurTextureByte += m_Painter.GetWide() * 4;
			pPopupTexture += m_Painter.GetPopupWide() * 4;
		}
	}

	return pTexture;
}

bool CClientHandler::IsVisuallyNonEmpty()
{
	return m_Browser && m_Browser->IsVisuallyNonEmpty();
}

void CClientHandler::SetErrorStrings( const char *pchTitle, const char *pchHeader, const char *pchCacheMiss,
                                      const char *pchBadURL, const char *pchConnectionProblem, const char *pchProxyProblem,
                                      const char *pchUnknown )
{
	m_sErrorTitle = pchTitle;
	m_sErrorHeader = pchHeader;
	m_sErrorCacheMiss = pchCacheMiss;
	m_sErrorBadURL = pchBadURL;
	m_sErrorConnectionProblem = pchConnectionProblem;
	m_sErrorProxyProblem = pchProxyProblem;
	m_sErrorUnknown = pchUnknown;
}

void CClientHandler::RequestScreenShot( const CHTMLProtoBufMsg<CMsgSavePageToJPEG> &cmd )
{
	m_Snapshot.m_sURLSnapshot = cmd.BodyConst().url().c_str();
	m_Snapshot.m_sFileNameSnapshot = cmd.BodyConst().filename().c_str();
	m_Snapshot.m_nWide = cmd.BodyConst().width();
	m_Snapshot.m_nTall = cmd.BodyConst().height();
	m_Snapshot.m_flRequestTimeout = Plat_FloatTime() + 5.0;
}

void CClientHandler::SavePageToJPEGIfNeeded( CefRefPtr<CefBrowser> browser, const byte *pRGBA )
{
	// The Linux build retains only the guard and profiling scope.
	if ( m_Snapshot.m_sURLSnapshot.IsValid() && GetWide() && GetTall() &&
	     m_Snapshot.m_sURLSnapshot == CStrAutoEncode( browser->GetMainFrame()->GetURL().c_str() ).ToString() )
	{
		VPROF( "CClientHandler::SavePageToJPEGIfNeeded" );
	}
}

void CCEFThread::ThreadLinkAtPosition( const CHTMLProtoBufMsg<CMsgLinkAtPosition> &htmlCommand )
{
	CefString pchURL;
	int iClient = 0;
	int bLiveLink = 0;
	int bInput = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
	{
		if ( m_listClientHandlers[iClient]->GetBrowser() )
			pchURL = m_listClientHandlers[iClient]->GetBrowser()->GetLinkAtPosition( htmlCommand.BodyConst().x(), htmlCommand.BodyConst().y(), bLiveLink, bInput );
	}

	CHTMLProtoBufMsg<CMsgLinkAtPositionResponse> cmd( eHTMLCommands_LinkAtPositionResponse );
	cmd.Body().set_x( htmlCommand.BodyConst().x() );
	cmd.Body().set_y( htmlCommand.BodyConst().y() );
	cmd.Body().set_blivelink( bLiveLink > 0 );
	cmd.Body().set_binput( bInput > 0 );
	if ( !pchURL.empty() )
		cmd.Body().set_url( pchURL );
	int m_iBrowser = htmlCommand.BodyConst().browser_handle();
	SEND_HTML_RESPONSE( eHTMLCommands_LinkAtPositionResponse );
}

void CCEFThread::ThreadZoomToElementAtPosition( const CHTMLProtoBufMsg<CMsgZoomToElementAtPosition> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
	{
		if ( m_listClientHandlers[iClient]->GetBrowser() )
		{
			CefRect initialRect, finalRect;
			float zoomLevel = m_listClientHandlers[iClient]->GetBrowser()->scalePageToFitElementAt(
			    htmlCommand.BodyConst().x(), htmlCommand.BodyConst().y(), initialRect, finalRect );

			int m_iBrowser = htmlCommand.BodyConst().browser_handle();
			ThreadBrowserVerticalScrollBarSizeHelper( m_iBrowser, true );
			ThreadBrowserHorizontalScrollBarSizeHelper( m_iBrowser, true );

			CHTMLProtoBufMsg<CMsgZoomToElementAtPositionResponse> cmd( eHTMLCommands_ZoomToElementAtPositionResponse );
			cmd.Body().set_zoom( zoomLevel );
			cmd.Body().set_initial_x( initialRect.x );
			cmd.Body().set_initial_y( initialRect.y );
			cmd.Body().set_initial_width( initialRect.width );
			cmd.Body().set_initial_height( initialRect.height );
			cmd.Body().set_final_x( finalRect.x );
			cmd.Body().set_final_y( finalRect.y );
			cmd.Body().set_final_width( finalRect.width );
			cmd.Body().set_final_height( finalRect.height );
			SEND_HTML_RESPONSE( eHTMLCommands_ZoomToElementAtPositionResponse );
		}
	}
}

void CCEFThread::ThreadZoomToFocusedElement( const CHTMLProtoBufMsg<CMsgZoomToFocusedElement> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
	{
		if ( m_listClientHandlers[iClient]->GetBrowser() )
		{
			CefRect initialRect, finalRect;
			float zoomLevel = m_listClientHandlers[iClient]->GetBrowser()->scalePageToFocusedElement(
			    htmlCommand.BodyConst().leftoffset(), htmlCommand.BodyConst().topoffset(), initialRect, finalRect );

			int m_iBrowser = htmlCommand.BodyConst().browser_handle();
			ThreadBrowserVerticalScrollBarSizeHelper( m_iBrowser, true );
			ThreadBrowserHorizontalScrollBarSizeHelper( m_iBrowser, true );

			CHTMLProtoBufMsg<CMsgZoomToElementAtPositionResponse> cmd( eHTMLCommands_ZoomToElementAtPositionResponse );
			cmd.Body().set_zoom( zoomLevel );
			cmd.Body().set_initial_x( initialRect.x );
			cmd.Body().set_initial_y( initialRect.y );
			cmd.Body().set_initial_width( initialRect.width );
			cmd.Body().set_initial_height( initialRect.height );
			cmd.Body().set_final_x( finalRect.x );
			cmd.Body().set_final_y( finalRect.y );
			cmd.Body().set_final_width( finalRect.width );
			cmd.Body().set_final_height( finalRect.height );
			SEND_HTML_RESPONSE( eHTMLCommands_ZoomToElementAtPositionResponse );
		}
	}
}

void CCEFThread::ThreadSetPageScale( const CHTMLProtoBufMsg<CMsgScalePageToValue> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
	{
		CClientHandler *pHandler = m_listClientHandlers[iClient];
		if ( pHandler->GetBrowser() )
		{
			int nPageHeightBefore = pHandler->GetBrowser()->VerticalScrollMax();
			int nPageWidthBefore = pHandler->GetBrowser()->HorizontalScrollMax();

			float zoomLevel = pHandler->GetBrowser()->setPageScaleFactor( htmlCommand.BodyConst().scale(), htmlCommand.BodyConst().x(), htmlCommand.BodyConst().y() );

			int idx = m_mapSizeChangesPending.Find( htmlCommand.BodyConst().browser_handle() );
			if ( idx == m_mapSizeChangesPending.InvalidIndex() )
			{
				SizeChange_t &sizeChange = m_mapSizeChangesPending[m_mapSizeChangesPending.Insert( htmlCommand.BodyConst().browser_handle() )];
				sizeChange.iBrowser = htmlCommand.BodyConst().browser_handle();
				sizeChange.nBeforeHeight = nPageHeightBefore;
				sizeChange.nBeforeWidth = nPageWidthBefore;
				sizeChange.flNewZoom = zoomLevel;
			}
		}
	}
}

void CCEFThread::SendSizeChangeEvents()
{
	for ( int i = 0; i < m_mapSizeChangesPending.MaxElement(); ++i )
	{
		if ( !m_mapSizeChangesPending.IsValidIndex( i ) )
			continue;
		int iClient = 0;
		if ( BIsValidBrowserHandle( m_mapSizeChangesPending[i].iBrowser, iClient ) )
		{
			CClientHandler *pHandler = m_listClientHandlers[iClient];
			if ( pHandler->GetBrowser() )
			{
				int nPageHeightAfter = pHandler->GetBrowser()->VerticalScrollMax();
				int nPageWidthAfter = pHandler->GetBrowser()->HorizontalScrollMax();

				int m_iBrowser = m_mapSizeChangesPending[i].iBrowser;
				ThreadBrowserVerticalScrollBarSizeHelper( m_iBrowser, true );
				ThreadBrowserHorizontalScrollBarSizeHelper( m_iBrowser, true );

				CHTMLProtoBufMsg<CMsgScalePageToValueResponse> cmd( eHTMLCommands_ScaleToValueResponse );
				cmd.Body().set_zoom( m_mapSizeChangesPending[i].flNewZoom );
				cmd.Body().set_width_delta( nPageWidthAfter - m_mapSizeChangesPending[i].nBeforeWidth );
				cmd.Body().set_height_delta( nPageHeightAfter - m_mapSizeChangesPending[i].nBeforeHeight );
				SEND_HTML_RESPONSE( eHTMLCommands_ScaleToValueResponse );
			}
		}
	}
	m_mapSizeChangesPending.RemoveAll();
}

void CCEFThread::ThreadExitFullScreen( const CHTMLProtoBufMsg<CMsgExitFullScreen> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
		m_listClientHandlers[iClient]->GetBrowser()->ExitFullScreen();
}

void CCEFThread::ThreadSavePageToJPEG( const CHTMLProtoBufMsg<CMsgSavePageToJPEG> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
		m_listClientHandlers[iClient]->RequestScreenShot( htmlCommand );
}

void CCEFThread::ThreadMouseMove( const CHTMLProtoBufMsg<CMsgMouseMove> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
		m_listClientHandlers[iClient]->SetMouseLocation( htmlCommand.BodyConst().x(), htmlCommand.BodyConst().y() );
}

void CCEFThread::ThreadMouseLeave( const CHTMLProtoBufMsg<CMsgMouseLeave> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
	{
		CefRefPtr<CefBrowser> browser = m_listClientHandlers[iClient]->GetBrowser();
		if ( browser )
		{
			int mx, my;
			m_listClientHandlers[iClient]->GetMouseLocation( mx, my );
			browser->SendMouseMoveEvent( mx, my, true );
		}
	}
}

CefBrowser::MouseButtonType ConvertMouseCodeToCEFCode( int code )
{
	switch ( code )
	{
	case 1:
		return MBT_RIGHT;
	case 2:
		return MBT_MIDDLE;
	case 0:
	default:
		return MBT_LEFT;
	}
}

void CCEFThread::ThreadMouseButtonDown( const CHTMLProtoBufMsg<CMsgMouseDown> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
	{
		CefRefPtr<CefBrowser> browser = m_listClientHandlers[iClient]->GetBrowser();
		if ( browser )
		{
			int nMouseX, nMouseY;
			m_listClientHandlers[iClient]->GetMouseLocation( nMouseX, nMouseY );
			browser->SendMouseClickEvent( nMouseX, nMouseY, ConvertMouseCodeToCEFCode( htmlCommand.BodyConst().mouse_button() ), false, 1 );
		}
	}
}

void CCEFThread::ThreadMouseButtonUp( const CHTMLProtoBufMsg<CMsgMouseUp> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
	{
		CefRefPtr<CefBrowser> browser = m_listClientHandlers[iClient]->GetBrowser();
		if ( browser )
		{
			int nMouseX, nMouseY;
			m_listClientHandlers[iClient]->GetMouseLocation( nMouseX, nMouseY );
			browser->SendMouseClickEvent( nMouseX, nMouseY, ConvertMouseCodeToCEFCode( htmlCommand.BodyConst().mouse_button() ), true, 1 );
		}
	}
}

void CCEFThread::ThreadMouseButtonDlbClick( const CHTMLProtoBufMsg<CMsgMouseDblClick> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
	{
		CefRefPtr<CefBrowser> browser = m_listClientHandlers[iClient]->GetBrowser();
		if ( browser )
		{
			int nMouseX, nMouseY;
			m_listClientHandlers[iClient]->GetMouseLocation( nMouseX, nMouseY );
			browser->SendMouseClickEvent( nMouseX, nMouseY, ConvertMouseCodeToCEFCode( htmlCommand.BodyConst().mouse_button() ), false, 2 );
		}
	}
}

void CCEFThread::ThreadMouseWheel( const CHTMLProtoBufMsg<CMsgMouseWheel> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
	{
		CefRefPtr<CefBrowser> browser = m_listClientHandlers[iClient]->GetBrowser();
		if ( browser )
		{
			int nMouseX, nMouseY;
			m_listClientHandlers[iClient]->GetMouseLocation( nMouseX, nMouseY );
			browser->SendMouseWheelEvent( nMouseX, nMouseY, htmlCommand.BodyConst().delta() );
		}
	}
}

void CCEFThread::ThreadKeyTyped( const CHTMLProtoBufMsg<CMsgKeyChar> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
	{
		CefRefPtr<CefBrowser> browser = m_listClientHandlers[iClient]->GetBrowser();
		if ( browser )
		{
			browser->SendKeyEvent( KT_CHAR, htmlCommand.BodyConst().unichar(), 0, false, false );
		}
	}
}

void CCEFThread::ThreadKeyDown( const CHTMLProtoBufMsg<CMsgKeyDown> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
	{
		CefRefPtr<CefBrowser> browser = m_listClientHandlers[iClient]->GetBrowser();
		if ( browser )
		{
			browser->SendKeyEvent( KT_KEYDOWN, htmlCommand.BodyConst().keycode(), htmlCommand.BodyConst().modifiers(), false, false );
		}
	}
}

void CCEFThread::ThreadKeyUp( const CHTMLProtoBufMsg<CMsgKeyUp> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
	{
		CefRefPtr<CefBrowser> browser = m_listClientHandlers[iClient]->GetBrowser();
		if ( browser )
		{
			browser->SendKeyEvent( KT_KEYUP, htmlCommand.BodyConst().keycode(), htmlCommand.BodyConst().modifiers(), false, false );
		}
	}
}

void CCEFThread::ThreadCloseFullScreenFlashIfOpen( const CHTMLProtoBufMsg<CMsgCloseFullScreenFlashIfOpen> &htmlCommand )
{

}

void CCEFThread::ThreadPauseFullScreenFlashMovieIfOpen( const CHTMLProtoBufMsg<CMsgPauseFullScreenFlashMovieIfOpen> &htmlCommand )
{

}

class CVisitor : public CefDOMVisitor
{
public:
	CVisitor( CThreadEvent *pEvent, CUtlString *psValue )
		{
		m_pEvent = pEvent;
		m_psValue = psValue;
	}

	virtual ~CVisitor()
	{
		m_pEvent->Set();
	}

	virtual void Visit( CefRefPtr<CefDOMDocument> document )
	{
		CefRefPtr<CefDOMNode> focusedNode = document->GetFocusedNode();
		*m_psValue = focusedNode->GetValue().c_str();
	}

private:
	CThreadEvent *m_pEvent;
	CUtlString *m_psValue;

	IMPLEMENT_REFCOUNTING( CVisitor );
};

void CCEFThread::ThreadGetFocusedNodeText( const CHTMLProtoBufMsg<CMsgFocusedNodeText> &htmlCommand )
{
	int iClient = 0;
	if ( BIsValidBrowserHandle( htmlCommand.BodyConst().browser_handle(), iClient ) )
	{
		CefRefPtr<CefBrowser> browser = m_listClientHandlers[iClient]->GetBrowser();
		if ( browser )
		{
			CThreadEvent event( false );
			CUtlString sValue;
			browser->GetFocusedFrame()->VisitDOM( new CVisitor( &event, &sValue ) );

			do
			{
				CefDoMessageLoopWork();
			}
			while ( !event.Wait( 100 ) );

			int m_iBrowser = htmlCommand.BodyConst().browser_handle();
			CHTMLProtoBufMsg<CMsgFocusedNodeTextResponse> cmd( eHTMLCommands_GetFocusedNodeValueResponse );
			cmd.Body().set_value( sValue.String() );
			SEND_HTML_RESPONSE( eHTMLCommands_GetFocusedNodeValueResponse );
		}
	}
}
