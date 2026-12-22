#include "libcef_dll/cpptoc/storage_visitor_cpptoc.h"

int storage_visitor_visit( struct _cef_storage_visitor_t *self, cef_storage_type_t type, const cef_string_t *origin, const cef_string_t *key, const cef_string_t *value, int count, int total, int *deleteData )
{
	if ( !self )
		return 0;
	if ( !origin )
		return 0;
	if ( !key )
		return 0;
	if ( !value )
		return 0;
	if ( !deleteData )
		return 0;

	bool deleteDataValue = *deleteData != 0;

	bool result = CefStorageVisitorCppToC::Get( self )->Visit( type, CefString( origin ), CefString( key ), CefString( value ), count, total, deleteDataValue );
	*deleteData = deleteDataValue ? 1 : 0;
	return result ? 1 : 0;
}

CefStorageVisitorCppToC::CefStorageVisitorCppToC( CefStorageVisitor *object )
	: CefCppToC<CefStorageVisitorCppToC, CefStorageVisitor, cef_storage_visitor_t>( object )
{
	GetStruct()->visit = storage_visitor_visit;
}
