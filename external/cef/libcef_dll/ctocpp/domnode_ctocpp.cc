#include "libcef_dll/ctocpp/domnode_ctocpp.h"
#include "libcef_dll/ctocpp/domdocument_ctocpp.h"
#include "libcef_dll/cpptoc/domevent_listener_cpptoc.h"
#include "libcef_dll/transfer_util.h"

bool CefDOMNodeCToCpp::HasElementAttributes()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, has_element_attributes ) )
		return false;
	int result = GetStruct()->has_element_attributes( GetStruct() );
	return result != 0;
}

bool CefDOMNodeCToCpp::HasChildren()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, has_children ) )
		return false;
	int result = GetStruct()->has_children( GetStruct() );
	return result != 0;
}

bool CefDOMNodeCToCpp::IsFormControlElement()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_form_control_element ) )
		return false;
	int result = GetStruct()->is_form_control_element( GetStruct() );
	return result != 0;
}

bool CefDOMNodeCToCpp::IsElement()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_element ) )
		return false;
	int result = GetStruct()->is_element( GetStruct() );
	return result != 0;
}

CefString CefDOMNodeCToCpp::GetFormControlElementType()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_form_control_element_type ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_form_control_element_type( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

bool CefDOMNodeCToCpp::IsSame( CefRefPtr<CefDOMNode> node )
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_same ) )
		return false;
	if ( !node.get() )
		return false;
	int result = GetStruct()->is_same( GetStruct(), CefDOMNodeCToCpp::Unwrap( node ) );
	return result != 0;
}

CefString CefDOMNodeCToCpp::GetName()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_name ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_name( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefString CefDOMNodeCToCpp::GetValue()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_value ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_value( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

bool CefDOMNodeCToCpp::SetValue( const CefString &value )
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_value ) )
		return false;
	if ( value.empty() )
		return false;
	int result = GetStruct()->set_value( GetStruct(), value.GetStruct() );
	return result != 0;
}

CefString CefDOMNodeCToCpp::GetAsMarkup()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_as_markup ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_as_markup( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefRefPtr<CefDOMDocument> CefDOMNodeCToCpp::GetDocument()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_document ) )
		return NULL;

	struct _cef_domdocument_t *result = GetStruct()->get_document( GetStruct() );
	return CefDOMDocumentCToCpp::Wrap( result );
}

CefRefPtr<CefDOMNode> CefDOMNodeCToCpp::GetPreviousSibling()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_previous_sibling ) )
		return NULL;

	struct _cef_domnode_t *result = GetStruct()->get_previous_sibling( GetStruct() );
	return CefDOMNodeCToCpp::Wrap( result );
}

CefRefPtr<CefDOMNode> CefDOMNodeCToCpp::GetParent()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_parent ) )
		return NULL;

	struct _cef_domnode_t *result = GetStruct()->get_parent( GetStruct() );
	return CefDOMNodeCToCpp::Wrap( result );
}

CefRefPtr<CefDOMNode> CefDOMNodeCToCpp::GetNextSibling()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_next_sibling ) )
		return NULL;

	struct _cef_domnode_t *result = GetStruct()->get_next_sibling( GetStruct() );
	return CefDOMNodeCToCpp::Wrap( result );
}

bool CefDOMNodeCToCpp::IsText()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_text ) )
		return false;
	int result = GetStruct()->is_text( GetStruct() );
	return result != 0;
}

CefRefPtr<CefDOMNode> CefDOMNodeCToCpp::GetFirstChild()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_first_child ) )
		return NULL;

	struct _cef_domnode_t *result = GetStruct()->get_first_child( GetStruct() );
	return CefDOMNodeCToCpp::Wrap( result );
}

CefRefPtr<CefDOMNode> CefDOMNodeCToCpp::GetLastChild()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_last_child ) )
		return NULL;

	struct _cef_domnode_t *result = GetStruct()->get_last_child( GetStruct() );
	return CefDOMNodeCToCpp::Wrap( result );
}

void CefDOMNodeCToCpp::AddEventListener( const CefString &eventType, CefRefPtr<CefDOMEventListener> listener, bool useCapture )
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, add_event_listener ) )
		return;
	if ( eventType.empty() )
		return;
	if ( !listener.get() )
		return;
	GetStruct()->add_event_listener( GetStruct(), eventType.GetStruct(), CefDOMEventListenerCppToC::Wrap( listener ), useCapture ? 1 : 0 );
}

CefString CefDOMNodeCToCpp::GetElementTagName()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_element_tag_name ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_element_tag_name( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

int CefDOMNodeCToCpp::GetType()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_type ) )
		return 0;
	return GetStruct()->get_type( GetStruct() );
}

bool CefDOMNodeCToCpp::HasElementAttribute( const CefString &name )
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, has_element_attribute ) )
		return false;
	if ( name.empty() )
		return false;
	int result = GetStruct()->has_element_attribute( GetStruct(), name.GetStruct() );
	return result != 0;
}

CefString CefDOMNodeCToCpp::GetElementAttribute( const CefString &name )
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_element_attribute ) )
		return CefString();
	if ( name.empty() )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_element_attribute( GetStruct(), name.GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

void CefDOMNodeCToCpp::GetElementAttributes( std::map<CefString, CefString> &attributes )
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_element_attributes ) )
		return;

	cef_string_map_t map = cef_string_map_alloc();
	if ( map )
		transfer_string_map_contents( attributes, map );

	GetStruct()->get_element_attributes( GetStruct(), map );

	if ( map )
	{
		attributes.clear();
		transfer_string_map_contents( map, attributes );
		cef_string_map_free( map );
	}
}

bool CefDOMNodeCToCpp::SetElementAttribute( const CefString &name, const CefString &value )
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_element_attribute ) )
		return false;
	if ( name.empty() )
		return false;
	if ( value.empty() )
		return false;
	int result = GetStruct()->set_element_attribute( GetStruct(), name.GetStruct(), value.GetStruct() );
	return result != 0;
}

CefString CefDOMNodeCToCpp::GetElementInnerText()
{
	cef_domnode_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_element_inner_text ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_element_inner_text( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}
