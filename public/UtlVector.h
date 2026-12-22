#ifndef UTLVECTOR_H
#define UTLVECTOR_H
#ifdef _WIN32
#pragma once
#endif

#include "UtlMemory.h"
#include <new>
#include <string.h>

template< class T >
class CUtlVector
{
public:
	CUtlVector( int growSize = 0, int initSize = 0 );
	CUtlVector( T * arg1, int arg2 );
	~CUtlVector();
	T & operator[]( int arg1 );
	const T & operator[]( int arg1 ) const;
	T & Element( int arg1 );
	const T & Element( int arg1 ) const;
	T * Base();
	const T * Base() const;
	int Count() const;
	int Size() const;
	bool IsValidIndex( int arg1 ) const;
	int AddToHead();
	int AddToTail();
	int InsertBefore( int arg1 );
	int InsertAfter( int arg1 );
	int AddToHead( const T & arg1 );
	int AddToTail( const T & arg1 );
	int InsertBefore( int arg1, const T & arg2 );
	int InsertAfter( int arg1, const T & arg2 );
	int AddMultipleToHead( int arg1 );
	int AddMultipleToTail( int arg1 );
	int InsertMultipleBefore( int arg1, int arg2 );
	int InsertMultipleAfter( int arg1, int arg2 );
	void SetSize( int arg1 );
	void CopyArray( const T * arg1, int arg2 );
	int AddVectorToTail( const CUtlVector<T> & arg1 );
	int Find( const T & arg1 );
	bool HasElement( const T & arg1 );
	void EnsureCapacity( int arg1 );
	void FastRemove( int arg1 );
	void Remove( int arg1 );
	void FindAndRemove( const T & arg1 );
	void RemoveMultiple( int arg1, int arg2 );
	void RemoveAll();
	void Purge();
	void PurgeAndDeleteElements();
	void SetGrowSize( int arg1 );

protected:
	CUtlVector( const CUtlVector<T> & arg1 );

private:
	void GrowVector( int arg1 );
	void ShiftElementsRight( int arg1, int arg2 );
	void ShiftElementsLeft( int arg1, int arg2 );
	void ResetDbgInfo();

private:
	CUtlMemory<T> m_Memory;
	int m_Size;
	T * m_pElements;
};


// Template definitions follow the original explicit-inline declarations.
template< class T >
inline CUtlVector<T>::CUtlVector( int growSize, int initSize )
	: m_Memory( growSize, initSize ), m_Size( 0 )
{
	ResetDbgInfo();
}

template< class T >
inline CUtlVector<T>::~CUtlVector()
{
	Purge();
}

template< class T >
void CUtlVector<T>::SetGrowSize( int size )
{
	m_Memory.SetGrowSize( size );
}

template< class T >
inline T &CUtlVector<T>::operator[]( int i )
{
	return m_Memory[i];
}

template< class T >
inline const T &CUtlVector<T>::operator[]( int i ) const
{
	return m_Memory[i];
}

template< class T >
inline T &CUtlVector<T>::Element( int i )
{
	return m_Memory[i];
}

template< class T >
inline const T &CUtlVector<T>::Element( int i ) const
{
	return m_Memory[i];
}

template< class T >
inline T *CUtlVector<T>::Base()
{
	return m_Memory.Base();
}

template< class T >
inline const T *CUtlVector<T>::Base() const
{
	return m_Memory.Base();
}

template< class T >
inline int CUtlVector<T>::Count() const
{
	return m_Size;
}

template< class T >
inline int CUtlVector<T>::Size() const
{
	return m_Size;
}

template< class T >
inline bool CUtlVector<T>::IsValidIndex( int i ) const
{
	return i >= 0 && i < m_Size;
}

template< class T >
inline void CUtlVector<T>::ResetDbgInfo()
{
}

template< class T >
void CUtlVector<T>::GrowVector( int num )
{
	if ( m_Size + num > m_Memory.NumAllocated() )
	{
		int nNeed = m_Size + num - m_Memory.NumAllocated();
		const int nGrowSize = m_Memory.GetGrowSize();
		if ( nNeed < nGrowSize ) nNeed = nGrowSize;
		m_Memory.Grow( nNeed );
	}
	m_Size += num;
	ResetDbgInfo();
}

template< class T >
void CUtlVector<T>::ShiftElementsRight( int elem, int num )
{
	int numToMove = m_Size - elem - num;
	if ( numToMove > 0 && num > 0 )
	{
		memmove( &Element( elem + num ), &Element( elem ), numToMove * sizeof( T ) );
	}
}

// Default insertion leaves POD image-entry padding untouched, as in Label.cpp.
template< class T >
int CUtlVector<T>::InsertBefore( int elem )
{
	GrowVector( 1 );
	ShiftElementsRight( elem, 1 );
	Construct( &Element( elem ) );
	return elem;
}

template< class T >
inline int CUtlVector<T>::AddToTail()
{
	return InsertBefore( m_Size );
}

template< class T >
int CUtlVector<T>::InsertBefore( int elem, const T &src )
{
	GrowVector( 1 );
	ShiftElementsRight( elem, 1 );
	CopyConstruct( &Element( elem ), src );
	return elem;
}

template< class T >
inline int CUtlVector<T>::AddToTail( const T &src )
{
	return InsertBefore( m_Size, src );
}

template< class T >
void CUtlVector<T>::RemoveAll()
{
	for ( int i = m_Size; --i >= 0; )
	{
		Destruct( &Element( i ) );
	}
	m_Size = 0;
}

template< class T >
void CUtlVector<T>::Purge()
{
	RemoveAll();
	m_Memory.Purge();
	ResetDbgInfo();
}

template< class T >
inline int CUtlVector<T>::AddMultipleToTail( int num )
{
	return InsertMultipleBefore( m_Size, num );
}

template< class T >
inline int CUtlVector<T>::InsertMultipleBefore( int elem, int num )
{
	if ( !num )
	{
		return elem;
	}
	GrowVector( num );
	ShiftElementsRight( elem, num );
	for ( int i = 0; i < num; i++ )
	{
		Construct( &Element( elem + i ) );
	}
	return elem;
}

template< class T >
void CUtlVector<T>::ShiftElementsLeft( int elem, int num )
{
	int numToMove = m_Size - elem - num;
	if ( numToMove > 0 && num > 0 )
	{
		memmove( &Element( elem ), &Element( elem + num ), numToMove * sizeof( T ) );
	}
}

template< class T >
void CUtlVector<T>::Remove( int elem )
{
	Destruct( &Element( elem ) );
	ShiftElementsLeft( elem, 1 );
	m_Size--;
}

template< class T >
int CUtlVector<T>::Find( const T &src )
{
	for ( int i = 0; i < Size(); i++ )
	{
		if ( Element( i ) == src )
		{
			return i;
		}
	}
	return -1;
}

template< class T >
void CUtlVector<T>::FindAndRemove( const T &src )
{
	int elem = Find( src );
	if ( elem != -1 )
	{
		Remove( elem );
	}
}

// Recovered from TextEntry's original DWARF inline expansions and machine code.
template< class T >
void CUtlVector<T>::SetSize( int size )
{
	RemoveAll();
	AddMultipleToTail( size );
}

template< class T >
void CUtlVector<T>::CopyArray( const T *pArray, int size )
{
	SetSize( size );
	for ( int i = 0; i < size; ++i ) Element( i ) = pArray[i];
}

template< class T >
void CUtlVector<T>::EnsureCapacity( int num )
{
	m_Memory.EnsureCapacity( num );
	ResetDbgInfo();
}

template< class T >
void CUtlVector<T>::FastRemove( int elem )
{
	Element( elem ).~T();
	if ( m_Size > 0 )
	{
		memcpy( &Element( elem ), &Element( m_Size - 1 ), sizeof( T ) );
		--m_Size;
	}
}

template< class T >
void CUtlVector<T>::RemoveMultiple( int elem, int num )
{
	for ( int i = 0; i < num; ++i ) Element( elem + i ).~T();
	ShiftElementsLeft( elem, num );
	m_Size -= num;
}

template< class T >
bool CUtlVector<T>::HasElement( const T &src )
{
	return Find( src ) >= 0;
}

#endif // UTLVECTOR_H
