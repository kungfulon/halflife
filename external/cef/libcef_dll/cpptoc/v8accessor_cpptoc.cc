#include "libcef_dll/cpptoc/v8accessor_cpptoc.h"
#include "libcef_dll/ctocpp/v8value_ctocpp.h"

int v8accessor_get( struct _cef_v8accessor_t *self, const cef_string_t *name, struct _cef_v8value_t *object, struct _cef_v8value_t **retval, cef_string_t *exception )
{
	if ( !self )
		return 0;
	if ( !name )
		return 0;
	if ( !object )
		return 0;
	if ( !retval )
		return 0;
	if ( !exception )
		return 0;

	CefRefPtr<CefV8Value> retvalValue;
	if ( retval && *retval )
		retvalValue = CefV8ValueCToCpp::Wrap( *retval );
	CefV8Value *retvalOriginal = retvalValue.get();
	CefString exceptionValue;
	exceptionValue.Attach( exception, false );

	bool handled = CefV8AccessorCppToC::Get( self )->Get( CefString( name ), CefV8ValueCToCpp::Wrap( object ), retvalValue, exceptionValue );
	if ( retvalValue.get() )
	{
		if ( retvalValue.get() != retvalOriginal )
			*retval = CefV8ValueCToCpp::Unwrap( retvalValue );
	}
	else
	{
		*retval = NULL;
	}
	return handled ? 1 : 0;
}

int v8accessor_set( struct _cef_v8accessor_t *self, const cef_string_t *name, struct _cef_v8value_t *object, struct _cef_v8value_t *value, cef_string_t *exception )
{
	if ( !self )
		return 0;
	if ( !name )
		return 0;
	if ( !object )
		return 0;
	if ( !value )
		return 0;
	if ( !exception )
		return 0;

	CefString exceptionValue;
	exceptionValue.Attach( exception, false );

	bool handled = CefV8AccessorCppToC::Get( self )->Set( CefString( name ), CefV8ValueCToCpp::Wrap( object ), CefV8ValueCToCpp::Wrap( value ), exceptionValue );
	return handled ? 1 : 0;
}

CefV8AccessorCppToC::CefV8AccessorCppToC( CefV8Accessor *object )
	: CefCppToC<CefV8AccessorCppToC, CefV8Accessor, cef_v8accessor_t>( object )
{
	GetStruct()->get = v8accessor_get;
	GetStruct()->set = v8accessor_set;
}
