#ifndef TIER1_UTLRBTREE_H
#define TIER1_UTLRBTREE_H
#ifdef _WIN32
#pragma once
#endif

#if defined( VSTDLIB_DLL_EXPORT ) || defined( CHROMEHTML_DLL )
#include "utlmemory.h"
#else
#include "UtlMemory.h"
#endif
#include <new>

template< class T >
class CDefOps
{
public:
	static bool LessFunc( const T &lhs, const T &rhs ) { return lhs < rhs; }
};

template< class RBTREE_T >
void SetDefLessFunc( RBTREE_T &RBTree )
{
	RBTree.SetLessFunc( CDefOps<typename RBTREE_T::KeyType_t>::LessFunc );
}

enum CompareOperands_t
{
	k_EEqual = 1,
	k_EGreaterThan = 2,
	k_ELessThan = 4,
	k_EGreaterThanOrEqualTo = k_EGreaterThan | k_EEqual,
	k_ELessThanOrEqualTo = k_ELessThan | k_EEqual
};

template< class T, class I = int, class L = bool (*)( const T &, const T & ) >
class CUtlRBTree
{
public:
	typedef T KeyType_t;
	typedef T ElemType_t;
	typedef L LessFunc_t;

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
	CUtlRBTree(int growSize = 0, int initSize = 0, const LessFunc_t &lessfunc = NULL);
	CUtlRBTree( const LessFunc_t &lessfunc );
	~CUtlRBTree();
	T & Element(I i);
	const T & Element(I i) const;
	T & operator[](I arg1);
	const T & operator[](I arg1) const;
	CUtlRBTree<T, I, L> &operator=( const CUtlRBTree<T, I, L> &tree );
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
	void SetLessFunc( const LessFunc_t &func );
	I NewNode();
	I Insert( const T &insert, bool bInsertDuplicates = true );
	void Insert( const T *elements, int count, bool bInsertDuplicates );
	I Find( const T &search ) const;
	I FindFirst( const T &search ) const;
	I FindClosest( const T &search, CompareOperands_t compare ) const;
	void RemoveAt(I elem);
	bool Remove( const T &search );
	void RemoveAll();
	bool HasElement( const T &search ) const;
	void FreeNode(I i);
	I FirstInorder() const;
	I NextInorder(I arg1) const;
	I PrevInorder(I arg1) const;
	I LastInorder() const;
	I FirstPreorder() const;
	I NextPreorder(I arg1) const;
	I PrevPreorder(I arg1) const;
	I LastPreorder() const;
	I FirstPostorder() const;
	I NextPostorder(I arg1) const;
	void Reinsert( I elem );
	void Swap( CUtlRBTree<T, I, L> &tree );
	void EnsureCapacity( int num );
protected:
	void SetParent(I i, I parent);
	void SetLeftChild(I i, I child);
	void SetRightChild(I i, I child);
	void LinkToParent( I i, I parent, bool isLeft );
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
	CUtlRBTree(const CUtlRBTree<T, I, L> & arg1);
	void FindInsertionPosition( const T &insert, bool bCheckForDuplicates, I &parent, bool &leftchild, bool &isDuplicate );
	void Unlink( I elem );
	void Link( I elem );
	void ResetDbgInfo();

protected:
	LessFunc_t m_LessFunc;
	CUtlMemory<Node_t> m_Elements;
	I m_Root;
	I m_NumElements;
	I m_FirstFree;
	I m_TotalElements;
	Node_t *m_pElements;
};

template< class T, class I, class L >
inline CUtlRBTree<T, I, L>::CUtlRBTree( int growSize, int initSize, const LessFunc_t &lessfunc )
	: m_LessFunc( lessfunc ), m_Elements( growSize, initSize ), m_Root( InvalidIndex() ),
	  m_NumElements( 0 ), m_FirstFree( InvalidIndex() ), m_TotalElements( 0 )
{
	ResetDbgInfo();
}

template< class T, class I, class L >
void CUtlRBTree<T, I, L>::SetLessFunc( const LessFunc_t &func )
{
	if ( !m_LessFunc )
	{
		m_LessFunc = func;
	}
}

template< class T, class I, class L >
inline CUtlRBTree<T, I, L>::~CUtlRBTree()
{
	RemoveAll();
}

template< class T, class I, class L >
inline I CUtlRBTree<T, I, L>::InvalidIndex() { return (I)-1; }

template< class T, class I, class L >
inline T &CUtlRBTree<T, I, L>::Element( I i ) { return m_Elements[i].m_Data; }

template< class T, class I, class L >
inline const T &CUtlRBTree<T, I, L>::Element( I i ) const { return m_Elements[i].m_Data; }

template< class T, class I, class L >
inline T &CUtlRBTree<T, I, L>::operator[]( I i ) { return Element( i ); }

template< class T, class I, class L >
inline const T &CUtlRBTree<T, I, L>::operator[]( I i ) const { return Element( i ); }

template< class T, class I, class L >
inline I CUtlRBTree<T, I, L>::Root() const { return m_Root; }

template< class T, class I, class L >
inline unsigned int CUtlRBTree<T, I, L>::Count() const { return m_NumElements; }

template< class T, class I, class L >
inline I CUtlRBTree<T, I, L>::MaxElement() const { return m_TotalElements; }

template< class T, class I, class L >
inline const typename CUtlRBTree<T, I, L>::Links_t &CUtlRBTree<T, I, L>::Links( I i ) const
{
	static Links_t s_Sentinel = { InvalidIndex(), InvalidIndex(), InvalidIndex(), BLACK };
	return *(( i == InvalidIndex() ) ? &s_Sentinel : (const Links_t *)&m_Elements[i]);
}

template< class T, class I, class L >
inline typename CUtlRBTree<T, I, L>::Links_t &CUtlRBTree<T, I, L>::Links( I i )
{
	return m_Elements[i];
}

template< class T, class I, class L >
inline I CUtlRBTree<T, I, L>::Parent( I i ) const { return Links( i ).m_Parent; }

template< class T, class I, class L >
inline I CUtlRBTree<T, I, L>::LeftChild( I i ) const { return Links( i ).m_Left; }

template< class T, class I, class L >
inline I CUtlRBTree<T, I, L>::RightChild( I i ) const { return Links( i ).m_Right; }

template< class T, class I, class L >
inline void CUtlRBTree<T, I, L>::SetParent( I i, I parent ) { Links( i ).m_Parent = parent; }

template< class T, class I, class L >
inline void CUtlRBTree<T, I, L>::SetLeftChild( I i, I child ) { Links( i ).m_Left = child; }

template< class T, class I, class L >
inline void CUtlRBTree<T, I, L>::SetRightChild( I i, I child ) { Links( i ).m_Right = child; }

template< class T, class I, class L >
inline bool CUtlRBTree<T, I, L>::IsLeftChild( I i ) const { return i == LeftChild( Parent( i ) ); }

template< class T, class I, class L >
inline bool CUtlRBTree<T, I, L>::IsRightChild( I i ) const { return i == RightChild( Parent( i ) ); }

template< class T, class I, class L >
inline bool CUtlRBTree<T, I, L>::IsRoot( I i ) const { return i == m_Root; }

template< class T, class I, class L >
inline bool CUtlRBTree<T, I, L>::IsLeaf( I elem ) const
{
	return LeftChild( elem ) == InvalidIndex() && RightChild( elem ) == InvalidIndex();
}

template< class T, class I, class L >
inline bool CUtlRBTree<T, I, L>::IsValidIndex( I i ) const
{
	if ( i < 0 || i >= MaxElement() )
		return false;

	return LeftChild( i ) != i;
}

template< class T, class I, class L >
inline typename CUtlRBTree<T, I, L>::NodeColor_t CUtlRBTree<T, I, L>::Color( I i ) const
{
	return (NodeColor_t)Links( i ).m_Tag;
}

template< class T, class I, class L >
inline bool CUtlRBTree<T, I, L>::IsRed( I i ) const { return Links( i ).m_Tag == RED; }

template< class T, class I, class L >
inline bool CUtlRBTree<T, I, L>::IsBlack( I i ) const { return Links( i ).m_Tag == BLACK; }

template< class T, class I, class L >
inline void CUtlRBTree<T, I, L>::SetColor( I i, NodeColor_t c ) { Links( i ).m_Tag = c; }

template< class T, class I, class L >
inline void CUtlRBTree<T, I, L>::ResetDbgInfo() { m_pElements = m_Elements.Base(); }

template< class T, class I, class L >
inline bool CUtlRBTree<T, I, L>::IsValid() const { return m_LessFunc != NULL; }

template< class T, class I, class L >
I CUtlRBTree<T, I, L>::NewNode()
{
	I newElem;
	if ( m_FirstFree == InvalidIndex() )
	{
		if ( m_Elements.NumAllocated() == m_TotalElements )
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
	ResetDbgInfo();
	return newElem;
}

template< class T, class I, class L >
I CUtlRBTree<T, I, L>::InsertAt( I parent, bool leftchild )
{
	I i = NewNode();
	LinkToParent( i, parent, leftchild );
	++m_NumElements;
	return i;
}

template< class T, class I, class L >
void CUtlRBTree<T, I, L>::LinkToParent( I i, I parent, bool isLeft )
{
	Links_t &elem = Links( i );
	elem.m_Parent = parent;
	elem.m_Left = elem.m_Right = InvalidIndex();
	elem.m_Tag = RED;
	if ( parent != InvalidIndex() )
	{
		if ( isLeft )
			Links( parent ).m_Left = i;
		else
			Links( parent ).m_Right = i;
	}
	else
	{
		m_Root = i;
	}
	InsertRebalance( i );
}

template< class T, class I, class L >
void CUtlRBTree<T, I, L>::FindInsertionPosition( const T &insert, bool bCheckForDuplicates, I &parent, bool &leftchild, bool &isDuplicate )
{
	isDuplicate = false;

	I current = m_Root;
	parent = InvalidIndex();
	leftchild = false;

	while ( current != InvalidIndex() )
	{
		parent = current;
		if ( m_LessFunc( insert, Element( current ) ) )
		{
			leftchild = true;
			current = LeftChild( current );
		}
		else if ( bCheckForDuplicates && !m_LessFunc( Element( current ), insert ) )
		{
			isDuplicate = true;
			current = InvalidIndex();
		}
		else
		{
			leftchild = false;
			current = RightChild( current );
		}
	}
}

template< class T, class I, class L >
I CUtlRBTree<T, I, L>::Insert( const T &insert, bool bInsertDuplicates )
{
	I parent;
	bool isDuplicate;
	bool leftchild;

	FindInsertionPosition( insert, !bInsertDuplicates, parent, leftchild, isDuplicate );
	if ( bInsertDuplicates || !isDuplicate )
	{
		I newNode = InsertAt( parent, leftchild );
		CopyConstruct( &Element( newNode ), insert );
		return newNode;
	}
	else
	{
		Element( parent ) = insert;
		return parent;
	}
}

template< class T, class I, class L >
I CUtlRBTree<T, I, L>::Find( const T &search ) const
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

template< class T, class I, class L >
void CUtlRBTree<T, I, L>::RotateLeft( I elem )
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

template< class T, class I, class L >
void CUtlRBTree<T, I, L>::RotateRight( I elem )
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

template< class T, class I, class L >
void CUtlRBTree<T, I, L>::InsertRebalance( I elem )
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

template< class T, class I, class L >
void CUtlRBTree<T, I, L>::FreeNode( I i )
{
	SetLeftChild( i, i );
	SetRightChild( i, m_FirstFree );
	m_FirstFree = i;
}

template< class T, class I, class L >
void CUtlRBTree<T, I, L>::Unlink( I elem )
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
	}
}

template< class T, class I, class L >
void CUtlRBTree<T, I, L>::RemoveAt( I elem )
{
	if ( elem != InvalidIndex() )
	{
		Unlink( elem );
		Destruct( &Element( elem ) );
		FreeNode( elem );
		--m_NumElements;
	}
}

template< class T, class I, class L >
bool CUtlRBTree<T, I, L>::Remove( const T &search )
{
	I node = Find( search );
	if ( node != InvalidIndex() )
	{
		RemoveAt( node );
		return true;
	}
	return false;
}

template< class T, class I, class L >
void CUtlRBTree<T, I, L>::RemoveRebalance( I elem )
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

template< class T, class I, class L >
void CUtlRBTree<T, I, L>::RemoveAll()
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

template< class T, class I, class L >
I CUtlRBTree<T, I, L>::FirstInorder() const
{
	I i = m_Root;
	while ( LeftChild( i ) != InvalidIndex() ) i = LeftChild( i );
	return i;
}

template< class T, class I, class L >
I CUtlRBTree<T, I, L>::NextInorder( I i ) const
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
		if ( parent == InvalidIndex() ) return InvalidIndex();
		i = parent;
		parent = Parent( i );
	}
	return parent;
}

template< class T, class I, class L >
I CUtlRBTree<T, I, L>::LastInorder() const
{
	I i = m_Root;
	while ( RightChild( i ) != InvalidIndex() ) i = RightChild( i );
	return i;
}

#endif // TIER1_UTLRBTREE_H
