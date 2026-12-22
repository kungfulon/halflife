#ifndef CEF_LIBCEF_DLL_CPPTOC_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_CPPTOC_H

#include "include/cef_base.h"
#include "include/capi/cef_base_capi.h"

template <class ClassName, class BaseName, class StructName>
class CefCppToC : public CefBase
{
public:
	CefCppToC( BaseName *object )
	{
		wrapper_.object = object;
		wrapper_.wrapper = this;
		memset( &wrapper_.structure, 0, sizeof( StructName ) );
		wrapper_.structure.base.size = sizeof( StructName );
		wrapper_.structure.base.add_ref = struct_add_ref;
		wrapper_.structure.base.release = struct_release;
		wrapper_.structure.base.get_refct = struct_get_refct;
	}

	virtual ~CefCppToC() {}

	virtual int AddRef()
	{
		GetClass()->AddRef();
		return refct_.AddRef();
	}

	virtual int Release()
	{
		GetClass()->Release();
		int retval = refct_.Release();
		if ( retval == 0 )
			delete this;
		return retval;
	}

	virtual int GetRefCt() { return refct_.GetRefCt(); }

	static StructName *Wrap( CefRefPtr<BaseName> object )
	{
		if ( !object.get() )
			return NULL;

		ClassName *wrapper = new ClassName( object.get() );
		wrapper->AddRef();
		return wrapper->GetStruct();
	}

	static CefRefPtr<BaseName> Unwrap( StructName *s )
	{
		if ( !s )
			return NULL;
		CefRefPtr<BaseName> object = Get( s );
		GetWrapper( s )->Release();
		return object;
	}

	static CefRefPtr<BaseName> Get( StructName *s )
	{
		return GetWrapper( s )->wrapper_.object;
	}

	StructName *GetStruct() { return &wrapper_.structure; }

private:
	BaseName *GetClass() const { return wrapper_.object; }

	struct Wrapper
	{
		StructName structure;
		CefCppToC *wrapper;
		BaseName *object;
	};

	static CefCppToC *GetWrapper( void *s )
	{
		return reinterpret_cast<Wrapper *>( s )->wrapper;
	}

	static int struct_add_ref( cef_base_t *self )
	{
		return self ? GetWrapper( self )->AddRef() : 0;
	}

	static int struct_release( cef_base_t *self )
	{
		return self ? GetWrapper( self )->Release() : 0;
	}

	static int struct_get_refct( cef_base_t *self )
	{
		return self ? GetWrapper( self )->GetRefCt() : 0;
	}

	CefRefCount refct_;
	Wrapper wrapper_;
};

#endif // CEF_LIBCEF_DLL_CPPTOC_CPPTOC_H
