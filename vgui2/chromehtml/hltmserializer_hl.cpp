#include "html/htmlmessages.pb.h"
#include "html/htmlprotobuf.h"
#include "html/ichromehtmlwrapper.h"
#include "html/ihtmlchrome.h"
#include "html/ihtmlserializer_hl.h"
#include "tier1/utlvector.h"
#include "tier0/vprof.h"
#include "tier1/utlstring.h"

#define SEND_HTML_COMMAND( command ) \
	cmd.Body().set_browser_handle( m_iBrowser ); \
	HTMLCommandBuffer_t *pBuf = m_pController->GetFreeCommandBuffer( command, m_iBrowser ); \
	cmd.SerializeCrossProc( &pBuf->m_Buffer ); \
	if ( m_iBrowser == -1 ) \
	{ \
		m_vecPendingMessages.AddToTail( pBuf ); \
	} \
	else \
	{ \
		m_pController->PushCommand( pBuf ); \
		m_pController->WakeThread(); \
	}

class HTMLSerializer : public IHTMLResponses, public IHTMLSerializer
{
public:
	HTMLSerializer( IHTMLResponses_HL1 *pResponseTarget, IHTMLChromeController *pController )
	{
		m_pResponseTarget = pResponseTarget;
		m_pController = pController;
		m_iBrowser = -1;
	}

	virtual void BrowserPosition( int x, int y )
	{
		CHTMLProtoBufMsg<CMsgBrowserPosition> cmd( eHTMLCommands_BrowserPosition );
		cmd.Body().set_x( x );
		cmd.Body().set_y( y );
		SEND_HTML_COMMAND( eHTMLCommands_BrowserPosition );
	}

	virtual void PostURL( const char *pchURL, const char *pchPostData )
	{
		CHTMLProtoBufMsg<CMsgPostURL> cmd( eHTMLCommands_PostURL );
		cmd.Body().set_url( pchURL );
		if ( pchPostData )
			cmd.Body().set_post( pchPostData );
		SEND_HTML_COMMAND( eHTMLCommands_PostURL );
	}

	virtual void StopLoad()
	{
		CHTMLProtoBufMsg<CMsgStopLoad> cmd( eHTMLCommands_StopLoad );
		SEND_HTML_COMMAND( eHTMLCommands_StopLoad );
	}

	virtual void Reload()
	{
		CHTMLProtoBufMsg<CMsgReload> cmd( eHTMLCommands_Reload );
		SEND_HTML_COMMAND( eHTMLCommands_Reload );
	}

	virtual void GoBack()
	{
		CHTMLProtoBufMsg<CMsgGoBack> cmd( eHTMLCommands_GoBack );
		SEND_HTML_COMMAND( eHTMLCommands_GoBack );
	}

	virtual void GoForward()
	{
		CHTMLProtoBufMsg<CMsgGoForward> cmd( eHTMLCommands_GoForward );
		SEND_HTML_COMMAND( eHTMLCommands_GoForward );
	}

	virtual void RunJavaScript( const char *pchScript )
	{
		CHTMLProtoBufMsg<CMsgExecuteJavaScript> cmd( eHTMLCommands_ExecuteJavaScript );
		cmd.Body().set_script( pchScript );
		SEND_HTML_COMMAND( eHTMLCommands_ExecuteJavaScript );
	}

	virtual void MouseDown( int code )
	{
		CHTMLProtoBufMsg<CMsgMouseDown> cmd( eHTMLCommands_MouseDown );
		cmd.Body().set_mouse_button( code );
		SEND_HTML_COMMAND( eHTMLCommands_MouseDown );
	}

	virtual void MouseUp( int code )
	{
		CHTMLProtoBufMsg<CMsgMouseUp> cmd( eHTMLCommands_MouseUp );
		cmd.Body().set_mouse_button( code );
		SEND_HTML_COMMAND( eHTMLCommands_MouseUp );
	}

	virtual void BrowserErrorStrings( const char *pchTitle, const char *pchHeader, const char *pchDetailCacheMiss, const char *pchDetailBadUURL, const char *pchDetailConnectionProblem, const char *pchDetailProxyProblem, const char *pchDetailUnknown )
	{
		CHTMLProtoBufMsg<CMsgBrowserErrorStrings> cmd( eHTMLCommands_BrowserErrorStrings );
		cmd.Body().set_title( pchTitle );
		cmd.Body().set_header( pchHeader );
		cmd.Body().set_cache_miss( pchDetailCacheMiss );
		cmd.Body().set_bad_url( pchDetailBadUURL );
		cmd.Body().set_connection_problem( pchDetailConnectionProblem );
		cmd.Body().set_proxy_problem( pchDetailProxyProblem );
		cmd.Body().set_unknown( pchDetailUnknown );
		SEND_HTML_COMMAND( eHTMLCommands_BrowserErrorStrings );
	}

	virtual void MouseMove( int x, int y )
	{
		CHTMLProtoBufMsg<CMsgMouseMove> cmd( eHTMLCommands_MouseMove );
		cmd.Body().set_x( x );
		cmd.Body().set_y( y );
		SEND_HTML_COMMAND( eHTMLCommands_MouseMove );
	}

	virtual void MouseDoubleClick( int code )
	{
		CHTMLProtoBufMsg<CMsgMouseDblClick> cmd( eHTMLCommands_MouseDblClick );
		cmd.Body().set_mouse_button( code );
		SEND_HTML_COMMAND( eHTMLCommands_MouseDblClick );
	}

	virtual void KeyChar( int unichar )
	{
		CHTMLProtoBufMsg<CMsgKeyChar> cmd( eHTMLCommands_KeyChar );
		cmd.Body().set_unichar( unichar );
		SEND_HTML_COMMAND( eHTMLCommands_KeyChar );
	}

	virtual void KeyDown( int key, int mods )
	{
		CHTMLProtoBufMsg<CMsgKeyDown> cmd( eHTMLCommands_KeyDown );
		cmd.Body().set_keycode( key );
		cmd.Body().set_modifiers( mods );
		SEND_HTML_COMMAND( eHTMLCommands_KeyDown );
	}

	// KeyUp shares the KeyDown wire fields. Its queue entry still carries KeyUp.
	virtual void KeyUp( int key, int mods )
	{
		CHTMLProtoBufMsg<CMsgKeyDown> cmd( eHTMLCommands_KeyUp );
		cmd.Body().set_keycode( key );
		cmd.Body().set_modifiers( mods );
		SEND_HTML_COMMAND( eHTMLCommands_KeyUp );
	}

	virtual void MouseWheel( int delta )
	{
		CHTMLProtoBufMsg<CMsgMouseWheel> cmd( eHTMLCommands_MouseWheel );
		cmd.Body().set_delta( delta );
		SEND_HTML_COMMAND( eHTMLCommands_MouseWheel );
	}

	virtual void BrowserSize( int wide, int tall )
	{
		CHTMLProtoBufMsg<CMsgBrowserSize> cmd( eHTMLCommands_BrowserSize );
		cmd.Body().set_width( wide );
		cmd.Body().set_height( tall );
		SEND_HTML_COMMAND( eHTMLCommands_BrowserSize );
	}

	virtual void SetHorizontalScroll( int scroll )
	{
		CHTMLProtoBufMsg<CMsgSetHorizontalScroll> cmd( eHTMLCommands_SetHorizontalScroll );
		cmd.Body().set_scroll( scroll );
		SEND_HTML_COMMAND( eHTMLCommands_SetHorizontalScroll );
	}

	virtual void SetVerticalScroll( int scroll )
	{
		CHTMLProtoBufMsg<CMsgSetVerticalScroll> cmd( eHTMLCommands_SetVerticalScroll );
		cmd.Body().set_scroll( scroll );
		SEND_HTML_COMMAND( eHTMLCommands_SetVerticalScroll );
	}

	virtual void SetFocus( bool focus )
	{
		CHTMLProtoBufMsg<CMsgSetFocus> cmd( eHTMLCommands_SetFocus );
		cmd.Body().set_focus( focus );
		SEND_HTML_COMMAND( eHTMLCommands_SetFocus );
	}

	virtual void AddHeader( const char *pchHeader, const char *pchValue )
	{
		CHTMLProtoBufMsg<CMsgAddHeader> cmd( eHTMLCommands_AddHeader );
		cmd.Body().set_key( pchHeader );
		cmd.Body().set_value( pchValue );
		SEND_HTML_COMMAND( eHTMLCommands_AddHeader );
	}

	virtual void NeedsPaintResponse( int tex )
	{
		CHTMLProtoBufMsg<CMsgNeedsPaintResponse> cmd( eHTMLCommands_NeedsPaintResponse );
		cmd.Body().set_textureid( tex );
		SEND_HTML_COMMAND( eHTMLCommands_NeedsPaintResponse );
	}

	virtual void StartRequestResponse( bool bRes )
	{
		CHTMLProtoBufMsg<CMsgStartRequestResponse> cmd( eHTMLCommands_StartRequestResponse );
		cmd.Body().set_ballow( bRes );
		SEND_HTML_COMMAND( eHTMLCommands_StartRequestResponse );
	}

	virtual void RequestBrowserSizes()
	{
		{
			CHTMLProtoBufMsg<CMsgVerticalScrollBarSize> cmd( eHTMLCommands_VerticalScrollBarSize );
			SEND_HTML_COMMAND( eHTMLCommands_VerticalScrollBarSize );
		}
		{
			CHTMLProtoBufMsg<CMsgHorizontalScrollBarSize> cmd( eHTMLCommands_HorizontalScrollBarSize );
			SEND_HTML_COMMAND( eHTMLCommands_HorizontalScrollBarSize );
		}
		{
			CHTMLProtoBufMsg<CMsgGetZoom> cmd( eHTMLCommands_GetZoom );
			SEND_HTML_COMMAND( eHTMLCommands_GetZoom );
		}
	}

	virtual void JSDialogResponse( int res )
	{
		CHTMLProtoBufMsg<CMsgJSDialogResponse> cmd( eHTMLCommands_JSDialogResponse );
		cmd.Body().set_result( res == 1 );
		SEND_HTML_COMMAND( eHTMLCommands_JSDialogResponse );
	}

	virtual void GetLinkAtPosition( int x, int y )
	{
		CHTMLProtoBufMsg<CMsgLinkAtPosition> cmd( eHTMLCommands_LinkAtPosition );
		cmd.Body().set_x( x );
		cmd.Body().set_y( y );
		SEND_HTML_COMMAND( eHTMLCommands_LinkAtPosition );
	}

	virtual void BrowserSetIndex( int idx )
	{
		m_iBrowser = idx;
		for ( int i = 0; i < m_vecPendingMessages.Count(); ++i )
		{
			m_vecPendingMessages[i]->m_iBrowser = m_iBrowser;
			m_pController->PushCommand( m_vecPendingMessages[i] );
			m_pController->WakeThread();
		}
		m_vecPendingMessages.RemoveAll();
	}

	virtual int BrowserGetIndex() { return m_iBrowser; }
	virtual void BrowserReady( const CMsgBrowserReady *pCmd )
	{
		m_pResponseTarget->BrowserReady();
	}
	virtual void BrowserNeedsPaint( const CMsgNeedsPaint *pCmd )
	{
		m_pResponseTarget->BrowserNeedsPaint( pCmd->textureid(), pCmd->wide(), pCmd->tall(), (const unsigned char *)pCmd->rgba(), pCmd->updatex(), pCmd->updatey(), pCmd->updatewide(), pCmd->updatetall(), pCmd->combobox_wide(), pCmd->combobox_tall(), (const unsigned char *)pCmd->combobox_rgba() );
	}
	virtual void BrowserStartRequest( const CMsgStartRequest *pCmd )
	{
		m_pResponseTarget->BrowserStartRequest( pCmd->url().c_str(), pCmd->target().c_str(), pCmd->postdata().c_str(), pCmd->bisredirect() );
	}
	virtual void BrowserURLChanged( const CMsgURLChanged *pCmd )
	{
		m_pResponseTarget->BrowserURLChanged( pCmd->url().c_str(), pCmd->postdata().c_str(), pCmd->bisredirect() );
	}
	virtual void BrowserFinishedRequest( const CMsgFinishedRequest *pCmd )
	{
		m_pResponseTarget->BrowserFinishedRequest( pCmd->url().c_str(), pCmd->pagetitle().c_str() );
	}
	virtual void BrowserShowPopup( const CMsgShowPopup *pCmd )
	{
		m_pResponseTarget->BrowserShowPopup();
	}
	virtual void BrowserHidePopup( const CMsgHidePopup *pCmd )
	{
		m_pResponseTarget->BrowserHidePopup();
	}
	virtual void BrowserOpenNewTab( const CMsgOpenNewTab *pCmd ) {}
	virtual void BrowserPopupHTMLWindow( const CMsgPopupHTMLWindow *pCmd )
	{
		m_pResponseTarget->BrowserPopupHTMLWindow( pCmd->url().c_str(), pCmd->wide(), pCmd->tall(), pCmd->x(), pCmd->y() );
	}
	virtual void BrowserSetHTMLTitle( const CMsgSetHTMLTitle *pCmd )
	{
		m_pResponseTarget->BrowserSetHTMLTitle( pCmd->title().c_str() );
	}
	virtual void BrowserLoadingResource( const CMsgLoadingResource *pCmd )
	{
		m_pResponseTarget->BrowserLoadingResource();
	}
	virtual void BrowserStatusText( const CMsgStatusText *pCmd )
	{
		m_pResponseTarget->BrowserStatusText( pCmd->text().c_str() );
	}
	virtual void BrowserSetCursor( const CMsgSetCursor *pCmd )
	{
		m_pResponseTarget->BrowserSetCursor( pCmd->cursor() );
	}
	virtual void BrowserFileLoadDialog( const CMsgFileLoadDialog *pCmd )
	{
		m_pResponseTarget->BrowserFileLoadDialog();
	}
	virtual void BrowserShowToolTip( const CMsgShowToolTip *pCmd )
	{
		m_pResponseTarget->BrowserShowToolTip( pCmd->text().c_str() );
	}
	virtual void BrowserUpdateToolTip( const CMsgUpdateToolTip *pCmd )
	{
		m_pResponseTarget->BrowserUpdateToolTip( pCmd->text().c_str() );
	}
	virtual void BrowserHideToolTip( const CMsgHideToolTip *pCmd )
	{
		m_pResponseTarget->BrowserHideToolTip();
	}
	virtual void BrowserSearchResults( const CMsgSearchResults *pCmd ) {}
	virtual void BrowserClose( const CMsgClose *pCmd )
	{
		m_pResponseTarget->BrowserClose();
	}
	virtual void BrowserHorizontalScrollBarSizeResponse( const CMsgHorizontalScrollBarSizeResponse *pCmd )
	{
		m_pResponseTarget->BrowserHorizontalScrollBarSizeResponse( pCmd->x(), pCmd->y(), pCmd->wide(), pCmd->tall(), pCmd->scroll(), pCmd->scroll_max(), pCmd->zoom() );
	}
	virtual void BrowserVerticalScrollBarSizeResponse( const CMsgVerticalScrollBarSizeResponse *pCmd )
	{
		m_pResponseTarget->BrowserVerticalScrollBarSizeResponse( pCmd->x(), pCmd->y(), pCmd->wide(), pCmd->tall(), pCmd->scroll(), pCmd->scroll_max(), pCmd->zoom() );
	}
	virtual void BrowserGetZoomResponse( const CMsgGetZoomResponse *pCmd )
	{
		m_pResponseTarget->BrowserGetZoomResponse( pCmd->zoom() );
	}
	virtual void BrowserLinkAtPositionResponse( const CMsgLinkAtPositionResponse *pCmd )
	{
		m_pResponseTarget->BrowserLinkAtPositionResponse( pCmd->url().c_str(), pCmd->x(), pCmd->y() );
	}
	virtual void BrowserZoomToElementAtPositionResponse( const CMsgZoomToElementAtPositionResponse *pCmd ) {}
	virtual void BrowserJSAlert( const CMsgJSAlert *pCmd )
	{
		m_pResponseTarget->BrowserJSAlert( pCmd->message().c_str() );
	}
	virtual void BrowserJSConfirm( const CMsgJSConfirm *pCmd )
	{
		m_pResponseTarget->BrowserJSConfirm( pCmd->message().c_str() );
	}
	virtual void BrowserCanGoBackandForward( const CMsgCanGoBackAndForward *pCmd )
	{
		m_pResponseTarget->BrowserCanGoBackandForward( pCmd->bgoback(), pCmd->bgoforward() );
	}
	virtual void BrowserOpenSteamURL( const CMsgOpenSteamURL *pCmd ) {}
	virtual void BrowserSizePopup( const CMsgSizePopup *pCmd )
	{
		m_pResponseTarget->BrowserSizePopup( pCmd->x(), pCmd->y(), pCmd->wide(), pCmd->tall() );
	}
	virtual void BrowserScalePageToValueResponse( const CMsgScalePageToValueResponse *pCmd ) {}
	virtual void BrowserRequestFullScreen( const CMsgRequestFullScreen *pCmd ) {}
	virtual void BrowserExitFullScreen( const CMsgExitFullScreen *pCmd ) {}
	virtual void BrowserGetCookiesForURLResponse( const CMsgGetCookiesForURLResponse *pCmd ) {}
	virtual void BrowserNodeGotFocus( const CMsgNodeHasFocus *pCmd ) {}
	virtual void BrowserSavePageToJPEGResponse( const CMsgSavePageToJPEGResponse *pCmd ) {}
	virtual void BrowserFocusedNodeValueResponse( const CMsgFocusedNodeTextResponse *pCmd ) {}
	virtual IHTMLResponses *GetResponseTarget() { return this; }

private:
	int m_iBrowser;
	IHTMLChromeController *m_pController;
	IHTMLResponses_HL1 *m_pResponseTarget;
	CUtlVector<HTMLCommandBuffer_t *, CUtlMemory<HTMLCommandBuffer_t *> > m_vecPendingMessages;
};

extern "C" IHTMLSerializer *CreateHTMLSerializer( IHTMLResponses_HL1 *pResponseTarget, IHTMLChromeController *pController )
{
	return new HTMLSerializer( pResponseTarget, pController );
}
