#include "libcef_dll/cpptoc/domvisitor_cpptoc.h"
#include "libcef_dll/ctocpp/domdocument_ctocpp.h"

void domvisitor_visit( struct _cef_domvisitor_t *self, struct _cef_domdocument_t *document )
{
	if ( !self )
		return;
	if ( !document )
		return;

	CefDOMVisitorCppToC::Get( self )->Visit( CefDOMDocumentCToCpp::Wrap( document ) );
}

CefDOMVisitorCppToC::CefDOMVisitorCppToC( CefDOMVisitor *object )
	: CefCppToC<CefDOMVisitorCppToC, CefDOMVisitor, cef_domvisitor_t>( object )
{
	GetStruct()->visit = domvisitor_visit;
}
