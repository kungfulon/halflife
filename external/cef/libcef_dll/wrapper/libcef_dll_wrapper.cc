#include "include/cef_app.h"
#include "include/cef_cookie.h"
#include "include/cef_origin_whitelist.h"
#include "include/cef_scheme.h"
#include "include/cef_storage.h"
#include "include/cef_task.h"
#include "include/cef_url.h"
#include "include/cef_v8.h"
#include "include/cef_version.h"
#include "include/capi/cef_shared_capi.h"
#include "libcef_dll/cpptoc/app_cpptoc.h"
#include "libcef_dll/cpptoc/cookie_visitor_cpptoc.h"
#include "libcef_dll/cpptoc/scheme_handler_factory_cpptoc.h"
#include "libcef_dll/cpptoc/storage_visitor_cpptoc.h"
#include "libcef_dll/cpptoc/task_cpptoc.h"
#include "libcef_dll/cpptoc/v8handler_cpptoc.h"

bool CefInitialize( const CefSettings &settings, CefRefPtr<CefApp> application, CefString cookiePath )
{
	if ( cef_build_revision() != CEF_BUILD_REVISION )
		return false;

	int result = cef_initialize( &settings, CefAppCppToC::Wrap( application ), cookiePath.GetStruct() );
	return result != 0;
}

void CefShutdown()
{
	cef_shutdown();
}

void CefDoMessageLoopWork()
{
	cef_do_message_loop_work();
}

void CefRunMessageLoop()
{
	cef_run_message_loop();
}

void CefQuitMessageLoop()
{
	cef_quit_message_loop();
}

bool CefVisitAllCookies( CefRefPtr<CefCookieVisitor> visitor )
{
	if ( !visitor.get() )
		return false;

	int result = cef_visit_all_cookies( CefCookieVisitorCppToC::Wrap( visitor ) );
	return result != 0;
}

bool CefVisitUrlCookies( const CefString &url, bool includeHttpOnly, CefRefPtr<CefCookieVisitor> visitor )
{
	if ( url.empty() )
		return false;
	if ( !visitor.get() )
		return false;

	int result = cef_visit_url_cookies( url.GetStruct(), includeHttpOnly ? 1 : 0, CefCookieVisitorCppToC::Wrap( visitor ) );
	return result != 0;
}

bool CefSetCookie( const CefString &url, const CefCookie &cookie )
{
	if ( url.empty() )
		return false;

	int result = cef_set_cookie( url.GetStruct(), &cookie );
	return result != 0;
}

bool CefDeleteCookies( const CefString &url, const CefString &cookieName )
{
	int result = cef_delete_cookies( url.GetStruct(), cookieName.GetStruct() );
	return result != 0;
}

bool CefSetCookiePath( const CefString &path )
{
	int result = cef_set_cookie_path( path.GetStruct() );
	return result != 0;
}

bool CefAddCrossOriginWhitelistEntry( const CefString &sourceOrigin, const CefString &targetProtocol, const CefString &targetDomain, bool allowTargetSubdomains )
{
	if ( sourceOrigin.empty() )
		return false;
	if ( targetProtocol.empty() )
		return false;
	if ( targetDomain.empty() )
		return false;

	int result = cef_add_cross_origin_whitelist_entry( sourceOrigin.GetStruct(), targetProtocol.GetStruct(), targetDomain.GetStruct(), allowTargetSubdomains ? 1 : 0 );
	return result != 0;
}

bool CefRemoveCrossOriginWhitelistEntry( const CefString &sourceOrigin, const CefString &targetProtocol, const CefString &targetDomain, bool allowTargetSubdomains )
{
	if ( sourceOrigin.empty() )
		return false;
	if ( targetProtocol.empty() )
		return false;
	if ( targetDomain.empty() )
		return false;

	int result = cef_remove_cross_origin_whitelist_entry( sourceOrigin.GetStruct(), targetProtocol.GetStruct(), targetDomain.GetStruct(), allowTargetSubdomains ? 1 : 0 );
	return result != 0;
}

bool CefClearCrossOriginWhitelist()
{
	int result = cef_clear_cross_origin_whitelist();
	return result != 0;
}

bool CefRegisterCustomScheme( const CefString &schemeName, bool standard, bool local, bool displayIsolated )
{
	if ( schemeName.empty() )
		return false;

	int result = cef_register_custom_scheme( schemeName.GetStruct(), standard ? 1 : 0, local ? 1 : 0, displayIsolated ? 1 : 0 );
	return result != 0;
}

bool CefRegisterSchemeHandlerFactory( const CefString &schemeName, const CefString &domainName, CefRefPtr<CefSchemeHandlerFactory> factory )
{
	if ( schemeName.empty() )
		return false;

	int result = cef_register_scheme_handler_factory( schemeName.GetStruct(), domainName.GetStruct(), CefSchemeHandlerFactoryCppToC::Wrap( factory ) );
	return result != 0;
}

bool CefClearSchemeHandlerFactories()
{
	int result = cef_clear_scheme_handler_factories();
	return result != 0;
}

bool CefVisitStorage( cef_storage_type_t type, const CefString &origin, const CefString &key, CefRefPtr<CefStorageVisitor> visitor )
{
	if ( !visitor.get() )
		return false;

	int result = cef_visit_storage( type, origin.GetStruct(), key.GetStruct(), CefStorageVisitorCppToC::Wrap( visitor ) );
	return result != 0;
}

bool CefSetStorage( cef_storage_type_t type, const CefString &origin, const CefString &key, const CefString &value )
{
	if ( origin.empty() )
		return false;
	if ( key.empty() )
		return false;
	if ( value.empty() )
		return false;

	int result = cef_set_storage( type, origin.GetStruct(), key.GetStruct(), value.GetStruct() );
	return result != 0;
}

bool CefDeleteStorage( cef_storage_type_t type, const CefString &origin, const CefString &key )
{
	int result = cef_delete_storage( type, origin.GetStruct(), key.GetStruct() );
	return result != 0;
}

bool CefSetStoragePath( cef_storage_type_t type, const CefString &path )
{
	int result = cef_set_storage_path( type, path.GetStruct() );
	return result != 0;
}

bool CefCurrentlyOn( CefThreadId threadId )
{
	int result = cef_currently_on( threadId );
	return result != 0;
}

bool CefPostTask( CefThreadId threadId, CefRefPtr<CefTask> task )
{
	if ( !task.get() )
		return false;

	int result = cef_post_task( threadId, CefTaskCppToC::Wrap( task ) );
	return result != 0;
}

bool CefPostDelayedTask( CefThreadId threadId, CefRefPtr<CefTask> task, int64 delayMs )
{
	if ( !task.get() )
		return false;

	int result = cef_post_delayed_task( threadId, CefTaskCppToC::Wrap( task ), delayMs );
	return result != 0;
}

bool CefParseURL( const CefString &url, CefURLParts &parts )
{
	if ( url.empty() )
		return false;

	int result = cef_parse_url( url.GetStruct(), &parts );
	return result != 0;
}

bool CefCreateURL( const CefURLParts &parts, CefString &url )
{
	int result = cef_create_url( &parts, url.GetWritableStruct() );
	return result != 0;
}

bool CefRegisterExtension( const CefString &extensionName, const CefString &javascriptCode, CefRefPtr<CefV8Handler> handler )
{
	if ( extensionName.empty() )
		return false;
	if ( javascriptCode.empty() )
		return false;

	int result = cef_register_extension( extensionName.GetStruct(), javascriptCode.GetStruct(), CefV8HandlerCppToC::Wrap( handler ) );
	return result != 0;
}
