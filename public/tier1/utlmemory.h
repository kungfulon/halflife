#ifndef TIER1_UTLMEMORY_H
#define TIER1_UTLMEMORY_H
#ifdef _WIN32
#pragma once
#endif

#include <stdlib.h>
#include <new>
#include <string.h>
#include <utility>

template <class T> inline void Construct( T *pMemory )
{
	new ( pMemory ) T;
}

template <class T> inline void CopyConstruct( T *pMemory, const T &src )
{
	new ( pMemory ) T( src );
}

template <class T> inline void Destruct( T *pMemory )
{
	pMemory->~T();
}

template <class T> class CUtlMemory
{
	T *m_pMemory;
	int m_nAllocationCount;
	int m_nGrowSize;

public:
	CUtlMemory( int growSize = 0, int initSize = 0 );
	CUtlMemory( T *, int );
	CUtlMemory( const T *, int );
	~CUtlMemory( void );
	T &operator[]( int );
	const T &operator[]( int ) const;
	T &Element( int );
	const T &Element( int ) const;
	bool IsIdxValid( int ) const;
	T *Base( void );
	const T *Base( void ) const;
	void SetExternalBuffer( T *, int );
	void SetExternalBuffer( const T *, int );
	void Swap( CUtlMemory & );
	void ConvertToGrowableMemory( int );
	int NumAllocated( void ) const;
	int Count( void ) const;
	void Grow( int num = 1 );
	void EnsureCapacity( int );
	void Purge( void );
	void Purge( int );
	bool IsExternallyAllocated( void ) const;
	bool IsReadOnly( void ) const;
	void SetGrowSize( int );
	int GetGrowSize( void ) const;

private:
	void ValidateGrowSize( void ) {}
};
template <class T>
CUtlMemory<T>::CUtlMemory( int growSize, int initSize )
    : m_pMemory( NULL ), m_nAllocationCount( initSize ), m_nGrowSize( growSize )
{
	ValidateGrowSize();
	if ( initSize )
	{
		m_pMemory = (T *)malloc( initSize * sizeof( T ) );
	}
}

template <class T>
CUtlMemory<T>::CUtlMemory( T *pMemory, int numElements )
    : m_pMemory( pMemory ), m_nAllocationCount( numElements ), m_nGrowSize( -1 )
{
}

template <class T> CUtlMemory<T>::~CUtlMemory()
{
	Purge();
}

template <class T> inline T &CUtlMemory<T>::operator[]( int i )
{
	return m_pMemory[i];
}

template <class T> inline const T &CUtlMemory<T>::operator[]( int i ) const
{
	return m_pMemory[i];
}

template <class T> bool CUtlMemory<T>::IsExternallyAllocated() const
{
	return m_nGrowSize < 0;
}

template <class T> void CUtlMemory<T>::SetGrowSize( int size )
{
	m_nGrowSize = size;
}

template <class T> inline T *CUtlMemory<T>::Base()
{
	return m_pMemory;
}

template <class T> inline const T *CUtlMemory<T>::Base() const
{
	return m_pMemory;
}

template <class T> inline int CUtlMemory<T>::NumAllocated() const
{
	return m_nAllocationCount;
}

template <class T> inline bool CUtlMemory<T>::IsIdxValid( int i ) const
{
	return i >= 0 && i < m_nAllocationCount;
}

template <class T> inline int CUtlMemory<T>::Count() const
{
	return m_nAllocationCount;
}
template <class T> inline T &CUtlMemory<T>::Element( int i )
{
	return m_pMemory[i];
}
template <class T> inline const T &CUtlMemory<T>::Element( int i ) const
{
	return m_pMemory[i];
}
template <class T> inline int CUtlMemory<T>::GetGrowSize() const
{
	return m_nGrowSize;
}
inline int UtlMemory_CalcNewAllocationCount( int nAllocationCount, int nGrowSize, int nNewSize, int nBytesItem )
{
	if ( nGrowSize )
	{
		nAllocationCount = ( ( nNewSize - 1 ) / nGrowSize + 1 ) * nGrowSize;
	}
	else
	{
		if ( !nAllocationCount )
			nAllocationCount = ( 31 + nBytesItem ) / nBytesItem;
		while ( nAllocationCount < nNewSize )
			nAllocationCount *= 2;
	}
	return nAllocationCount;
}
template <class T> void CUtlMemory<T>::Grow( int num )
{
	if ( IsExternallyAllocated() )
		return;
	int nAllocationRequested = m_nAllocationCount + num;
	m_nAllocationCount =
	    UtlMemory_CalcNewAllocationCount( m_nAllocationCount, m_nGrowSize, nAllocationRequested, sizeof( T ) );
	if ( m_pMemory )
		m_pMemory = (T *)realloc( m_pMemory, m_nAllocationCount * sizeof( T ) );
	else
		m_pMemory = (T *)malloc( m_nAllocationCount * sizeof( T ) );
}
template <class T> inline void CUtlMemory<T>::EnsureCapacity( int num )
{
	if ( m_nAllocationCount >= num )
		return;
	if ( IsExternallyAllocated() )
		return;
	m_nAllocationCount = num;
	if ( m_pMemory )
		m_pMemory = (T *)realloc( m_pMemory, m_nAllocationCount * sizeof( T ) );
	else
		m_pMemory = (T *)malloc( m_nAllocationCount * sizeof( T ) );
}
template <class T> void CUtlMemory<T>::Purge()
{
	if ( !IsExternallyAllocated() )
	{
		if ( m_pMemory )
		{
			free( m_pMemory );
			m_pMemory = NULL;
		}
		m_nAllocationCount = 0;
	}
}

template <class T> void swap( T &a, T &b )
{
	T tmp = a;
	a = b;
	b = tmp;
}

template <class T> void CUtlMemory<T>::SetExternalBuffer( T *pMemory, int numElements )
{
	Purge();
	m_pMemory = pMemory;
	m_nAllocationCount = numElements;
	m_nGrowSize = -1;
}

template <class T> void CUtlMemory<T>::ConvertToGrowableMemory( int nGrowSize )
{
	if ( !IsExternallyAllocated() )
		return;

	m_nGrowSize = nGrowSize;
	if ( m_nAllocationCount )
	{
		int nNumBytes = m_nAllocationCount * sizeof( T );
		T *pMemory = (T *)malloc( nNumBytes );
		memcpy( pMemory, m_pMemory, nNumBytes );
		m_pMemory = pMemory;
	}
	else
	{
		m_pMemory = NULL;
	}
}

template <class T> void CUtlMemory<T>::Swap( CUtlMemory<T> &mem )
{
	::swap( m_nGrowSize, mem.m_nGrowSize );
	::swap( m_pMemory, mem.m_pMemory );
	::swap( m_nAllocationCount, mem.m_nAllocationCount );
}

#endif // TIER1_UTLMEMORY_H
