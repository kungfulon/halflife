#include "libcef_dll/ctocpp/frame_ctocpp.h"
#include "libcef_dll/ctocpp/browser_ctocpp.h"
#include "libcef_dll/cpptoc/domvisitor_cpptoc.h"
#include "libcef_dll/ctocpp/request_ctocpp.h"
#include "libcef_dll/ctocpp/stream_reader_ctocpp.h"
#include "libcef_dll/ctocpp/v8context_ctocpp.h"

int64 CefFrameCToCpp::GetIdentifier()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_identifier ) )
		return 0;
	return GetStruct()->get_identifier( GetStruct() );
}

bool CefFrameCToCpp::IsFocused()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_focused ) )
		return false;
	int result = GetStruct()->is_focused( GetStruct() );
	return result != 0;
}

bool CefFrameCToCpp::IsMain()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_main ) )
		return false;
	int result = GetStruct()->is_main( GetStruct() );
	return result != 0;
}

void CefFrameCToCpp::ViewSource()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, view_source ) )
		return;
	GetStruct()->view_source( GetStruct() );
}

void CefFrameCToCpp::Print()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, print ) )
		return;
	GetStruct()->print( GetStruct() );
}

void CefFrameCToCpp::SelectAll()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, select_all ) )
		return;
	GetStruct()->select_all( GetStruct() );
}

void CefFrameCToCpp::Delete()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, del ) )
		return;
	GetStruct()->del( GetStruct() );
}

void CefFrameCToCpp::Paste()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, paste ) )
		return;
	GetStruct()->paste( GetStruct() );
}

void CefFrameCToCpp::Copy()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, copy ) )
		return;
	GetStruct()->copy( GetStruct() );
}

CefString CefFrameCToCpp::GetSource()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_source ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_source( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefString CefFrameCToCpp::GetText()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_text ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_text( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

void CefFrameCToCpp::LoadRequest( CefRefPtr<CefRequest> request )
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, load_request ) )
		return;
	if ( !request.get() )
		return;
	GetStruct()->load_request( GetStruct(), CefRequestCToCpp::Unwrap( request ) );
}

void CefFrameCToCpp::LoadURL( const CefString &url )
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, load_url ) )
		return;
	if ( url.empty() )
		return;
	GetStruct()->load_url( GetStruct(), url.GetStruct() );
}

void CefFrameCToCpp::LoadString( const CefString &content, const CefString &url )
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, load_string ) )
		return;
	if ( content.empty() )
		return;
	if ( url.empty() )
		return;
	GetStruct()->load_string( GetStruct(), content.GetStruct(), url.GetStruct() );
}

void CefFrameCToCpp::LoadStream( CefRefPtr<CefStreamReader> stream, const CefString &url )
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, load_stream ) )
		return;
	if ( !stream.get() )
		return;
	if ( url.empty() )
		return;
	GetStruct()->load_stream( GetStruct(), CefStreamReaderCToCpp::Unwrap( stream ), url.GetStruct() );
}

void CefFrameCToCpp::ExecuteJavaScript( const CefString &code, const CefString &scriptUrl, int startLine )
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, execute_java_script ) )
		return;
	if ( code.empty() )
		return;
	GetStruct()->execute_java_script( GetStruct(), code.GetStruct(), scriptUrl.GetStruct(), startLine );
}

void CefFrameCToCpp::Cut()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, cut ) )
		return;
	GetStruct()->cut( GetStruct() );
}

void CefFrameCToCpp::Redo()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, redo ) )
		return;
	GetStruct()->redo( GetStruct() );
}

CefString CefFrameCToCpp::GetName()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_name ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_name( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

void CefFrameCToCpp::Undo()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, undo ) )
		return;
	GetStruct()->undo( GetStruct() );
}

CefRefPtr<CefFrame> CefFrameCToCpp::GetParent()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_parent ) )
		return NULL;

	struct _cef_frame_t *result = GetStruct()->get_parent( GetStruct() );
	return CefFrameCToCpp::Wrap( result );
}

CefString CefFrameCToCpp::GetURL()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_url ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_url( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefRefPtr<CefBrowser> CefFrameCToCpp::GetBrowser()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_browser ) )
		return NULL;

	struct _cef_browser_t *result = GetStruct()->get_browser( GetStruct() );
	return CefBrowserCToCpp::Wrap( result );
}

CefRefPtr<CefV8Context> CefFrameCToCpp::GetV8Context()
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_v8context ) )
		return NULL;

	struct _cef_v8context_t *result = GetStruct()->get_v8context( GetStruct() );
	return CefV8ContextCToCpp::Wrap( result );
}

void CefFrameCToCpp::VisitDOM( CefRefPtr<CefDOMVisitor> visitor )
{
	cef_frame_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, visit_dom ) )
		return;
	if ( !visitor.get() )
		return;
	GetStruct()->visit_dom( GetStruct(), CefDOMVisitorCppToC::Wrap( visitor ) );
}
