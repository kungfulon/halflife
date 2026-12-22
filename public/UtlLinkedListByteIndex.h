#ifndef UTLLINKEDLIST_BYTEINDEX_H
#define UTLLINKEDLIST_BYTEINDEX_H
#ifdef _WIN32
#pragma once
#endif

#include "UtlLinkedListGeneric.h"
#include <new>

template<class T>
class CUtlLinkedList<T, unsigned char>
{
protected:
	struct ListElem_t
	{
	public:
		T m_Element;
		unsigned char m_Previous;
		unsigned char m_Next;
	};
	CUtlMemory<typename CUtlLinkedList<T, unsigned char>::ListElem_t> m_Memory;
	unsigned char m_Head;
	unsigned char m_Tail;
	unsigned char m_FirstFree;
	unsigned char m_ElementCount;
	unsigned char m_TotalElements;
	ListElem_t * m_pElements;
public:
	CUtlLinkedList( int arg1, int arg2 );
	CUtlLinkedList( void * arg1, int arg2 );
	~CUtlLinkedList(  );
	T & Element( unsigned char arg1 );
	const T & Element( unsigned char arg1 ) const;
	T & operator[]( unsigned char arg1 );
	const T & operator[]( unsigned char arg1 ) const;
	void EnsureCapacity( int arg1 );
	void Purge(  );
	void PurgeAndDeleteElements(  );
	unsigned char InsertBefore( unsigned char arg1 );
	unsigned char InsertAfter( unsigned char arg1 );
	unsigned char AddToHead(  );
	unsigned char AddToTail(  );
	unsigned char InsertBefore( unsigned char arg1, const T & arg2 );
	unsigned char InsertAfter( unsigned char arg1, const T & arg2 );
	unsigned char AddToHead( const T & arg1 );
	unsigned char AddToTail( const T & arg1 );
	unsigned char Find( const T & arg1 );
	void FindAndRemove( const T & arg1 );
	void Remove( unsigned char arg1 );
	void RemoveAll(  );
	unsigned char Alloc( bool arg1 );
	void Free( unsigned char arg1 );
	void LinkBefore( unsigned char arg1, unsigned char arg2 );
	void LinkAfter( unsigned char arg1, unsigned char arg2 );
	void Unlink( unsigned char arg1 );
	void LinkToHead( unsigned char arg1 );
	void LinkToTail( unsigned char arg1 );
	static unsigned char InvalidIndex(  );
	static size_t ElementSize(  );
	int Count(  ) const;
	unsigned char MaxElementIndex(  ) const;
	unsigned char Head(  ) const;
	unsigned char Tail(  ) const;
	unsigned char Previous( unsigned char arg1 ) const;
	unsigned char Next( unsigned char arg1 ) const;
	bool IsValidIndex( unsigned char arg1 ) const;
	bool IsInList( unsigned char arg1 ) const;
protected:
	void ConstructList(  );
	ListElem_t & InternalElement( unsigned char arg1 );
	const ListElem_t & InternalElement( unsigned char arg1 ) const;
	void ResetDbgInfo(  );
	CUtlLinkedList( const CUtlLinkedList<T, unsigned char> & arg1 );
};

template<class T>
inline T &CUtlLinkedList<T, unsigned char>::Element( unsigned char i ) { return m_Memory[i].m_Element; }
template<class T>
inline const T &CUtlLinkedList<T, unsigned char>::Element( unsigned char i ) const { return m_Memory[i].m_Element; }
template<class T>
inline T &CUtlLinkedList<T, unsigned char>::operator[]( unsigned char i ) { return m_Memory[i].m_Element; }
template<class T>
inline const T &CUtlLinkedList<T, unsigned char>::operator[]( unsigned char i ) const { return Element( i ); }
template<class T>
inline unsigned char CUtlLinkedList<T, unsigned char>::InvalidIndex() { return (unsigned char)-1; }

template<class T>
CUtlLinkedList<T, unsigned char>::CUtlLinkedList( int growSize, int initSize )
	: m_Memory( growSize, initSize )
{
	ConstructList();
	ResetDbgInfo();
}
template<class T>
CUtlLinkedList<T, unsigned char>::~CUtlLinkedList() { RemoveAll(); }
template<class T>
void CUtlLinkedList<T, unsigned char>::ConstructList()
{
	m_Head = InvalidIndex();
	m_Tail = InvalidIndex();
	m_FirstFree = InvalidIndex();
	m_ElementCount = m_TotalElements = 0;
}
template<class T>
inline void CUtlLinkedList<T, unsigned char>::ResetDbgInfo() { m_pElements = m_Memory.Base(); }
template<class T>
inline typename CUtlLinkedList<T, unsigned char>::ListElem_t &CUtlLinkedList<T, unsigned char>::InternalElement( unsigned char i ) { return m_Memory[i]; }
template<class T>
inline const typename CUtlLinkedList<T, unsigned char>::ListElem_t &CUtlLinkedList<T, unsigned char>::InternalElement( unsigned char i ) const { return m_Memory[i]; }
template<class T>
inline int CUtlLinkedList<T, unsigned char>::Count() const { return m_ElementCount; }
template<class T>
inline unsigned char CUtlLinkedList<T, unsigned char>::Head() const { return m_Head; }
template<class T>
inline unsigned char CUtlLinkedList<T, unsigned char>::Tail() const { return m_Tail; }
template<class T>
inline unsigned char CUtlLinkedList<T, unsigned char>::Previous( unsigned char i ) const { return InternalElement( i ).m_Previous; }
template<class T>
inline unsigned char CUtlLinkedList<T, unsigned char>::Next( unsigned char i ) const { return InternalElement( i ).m_Next; }
template<class T>
inline bool CUtlLinkedList<T, unsigned char>::IsValidIndex( unsigned char i ) const
{
	return i < m_TotalElements && ( m_Memory[i].m_Previous != i || m_Memory[i].m_Next == i );
}
template<class T>
inline bool CUtlLinkedList<T, unsigned char>::IsInList( unsigned char i ) const
{
	return i < m_TotalElements && Previous( i ) != i;
}
template<class T>
unsigned char CUtlLinkedList<T, unsigned char>::Alloc( bool multilist )
{
	unsigned char elem;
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
template<class T>
void CUtlLinkedList<T, unsigned char>::Unlink( unsigned char elem )
{
	if ( !IsInList( elem ) ) return;
	ListElem_t &oldElem = InternalElement( elem );
	if ( oldElem.m_Previous != InvalidIndex() ) InternalElement( oldElem.m_Previous ).m_Next = oldElem.m_Next;
	else m_Head = oldElem.m_Next;
	if ( oldElem.m_Next != InvalidIndex() ) InternalElement( oldElem.m_Next ).m_Previous = oldElem.m_Previous;
	else m_Tail = oldElem.m_Previous;
	oldElem.m_Previous = oldElem.m_Next = elem;
	--m_ElementCount;
}
template<class T>
void CUtlLinkedList<T, unsigned char>::LinkBefore( unsigned char before, unsigned char elem )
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
	if ( newElem.m_Previous == InvalidIndex() ) m_Head = elem;
	else InternalElement( newElem.m_Previous ).m_Next = elem;
	++m_ElementCount;
}
template<class T>
unsigned char CUtlLinkedList<T, unsigned char>::InsertBefore( unsigned char before )
{
	unsigned char newNode = Alloc( false );
	LinkBefore( before, newNode );
	Construct( &Element( newNode ) );
	return newNode;
}
template<class T>
void CUtlLinkedList<T, unsigned char>::Free( unsigned char elem )
{
	Destruct( &Element( elem ) );
	if ( IsInList( elem ) ) Unlink( elem );
	InternalElement( elem ).m_Next = m_FirstFree;
	m_FirstFree = elem;
}
template<class T>
void CUtlLinkedList<T, unsigned char>::Remove( unsigned char elem ) { Free( elem ); }
template<class T>
void CUtlLinkedList<T, unsigned char>::RemoveAll()
{
	if ( !m_TotalElements ) return;
	unsigned char next = InvalidIndex();
	for ( int i = m_TotalElements; --i >= 0; )
	{
		if ( IsValidIndex( i ) ) Destruct( &Element( i ) );
		InternalElement( i ).m_Next = next;
		InternalElement( i ).m_Previous = i;
		next = i;
	}
	m_FirstFree = 0;
	m_Head = InvalidIndex();
	m_Tail = InvalidIndex();
	m_ElementCount = 0;
}

template<class T>
inline unsigned char CUtlLinkedList<T, unsigned char>::AddToTail() { return InsertBefore( InvalidIndex() ); }

#endif // UTLLINKEDLIST_BYTEINDEX_H
