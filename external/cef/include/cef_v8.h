#ifndef CEF_INCLUDE_CEF_V8_H
#define CEF_INCLUDE_CEF_V8_H

#include "include/cef_base.h"

typedef std::vector<CefRefPtr<CefV8Value> > CefV8ValueList;

class CefV8Context : public virtual CefBase
{
public:
	static CefRefPtr<CefV8Context> GetCurrentContext();
	static CefRefPtr<CefV8Context> GetEnteredContext();
	static bool InContext();
	virtual CefRefPtr<CefBrowser> GetBrowser() = 0;
	virtual CefRefPtr<CefFrame> GetFrame() = 0;
	virtual CefRefPtr<CefV8Value> GetGlobal() = 0;
	virtual bool Enter() = 0;
	virtual bool Exit() = 0;
	virtual bool IsSame( CefRefPtr<CefV8Context> ) = 0;
};

class CefV8Handler : public virtual CefBase
{
public:
	virtual bool Execute( const CefString &, CefRefPtr<CefV8Value>, const CefV8ValueList &, CefRefPtr<CefV8Value> &, CefString & ) = 0;
};

class CefV8Accessor : public virtual CefBase
{
public:
	virtual bool Get( const CefString &, CefRefPtr<CefV8Value>, CefRefPtr<CefV8Value> &, CefString & ) = 0;
	virtual bool Set( const CefString &, CefRefPtr<CefV8Value>, CefRefPtr<CefV8Value>, CefString & ) = 0;
};

class CefV8Exception : public virtual CefBase
{
public:
	virtual CefString GetMessage() = 0;
	virtual CefString GetSourceLine() = 0;
	virtual CefString GetScriptResourceName() = 0;
	virtual int GetLineNumber() = 0;
	virtual int GetStartPosition() = 0;
	virtual int GetEndPosition() = 0;
	virtual int GetStartColumn() = 0;
	virtual int GetEndColumn() = 0;
};

class CefV8Value : public virtual CefBase
{
public:
	static CefRefPtr<CefV8Value> CreateUndefined();
	static CefRefPtr<CefV8Value> CreateNull();
	static CefRefPtr<CefV8Value> CreateBool( bool value );
	static CefRefPtr<CefV8Value> CreateInt( int value );
	static CefRefPtr<CefV8Value> CreateDouble( double value );
	static CefRefPtr<CefV8Value> CreateDate( const CefTime &date );
	static CefRefPtr<CefV8Value> CreateString( const CefString &value );
	static CefRefPtr<CefV8Value> CreateObject( CefRefPtr<CefBase> userData, CefRefPtr<CefV8Accessor> accessor );
	static CefRefPtr<CefV8Value> CreateArray();
	static CefRefPtr<CefV8Value> CreateFunction( const CefString &name, CefRefPtr<CefV8Handler> handler );
	virtual bool IsUndefined() = 0;
	virtual bool IsNull() = 0;
	virtual bool IsBool() = 0;
	virtual bool IsInt() = 0;
	virtual bool IsDouble() = 0;
	virtual bool IsDate() = 0;
	virtual bool IsString() = 0;
	virtual bool IsObject() = 0;
	virtual bool IsArray() = 0;
	virtual bool IsFunction() = 0;
	virtual bool IsSame( CefRefPtr<CefV8Value> ) = 0;
	virtual bool GetBoolValue() = 0;
	virtual int GetIntValue() = 0;
	virtual double GetDoubleValue() = 0;
	virtual CefTime GetDateValue() = 0;
	virtual CefString GetStringValue() = 0;
	virtual bool HasValue( const CefString & ) = 0;
	virtual bool HasValue( int ) = 0;
	virtual bool DeleteValue( const CefString & ) = 0;
	virtual bool DeleteValue( int ) = 0;
	virtual CefRefPtr<CefV8Value> GetValue( const CefString & ) = 0;
	virtual CefRefPtr<CefV8Value> GetValue( int ) = 0;
	virtual bool SetValue( const CefString &, CefRefPtr<CefV8Value>, cef_v8_propertyattribute_t ) = 0;
	virtual bool SetValue( int, CefRefPtr<CefV8Value> ) = 0;
	virtual bool SetValue( const CefString &, cef_v8_accesscontrol_t, cef_v8_propertyattribute_t ) = 0;
	virtual bool GetKeys( std::vector<CefString> & ) = 0;
	virtual CefRefPtr<CefBase> GetUserData() = 0;
	virtual int GetArrayLength() = 0;
	virtual CefString GetFunctionName() = 0;
	virtual CefRefPtr<CefV8Handler> GetFunctionHandler() = 0;
	virtual bool ExecuteFunction( CefRefPtr<CefV8Value>, const CefV8ValueList &, CefRefPtr<CefV8Value> &, CefRefPtr<CefV8Exception> &, bool ) = 0;
	virtual bool ExecuteFunctionWithContext( CefRefPtr<CefV8Context>, CefRefPtr<CefV8Value>, const CefV8ValueList &, CefRefPtr<CefV8Value> &, CefRefPtr<CefV8Exception> &, bool ) = 0;
};

bool CefRegisterExtension( const CefString &extensionName, const CefString &javascriptCode, CefRefPtr<CefV8Handler> handler );

#endif // CEF_INCLUDE_CEF_V8_H
