#ifndef UTLQUEUE_H
#define UTLQUEUE_H

#include "UtlVector.h"

template< class T >
class CUtlQueue
{
public:
	CUtlQueue( int growSize = 0, int initSize = 0 ) : m_heap( growSize, initSize ) {}
	CUtlQueue( T *memory, int numElements ) : m_heap( memory, numElements ) {}

	const T &RemoveAtHead()
	{
		m_current = m_heap[0];
		m_heap.Remove( 0 );
		return m_current;
	}

	const T &RemoveAtTail()
	{
		m_current = m_heap[Count() - 1];
		m_heap.Remove( Count() - 1 );
		return m_current;
	}

	const T &Head() { return m_current = m_heap[0]; }
	const T &Tail() { return m_current = m_heap[Count() - 1]; }
	void Insert( const T &element );
	bool Check( T element );

	int Count() const { return m_heap.Count(); }
	void RemoveAll() { m_heap.RemoveAll(); }
	void Purge() { m_heap.Purge(); }

protected:
	CUtlVector<T> m_heap;
	T m_current;
};

template< class T >
void CUtlQueue<T>::Insert( const T &element )
{
	int index = m_heap.AddToTail();
	m_heap[index] = element;
}

template< class T >
bool CUtlQueue<T>::Check( T element )
{
	int index = m_heap.Find( element );
	return index != -1;
}

#endif // UTLQUEUE_H
