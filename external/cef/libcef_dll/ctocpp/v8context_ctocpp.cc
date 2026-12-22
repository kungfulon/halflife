#include "libcef_dll/ctocpp/v8context_ctocpp.h"
#include "libcef_dll/ctocpp/browser_ctocpp.h"
#include "libcef_dll/ctocpp/frame_ctocpp.h"
#include "libcef_dll/ctocpp/v8value_ctocpp.h"

CefRefPtr<CefV8Context> CefV8Context::GetCurrentContext()
{
	cef_v8context_t *result = cef_v8context_get_current_context();
	return CefV8ContextCToCpp::Wrap( result );
}

CefRefPtr<CefV8Context> CefV8Context::GetEnteredContext()
{
	cef_v8context_t *result = cef_v8context_get_entered_context();
	return CefV8ContextCToCpp::Wrap( result );
}

bool CefV8Context::InContext()
{
	return cef_v8context_in_context() != 0;
}

CefRefPtr<CefV8Value> CefV8ContextCToCpp::GetGlobal()
{
	cef_v8context_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_global ) )
		return NULL;

	struct _cef_v8value_t *result = GetStruct()->get_global( GetStruct() );
	return CefV8ValueCToCpp::Wrap( result );
}

CefRefPtr<CefFrame> CefV8ContextCToCpp::GetFrame()
{
	cef_v8context_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_frame ) )
		return NULL;

	struct _cef_frame_t *result = GetStruct()->get_frame( GetStruct() );
	return CefFrameCToCpp::Wrap( result );
}

CefRefPtr<CefBrowser> CefV8ContextCToCpp::GetBrowser()
{
	cef_v8context_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_browser ) )
		return NULL;

	struct _cef_browser_t *result = GetStruct()->get_browser( GetStruct() );
	return CefBrowserCToCpp::Wrap( result );
}

bool CefV8ContextCToCpp::Exit()
{
	cef_v8context_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, exit ) )
		return false;
	int result = GetStruct()->exit( GetStruct() );
	return result != 0;
}

bool CefV8ContextCToCpp::Enter()
{
	cef_v8context_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, enter ) )
		return false;
	int result = GetStruct()->enter( GetStruct() );
	return result != 0;
}

bool CefV8ContextCToCpp::IsSame( CefRefPtr<CefV8Context> context )
{
	cef_v8context_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_same ) )
		return false;
	if ( !context.get() )
		return false;
	int result = GetStruct()->is_same( GetStruct(), CefV8ContextCToCpp::Unwrap( context ) );
	return result != 0;
}
