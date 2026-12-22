#ifndef VGUI_SECTIONEDLISTPANEL_TYPES_H
#define VGUI_SECTIONEDLISTPANEL_TYPES_H
#ifdef _WIN32
#pragma once
#endif

#include "UtlLinkedList.h"

namespace vgui2 { class CItemButton; }

template<>
class CUtlLinkedList<vgui2::CItemButton*, int>
{
protected:
	struct ListElem_t
	{
	public:
		vgui2::CItemButton * m_Element;
		int m_Previous;
		int m_Next;
	};
	CUtlMemory<CUtlLinkedList<vgui2::CItemButton*, int>::ListElem_t> m_Memory;
	int m_Head;
	int m_Tail;
	int m_FirstFree;
	int m_ElementCount;
	int m_TotalElements;
	ListElem_t * m_pElements;
public:
	CUtlLinkedList( int arg1, int arg2 );
	CUtlLinkedList( void * arg1, int arg2 );
	~CUtlLinkedList(  );
	vgui2::CItemButton * & Element( int arg1 );
	vgui2::CItemButton * const & Element( int arg1 ) const;
	vgui2::CItemButton * & operator[]( int arg1 );
	vgui2::CItemButton * const & operator[]( int arg1 ) const;
	void EnsureCapacity( int arg1 );
	void Purge(  );
	void PurgeAndDeleteElements(  );
	int InsertBefore( int arg1 );
	int InsertAfter( int arg1 );
	int AddToHead(  );
	int AddToTail(  );
	int InsertBefore( int arg1, vgui2::CItemButton * const & arg2 );
	int InsertAfter( int arg1, vgui2::CItemButton * const & arg2 );
	int AddToHead( vgui2::CItemButton * const & arg1 );
	int AddToTail( vgui2::CItemButton * const & arg1 );
	int Find( vgui2::CItemButton * const & arg1 );
	void FindAndRemove( vgui2::CItemButton * const & arg1 );
	void Remove( int arg1 );
	void RemoveAll(  );
	int Alloc( bool arg1 );
	void Free( int arg1 );
	void LinkBefore( int arg1, int arg2 );
	void LinkAfter( int arg1, int arg2 );
	void Unlink( int arg1 );
	void LinkToHead( int arg1 );
	void LinkToTail( int arg1 );
	static int InvalidIndex(  );
	static size_t ElementSize(  );
	int Count(  ) const;
	int MaxElementIndex(  ) const;
	int Head(  ) const;
	int Tail(  ) const;
	int Previous( int arg1 ) const;
	int Next( int arg1 ) const;
	bool IsValidIndex( int arg1 ) const;
	bool IsInList( int arg1 ) const;
protected:
	void ConstructList(  );
	ListElem_t & InternalElement( int arg1 );
	const ListElem_t & InternalElement( int arg1 ) const;
	void ResetDbgInfo(  );
	CUtlLinkedList( const CUtlLinkedList<vgui2::CItemButton*, int> & arg1 );
};

inline CUtlLinkedList<vgui2::CItemButton*, int>::CUtlLinkedList( int growSize, int initSize )
	: m_Memory( growSize, initSize )
{
	ConstructList();
}
inline CUtlLinkedList<vgui2::CItemButton*, int>::~CUtlLinkedList() { RemoveAll(); }
inline void CUtlLinkedList<vgui2::CItemButton*, int>::ConstructList()
{
	m_Head = m_Tail = m_FirstFree = InvalidIndex();
	m_ElementCount = m_TotalElements = 0;
	ResetDbgInfo();
}
inline void CUtlLinkedList<vgui2::CItemButton*, int>::ResetDbgInfo() { m_pElements = m_Memory.Base(); }
inline CUtlLinkedList<vgui2::CItemButton*, int>::ListElem_t &CUtlLinkedList<vgui2::CItemButton*, int>::InternalElement( int i ) { return m_Memory[i]; }
inline const CUtlLinkedList<vgui2::CItemButton*, int>::ListElem_t &CUtlLinkedList<vgui2::CItemButton*, int>::InternalElement( int i ) const { return m_Memory[i]; }
inline vgui2::CItemButton *&CUtlLinkedList<vgui2::CItemButton*, int>::Element( int i ) { return m_Memory[i].m_Element; }
inline vgui2::CItemButton *const &CUtlLinkedList<vgui2::CItemButton*, int>::Element( int i ) const { return m_Memory[i].m_Element; }
inline vgui2::CItemButton *&CUtlLinkedList<vgui2::CItemButton*, int>::operator[]( int i ) { return m_Memory[i].m_Element; }
inline vgui2::CItemButton *const &CUtlLinkedList<vgui2::CItemButton*, int>::operator[]( int i ) const { return m_Memory[i].m_Element; }
inline int CUtlLinkedList<vgui2::CItemButton*, int>::InvalidIndex() { return -1; }
inline size_t CUtlLinkedList<vgui2::CItemButton*, int>::ElementSize() { return sizeof( vgui2::CItemButton * ); }
inline int CUtlLinkedList<vgui2::CItemButton*, int>::Count() const { return m_ElementCount; }
inline int CUtlLinkedList<vgui2::CItemButton*, int>::MaxElementIndex() const { return m_Memory.NumAllocated(); }
inline int CUtlLinkedList<vgui2::CItemButton*, int>::Head() const { return m_Head; }
inline int CUtlLinkedList<vgui2::CItemButton*, int>::Tail() const { return m_Tail; }
inline int CUtlLinkedList<vgui2::CItemButton*, int>::Previous( int i ) const { return m_Memory[i].m_Previous; }
inline int CUtlLinkedList<vgui2::CItemButton*, int>::Next( int i ) const { return m_Memory[i].m_Next; }
inline bool CUtlLinkedList<vgui2::CItemButton*, int>::IsValidIndex( int i ) const
{
	return i >= 0 && i < m_TotalElements && ( m_Memory[i].m_Previous != i || m_Memory[i].m_Next == i );
}
inline bool CUtlLinkedList<vgui2::CItemButton*, int>::IsInList( int i ) const
{
	return IsValidIndex( i ) && m_Memory[i].m_Previous != i;
}
inline void CUtlLinkedList<vgui2::CItemButton*, int>::RemoveAll()
{
	if ( !m_TotalElements ) return;
	int next = InvalidIndex();
	for ( int i = m_TotalElements - 1; i >= 0; --i )
	{
		m_Memory[i].m_Next = next;
		m_Memory[i].m_Previous = i;
		next = i;
	}
	m_Head = m_Tail = InvalidIndex();
	m_FirstFree = 0;
	m_ElementCount = 0;
}
inline int CUtlLinkedList<vgui2::CItemButton*, int>::Alloc( bool multilist )
{
	int elem;
	if ( m_FirstFree == InvalidIndex() )
	{
		if ( m_TotalElements == m_Memory.NumAllocated() ) m_Memory.Grow();
		elem = m_TotalElements++;
	}
	else
	{
		elem = m_FirstFree;
		m_FirstFree = m_Memory[elem].m_Next;
	}
	if ( !multilist )
	{
		m_Memory[elem].m_Previous = elem;
		m_Memory[elem].m_Next = elem;
	}
	ResetDbgInfo();
	return elem;
}
inline void CUtlLinkedList<vgui2::CItemButton*, int>::Unlink( int elem )
{
	if ( !IsInList( elem ) ) return;
	ListElem_t &node = m_Memory[elem];
	if ( node.m_Previous != InvalidIndex() ) m_Memory[node.m_Previous].m_Next = node.m_Next;
	else m_Head = node.m_Next;
	if ( node.m_Next != InvalidIndex() ) m_Memory[node.m_Next].m_Previous = node.m_Previous;
	else m_Tail = node.m_Previous;
	node.m_Previous = node.m_Next = elem;
	--m_ElementCount;
}
inline void CUtlLinkedList<vgui2::CItemButton*, int>::LinkBefore( int before, int elem )
{
	Unlink( elem );
	ListElem_t &node = m_Memory[elem];
	node.m_Next = before;
	node.m_Previous = before == InvalidIndex() ? m_Tail : m_Memory[before].m_Previous;
	if ( node.m_Previous == InvalidIndex() ) m_Head = elem;
	else m_Memory[node.m_Previous].m_Next = elem;
	if ( before == InvalidIndex() ) m_Tail = elem;
	else m_Memory[before].m_Previous = elem;
	++m_ElementCount;
}
inline int CUtlLinkedList<vgui2::CItemButton*, int>::InsertBefore( int before, vgui2::CItemButton *const &src )
{
	int elem = Alloc( false );
	LinkBefore( before, elem );
	m_Memory[elem].m_Element = src;
	return elem;
}
inline int CUtlLinkedList<vgui2::CItemButton*, int>::AddToTail( vgui2::CItemButton *const &src )
{
	return InsertBefore( InvalidIndex(), src );
}


inline int CUtlLinkedList<vgui2::CItemButton*, int>::InsertBefore( int before )
{
	int elem = Alloc( false );
	LinkBefore( before, elem );
	return elem;
}
inline int CUtlLinkedList<vgui2::CItemButton*, int>::AddToTail() { return InsertBefore( InvalidIndex() ); }
inline void CUtlLinkedList<vgui2::CItemButton*, int>::Free( int elem )
{
	Unlink( elem );
	m_Memory[elem].m_Previous = elem;
	m_Memory[elem].m_Next = m_FirstFree;
	m_FirstFree = elem;
}
inline void CUtlLinkedList<vgui2::CItemButton*, int>::Remove( int elem ) { Free( elem ); }

#endif // VGUI_SECTIONEDLISTPANEL_TYPES_H
