#include "libcef_dll/ctocpp/domdocument_ctocpp.h"
#include "libcef_dll/ctocpp/domnode_ctocpp.h"

int CefDOMDocumentCToCpp::GetSelectionEndOffset()
{
	cef_domdocument_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_selection_end_offset ) )
		return 0;
	return GetStruct()->get_selection_end_offset( GetStruct() );
}

CefRefPtr<CefDOMNode> CefDOMDocumentCToCpp::GetSelectionEndNode()
{
	cef_domdocument_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_selection_end_node ) )
		return NULL;

	struct _cef_domnode_t *result = GetStruct()->get_selection_end_node( GetStruct() );
	return CefDOMNodeCToCpp::Wrap( result );
}

CefRefPtr<CefDOMNode> CefDOMDocumentCToCpp::GetDocument()
{
	cef_domdocument_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_document ) )
		return NULL;

	struct _cef_domnode_t *result = GetStruct()->get_document( GetStruct() );
	return CefDOMNodeCToCpp::Wrap( result );
}

CefRefPtr<CefDOMNode> CefDOMDocumentCToCpp::GetBody()
{
	cef_domdocument_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_body ) )
		return NULL;

	struct _cef_domnode_t *result = GetStruct()->get_body( GetStruct() );
	return CefDOMNodeCToCpp::Wrap( result );
}

CefString CefDOMDocumentCToCpp::GetTitle()
{
	cef_domdocument_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_title ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_title( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefRefPtr<CefDOMNode> CefDOMDocumentCToCpp::GetElementById( const CefString &id )
{
	cef_domdocument_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_element_by_id ) )
		return NULL;
	if ( id.empty() )
		return NULL;

	struct _cef_domnode_t *result = GetStruct()->get_element_by_id( GetStruct(), id.GetStruct() );
	return CefDOMNodeCToCpp::Wrap( result );
}

CefRefPtr<CefDOMNode> CefDOMDocumentCToCpp::GetHead()
{
	cef_domdocument_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_head ) )
		return NULL;

	struct _cef_domnode_t *result = GetStruct()->get_head( GetStruct() );
	return CefDOMNodeCToCpp::Wrap( result );
}

int CefDOMDocumentCToCpp::GetSelectionStartOffset()
{
	cef_domdocument_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_selection_start_offset ) )
		return 0;
	return GetStruct()->get_selection_start_offset( GetStruct() );
}

CefRefPtr<CefDOMNode> CefDOMDocumentCToCpp::GetFocusedNode()
{
	cef_domdocument_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_focused_node ) )
		return NULL;

	struct _cef_domnode_t *result = GetStruct()->get_focused_node( GetStruct() );
	return CefDOMNodeCToCpp::Wrap( result );
}

bool CefDOMDocumentCToCpp::HasSelection()
{
	cef_domdocument_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, has_selection ) )
		return false;
	int result = GetStruct()->has_selection( GetStruct() );
	return result != 0;
}

CefRefPtr<CefDOMNode> CefDOMDocumentCToCpp::GetSelectionStartNode()
{
	cef_domdocument_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_selection_start_node ) )
		return NULL;

	struct _cef_domnode_t *result = GetStruct()->get_selection_start_node( GetStruct() );
	return CefDOMNodeCToCpp::Wrap( result );
}

int CefDOMDocumentCToCpp::GetType()
{
	cef_domdocument_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_type ) )
		return 0;
	return GetStruct()->get_type( GetStruct() );
}

CefString CefDOMDocumentCToCpp::GetSelectionAsText()
{
	cef_domdocument_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_selection_as_text ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_selection_as_text( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefString CefDOMDocumentCToCpp::GetBaseURL()
{
	cef_domdocument_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_base_url ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_base_url( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefString CefDOMDocumentCToCpp::GetSelectionAsMarkup()
{
	cef_domdocument_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_selection_as_markup ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_selection_as_markup( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefString CefDOMDocumentCToCpp::GetCompleteURL( const CefString &partialURL )
{
	cef_domdocument_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_complete_url ) )
		return CefString();
	if ( partialURL.empty() )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_complete_url( GetStruct(), partialURL.GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}
