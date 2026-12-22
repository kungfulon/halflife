#include "libcef_dll/cpptoc/base_cpptoc.h"
#include "libcef_dll/ctocpp/v8value_ctocpp.h"
#include "libcef_dll/ctocpp/v8context_ctocpp.h"
#include "libcef_dll/ctocpp/v8exception_ctocpp.h"
#include "libcef_dll/cpptoc/v8accessor_cpptoc.h"
#include "libcef_dll/cpptoc/v8handler_cpptoc.h"
#include "libcef_dll/transfer_util.h"

CefString CefV8ValueCToCpp::GetStringValue()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_string_value ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_string_value( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

CefRefPtr<CefV8Handler> CefV8ValueCToCpp::GetFunctionHandler()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_function_handler ) )
		return NULL;

	struct _cef_v8handler_t *result = GetStruct()->get_function_handler( GetStruct() );
	return CefV8HandlerCppToC::Unwrap( result );
}

// This is the only unit that wraps a bare CefBase. Keeping the inline
// definition here gives GCC 4.6 the original order of the V8 accessors.
inline int CefBaseCppToC::Release()
{
	ReleaseObject( wrapper_.object );
	int retval = refct_.Release();
	if ( retval == 0 )
		delete this;
	return retval;
}

CefRefPtr<CefV8Value> CefV8Value::CreateUndefined()
{
	cef_v8value_t *result = cef_v8value_create_undefined();
	return CefV8ValueCToCpp::Wrap( result );
}

CefRefPtr<CefV8Value> CefV8Value::CreateNull()
{
	cef_v8value_t *result = cef_v8value_create_null();
	return CefV8ValueCToCpp::Wrap( result );
}

CefRefPtr<CefV8Value> CefV8Value::CreateBool( bool value )
{
	cef_v8value_t *result = cef_v8value_create_bool( value ? 1 : 0 );
	return CefV8ValueCToCpp::Wrap( result );
}

CefRefPtr<CefV8Value> CefV8Value::CreateInt( int value )
{
	cef_v8value_t *result = cef_v8value_create_int( value );
	return CefV8ValueCToCpp::Wrap( result );
}

CefRefPtr<CefV8Value> CefV8Value::CreateDouble( double value )
{
	cef_v8value_t *result = cef_v8value_create_double( value );
	return CefV8ValueCToCpp::Wrap( result );
}

CefRefPtr<CefV8Value> CefV8Value::CreateDate( const CefTime &date )
{
	cef_v8value_t *result = cef_v8value_create_date( &date );
	return CefV8ValueCToCpp::Wrap( result );
}

CefRefPtr<CefV8Value> CefV8Value::CreateString( const CefString &value )
{
	cef_v8value_t *result = cef_v8value_create_string( value.GetStruct() );
	return CefV8ValueCToCpp::Wrap( result );
}

CefRefPtr<CefV8Value> CefV8Value::CreateObject( CefRefPtr<CefBase> userData, CefRefPtr<CefV8Accessor> accessor )
{
	cef_v8value_t *result = cef_v8value_create_object_with_accessor( CefBaseCppToC::Wrap( userData ), CefV8AccessorCppToC::Wrap( accessor ) );
	return CefV8ValueCToCpp::Wrap( result );
}

CefRefPtr<CefV8Value> CefV8Value::CreateArray()
{
	cef_v8value_t *result = cef_v8value_create_array();
	return CefV8ValueCToCpp::Wrap( result );
}

CefRefPtr<CefV8Value> CefV8Value::CreateFunction( const CefString &name, CefRefPtr<CefV8Handler> handler )
{
	if ( name.empty() )
		return NULL;
	if ( !handler.get() )
		return NULL;
	cef_v8value_t *result = cef_v8value_create_function( name.GetStruct(), CefV8HandlerCppToC::Wrap( handler ) );
	return CefV8ValueCToCpp::Wrap( result );
}

bool CefV8ValueCToCpp::HasValue( const CefString &key )
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, has_value_bykey ) )
		return false;
	if ( key.empty() )
		return false;
	int result = GetStruct()->has_value_bykey( GetStruct(), key.GetStruct() );
	return result != 0;
}

bool CefV8ValueCToCpp::DeleteValue( const CefString &key )
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, delete_value_bykey ) )
		return false;
	if ( key.empty() )
		return false;
	int result = GetStruct()->delete_value_bykey( GetStruct(), key.GetStruct() );
	return result != 0;
}

bool CefV8ValueCToCpp::SetValue( const CefString &key, cef_v8_accesscontrol_t access, cef_v8_propertyattribute_t attribute )
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_value_byaccessor ) )
		return false;
	if ( key.empty() )
		return false;
	int result = GetStruct()->set_value_byaccessor( GetStruct(), key.GetStruct(), access, attribute );
	return result != 0;
}

int CefV8ValueCToCpp::GetArrayLength()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_array_length ) )
		return 0;
	return GetStruct()->get_array_length( GetStruct() );
}

bool CefV8ValueCToCpp::DeleteValue( int index )
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, delete_value_byindex ) )
		return false;
	if ( index < 0 )
		return false;
	int result = GetStruct()->delete_value_byindex( GetStruct(), index );
	return result != 0;
}

bool CefV8ValueCToCpp::HasValue( int index )
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, has_value_byindex ) )
		return false;
	if ( index < 0 )
		return false;
	int result = GetStruct()->has_value_byindex( GetStruct(), index );
	return result != 0;
}

double CefV8ValueCToCpp::GetDoubleValue()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_double_value ) )
		return 0;
	return GetStruct()->get_double_value( GetStruct() );
}

int CefV8ValueCToCpp::GetIntValue()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_int_value ) )
		return 0;
	return GetStruct()->get_int_value( GetStruct() );
}

bool CefV8ValueCToCpp::GetBoolValue()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_bool_value ) )
		return false;
	int result = GetStruct()->get_bool_value( GetStruct() );
	return result != 0;
}

bool CefV8ValueCToCpp::IsFunction()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_function ) )
		return false;
	int result = GetStruct()->is_function( GetStruct() );
	return result != 0;
}

bool CefV8ValueCToCpp::IsArray()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_array ) )
		return false;
	int result = GetStruct()->is_array( GetStruct() );
	return result != 0;
}

bool CefV8ValueCToCpp::IsObject()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_object ) )
		return false;
	int result = GetStruct()->is_object( GetStruct() );
	return result != 0;
}

bool CefV8ValueCToCpp::IsString()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_string ) )
		return false;
	int result = GetStruct()->is_string( GetStruct() );
	return result != 0;
}

bool CefV8ValueCToCpp::IsSame( CefRefPtr<CefV8Value> value )
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_same ) )
		return false;
	if ( !value.get() )
		return false;
	int result = GetStruct()->is_same( GetStruct(), CefV8ValueCToCpp::Unwrap( value ) );
	return result != 0;
}

bool CefV8ValueCToCpp::IsDate()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_date ) )
		return false;
	int result = GetStruct()->is_date( GetStruct() );
	return result != 0;
}

bool CefV8ValueCToCpp::IsDouble()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_double ) )
		return false;
	int result = GetStruct()->is_double( GetStruct() );
	return result != 0;
}

bool CefV8ValueCToCpp::IsInt()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_int ) )
		return false;
	int result = GetStruct()->is_int( GetStruct() );
	return result != 0;
}

CefTime CefV8ValueCToCpp::GetDateValue()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_date_value ) )
		return CefTime();
	return GetStruct()->get_date_value( GetStruct() );
}

bool CefV8ValueCToCpp::IsBool()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_bool ) )
		return false;
	int result = GetStruct()->is_bool( GetStruct() );
	return result != 0;
}

bool CefV8ValueCToCpp::IsNull()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_null ) )
		return false;
	int result = GetStruct()->is_null( GetStruct() );
	return result != 0;
}

CefRefPtr<CefV8Value> CefV8ValueCToCpp::GetValue( const CefString &key )
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_value_bykey ) )
		return NULL;
	if ( key.empty() )
		return NULL;

	struct _cef_v8value_t *result = GetStruct()->get_value_bykey( GetStruct(), key.GetStruct() );
	return CefV8ValueCToCpp::Wrap( result );
}

CefRefPtr<CefV8Value> CefV8ValueCToCpp::GetValue( int index )
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_value_byindex ) )
		return NULL;
	if ( index < 0 )
		return NULL;

	struct _cef_v8value_t *result = GetStruct()->get_value_byindex( GetStruct(), index );
	return CefV8ValueCToCpp::Wrap( result );
}

bool CefV8ValueCToCpp::SetValue( const CefString &key, CefRefPtr<CefV8Value> value, cef_v8_propertyattribute_t attribute )
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_value_bykey ) )
		return false;
	if ( key.empty() )
		return false;
	if ( !value.get() )
		return false;
	int result = GetStruct()->set_value_bykey( GetStruct(), key.GetStruct(), CefV8ValueCToCpp::Unwrap( value ), attribute );
	return result != 0;
}

bool CefV8ValueCToCpp::SetValue( int index, CefRefPtr<CefV8Value> value )
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, set_value_byindex ) )
		return false;
	if ( index < 0 )
		return false;
	if ( !value.get() )
		return false;
	int result = GetStruct()->set_value_byindex( GetStruct(), index, CefV8ValueCToCpp::Unwrap( value ) );
	return result != 0;
}

bool CefV8ValueCToCpp::GetKeys( std::vector<CefString> &keys )
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_keys ) )
		return false;

	cef_string_list_t list = cef_string_list_alloc();
	if ( list )
		transfer_string_list_contents( keys, list );

	int result = GetStruct()->get_keys( GetStruct(), list );

	if ( list )
	{
		keys.clear();
		transfer_string_list_contents( list, keys );
		cef_string_list_free( list );
	}
	return result != 0;
}

CefRefPtr<CefBase> CefV8ValueCToCpp::GetUserData()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_user_data ) )
		return NULL;
	cef_base_t *result = s->get_user_data( s );
	return CefBaseCppToC::Unwrap( result );
}

bool CefV8ValueCToCpp::IsUndefined()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, is_undefined ) )
		return false;
	int result = GetStruct()->is_undefined( GetStruct() );
	return result != 0;
}

CefString CefV8ValueCToCpp::GetFunctionName()
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, get_function_name ) )
		return CefString();

	cef_string_userfree_utf8_t result = GetStruct()->get_function_name( GetStruct() );
	CefString value;
	value.AttachToUserFree( result );
	return value;
}

bool CefV8ValueCToCpp::ExecuteFunction( CefRefPtr<CefV8Value> object, const CefV8ValueList &args, CefRefPtr<CefV8Value> &retVal, CefRefPtr<CefV8Exception> &exception, bool rethrow )
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, execute_function ) )
		return false;

	size_t count = args.size();
	cef_v8value_t **items = NULL;
	if ( count )
	{
		// The original bridge has no matching array delete here.
		items = new cef_v8value_t *[count];
		if ( items )
		{
			for ( size_t i = 0; i < count; ++i )
				items[i] = CefV8ValueCToCpp::Unwrap( args[i] );
		}
	}

	cef_v8value_t *retValPtr = NULL;
	if ( retVal.get() )
		retValPtr = CefV8ValueCToCpp::Unwrap( retVal );
	cef_v8value_t *retValOriginal = retValPtr;

	cef_v8exception_t *exceptionPtr = NULL;
	if ( exception.get() )
		exceptionPtr = CefV8ExceptionCToCpp::Unwrap( exception );
	cef_v8exception_t *exceptionOriginal = exceptionPtr;

	int result = GetStruct()->execute_function( GetStruct(), CefV8ValueCToCpp::Unwrap( object ), count, items, &retValPtr, &exceptionPtr, rethrow ? 1 : 0 );

	if ( retValPtr )
	{
		if ( retValPtr != retValOriginal )
			retVal = CefV8ValueCToCpp::Wrap( retValPtr );
	}
	else
	{
		retVal = NULL;
	}

	if ( exceptionPtr )
	{
		if ( exceptionPtr != exceptionOriginal )
			exception = CefV8ExceptionCToCpp::Wrap( exceptionPtr );
	}
	else
	{
		exception = NULL;
	}

	return result != 0;
}

bool CefV8ValueCToCpp::ExecuteFunctionWithContext( CefRefPtr<CefV8Context> context, CefRefPtr<CefV8Value> object, const CefV8ValueList &args, CefRefPtr<CefV8Value> &retVal, CefRefPtr<CefV8Exception> &exception, bool rethrow )
{
	cef_v8value_t *s = GetStruct();
	if ( CEF_MEMBER_MISSING( s, execute_function_with_context ) )
		return false;
	if ( !context.get() )
		return false;

	size_t count = args.size();
	cef_v8value_t **items = NULL;
	if ( count )
	{
		// The original bridge has no matching array delete here.
		items = new cef_v8value_t *[count];
		if ( items )
		{
			for ( size_t i = 0; i < count; ++i )
				items[i] = CefV8ValueCToCpp::Unwrap( args[i] );
		}
	}

	cef_v8value_t *retValPtr = NULL;
	if ( retVal.get() )
		retValPtr = CefV8ValueCToCpp::Unwrap( retVal );
	cef_v8value_t *retValOriginal = retValPtr;

	cef_v8exception_t *exceptionPtr = NULL;
	cef_v8exception_t *exceptionOriginal = NULL;
	if ( exception.get() )
	{
		exceptionPtr = CefV8ExceptionCToCpp::Unwrap( exception );
		exceptionOriginal = exceptionPtr;
	}

	int result = GetStruct()->execute_function_with_context( GetStruct(), CefV8ContextCToCpp::Unwrap( context ), CefV8ValueCToCpp::Unwrap( object ), count, items, &retValPtr, &exceptionPtr, rethrow ? 1 : 0 );

	if ( retValPtr )
	{
		if ( retValPtr != retValOriginal )
			retVal = CefV8ValueCToCpp::Wrap( retValPtr );
	}
	else
	{
		retVal = NULL;
	}

	if ( exceptionPtr )
	{
		if ( exceptionPtr != exceptionOriginal )
			exception = CefV8ExceptionCToCpp::Wrap( exceptionPtr );
	}
	else
	{
		exception = NULL;
	}

	return result != 0;
}
