#ifndef UTLSTACK_H
#define UTLSTACK_H

#include "UtlMemory.h"

template< class T >
class CUtlStack
{
public:
	CUtlStack( int growSize = 0, int initSize = 0 ) : m_Memory( growSize, initSize ), m_Size( 0 ) {}
	~CUtlStack() { Purge(); }

	T &operator[]( int i ) { return m_Memory[i]; }
	const T &operator[]( int i ) const { return m_Memory[i]; }
	T &Element( int i ) { return m_Memory[i]; }
	const T &Element( int i ) const { return m_Memory[i]; }
	T *Base() { return m_Memory.Base(); }
	const T *Base() const { return m_Memory.Base(); }
	T &Top() { return Element( m_Size - 1 ); }
	const T &Top() const { return Element( m_Size - 1 ); }
	int Count() const { return m_Size; }
	bool IsIdxValid( int i ) const { return i >= 0 && i < m_Size; }
	void EnsureCapacity( int size ) { m_Memory.EnsureCapacity( size ); }

	int Push();
	int Push( const T &src );

	void Pop();
	void Pop( T &dst );

	void Clear()
	{
		for ( int i = m_Size - 1; i >= 0; --i )
			Destruct( &m_Memory[i] );
		m_Size = 0;
	}

	void Purge()
	{
		Clear();
		m_Memory.Purge();
	}

	bool Check( T value );

private:
	void GrowStack();
	void ResetDbgInfo() {}
	CUtlMemory<T> m_Memory;
	int m_Size;
};

template< class T >
void CUtlStack<T>::GrowStack()
{
	if ( m_Size >= m_Memory.NumAllocated() )
	{
		m_Memory.Grow();
		ResetDbgInfo();
	}
	++m_Size;
}

template< class T >
int CUtlStack<T>::Push()
{
	GrowStack();
	Construct( &Element( m_Size - 1 ) );
	return m_Size - 1;
}

template< class T >
int CUtlStack<T>::Push( const T &src )
{
	GrowStack();
	CopyConstruct( &Element( m_Size - 1 ), src );
	return m_Size - 1;
}

template< class T >
void CUtlStack<T>::Pop()
{
	Destruct( &Element( m_Size - 1 ) );
	--m_Size;
}

template< class T >
void CUtlStack<T>::Pop( T &dst )
{
	dst = Top();
	Pop();
}

#endif // UTLSTACK_H
