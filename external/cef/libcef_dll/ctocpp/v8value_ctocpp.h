#ifndef CEF_LIBCEF_DLL_CTOCPP_V8VALUE_CTOCPP_H
#define CEF_LIBCEF_DLL_CTOCPP_V8VALUE_CTOCPP_H

#include "libcef_dll/ctocpp/ctocpp.h"
#include "include/cef_v8.h"
#include "include/capi/cef_v8value_capi.h"

class CefV8ValueCToCpp : public CefCToCpp<CefV8ValueCToCpp, CefV8Value, cef_v8value_t>
{
public:
	explicit CefV8ValueCToCpp( cef_v8value_t *s ) : CefCToCpp<CefV8ValueCToCpp, CefV8Value, cef_v8value_t>( s ) {}
	virtual ~CefV8ValueCToCpp() {}

	virtual bool IsUndefined();
	virtual bool IsNull();
	virtual bool IsBool();
	virtual bool IsInt();
	virtual bool IsDouble();
	virtual bool IsDate();
	virtual bool IsString();
	virtual bool IsObject();
	virtual bool IsArray();
	virtual bool IsFunction();
	virtual bool IsSame( CefRefPtr<CefV8Value> value );
	virtual bool GetBoolValue();
	virtual int GetIntValue();
	virtual double GetDoubleValue();
	virtual CefTime GetDateValue();
	virtual CefString GetStringValue();
	virtual bool HasValue( const CefString &key );
	virtual bool HasValue( int index );
	virtual bool DeleteValue( const CefString &key );
	virtual bool DeleteValue( int index );
	virtual CefRefPtr<CefV8Value> GetValue( const CefString &key );
	virtual CefRefPtr<CefV8Value> GetValue( int index );
	virtual bool SetValue( const CefString &key, CefRefPtr<CefV8Value> value, cef_v8_propertyattribute_t attribute );
	virtual bool SetValue( int index, CefRefPtr<CefV8Value> value );
	virtual bool SetValue( const CefString &key, cef_v8_accesscontrol_t access, cef_v8_propertyattribute_t attribute );
	virtual bool GetKeys( std::vector<CefString> &keys );
	virtual CefRefPtr<CefBase> GetUserData();
	virtual int GetArrayLength();
	virtual CefString GetFunctionName();
	virtual CefRefPtr<CefV8Handler> GetFunctionHandler();
	virtual bool ExecuteFunction( CefRefPtr<CefV8Value> object, const CefV8ValueList &args, CefRefPtr<CefV8Value> &retVal, CefRefPtr<CefV8Exception> &exception, bool rethrow );
	virtual bool ExecuteFunctionWithContext( CefRefPtr<CefV8Context> context, CefRefPtr<CefV8Value> object, const CefV8ValueList &args, CefRefPtr<CefV8Value> &retVal, CefRefPtr<CefV8Exception> &exception, bool rethrow );
};

#endif // CEF_LIBCEF_DLL_CTOCPP_V8VALUE_CTOCPP_H
