#include "libcef_dll/ctocpp/domevent_ctocpp.h"
#include "libcef_dll/ctocpp/domdocument_ctocpp.h"
#include "libcef_dll/ctocpp/domnode_ctocpp.h"

CefString CefDOMEventCToCpp::GetType()
{
	cef_domevent_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_type ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_type( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

bool CefDOMEventCToCpp::CanCancel()
{
	cef_domevent_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, can_cancel ) )
		return false;
	int result = GetStruct()->can_cancel( GetStruct() );
	return result != 0;
}

bool CefDOMEventCToCpp::CanBubble()
{
	cef_domevent_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, can_bubble ) )
		return false;
	int result = GetStruct()->can_bubble( GetStruct() );
	return result != 0;
}

int CefDOMEventCToCpp::GetPhase()
{
	cef_domevent_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_phase ) )
		return 0;
	return GetStruct()->get_phase( GetStruct() );
}

int CefDOMEventCToCpp::GetCategory()
{
	cef_domevent_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_category ) )
		return 0;
	return GetStruct()->get_category( GetStruct() );
}

CefRefPtr<CefDOMDocument> CefDOMEventCToCpp::GetDocument()
{
	cef_domevent_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_document ) )
		return NULL;

	struct _cef_domdocument_t *result = GetStruct()->get_document( GetStruct() );
	return CefDOMDocumentCToCpp::Wrap( result );
}

CefRefPtr<CefDOMNode> CefDOMEventCToCpp::GetTarget()
{
	cef_domevent_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_target ) )
		return NULL;

	struct _cef_domnode_t *result = GetStruct()->get_target( GetStruct() );
	return CefDOMNodeCToCpp::Wrap( result );
}

CefRefPtr<CefDOMNode> CefDOMEventCToCpp::GetCurrentTarget()
{
	cef_domevent_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_current_target ) )
		return NULL;

	struct _cef_domnode_t *result = GetStruct()->get_current_target( GetStruct() );
	return CefDOMNodeCToCpp::Wrap( result );
}
