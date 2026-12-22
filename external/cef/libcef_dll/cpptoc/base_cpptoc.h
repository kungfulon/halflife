#ifndef CEF_LIBCEF_DLL_CPPTOC_BASE_CPPTOC_H
#define CEF_LIBCEF_DLL_CPPTOC_BASE_CPPTOC_H

#include "include/cef_base.h"
#include "include/capi/cef_base_capi.h"

class CefBaseCppToC : public CefBase
{
public:
	CefBaseCppToC( CefBase *object )
	{
		wrapper_.object = object;
		wrapper_.wrapper = this;
		memset( &wrapper_.structure, 0, sizeof( cef_base_t ) );
		wrapper_.structure.size = sizeof( cef_base_t );
		wrapper_.structure.add_ref = struct_add_ref;
		wrapper_.structure.release = struct_release;
		wrapper_.structure.get_refct = struct_get_refct;
	}

	virtual ~CefBaseCppToC() {}

	virtual int AddRef()
	{
		wrapper_.object->AddRef();
		return refct_.AddRef();
	}

	virtual inline int Release();

	virtual int GetRefCt() { return refct_.GetRefCt(); }

	static cef_base_t *Wrap( CefRefPtr<CefBase> object )
	{
		if ( !object.get() )
			return NULL;

		CefBaseCppToC *wrapper = new CefBaseCppToC( object.get() );
		wrapper->AddRef();
		return wrapper->GetStruct();
	}

	static CefRefPtr<CefBase> Unwrap( cef_base_t *s )
	{
		if ( !s )
			return NULL;
		CefRefPtr<CefBase> object = Get( s );
		GetWrapper( s )->Release();
		return object;
	}

	static CefRefPtr<CefBase> Get( cef_base_t *s )
	{
		return GetWrapper( s )->wrapper_.object;
	}

	cef_base_t *GetStruct() { return &wrapper_.structure; }

private:
	template <typename T> static void ReleaseObject( T *p ) { p->Release(); }

	struct Wrapper
	{
		cef_base_t structure;
		CefBaseCppToC *wrapper;
		CefBase *object;
	};

	static CefBaseCppToC *GetWrapper( void *s )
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

#endif // CEF_LIBCEF_DLL_CPPTOC_BASE_CPPTOC_H
