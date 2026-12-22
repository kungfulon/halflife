#ifndef TIER1_UTLMAP_H
#define TIER1_UTLMAP_H
#ifdef _WIN32
#pragma once
#endif

#include "utlrbtree.h"

template <class K, class T, class I = int> class CUtlMap
{
public:
	typedef K KeyType_t;
	typedef T ElemType_t;
	typedef I IndexType_t;
	typedef bool ( *LessFunc_t )( const K &, const K & );

	CUtlMap( int growSize = 0, int initSize = 0, LessFunc_t lessfunc = NULL )
		: m_Tree( growSize, initSize, CKeyLess( lessfunc ) ) {}
	CUtlMap( LessFunc_t lessfunc ) : m_Tree( 0, 0, CKeyLess( lessfunc ) ) {}

	T &Element( I i ) { return m_Tree.Element( i ).elem; }
	const T &Element( I i ) const { return m_Tree.Element( i ).elem; }
	T &operator[]( I i ) { return m_Tree.Element( i ).elem; }
	const T &operator[]( I i ) const { return m_Tree.Element( i ).elem; }
	K &Key( I i ) { return m_Tree[i].key; }
	const K &Key( I i ) const { return m_Tree[i].key; }

	unsigned int Count() const { return m_Tree.Count(); }
	I MaxElement() const { return m_Tree.MaxElement(); }
	bool IsValidIndex( I i ) const { return m_Tree.IsValidIndex( i ); }
	bool IsValid() const { return m_Tree.IsValid(); }
	static I InvalidIndex() { return CTree::InvalidIndex(); }
	void SetLessFunc( LessFunc_t func ) { m_Tree.SetLessFunc( CKeyLess( func ) ); }

	I Insert( const K &key, const T &elem )
	{
		Node_t node;
		node.key = key;
		node.elem = elem;
		return m_Tree.Insert( node, false );
	}

	I Insert( const K &key )
	{
		Node_t node;
		node.key = key;
		return m_Tree.Insert( node, false );
	}

	I InsertWithDupes( const K &key, const T &elem )
	{
		Node_t node;
		node.key = key;
		node.elem = elem;
		return m_Tree.Insert( node, true );
	}

	I Find( const K &key ) const
	{
		Node_t dummyNode;
		dummyNode.key = key;
		return m_Tree.Find( dummyNode );
	}

	void RemoveAt( I i ) { m_Tree.RemoveAt( i ); }
	void RemoveAll() { m_Tree.RemoveAll(); }
	I FirstInorder() const { return m_Tree.FirstInorder(); }
	I NextInorder( I i ) const { return m_Tree.NextInorder( i ); }

protected:
	struct Node_t
	{
		KeyType_t key;
		ElemType_t elem;
	};

	class CKeyLess
	{
	public:
		CKeyLess( LessFunc_t func ) : m_LessFunc( func ) {}
		bool operator!() const { return !m_LessFunc; }
		bool operator()( const Node_t &lhs, const Node_t &rhs ) const
		{
			return m_LessFunc( lhs.key, rhs.key );
		}

		LessFunc_t m_LessFunc;
	};

	typedef CUtlRBTree<Node_t, I, CKeyLess> CTree;
	CTree *AccessTree() { return &m_Tree; }
	CTree m_Tree;
};

#endif // TIER1_UTLMAP_H
