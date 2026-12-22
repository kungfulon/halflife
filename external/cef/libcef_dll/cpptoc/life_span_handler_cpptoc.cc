#include "libcef_dll/cpptoc/life_span_handler_cpptoc.h"
#include "libcef_dll/ctocpp/browser_ctocpp.h"
#include "libcef_dll/cpptoc/client_cpptoc.h"

int life_span_handler_on_before_popup( struct _cef_life_span_handler_t *self, struct _cef_browser_t *parentBrowser, const struct _cef_popup_features_t *popupFeatures, struct _cef_window_info_t *windowInfo, const cef_string_t *url, struct _cef_client_t **client, struct _cef_browser_settings_t *settings )
{
	if ( !self )
		return 0;
	if ( !parentBrowser )
		return 0;
	if ( !popupFeatures )
		return 0;
	if ( !windowInfo )
		return 0;
	if ( !client )
		return 0;
	if ( !settings )
		return 0;

	CefPopupFeatures popupFeaturesValue;
	if ( popupFeatures )
		popupFeaturesValue.Set( *popupFeatures, false );
	CefWindowInfo windowInfoValue;
	if ( windowInfo )
		windowInfoValue.AttachTo( *windowInfo );
	CefRefPtr<CefClient> clientValue;
	CefClient *clientOriginal = NULL;
	if ( client && *client )
	{
		clientValue = CefClientCppToC::Unwrap( *client );
		clientOriginal = clientValue.get();
	}
	CefBrowserSettings settingsValue;
	if ( settings )
		settingsValue.AttachTo( *settings );

	bool handled = CefLifeSpanHandlerCppToC::Get( self )->OnBeforePopup( CefBrowserCToCpp::Wrap( parentBrowser ), popupFeaturesValue, windowInfoValue, CefString( url ), clientValue, settingsValue );
	if ( windowInfo )
		windowInfoValue.DetachTo( *windowInfo );
	if ( client )
	{
		if ( clientValue.get() )
		{
			if ( clientValue.get() != clientOriginal )
				*client = CefClientCppToC::Wrap( clientValue );
		}
		else
		{
			*client = NULL;
		}
	}
	if ( settings )
		settingsValue.DetachTo( *settings );
	return handled ? 1 : 0;
}

void life_span_handler_on_after_created( struct _cef_life_span_handler_t *self, struct _cef_browser_t *browser )
{
	if ( !self )
		return;
	if ( !browser )
		return;

	CefLifeSpanHandlerCppToC::Get( self )->OnAfterCreated( CefBrowserCToCpp::Wrap( browser ) );
}

int life_span_handler_run_modal( struct _cef_life_span_handler_t *self, struct _cef_browser_t *browser )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;

	bool handled = CefLifeSpanHandlerCppToC::Get( self )->RunModal( CefBrowserCToCpp::Wrap( browser ) );
	return handled ? 1 : 0;
}

int life_span_handler_do_close( struct _cef_life_span_handler_t *self, struct _cef_browser_t *browser )
{
	if ( !self )
		return 0;
	if ( !browser )
		return 0;

	bool handled = CefLifeSpanHandlerCppToC::Get( self )->DoClose( CefBrowserCToCpp::Wrap( browser ) );
	return handled ? 1 : 0;
}

void life_span_handler_on_before_close( struct _cef_life_span_handler_t *self, struct _cef_browser_t *browser )
{
	if ( !self )
		return;
	if ( !browser )
		return;

	CefLifeSpanHandlerCppToC::Get( self )->OnBeforeClose( CefBrowserCToCpp::Wrap( browser ) );
}

int life_span_handler_on_new_tab( struct _cef_life_span_handler_t *self, struct _cef_browser_t *parentBrowser, const struct _cef_popup_features_t *popupFeatures, struct _cef_window_info_t *windowInfo, const cef_string_t *url, int bForeground, struct _cef_client_t **client, struct _cef_browser_settings_t *settings )
{
	if ( !self )
		return 0;
	if ( !parentBrowser )
		return 0;
	if ( !popupFeatures )
		return 0;
	if ( !windowInfo )
		return 0;
	if ( !client )
		return 0;
	if ( !settings )
		return 0;

	CefPopupFeatures popupFeaturesValue;
	if ( popupFeatures )
		popupFeaturesValue.Set( *popupFeatures, false );
	CefWindowInfo windowInfoValue;
	if ( windowInfo )
		windowInfoValue.AttachTo( *windowInfo );
	CefRefPtr<CefClient> clientValue;
	CefClient *clientOriginal = NULL;
	if ( client && *client )
	{
		clientValue = CefClientCppToC::Unwrap( *client );
		clientOriginal = clientValue.get();
	}
	CefBrowserSettings settingsValue;
	if ( settings )
		settingsValue.AttachTo( *settings );

	bool handled = CefLifeSpanHandlerCppToC::Get( self )->OnNewTab( CefBrowserCToCpp::Wrap( parentBrowser ), popupFeaturesValue, windowInfoValue, CefString( url ), bForeground != 0, clientValue, settingsValue );
	if ( windowInfo )
		windowInfoValue.DetachTo( *windowInfo );
	if ( client )
	{
		if ( clientValue.get() )
		{
			if ( clientValue.get() != clientOriginal )
				*client = CefClientCppToC::Wrap( clientValue );
		}
		else
		{
			*client = NULL;
		}
	}
	if ( settings )
		settingsValue.DetachTo( *settings );
	return handled ? 1 : 0;
}

CefLifeSpanHandlerCppToC::CefLifeSpanHandlerCppToC( CefLifeSpanHandler *object )
	: CefCppToC<CefLifeSpanHandlerCppToC, CefLifeSpanHandler, cef_life_span_handler_t>( object )
{
	GetStruct()->on_before_popup = life_span_handler_on_before_popup;
	GetStruct()->on_after_created = life_span_handler_on_after_created;
	GetStruct()->run_modal = life_span_handler_run_modal;
	GetStruct()->do_close = life_span_handler_do_close;
	GetStruct()->on_before_close = life_span_handler_on_before_close;
	GetStruct()->on_new_tab = life_span_handler_on_new_tab;
}
