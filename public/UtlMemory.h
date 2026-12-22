#ifndef UTLMEMORY_H
#define UTLMEMORY_H
#ifdef _WIN32
#pragma once
#endif

#include <stdlib.h>
#include <new>

// Original UtlMemory.h construction helpers, declared inline in DWARF.
template< class T >
inline void Construct( T *pMemory )
{
	new (pMemory) T;
}

template< class T >
inline void CopyConstruct( T *pMemory, const T &src )
{
	new (pMemory) T( src );
}

template< class T >
inline void Destruct( T *pMemory )
{
	pMemory->~T();
}

template< class T >
class CUtlMemory
{
public:
	CUtlMemory( int growSize = 0, int initSize = 0 );
	CUtlMemory( T *pMemory, int numElements );
	~CUtlMemory();
	T &operator[]( int i );
	const T &operator[]( int i ) const;
	bool IsIdxValid( int i ) const;
	T *Base();
	const T *Base() const;
	int NumAllocated() const;
	void Grow( int num = 0 );
	void EnsureCapacity( int num );
	void Purge();
	bool IsExternallyAllocated() const;
	void SetGrowSize( int size );
	int GetGrowSize() const { return m_GrowSize; }

private:
	T *m_pMemory;
	int m_NumAllocated;
	int m_GrowSize;
};

// Keep ordinary template definitions outside the class, as recorded by DWARF.
template< class T >
CUtlMemory<T>::CUtlMemory( int growSize, int initSize )
	: m_pMemory( NULL ), m_NumAllocated( initSize ), m_GrowSize( growSize )
{
	if ( initSize )
	{
		m_pMemory = (T *)malloc( initSize * sizeof( T ) );
	}
}

template< class T >
CUtlMemory<T>::CUtlMemory( T *pMemory, int numElements )
	: m_pMemory( pMemory ), m_NumAllocated( numElements ), m_GrowSize( -1 )
{
}

template< class T >
CUtlMemory<T>::~CUtlMemory()
{
	Purge();
}

template< class T >
inline T &CUtlMemory<T>::operator[]( int i )
{ return m_pMemory[i]; }

template< class T >
inline const T &CUtlMemory<T>::operator[]( int i ) const
{ return m_pMemory[i]; }

template< class T >
bool CUtlMemory<T>::IsExternallyAllocated() const
{ return m_GrowSize < 0; }

template< class T >
void CUtlMemory<T>::SetGrowSize( int size )
{ m_GrowSize = size; }

template< class T >
inline T *CUtlMemory<T>::Base()
{ return m_pMemory; }

template< class T >
inline const T *CUtlMemory<T>::Base() const
{ return m_pMemory; }

template< class T >
inline int CUtlMemory<T>::NumAllocated() const
{ return m_NumAllocated; }

template< class T >
inline bool CUtlMemory<T>::IsIdxValid( int i ) const
{ return i >= 0 && i < m_NumAllocated; }

template< class T >
void CUtlMemory<T>::Grow( int num )
{
	if ( IsExternallyAllocated() && num > 0 ) return;
	int growSize = num;
	if ( num <= 0 ) growSize = m_GrowSize;
	if ( growSize ) m_NumAllocated += growSize;
	else m_NumAllocated += m_NumAllocated ? m_NumAllocated : 1;
	if ( m_pMemory )
	{
		m_pMemory = (T *)realloc( m_pMemory, m_NumAllocated * sizeof( T ) );
	}
	else
	{
		m_pMemory = (T *)malloc( m_NumAllocated * sizeof( T ) );
	}
}

template< class T >
inline void CUtlMemory<T>::EnsureCapacity( int num )
{
	if ( num > m_NumAllocated )
	{
		Grow( num - m_NumAllocated );
	}
}

template< class T >
void CUtlMemory<T>::Purge()
{
	if ( !IsExternallyAllocated() )
	{
		if ( m_pMemory )
		{
			free( m_pMemory );
			m_pMemory = NULL;
		}
		m_NumAllocated = 0;
	}
}

#endif // UTLMEMORY_H
