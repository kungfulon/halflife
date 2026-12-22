#ifndef VGUI_PHANDLE_H
#define VGUI_PHANDLE_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui/VGUI.h"
#include <stddef.h>

namespace vgui2
{
	class Panel;

	class PHandle
	{
	public:
		PHandle() : m_iPanelID( (HPanel)-1 ) {}
		Panel *Get();
		Panel *Set( Panel *panel );
		operator Panel *() { return Get(); }
		Panel *operator->() { return Get(); }
		Panel *operator=( Panel *pPanel ) { return Set( pPanel ); }
		bool operator==( Panel *panel ) { return Get() == panel; }
		operator bool() { return Get() != NULL; }

	private:
		HPanel m_iPanelID;
	};
	class VPanelHandle
	{
	public:
		VPanelHandle() : m_iPanelID( (HPanel)-1 ) {}
		VPANEL Get();
		VPANEL Set( VPANEL panel );
		operator VPANEL() { return Get(); }
		VPANEL operator=( VPANEL pPanel ) { return Set( pPanel ); }
		bool operator==( VPANEL panel ) { return Get() == panel; }
		operator bool() { return Get() != 0; }

	private:
		HPanel m_iPanelID;
	};
	template< class T >
	class DHANDLE : public PHandle
	{
	public:
		T * Get(  );
		T * Set( T * arg1 );
		operator T*(  );
		T * operator->(  );
		T * operator=( T * arg1 );
		bool operator==( Panel * arg1 );
		operator bool(  );
	};

template<class T> inline T *DHANDLE<T>::Get() { return (T *)PHandle::Get(); }
template<class T> inline T *DHANDLE<T>::Set( T *panel ) { return (T *)PHandle::Set( panel ); }
}


namespace vgui2
{
template<class T> inline DHANDLE<T>::operator T *() { return (T *)PHandle::Get(); }
template<class T> inline T *DHANDLE<T>::operator->() { return (T *)PHandle::Get(); }
template<class T> inline T *DHANDLE<T>::operator=( T *panel ) { return (T *)PHandle::Set( panel ); }
template<class T> inline bool DHANDLE<T>::operator==( Panel *panel ) { return PHandle::Get() == panel; }
template<class T> inline DHANDLE<T>::operator bool() { return PHandle::Get() != NULL; }
}

#endif // VGUI_PHANDLE_H
