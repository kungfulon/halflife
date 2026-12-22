#ifndef UTLRBTREE_H
#define UTLRBTREE_H
#ifdef _WIN32
#pragma once
#endif

#include <steam/steamtypes.h>
#include "minmax.h"
#include "UtlMemory.h"
#include <stdio.h>
#include <new>

template< class T, class I = int >
class CUtlRBTree
{
public:
	typedef bool (*LessFunc_t)( const T &, const T & );

protected:
	struct Links_t
	{
		I m_Left;
		I m_Right;
		I m_Parent;
		I m_Tag;
	};
	struct Node_t : public Links_t
	{
		T m_Data;
	};
	enum NodeColor_t
	{
		RED = 0,
		BLACK = 1
	};

public:
	CUtlRBTree(int growSize = 0, int initSize = 0, LessFunc_t lessfunc = NULL);
	~CUtlRBTree();
	T & Element(I i);
	const T & Element(I i) const;
	T & operator[](I i);
	const T & operator[](I i) const;
	I Root() const;
	unsigned int Count() const;
	I MaxElement() const;
	I Parent(I i) const;
	I LeftChild(I i) const;
	I RightChild(I i) const;
	bool IsLeftChild(I i) const;
	bool IsRightChild(I i) const;
	bool IsRoot(I i) const;
	bool IsLeaf(I arg1) const;
	bool IsValidIndex(I i) const;
	bool IsValid() const;
	static I InvalidIndex();
	int Depth(I arg1) const;
	int Depth() const;
	void SetLessFunc( LessFunc_t func );
	I NewNode();
	I Insert(const T & arg1);
	I Find(const T & arg1) const;
	void RemoveAt(I elem);
	void Remove(const T & arg1);
	void RemoveAll();
	void FreeNode(I i);
	I FirstInorder() const;
	I NextInorder(I i) const;
	I PrevInorder(I arg1) const;
	I LastInorder() const;
	I FirstPreorder() const;
	I NextPreorder(I arg1) const;
	I PrevPreorder(I arg1) const;
	I LastPreorder() const;
	I FirstPostorder() const;
	I NextPostorder(I arg1) const;
protected:
	void SetParent(I i, I parent);
	void SetLeftChild(I i, I child);
	void SetRightChild(I i, I child);
	const Links_t & Links(I i) const;
	Links_t & Links(I i);
	bool IsRed(I i) const;
	bool IsBlack(I i) const;
	NodeColor_t Color(I i) const;
	void SetColor(I i, NodeColor_t c);
	void RotateLeft(I elem);
	void RotateRight(I elem);
	void InsertRebalance(I elem);
	void RemoveRebalance(I elem);
	I InsertAt(I parent, bool leftchild);
	CUtlRBTree(const CUtlRBTree<T, I> & arg1);
	I CreateInsertedNode(const T & arg1);
	void ResetDbgInfo();

protected:
	LessFunc_t m_LessFunc;
	CUtlMemory<Node_t> m_Elements;
	I m_Root;
	I m_NumElements;
	I m_FirstFree;
	I m_TotalElements;
};

// Template operations recovered from the original utlrbtree.h declarations.
// Keep its inline specifiers: they affect GCC 5 helper emission and inlining.
template< class T, class I >
CUtlRBTree<T, I>::CUtlRBTree( int growSize, int initSize, LessFunc_t lessfunc )
	: m_LessFunc( lessfunc ), m_Elements( growSize, initSize ), m_Root( InvalidIndex() ),
	  m_NumElements( 0 ), m_FirstFree( InvalidIndex() ), m_TotalElements( 0 )
{
	ResetDbgInfo();
}

// Recovered from the original utlrbtree.h:1132 inline expansion.
template< class T, class I >
void CUtlRBTree<T, I>::SetLessFunc( LessFunc_t func )
{
	if ( !m_LessFunc )
	{
		m_LessFunc = func;
	}
}

template< class T, class I >
CUtlRBTree<T, I>::~CUtlRBTree()
{
}

template< class T, class I >
I CUtlRBTree<T, I>::InvalidIndex() { return (I)-1; }

template< class T, class I >
inline T &CUtlRBTree<T, I>::Element( I i ) { return m_Elements[i].m_Data; }

template< class T, class I >
inline const T &CUtlRBTree<T, I>::Element( I i ) const { return m_Elements[i].m_Data; }

template< class T, class I >
inline T &CUtlRBTree<T, I>::operator[]( I i ) { return Element( i ); }

template< class T, class I >
inline const T &CUtlRBTree<T, I>::operator[]( I i ) const { return Element( i ); }

template< class T, class I >
inline I CUtlRBTree<T, I>::Root() const { return m_Root; }

template< class T, class I >
inline unsigned int CUtlRBTree<T, I>::Count() const { return m_NumElements; }

template< class T, class I >
inline I CUtlRBTree<T, I>::MaxElement() const { return m_TotalElements; }

template< class T, class I >
inline const typename CUtlRBTree<T, I>::Links_t &CUtlRBTree<T, I>::Links( I i ) const
{
	static Links_t s_Sentinel = { InvalidIndex(), InvalidIndex(), InvalidIndex(), BLACK };
	return *(( i == InvalidIndex() ) ? &s_Sentinel : (const Links_t *)&m_Elements[i]);
}

template< class T, class I >
inline typename CUtlRBTree<T, I>::Links_t &CUtlRBTree<T, I>::Links( I i )
{
	return m_Elements[i];
}

template< class T, class I >
inline I CUtlRBTree<T, I>::Parent( I i ) const { return Links( i ).m_Parent; }

template< class T, class I >
inline I CUtlRBTree<T, I>::LeftChild( I i ) const { return Links( i ).m_Left; }

template< class T, class I >
inline I CUtlRBTree<T, I>::RightChild( I i ) const { return Links( i ).m_Right; }

template< class T, class I >
inline void CUtlRBTree<T, I>::SetParent( I i, I parent ) { Links( i ).m_Parent = parent; }

template< class T, class I >
inline void CUtlRBTree<T, I>::SetLeftChild( I i, I child ) { Links( i ).m_Left = child; }

template< class T, class I >
inline void CUtlRBTree<T, I>::SetRightChild( I i, I child ) { Links( i ).m_Right = child; }

template< class T, class I >
inline bool CUtlRBTree<T, I>::IsLeftChild( I i ) const { return i == LeftChild( Parent( i ) ); }

template< class T, class I >
inline bool CUtlRBTree<T, I>::IsRightChild( I i ) const { return i == RightChild( Parent( i ) ); }

template< class T, class I >
inline bool CUtlRBTree<T, I>::IsRoot( I i ) const { return i == m_Root; }

template< class T, class I >
inline bool CUtlRBTree<T, I>::IsLeaf( I elem ) const
{
	return LeftChild( elem ) == InvalidIndex() && RightChild( elem ) == InvalidIndex();
}

template< class T, class I >
inline bool CUtlRBTree<T, I>::IsValidIndex( I i ) const
{
	return LeftChild( i ) != i;
}

template< class T, class I >
inline typename CUtlRBTree<T, I>::NodeColor_t CUtlRBTree<T, I>::Color( I i ) const
{
	return (NodeColor_t)Links( i ).m_Tag;
}

template< class T, class I >
inline bool CUtlRBTree<T, I>::IsRed( I i ) const { return Links( i ).m_Tag == RED; }

template< class T, class I >
inline bool CUtlRBTree<T, I>::IsBlack( I i ) const { return Links( i ).m_Tag == BLACK; }

template< class T, class I >
inline void CUtlRBTree<T, I>::SetColor( I i, NodeColor_t c ) { Links( i ).m_Tag = c; }

template< class T, class I >
inline void CUtlRBTree<T, I>::ResetDbgInfo() {}

template< class T, class I >
inline bool CUtlRBTree<T, I>::IsValid() const { return m_LessFunc != NULL; }

template< class T, class I >
I CUtlRBTree<T, I>::NewNode()
{
	I newElem;
	if ( m_FirstFree == InvalidIndex() )
	{
		if ( m_Elements.NumAllocated() == (int)m_TotalElements )
		{
			m_Elements.Grow();
		}
		newElem = m_TotalElements++;
	}
	else
	{
		newElem = m_FirstFree;
		m_FirstFree = RightChild( newElem );
	}
	Construct( &Element( newElem ) );
	return newElem;
}

template< class T, class I >
I CUtlRBTree<T, I>::InsertAt( I parent, bool leftchild )
{
	I i = NewNode();
	Links_t &elem = Links( i );
	elem.m_Parent = parent;
	elem.m_Left = elem.m_Right = InvalidIndex();
	elem.m_Tag = RED;
	if ( parent != InvalidIndex() )
	{
		if ( leftchild )
			Links( parent ).m_Left = i;
		else
			Links( parent ).m_Right = i;
	}
	else
	{
		m_Root = i;
	}
	InsertRebalance( i );
	++m_NumElements;
	return i;
}

template< class T, class I >
I CUtlRBTree<T, I>::CreateInsertedNode( const T &insert )
{
	I current = m_Root;
	I parent = InvalidIndex();
	bool leftchild = false;
	while ( current != InvalidIndex() )
	{
		parent = current;
		if ( m_LessFunc( insert, Element( current ) ) )
		{
			leftchild = true;
			current = LeftChild( current );
		}
		else
		{
			leftchild = false;
			current = RightChild( current );
		}
	}
	return InsertAt( parent, leftchild );
}

template< class T, class I >
I CUtlRBTree<T, I>::Insert( const T &insert )
{
	I newnode = CreateInsertedNode( insert );
	CopyConstruct( &Element( newnode ), insert );
	return newnode;
}

template< class T, class I >
I CUtlRBTree<T, I>::Find( const T &search ) const
{
	I current = m_Root;
	while ( current != InvalidIndex() )
	{
		if ( m_LessFunc( search, Element( current ) ) )
		{
			current = LeftChild( current );
		}
		else if ( m_LessFunc( Element( current ), search ) )
		{
			current = RightChild( current );
		}
		else
		{
			break;
		}
	}
	return current;
}

template< class T, class I >
void CUtlRBTree<T, I>::RotateLeft( I elem )
{
	I rightchild = RightChild( elem );
	SetRightChild( elem, LeftChild( rightchild ) );
	if ( LeftChild( rightchild ) != InvalidIndex() )
	{
		SetParent( LeftChild( rightchild ), elem );
	}
	if ( rightchild != InvalidIndex() )
	{
		SetParent( rightchild, Parent( elem ) );
	}
	if ( !IsRoot( elem ) )
	{
		if ( IsLeftChild( elem ) )
		{
			SetLeftChild( Parent( elem ), rightchild );
		}
		else
		{
			SetRightChild( Parent( elem ), rightchild );
		}
	}
	else
	{
		m_Root = rightchild;
	}
	SetLeftChild( rightchild, elem );
	if ( elem != InvalidIndex() )
	{
		SetParent( elem, rightchild );
	}
}

template< class T, class I >
void CUtlRBTree<T, I>::RotateRight( I elem )
{
	I leftchild = LeftChild( elem );
	SetLeftChild( elem, RightChild( leftchild ) );
	if ( RightChild( leftchild ) != InvalidIndex() )
	{
		SetParent( RightChild( leftchild ), elem );
	}
	if ( leftchild != InvalidIndex() )
	{
		SetParent( leftchild, Parent( elem ) );
	}
	if ( !IsRoot( elem ) )
	{
		if ( IsRightChild( elem ) )
		{
			SetRightChild( Parent( elem ), leftchild );
		}
		else
		{
			SetLeftChild( Parent( elem ), leftchild );
		}
	}
	else
	{
		m_Root = leftchild;
	}
	SetRightChild( leftchild, elem );
	if ( elem != InvalidIndex() )
	{
		SetParent( elem, leftchild );
	}
}

template< class T, class I >
void CUtlRBTree<T, I>::InsertRebalance( I elem )
{
	while ( !IsRoot( elem ) && Color( Parent( elem ) ) == RED )
	{
		I parent = Parent( elem );
		I grandparent = Parent( parent );
		if ( IsLeftChild( parent ) )
		{
			I uncle = RightChild( grandparent );
			if ( IsRed( uncle ) )
			{
				SetColor( parent, BLACK );
				SetColor( uncle, BLACK );
				SetColor( grandparent, RED );
				elem = grandparent;
			}
			else
			{
				if ( IsRightChild( elem ) )
				{
					elem = parent;
					RotateLeft( elem );
					parent = Parent( elem );
					grandparent = Parent( parent );
				}
				SetColor( parent, BLACK );
				SetColor( grandparent, RED );
				RotateRight( grandparent );
			}
		}
		else
		{
			I uncle = LeftChild( grandparent );
			if ( IsRed( uncle ) )
			{
				SetColor( parent, BLACK );
				SetColor( uncle, BLACK );
				SetColor( grandparent, RED );
				elem = grandparent;
			}
			else
			{
				if ( IsLeftChild( elem ) )
				{
					elem = parent;
					RotateRight( elem );
					parent = Parent( elem );
					grandparent = Parent( parent );
				}
				SetColor( parent, BLACK );
				SetColor( grandparent, RED );
				RotateLeft( grandparent );
			}
		}
	}
	SetColor( m_Root, BLACK );
}

template< class T, class I >
void CUtlRBTree<T, I>::FreeNode( I i )
{
	Destruct( &Element( i ) );
	SetLeftChild( i, i );
	SetRightChild( i, m_FirstFree );
	--m_NumElements;
	m_FirstFree = i;
}

template< class T, class I >
void CUtlRBTree<T, I>::RemoveAt( I elem )
{
	if ( elem != InvalidIndex() )
	{
		I x, y;
		if ( LeftChild( elem ) == InvalidIndex() || RightChild( elem ) == InvalidIndex() )
		{
			y = elem;
		}
		else
		{
			y = RightChild( elem );
			while ( LeftChild( y ) != InvalidIndex() )
			{
				y = LeftChild( y );
			}
		}
		if ( LeftChild( y ) != InvalidIndex() )
		{
			x = LeftChild( y );
		}
		else
		{
			x = RightChild( y );
		}
		if ( x != InvalidIndex() ) SetParent( x, Parent( y ) );
		if ( !IsRoot( y ) )
		{
			if ( IsLeftChild( y ) ) SetLeftChild( Parent( y ), x );
			else SetRightChild( Parent( y ), x );
		}
		else
		{
			m_Root = x;
		}
		NodeColor_t ycolor = Color( y );
		if ( y != elem )
		{
			SetParent( y, Parent( elem ) );
			SetRightChild( y, RightChild( elem ) );
			SetLeftChild( y, LeftChild( elem ) );
			if ( !IsRoot( elem ) )
			{
				if ( IsLeftChild( elem ) ) SetLeftChild( Parent( elem ), y );
				else SetRightChild( Parent( elem ), y );
			}
			else
			{
				m_Root = y;
			}
			if ( LeftChild( y ) != InvalidIndex() ) SetParent( LeftChild( y ), y );
			if ( RightChild( y ) != InvalidIndex() ) SetParent( RightChild( y ), y );
			SetColor( y, Color( elem ) );
		}
		if ( x != InvalidIndex() && ycolor == BLACK ) RemoveRebalance( x );
		FreeNode( elem );
	}
}

template< class T, class I >
void CUtlRBTree<T, I>::RemoveRebalance( I elem )
{
	while ( elem != m_Root && IsBlack( elem ) )
	{
		I parent = Parent( elem );
		if ( elem == LeftChild( parent ) )
		{
			I sibling = RightChild( parent );
			if ( IsRed( sibling ) )
			{
				SetColor( sibling, BLACK );
				SetColor( parent, RED );
				RotateLeft( parent );
				parent = Parent( elem );
				sibling = RightChild( parent );
			}
			if ( IsBlack( LeftChild( sibling ) ) && IsBlack( RightChild( sibling ) ) )
			{
				if ( sibling != InvalidIndex() ) SetColor( sibling, RED );
				elem = parent;
			}
			else
			{
				if ( IsBlack( RightChild( sibling ) ) )
				{
					SetColor( LeftChild( sibling ), BLACK );
					SetColor( sibling, RED );
					RotateRight( sibling );
					parent = Parent( elem );
					sibling = RightChild( parent );
				}
				SetColor( sibling, Color( parent ) );
				SetColor( parent, BLACK );
				SetColor( RightChild( sibling ), BLACK );
				RotateLeft( parent );
				elem = m_Root;
			}
		}
		else
		{
			I sibling = LeftChild( parent );
			if ( IsRed( sibling ) )
			{
				SetColor( sibling, BLACK );
				SetColor( parent, RED );
				RotateRight( parent );
				parent = Parent( elem );
				sibling = LeftChild( parent );
			}
			if ( IsBlack( RightChild( sibling ) ) && IsBlack( LeftChild( sibling ) ) )
			{
				if ( sibling != InvalidIndex() ) SetColor( sibling, RED );
				elem = parent;
			}
			else
			{
				if ( IsBlack( LeftChild( sibling ) ) )
				{
					SetColor( RightChild( sibling ), BLACK );
					SetColor( sibling, RED );
					RotateLeft( sibling );
					parent = Parent( elem );
					sibling = LeftChild( parent );
				}
				SetColor( sibling, Color( parent ) );
				SetColor( parent, BLACK );
				SetColor( LeftChild( sibling ), BLACK );
				RotateRight( parent );
				elem = m_Root;
			}
		}
	}
	SetColor( elem, BLACK );
}

template< class T, class I >
void CUtlRBTree<T, I>::RemoveAll()
{
	I prev = InvalidIndex();
	for ( int i = m_TotalElements; --i >= 0; )
	{
		I idx = (I)i;
		if ( IsValidIndex( idx ) )
		{
			Destruct( &Element( idx ) );
		}
		SetRightChild( idx, prev );
		SetLeftChild( idx, idx );
		prev = idx;
	}
	m_FirstFree = m_TotalElements ? 0 : InvalidIndex();
	m_Root = InvalidIndex();
	m_NumElements = 0;
}

template< class T, class I >
I CUtlRBTree<T, I>::FirstInorder() const
{
	I i = m_Root;
	while ( LeftChild( i ) != InvalidIndex() ) i = LeftChild( i );
	return i;
}

template< class T, class I >
I CUtlRBTree<T, I>::NextInorder( I i ) const
{
	if ( RightChild( i ) != InvalidIndex() )
	{
		i = RightChild( i );
		while ( LeftChild( i ) != InvalidIndex() ) i = LeftChild( i );
		return i;
	}
	I parent = Parent( i );
	while ( IsRightChild( i ) )
	{
		i = parent;
		if ( i == InvalidIndex() ) break;
		parent = Parent( i );
	}
	return parent;
}

template< class T, class I >
I CUtlRBTree<T, I>::LastInorder() const
{
	I i = m_Root;
	while ( RightChild( i ) != InvalidIndex() ) i = RightChild( i );
	return i;
}

#endif // UTLRBTREE_H
