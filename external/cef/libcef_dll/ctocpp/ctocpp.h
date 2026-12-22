#ifndef CEF_LIBCEF_DLL_CTOCPP_CTOCPP_H
#define CEF_LIBCEF_DLL_CTOCPP_CTOCPP_H

#include "include/cef_base.h"
#include "include/capi/cef_base_capi.h"

#define CEF_MEMBER_MISSING( s, field ) \
	( (s)->base.size < (size_t)( (const char *)&(s)->field - (const char *)(s) ) + sizeof( (s)->field ) || !(s)->field )

template <class ClassName, class BaseName, class StructName>
class CefCToCpp : public BaseName
{
public:
	explicit CefCToCpp( StructName *s ) : struct_( s ) {}
	virtual ~CefCToCpp() {}

	virtual int AddRef()
	{
		UnderlyingAddRef();
		return refct_.AddRef();
	}

	virtual int Release()
	{
		UnderlyingRelease();
		int retval = refct_.Release();
		if ( retval == 0 )
			delete this;
		return retval;
	}

	virtual int GetRefCt() { return refct_.GetRefCt(); }

	static CefRefPtr<BaseName> Wrap( StructName *s )
	{
		if ( !s )
			return NULL;
		ClassName *instance = new ClassName( s );
		CefRefPtr<BaseName> wrapper = instance;
		instance->UnderlyingRelease();
		return wrapper;
	}

	static StructName *Unwrap( CefRefPtr<BaseName> object )
	{
		if ( !object.get() )
			return NULL;
		ClassName *wrapper = static_cast<ClassName *>( object.get() );
		wrapper->UnderlyingAddRef();
		return wrapper->GetStruct();
	}

	StructName *GetStruct() { return struct_; }

	void UnderlyingAddRef()
	{
		if ( struct_->base.add_ref )
			struct_->base.add_ref( &struct_->base );
	}
	void UnderlyingRelease()
	{
		if ( struct_->base.release )
			struct_->base.release( &struct_->base );
	}

private:
	CefRefCount refct_;
	StructName *struct_;
};

#endif // CEF_LIBCEF_DLL_CTOCPP_CTOCPP_H
