#include "libcef_dll/cpptoc/v8handler_cpptoc.h"
#include "libcef_dll/ctocpp/v8value_ctocpp.h"

int v8handler_execute( struct _cef_v8handler_t *self, const cef_string_t *name, struct _cef_v8value_t *object, size_t argumentsCount, struct _cef_v8value_t * const *arguments, struct _cef_v8value_t **retval, cef_string_t *exception )
{
	if ( !self )
		return 0;
	if ( !name )
		return 0;
	if ( !object )
		return 0;
	if ( argumentsCount && !arguments )
		return 0;
	if ( !retval )
		return 0;
	if ( !exception )
		return 0;

	CefV8ValueList argumentsValue;
	if ( argumentsCount > 0 )
	{
		for ( size_t i = 0; i < argumentsCount; ++i )
			argumentsValue.push_back( CefV8ValueCToCpp::Wrap( arguments[i] ) );
	}

	CefRefPtr<CefV8Value> retvalValue;
	if ( retval && *retval )
		retvalValue = CefV8ValueCToCpp::Wrap( *retval );
	CefV8Value *retvalOriginal = retvalValue.get();
	CefString exceptionValue;
	exceptionValue.Attach( exception, false );

	bool handled = CefV8HandlerCppToC::Get( self )->Execute( CefString( name ), CefV8ValueCToCpp::Wrap( object ), argumentsValue, retvalValue, exceptionValue );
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

CefV8HandlerCppToC::CefV8HandlerCppToC( CefV8Handler *object )
	: CefCppToC<CefV8HandlerCppToC, CefV8Handler, cef_v8handler_t>( object )
{
	GetStruct()->execute = v8handler_execute;
}
