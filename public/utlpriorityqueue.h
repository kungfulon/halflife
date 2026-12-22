#ifndef UTLPRIORITYQUEUE_H
#define UTLPRIORITYQUEUE_H
#ifdef _WIN32
#pragma once
#endif

#include "UtlVector.h"

template< class T >
class CUtlPriorityQueue
{
public:
	typedef bool (*LessFunc_t)( const T &, const T & );

	CUtlPriorityQueue( int growSize, int initSize, LessFunc_t lessFunc )
		: m_heap( growSize, initSize ), m_LessFunc( lessFunc ) {}
	CUtlPriorityQueue( T *memory, int size, LessFunc_t lessFunc )
		: m_heap( memory, size ), m_LessFunc( lessFunc ) {}

	const T &ElementAtHead() const { return m_heap[0]; }
	const T &ElementAtTail() const { return m_heap[m_heap.Count() - 1]; }
	void RemoveAtHead();
	void RemoveAtTail() { m_heap.FastRemove( m_heap.Count() - 1 ); }
	void Insert( const T &element );
	void SetLessFunc( LessFunc_t lessFunc ) { m_LessFunc = lessFunc; }
	int Count() const { return m_heap.Count(); }
	void RemoveAll() { m_heap.RemoveAll(); }
	void Purge() { m_heap.Purge(); }

protected:
	void Swap( int i, int j );
	CUtlVector<T> m_heap;
	LessFunc_t m_LessFunc;
};

template< class T >
void CUtlPriorityQueue<T>::RemoveAtHead()
{
	m_heap.FastRemove( 0 );
	int index = 0;
	int count = m_heap.Count();
	if ( !count )
		return;

	int half = count / 2;
	int larger = index;
	while ( index < half )
	{
		int child = ( index + 1 ) * 2 - 1;
		if ( child < count )
		{
			if ( m_LessFunc( m_heap[larger], m_heap[child] ) )
				larger = child;
		}

		++child;
		if ( child < count )
		{
			if ( m_LessFunc( m_heap[larger], m_heap[child] ) )
				larger = child;
		}

		if ( larger == index )
			break;
		Swap( index, larger );
		index = larger;
	}
}

template< class T >
void CUtlPriorityQueue<T>::Insert( const T &element )
{
	int index = m_heap.AddToTail();
	m_heap[index] = element;
	while ( index != 0 )
	{
		int parent = ( index + 1 ) / 2 - 1;
		if ( m_LessFunc( m_heap[index], m_heap[parent] ) )
			break;
		Swap( parent, index );
		index = parent;
	}
}

template< class T >
inline void CUtlPriorityQueue<T>::Swap( int i, int j )
{
	T temp = m_heap[i];
	m_heap[i] = m_heap[j];
	m_heap[j] = temp;
}

#endif // UTLPRIORITYQUEUE_H
