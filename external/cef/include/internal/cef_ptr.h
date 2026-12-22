#ifndef CEF_INCLUDE_INTERNAL_CEF_PTR_H
#define CEF_INCLUDE_INTERNAL_CEF_PTR_H

#include <stddef.h>

template <class T>
class CefRefPtr
{
public:
	CefRefPtr() : ptr_( NULL ) {}
	CefRefPtr( T *p ) : ptr_( p )
	{
		if ( ptr_ )
			ptr_->AddRef();
	}
	CefRefPtr( const CefRefPtr<T> &r ) : ptr_( r.ptr_ )
	{
		if ( ptr_ )
			ptr_->AddRef();
	}
	~CefRefPtr()
	{
		if ( ptr_ )
			ptr_->Release();
	}

	T *get() const { return ptr_; }
	operator T *() const { return ptr_; }
	T *operator->() const { return ptr_; }

	CefRefPtr<T> &operator=( T *p )
	{
		if ( p )
			p->AddRef();
		if ( ptr_ )
			ptr_->Release();
		ptr_ = p;
		return *this;
	}

	CefRefPtr<T> &operator=( const CefRefPtr<T> &r )
	{
		return *this = r.ptr_;
	}

	void swap( T **p )
	{
		T *temp = ptr_;
		ptr_ = *p;
		*p = temp;
	}
	void swap( CefRefPtr<T> &r ) { swap( &r.ptr_ ); }

private:
	T *ptr_;
};

#endif // CEF_INCLUDE_INTERNAL_CEF_PTR_H
