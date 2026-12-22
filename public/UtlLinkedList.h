#ifndef UTLLINKEDLIST_H
#define UTLLINKEDLIST_H
#ifdef _WIN32
#pragma once
#endif

#include "UtlMemory.h"

namespace vgui2 { class MenuItem; }

template< class T, class I = unsigned short >
class CUtlLinkedList;

template<class T, class I>
class CUtlLinkedList
{
protected:
	struct ListElem_t
	{
	public:
		T  m_Element;
		int m_Previous;
		int m_Next;
	};
	CUtlMemory<typename CUtlLinkedList<T, I>::ListElem_t> m_Memory;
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
	T  & Element( int arg1 );
	T  const & Element( int arg1 ) const;
	T  & operator[]( int arg1 );
	T  const & operator[]( int arg1 ) const;
	void EnsureCapacity( int arg1 );
	void Purge(  );
	void PurgeAndDeleteElements(  );
	int InsertBefore( int arg1 );
	int InsertAfter( int arg1 );
	int AddToHead(  );
	int AddToTail(  );
	int InsertBefore( int arg1, T  const & arg2 );
	int InsertAfter( int arg1, T  const & arg2 );
	int AddToHead( T  const & arg1 );
	int AddToTail( T  const & arg1 );
	int Find( T  const & arg1 );
	void FindAndRemove( T  const & arg1 );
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
	CUtlLinkedList( const CUtlLinkedList<T, I> & arg1 );
};

template<class T, class I>
CUtlLinkedList<T, I>::CUtlLinkedList( int growSize, int initSize )
	: m_Memory( growSize, initSize )
{
	ConstructList();
	ResetDbgInfo();
}
template<class T, class I>
CUtlLinkedList<T, I>::~CUtlLinkedList() { RemoveAll(); }
template<class T, class I>
void CUtlLinkedList<T, I>::ConstructList()
{
	m_Head = InvalidIndex();
	m_Tail = InvalidIndex();
	m_FirstFree = InvalidIndex();
	m_ElementCount = m_TotalElements = 0;
}
template<class T, class I>
inline void CUtlLinkedList<T, I>::ResetDbgInfo() { m_pElements = m_Memory.Base(); }
template<class T, class I>
inline typename CUtlLinkedList<T, I>::ListElem_t &CUtlLinkedList<T, I>::InternalElement( int i ) { return m_Memory[i]; }
template<class T, class I>
inline const typename CUtlLinkedList<T, I>::ListElem_t &CUtlLinkedList<T, I>::InternalElement( int i ) const { return m_Memory[i]; }
template<class T, class I>
inline T &CUtlLinkedList<T, I>::Element( int i ) { return m_Memory[i].m_Element; }
template<class T, class I>
inline T const &CUtlLinkedList<T, I>::Element( int i ) const { return m_Memory[i].m_Element; }
template<class T, class I>
inline T &CUtlLinkedList<T, I>::operator[]( int i ) { return m_Memory[i].m_Element; }
template<class T, class I>
inline T const &CUtlLinkedList<T, I>::operator[]( int i ) const { return m_Memory[i].m_Element; }
template<class T, class I>
inline int CUtlLinkedList<T, I>::InvalidIndex() { return -1; }
template<class T, class I>
inline size_t CUtlLinkedList<T, I>::ElementSize() { return sizeof( T  ); }
template<class T, class I>
inline int CUtlLinkedList<T, I>::Count() const { return m_ElementCount; }
template<class T, class I>
inline int CUtlLinkedList<T, I>::MaxElementIndex() const { return m_Memory.NumAllocated(); }
template<class T, class I>
inline int CUtlLinkedList<T, I>::Head() const { return m_Head; }
template<class T, class I>
inline int CUtlLinkedList<T, I>::Tail() const { return m_Tail; }
template<class T, class I>
inline int CUtlLinkedList<T, I>::Previous( int i ) const { return InternalElement( i ).m_Previous; }
template<class T, class I>
inline int CUtlLinkedList<T, I>::Next( int i ) const { return InternalElement( i ).m_Next; }
template<class T, class I>
inline bool CUtlLinkedList<T, I>::IsValidIndex( int i ) const
{
	return i < m_TotalElements && i >= 0 && ( m_Memory[i].m_Previous != i || m_Memory[i].m_Next == i );
}
template<class T, class I>
inline bool CUtlLinkedList<T, I>::IsInList( int i ) const
{
	return i < m_TotalElements && i >= 0 && Previous( i ) != i;
}
template<class T, class I>
void CUtlLinkedList<T, I>::RemoveAll()
{
	if ( !m_TotalElements ) return;
	int prev = InvalidIndex();
	for ( int i = m_TotalElements; --i >= 0; )
	{
		if ( !__has_trivial_destructor( T ) && IsValidIndex( i ) )
			Destruct( &Element( i ) );
		m_Memory[i].m_Next = prev;
		m_Memory[i].m_Previous = i;
		prev = i;
	}
	m_Head = m_Tail = InvalidIndex();
	m_FirstFree = 0;
	m_ElementCount = 0;
}
template<class T, class I>
int CUtlLinkedList<T, I>::Alloc( bool multilist )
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
		m_FirstFree = InternalElement( elem ).m_Next;
	}
	if ( !multilist )
	{
		InternalElement( elem ).m_Next = InternalElement( elem ).m_Previous = elem;
	}
	Construct( &Element( elem ) );
	ResetDbgInfo();
	return elem;
}
template<class T, class I>
void CUtlLinkedList<T, I>::Unlink( int elem )
{
	if ( IsInList( elem ) )
	{
		ListElem_t &oldElem = InternalElement( elem );
		if ( oldElem.m_Previous != InvalidIndex() )
			InternalElement( oldElem.m_Previous ).m_Next = oldElem.m_Next;
		else
			m_Head = oldElem.m_Next;
		if ( oldElem.m_Next != InvalidIndex() )
			InternalElement( oldElem.m_Next ).m_Previous = oldElem.m_Previous;
		else
			m_Tail = oldElem.m_Previous;
		oldElem.m_Previous = oldElem.m_Next = elem;
		--m_ElementCount;
	}
}
template<class T, class I>
void CUtlLinkedList<T, I>::LinkBefore( int before, int elem )
{
	Unlink( elem );
	ListElem_t &newElem = InternalElement( elem );
	newElem.m_Next = before;
	if ( before == InvalidIndex() )
	{
		newElem.m_Previous = m_Tail;
		m_Tail = elem;
	}
	else
	{
		ListElem_t &beforeElem = InternalElement( before );
		newElem.m_Previous = beforeElem.m_Previous;
		beforeElem.m_Previous = elem;
	}
	if ( newElem.m_Previous == InvalidIndex() )
		m_Head = elem;
	else
		InternalElement( newElem.m_Previous ).m_Next = elem;
	++m_ElementCount;
}
template<class T, class I>
int CUtlLinkedList<T, I>::InsertBefore( int before, T const &src )
{
	int newNode = Alloc( false );
	LinkBefore( before, newNode );
	CopyConstruct( &Element( newNode ), src );
	return newNode;
}
template<class T, class I>
inline int CUtlLinkedList<T, I>::AddToTail( T const &src )
{
	return InsertBefore( InvalidIndex(), src );
}


template<class T, class I>
int CUtlLinkedList<T, I>::InsertBefore( int before )
{
	int newNode = Alloc( false );
	LinkBefore( before, newNode );
	Construct( &Element( newNode ) );
	return newNode;
}
template<class T, class I>
inline int CUtlLinkedList<T, I>::AddToTail() { return InsertBefore( InvalidIndex() ); }
template<class T, class I>
void CUtlLinkedList<T, I>::Free( int elem )
{
	Destruct( &Element( elem ) );
	if ( IsInList( elem ) ) Unlink( elem );
	m_Memory[elem].m_Next = m_FirstFree;
	m_FirstFree = elem;
}
template<class T, class I>
void CUtlLinkedList<T, I>::Remove( int elem ) { Free( elem ); }

#endif // UTLLINKEDLIST_H
