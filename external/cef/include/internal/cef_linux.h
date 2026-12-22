#ifndef CEF_INCLUDE_INTERNAL_CEF_LINUX_H
#define CEF_INCLUDE_INTERNAL_CEF_LINUX_H

#include "include/internal/cef_types_wrappers.h"
#include <pthread.h>

class CefCriticalSection
{
public:
	CefCriticalSection()
	{
		pthread_mutexattr_init( &attr_ );
		pthread_mutexattr_settype( &attr_, PTHREAD_MUTEX_RECURSIVE );
		pthread_mutex_init( &lock_, &attr_ );
	}
	virtual ~CefCriticalSection()
	{
		pthread_mutex_destroy( &lock_ );
		pthread_mutexattr_destroy( &attr_ );
	}
	void Lock() { pthread_mutex_lock( &lock_ ); }
	void Unlock() { pthread_mutex_unlock( &lock_ ); }

private:
	pthread_mutex_t lock_;
	pthread_mutexattr_t attr_;
};

class CefWindowInfoTraits
{
public:
	typedef cef_window_info_t struct_type;
	static void init( struct_type *s ) {}
	static void clear( struct_type *s )
	{
	}
	static void set( const struct_type *src, struct_type *dst, bool copy )
	{
		dst->m_ParentWidget = src->m_ParentWidget;
		dst->m_Widget = src->m_Widget;
		dst->m_x = src->m_x;
		dst->m_y = src->m_y;
		dst->m_nWidth = src->m_nWidth;
		dst->m_nHeight = src->m_nHeight;
		dst->m_bWindowRenderingDisabled = src->m_bWindowRenderingDisabled;
		dst->m_bPopupWindow = src->m_bPopupWindow;
	}
};

class CefWindowInfo : public CefStructBase<CefWindowInfoTraits>
{
public:
	CefWindowInfo() {}
	CefWindowInfo( const cef_window_info_t &s ) : CefStructBase<CefWindowInfoTraits>( s ) {}
	CefWindowInfo( const CefWindowInfo &s ) : CefStructBase<CefWindowInfoTraits>( s ) {}
	void SetAsChild( GtkWidget *parent ) { m_ParentWidget = parent; }
	void SetAsOffScreen( GtkWidget *parent )
	{
		m_ParentWidget = parent;
		m_bWindowRenderingDisabled = true;
	}
};

#endif // CEF_INCLUDE_INTERNAL_CEF_LINUX_H
