#ifndef TIER1_UTLVECTOR_H
#define TIER1_UTLVECTOR_H
#ifdef _WIN32
#pragma once
#endif

#include "utlmemory.h"
#include "vstdlib/strtools.h"
template <class T, class A> class CUtlVector
{
public:
	typedef A CAllocator;

protected:
	CAllocator m_Memory;
	int m_Size;
	T *m_pElements;

public:
	CUtlVector( int growSize = 0, int initSize = 0 );
	CUtlVector( T *, int, int );
	~CUtlVector( void );
	CUtlVector &operator=( const CUtlVector & );
	T &operator[]( int );
	const T &operator[]( int ) const;
	T &Element( int );
	const T &Element( int ) const;
	T *Base( void );
	const T *Base( void ) const;
	int Count( void ) const;
	int Size( void ) const;
	bool IsValidIndex( int ) const;
	static int InvalidIndex( void );
	int AddToHead( void );
	int AddToTail( void );
	int InsertBefore( int );
	int InsertAfter( int );
	int AddToHead( const T & );
	int AddToTail( const T & );
	int InsertBefore( int, const T & );
	int InsertAfter( int, const T & );
	int AddMultipleToHead( int );
	int AddMultipleToTail( int, const T * = NULL );
	int InsertMultipleBefore( int, int, const T * = NULL );
	int InsertMultipleAfter( int, int );
	void SetSize( int );
	void SetCount( int );
	void CopyArray( const T *, int );
	void Swap( CUtlVector & );
	int AddVectorToTail( const CUtlVector & );
	int Find( const T & ) const;
	bool HasElement( const T & );
	void EnsureCapacity( int );
	void EnsureCount( int );
	void FastRemove( int );
	void Remove( int );
	void FindAndRemove( const T & );
	void RemoveMultiple( int, int );
	void RemoveAll( void );
	void Purge( void );
	void PurgeAndDeleteElements( void );
	void Compact( void );
	void SetGrowSize( int );
	int NumAllocated( void ) const;
	void Sort( int ( * )( const T *, const T * ) );
	void Sort_s( void *, int ( * )( void *, const T *, const T * ) );

protected:
	CUtlVector( const CUtlVector & );
	void GrowVector( int );
	void ShiftElementsRight( int, int );
	void ShiftElementsLeft( int, int );
	void ResetDbgInfo( void );
};

template <class T, class A> inline T *CUtlVector<T, A>::Base()
{
	return m_Memory.Base();
}

template <class T, class A> inline const T *CUtlVector<T, A>::Base() const
{
	return m_Memory.Base();
}

template <class T, class A> inline void CUtlVector<T, A>::ResetDbgInfo()
{
	m_pElements = Base();
}

template <class T, class A>
inline CUtlVector<T, A>::CUtlVector( int growSize, int initSize ) : m_Memory( growSize, initSize ), m_Size( 0 )
{
	ResetDbgInfo();
}

template <class T, class A> inline CUtlVector<T, A>::~CUtlVector()
{
	Purge();
}

template <class T, class A> void CUtlVector<T, A>::SetGrowSize( int size )
{
	m_Memory.SetGrowSize( size );
}

template <class T, class A> inline T &CUtlVector<T, A>::operator[]( int i )
{
	return Base()[i];
}

template <class T, class A> inline const T &CUtlVector<T, A>::operator[]( int i ) const
{
	return Base()[i];
}

template <class T, class A> inline T &CUtlVector<T, A>::Element( int i )
{
	return Base()[i];
}

template <class T, class A> inline const T &CUtlVector<T, A>::Element( int i ) const
{
	return Base()[i];
}

template <class T, class A> inline int CUtlVector<T, A>::Count() const
{
	return m_Size;
}

template <class T, class A> inline int CUtlVector<T, A>::Size() const
{
	return m_Size;
}

template <class T, class A> inline int CUtlVector<T, A>::NumAllocated() const
{
	return m_Memory.NumAllocated();
}

template <class T, class A> inline bool CUtlVector<T, A>::IsValidIndex( int i ) const
{
	return i >= 0 && i < m_Size;
}

template <class T, class A> void CUtlVector<T, A>::GrowVector( int num )
{
	if ( m_Size + num > m_Memory.NumAllocated() )
	{
		m_Memory.Grow( m_Size + num - m_Memory.NumAllocated() );
	}
	m_Size += num;
	ResetDbgInfo();
}

template <class T, class A> inline void CUtlVector<T, A>::SetCount( int count )
{
	SetSize( count );
}

template <class T, class A> void CUtlVector<T, A>::SetSize( int size )
{
	RemoveAll();
	AddMultipleToTail( size );
}

template <class T, class A> void CUtlVector<T, A>::EnsureCapacity( int num )
{
	m_Memory.EnsureCapacity( num );
	ResetDbgInfo();
}

template <class T, class A> void CUtlVector<T, A>::EnsureCount( int num )
{
	if ( m_Size < num )
		AddMultipleToTail( num - m_Size );
}

template <class T, class A> void CUtlVector<T, A>::ShiftElementsRight( int elem, int num )
{
	int numToMove = m_Size - elem - num;
	if ( numToMove > 0 && num > 0 )
	{
		Q_memmove( &Element( elem + num ), &Element( elem ), numToMove * sizeof( T ) );
	}
}

template <class T, class A> void CUtlVector<T, A>::ShiftElementsLeft( int elem, int num )
{
	int numToMove = m_Size - elem - num;
	if ( numToMove > 0 && num > 0 )
	{
		Q_memmove( &Element( elem ), &Element( elem + num ), numToMove * sizeof( T ) );
	}
}

template <class T, class A> inline int CUtlVector<T, A>::AddToHead()
{
	return InsertBefore( 0 );
}

template <class T, class A> inline int CUtlVector<T, A>::AddToHead( const T &src )
{
	return InsertBefore( 0, src );
}

template <class T, class A> inline int CUtlVector<T, A>::AddToTail()
{
	return InsertBefore( m_Size );
}

template <class T, class A> inline int CUtlVector<T, A>::AddToTail( const T &src )
{
	return InsertBefore( m_Size, src );
}

template <class T, class A> int CUtlVector<T, A>::InsertBefore( int elem )
{
	GrowVector( 1 );
	ShiftElementsRight( elem, 1 );
	Construct( &Element( elem ) );
	return elem;
}

template <class T, class A> int CUtlVector<T, A>::InsertBefore( int elem, const T &src )
{
	GrowVector( 1 );
	ShiftElementsRight( elem, 1 );
	CopyConstruct( &Element( elem ), src );
	return elem;
}

template <class T, class A> inline int CUtlVector<T, A>::AddMultipleToTail( int num, const T *pToCopy )
{
	return InsertMultipleBefore( m_Size, num, pToCopy );
}

template <class T, class A> void CUtlVector<T, A>::CopyArray( const T *pArray, int size )
{
	SetSize( size );
	for ( int i = 0; i < size; ++i )
		Element( i ) = pArray[i];
}

template <class T, class A> inline int CUtlVector<T, A>::InsertMultipleBefore( int elem, int num, const T *pToInsert )
{
	if ( !num )
	{
		return elem;
	}
	GrowVector( num );
	ShiftElementsRight( elem, num );
	for ( int i = 0; i < num; i++ )
		Construct( &Element( elem + i ) );
	if ( pToInsert )
	{
		for ( int i = 0; i < num; i++ )
			Element( elem + i ) = pToInsert[i];
	}
	return elem;
}

template <class T, class A> int CUtlVector<T, A>::Find( const T &src ) const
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

template <class T, class A> bool CUtlVector<T, A>::HasElement( const T &src )
{
	return Find( src ) >= 0;
}

template <class T, class A> void CUtlVector<T, A>::FindAndRemove( const T &src )
{
	int elem = Find( src );
	if ( elem != -1 )
	{
		Remove( elem );
	}
}

template <class T, class A> void CUtlVector<T, A>::Remove( int elem )
{
	Destruct( &Element( elem ) );
	ShiftElementsLeft( elem, 1 );
	m_Size--;
}

template <class T, class A> void CUtlVector<T, A>::FastRemove( int elem )
{
	Element( elem ).~T();
	if ( elem != m_Size - 1 )
	{
		memcpy( &Element( elem ), &Element( m_Size - 1 ), sizeof( T ) );
	}
	--m_Size;
}

template <class T, class A> void CUtlVector<T, A>::RemoveMultiple( int elem, int num )
{
	for ( int i = 0; i < num; ++i )
		Element( elem + i ).~T();
	ShiftElementsLeft( elem, num );
	m_Size -= num;
}

template <class T, class A> void CUtlVector<T, A>::RemoveAll()
{
	for ( int i = m_Size; --i >= 0; )
	{
		Destruct( &Element( i ) );
	}
	m_Size = 0;
}

template <class T, class A> inline void CUtlVector<T, A>::Purge()
{
	RemoveAll();
	m_Memory.Purge();
	ResetDbgInfo();
}

template <class T, class A> void CUtlVector<T, A>::PurgeAndDeleteElements()
{
	for ( int i = 0; i < m_Size; ++i )
		delete Element( i );
	Purge();
}

#endif // TIER1_UTLVECTOR_H
