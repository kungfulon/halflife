#ifndef TIER1_UTLLINKEDLIST_H
#define TIER1_UTLLINKEDLIST_H
#ifdef _WIN32
#pragma once
#endif

#include "utlmemory.h"
#include "tier0/dbg.h"
#include <typeinfo>
template <class T, class I = int> class CUtlLinkedList;

template <class T, class I> class CUtlLinkedList
{
protected:
	struct ListElem_t
	{
	public:
		T m_Element;
		I m_Previous;
		I m_Next;

	private:
		ListElem_t( const ListElem_t & );
	};
	CUtlMemory<ListElem_t> m_Memory;
	I m_Head;
	I m_Tail;
	I m_FirstFree;
	I m_ElementCount;
	I m_TotalElements;
	ListElem_t *m_pElements;

public:
	CUtlLinkedList( int growSize = 0, int initSize = 0 );
	CUtlLinkedList( void *arg1, int arg2 );
	~CUtlLinkedList();
	T &Element( I arg1 );
	T const &Element( I arg1 ) const;
	T &operator[]( I arg1 );
	T const &operator[]( I arg1 ) const;
	void EnsureCapacity( int arg1 );
	void Purge();
	void PurgeAndDeleteElements();
	I InsertBefore( I arg1 );
	I InsertAfter( I arg1 );
	I AddToHead();
	I AddToTail();
	I InsertBefore( I arg1, T const &arg2 );
	I InsertAfter( I arg1, T const &arg2 );
	I AddToHead( T const &arg1 );
	I AddToTail( T const &arg1 );
	I Find( T const &arg1 ) const;
	bool FindAndRemove( T const &arg1 );
	void Remove( I arg1 );
	void RemoveAll();
	I Alloc( bool arg1 );
	void Free( I arg1 );
	void LinkBefore( I arg1, I arg2 );
	void LinkAfter( I arg1, I arg2 );
	void Unlink( I arg1 );
	void LinkToHead( I arg1 );
	void LinkToTail( I arg1 );
	static I InvalidIndex();
	static size_t ElementSize();
	int Count() const;
	I MaxElementIndex() const;
	I Head() const;
	I Tail() const;
	I Previous( I arg1 ) const;
	I Next( I arg1 ) const;
	bool IsValidIndex( I arg1 ) const;
	bool IsInList( I arg1 ) const;

protected:
	I AllocInternal( bool multilist );
	void ConstructList();
	ListElem_t &InternalElement( I arg1 );
	const ListElem_t &InternalElement( I arg1 ) const;
	void ResetDbgInfo();
	CUtlLinkedList( const CUtlLinkedList<T, I> &arg1 );
};

template <class T, class I>
CUtlLinkedList<T, I>::CUtlLinkedList( int growSize, int initSize ) : m_Memory( growSize, initSize )
{
	ConstructList();
	ResetDbgInfo();
}
template <class T, class I> CUtlLinkedList<T, I>::~CUtlLinkedList()
{
	RemoveAll();
}
template <class T, class I> void CUtlLinkedList<T, I>::ConstructList()
{
	m_Head = InvalidIndex();
	m_Tail = InvalidIndex();
	m_FirstFree = InvalidIndex();
	m_ElementCount = m_TotalElements = 0;
}
template <class T, class I> inline void CUtlLinkedList<T, I>::ResetDbgInfo()
{
	m_pElements = m_Memory.Base();
}
template <class T, class I>
inline typename CUtlLinkedList<T, I>::ListElem_t &CUtlLinkedList<T, I>::InternalElement( I i )
{
	return m_Memory[i];
}
template <class T, class I>
inline const typename CUtlLinkedList<T, I>::ListElem_t &CUtlLinkedList<T, I>::InternalElement( I i ) const
{
	return m_Memory[i];
}
template <class T, class I> inline T &CUtlLinkedList<T, I>::Element( I i )
{
	return m_Memory[i].m_Element;
}
template <class T, class I> inline T const &CUtlLinkedList<T, I>::Element( I i ) const
{
	return m_Memory[i].m_Element;
}
template <class T, class I> inline T &CUtlLinkedList<T, I>::operator[]( I i )
{
	return m_Memory[i].m_Element;
}
template <class T, class I> inline T const &CUtlLinkedList<T, I>::operator[]( I i ) const
{
	return m_Memory[i].m_Element;
}
template <class T, class I> inline I CUtlLinkedList<T, I>::InvalidIndex()
{
	return -1;
}
template <class T, class I> inline size_t CUtlLinkedList<T, I>::ElementSize()
{
	return sizeof( T );
}
template <class T, class I> inline int CUtlLinkedList<T, I>::Count() const
{
	return m_ElementCount;
}
template <class T, class I> inline I CUtlLinkedList<T, I>::MaxElementIndex() const
{
	return m_Memory.NumAllocated();
}
template <class T, class I> inline I CUtlLinkedList<T, I>::Head() const
{
	return m_Head;
}
template <class T, class I> inline I CUtlLinkedList<T, I>::Tail() const
{
	return m_Tail;
}
template <class T, class I> inline I CUtlLinkedList<T, I>::Previous( I i ) const
{
	return InternalElement( i ).m_Previous;
}
template <class T, class I> inline I CUtlLinkedList<T, I>::Next( I i ) const
{
	return InternalElement( i ).m_Next;
}
template <class T, class I> inline bool CUtlLinkedList<T, I>::IsValidIndex( I i ) const
{
#ifdef CHROMEHTML_DLL
	// Evaluate both bounds before the node checks. In this build Scout also
	// folds the nonnegative test for indices taken from browser handles.
	return ( ( i >= 0 ) & ( i < m_TotalElements ) ) && ( m_Memory[i].m_Previous != i || m_Memory[i].m_Next == i );
#else
	return i < m_TotalElements && i >= 0 && ( m_Memory[i].m_Previous != i || m_Memory[i].m_Next == i );
#endif
}
template <class T, class I> inline bool CUtlLinkedList<T, I>::IsInList( I i ) const
{
	return i < m_TotalElements && i >= 0 && Previous( i ) != i;
}
template <class T, class I> void CUtlLinkedList<T, I>::RemoveAll()
{
	if ( !m_TotalElements )
		return;
	I prev = InvalidIndex();
	for ( int i = m_TotalElements; --i >= 0; )
	{
		if ( IsValidIndex( i ) )
			Destruct( &Element( i ) );
		InternalElement( i ).m_Next = prev;
		InternalElement( i ).m_Previous = i;
		prev = i;
	}
	m_FirstFree = 0;
	m_Head = InvalidIndex();
	m_Tail = InvalidIndex();
	m_ElementCount = 0;
}
template <class T, class I> I CUtlLinkedList<T, I>::AllocInternal( bool multilist )
{
	I elem;
	if ( m_FirstFree == InvalidIndex() )
	{
		if ( m_TotalElements == m_Memory.NumAllocated() )
			m_Memory.Grow();
		elem = m_TotalElements++;
		if ( elem == InvalidIndex() )
			Error( "%s overflow!\n", typeid( *this ).name() );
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
	ResetDbgInfo();
	return elem;
}
template <class T, class I> void CUtlLinkedList<T, I>::Unlink( I elem )
{
	if ( IsInList( elem ) )
	{
		ListElem_t *pBase = m_Memory.Base();
		ListElem_t *pOldElem = &pBase[elem];
		if ( pOldElem->m_Previous != InvalidIndex() )
			pBase[pOldElem->m_Previous].m_Next = pOldElem->m_Next;
		else
			m_Head = pOldElem->m_Next;
		if ( pOldElem->m_Next != InvalidIndex() )
			pBase[pOldElem->m_Next].m_Previous = pOldElem->m_Previous;
		else
			m_Tail = pOldElem->m_Previous;
		pOldElem->m_Previous = pOldElem->m_Next = elem;
		--m_ElementCount;
	}
}
template <class T, class I> void CUtlLinkedList<T, I>::LinkBefore( I before, I elem )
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
template <class T, class I> I CUtlLinkedList<T, I>::InsertBefore( I before, T const &src )
{
	I newNode = AllocInternal( false );
	LinkBefore( before, newNode );
	CopyConstruct( &Element( newNode ), src );
	return newNode;
}
template <class T, class I> inline I CUtlLinkedList<T, I>::AddToTail( T const &src )
{
	return InsertBefore( InvalidIndex(), src );
}

template <class T, class I> I CUtlLinkedList<T, I>::InsertBefore( I before )
{
	I newNode = AllocInternal( false );
	LinkBefore( before, newNode );
	Construct( &Element( newNode ) );
	return newNode;
}
template <class T, class I> inline I CUtlLinkedList<T, I>::AddToTail()
{
	return InsertBefore( InvalidIndex() );
}
template <class T, class I> void CUtlLinkedList<T, I>::Free( I elem )
{
	Unlink( elem );
	ListElem_t &internalElem = InternalElement( elem );
	Destruct( &internalElem.m_Element );
	internalElem.m_Next = m_FirstFree;
	m_FirstFree = elem;
}
template <class T, class I> void CUtlLinkedList<T, I>::Remove( I elem )
{
	Free( elem );
}

template <class T, class I> I CUtlLinkedList<T, I>::Alloc( bool multilist )
{
	I elem = AllocInternal( multilist );
	Construct( &Element( elem ) );
	return elem;
}
template <class T, class I> I CUtlLinkedList<T, I>::Find( const T &src ) const
{
	for ( I i = Head(); i != InvalidIndex(); i = Next( i ) )
		if ( Element( i ) == src )
			return i;
	return InvalidIndex();
}
template <class T, class I> bool CUtlLinkedList<T, I>::FindAndRemove( const T &src )
{
	I i = Find( src );
	if ( i == InvalidIndex() )
		return false;
	Remove( i );
	return true;
}

#endif // TIER1_UTLLINKEDLIST_H
