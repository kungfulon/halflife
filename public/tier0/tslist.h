#ifndef TIER0_TSLIST_H
#define TIER0_TSLIST_H
#ifdef _WIN32
#pragma once
#endif

#include "threadtools.h"

struct __attribute__((aligned(8))) TSLNodeBase_t
{
	TSLNodeBase_t *Next;
};
union __attribute__((aligned(8))) TSLHead_t
{
	struct Value_t
	{
		TSLNodeBase_t *Next;
		int16 Depth;
		int16 Sequence;
	} value;
	struct Value32_t
	{
		TSLNodeBase_t *Next_do_not_use_me;
		int32 DepthAndSequence;
	} value32;
	int64 value64x128;
};

class CTSListBase
{
public:
	CTSListBase();
	~CTSListBase();
	TSLNodeBase_t *Push( TSLNodeBase_t *pNode );
	TSLNodeBase_t *Pop();
	TSLNodeBase_t *Detach();
	TSLHead_t *AccessUnprotected() { return &m_Head; }
	int Count() const { return m_Head.value.Depth; }

private:
	TSLHead_t m_Head;
};

template <class T> class CTSList : public CTSListBase
{
public:
	struct Node_t : public TSLNodeBase_t
	{
		Node_t() {}
		Node_t( const T &item ) : elem( item ) {}
		T elem;
		static void *operator new( size_t size );
		static void operator delete( void *p );
	};

	~CTSList();
	void Purge();
	void RemoveAll();
	Node_t *Push( Node_t *pNode );
	Node_t *Pop();
	void PushItem( const T &item );
	bool PopItem( T *pResult );
	Node_t *Detach();
};

template <class T, bool bOptimizer = false> class CTSQueue
{
public:
	struct __attribute__((aligned(8))) Node_t
	{
		static void *operator new( size_t size );
		static void operator delete( void *p );
		Node_t() {}
		Node_t( const T &init ) : elem( init ) {}
		Node_t *pNext;
		T elem;
	};

	union __attribute__((aligned(8))) NodeLink_t
	{
		struct Value_t
		{
			Node_t *pNode;
			intp sequence;
		} value;
		int64 value64x128;
	};

	CTSQueue();
	~CTSQueue();
	void Purge();
	void RemoveAll();
	bool ValidateQueue();
	void FinishPush( Node_t *, const NodeLink_t & );
	Node_t *Push( Node_t *pNode );
	Node_t *Pop();
	void FreeNode( Node_t *pNode );
	void PushItem( const T &item );
	bool PopItem( T *pResult );
	int Count() const { return m_Count; }

private:
	Node_t *End() { return (Node_t *)this; }
	Node_t *InterlockedCompareExchangeNode( Node_t *volatile *, Node_t *, Node_t * );
	bool InterlockedCompareExchangeNodeLink( volatile NodeLink_t *, const NodeLink_t &, const NodeLink_t & );

	NodeLink_t m_Head;
	NodeLink_t m_Tail;
	CInterlockedInt m_Count;
	CTSListBase m_FreeNodes;
};

#include "memalloc.h"

bool ThreadInterlockedAssignIf64( volatile int64 *pDest, int64 value, int64 comperand );

inline bool ThreadInterlockedAssignIf64x128( volatile int64 *pDest, const int64 value, const int64 comperand )
{
	return ThreadInterlockedAssignIf64( pDest, value, comperand );
}

inline void ThreadPause()
{
	__asm__ __volatile__( "pause" : : );
}

inline CTSListBase::CTSListBase()
{
	m_Head.value64x128 = 0;
}

inline CTSListBase::~CTSListBase()
{
	Detach();
}

inline TSLNodeBase_t *CTSListBase::Push( TSLNodeBase_t *pNode )
{
	TSLHead_t oldHead;
	TSLHead_t newHead;
	newHead.value.Next = pNode;
	for ( ;; )
	{
		oldHead.value64x128 = m_Head.value64x128;
		pNode->Next = oldHead.value.Next;
		newHead.value32.DepthAndSequence = oldHead.value32.DepthAndSequence + 0x10001;
		if ( ThreadInterlockedAssignIf64x128( &m_Head.value64x128, newHead.value64x128, oldHead.value64x128 ) )
			return oldHead.value.Next;

		ThreadPause();
	}
}

inline TSLNodeBase_t *CTSListBase::Pop()
{
	TSLHead_t oldHead;
	TSLHead_t newHead;
	for ( ;; )
	{
		oldHead.value64x128 = m_Head.value64x128;
		if ( !oldHead.value.Next )
			return NULL;

		newHead.value.Next = oldHead.value.Next->Next;
		newHead.value32.DepthAndSequence = oldHead.value32.DepthAndSequence - 1;
		if ( ThreadInterlockedAssignIf64x128( &m_Head.value64x128, newHead.value64x128, oldHead.value64x128 ) )
			return oldHead.value.Next;

		ThreadPause();
	}
}

inline TSLNodeBase_t *CTSListBase::Detach()
{
	TSLHead_t oldHead;
	TSLHead_t newHead;
	do
	{
		ThreadPause();
		oldHead.value64x128 = m_Head.value64x128;
		if ( !oldHead.value.Next )
			return NULL;
		newHead.value.Next = NULL;
		newHead.value.Depth = 0;
		newHead.value.Sequence = oldHead.value.Sequence;
	} while ( !ThreadInterlockedAssignIf64x128( &m_Head.value64x128, newHead.value64x128, oldHead.value64x128 ) );
	return oldHead.value.Next;
}

template <class T> inline void *CTSList<T>::Node_t::operator new( size_t size )
{
	Node_t *pNode = (Node_t *)MemAlloc_AllocAligned( size, 8, __FILE__, __LINE__, true );
	return pNode;
}

template <class T> inline void CTSList<T>::Node_t::operator delete( void *p )
{
	MemAlloc_FreeAligned( p );
}

template <class T> inline CTSList<T>::~CTSList()
{
	Purge();
}

template <class T> inline void CTSList<T>::Purge()
{
	Node_t *pCurrent = Detach();
	while ( pCurrent )
	{
		Node_t *pNext = (Node_t *)pCurrent->Next;
		delete pCurrent;
		pCurrent = pNext;
	}
}

template <class T> inline typename CTSList<T>::Node_t *CTSList<T>::Push( Node_t *pNode )
{
	return (Node_t *)CTSListBase::Push( pNode );
}

template <class T> inline typename CTSList<T>::Node_t *CTSList<T>::Pop()
{
	return (Node_t *)CTSListBase::Pop();
}

template <class T> inline void CTSList<T>::PushItem( const T &init )
{
	Push( new Node_t( init ) );
}

template <class T> inline bool CTSList<T>::PopItem( T *pResult )
{
	Node_t *pNode = Pop();
	if ( !pNode )
		return false;
	*pResult = pNode->elem;
	delete pNode;
	return true;
}

template <class T> inline typename CTSList<T>::Node_t *CTSList<T>::Detach()
{
	return (Node_t *)CTSListBase::Detach();
}

template <class T, bool b> inline void *CTSQueue<T, b>::Node_t::operator new( size_t size )
{
	Node_t *pNode = (Node_t *)MemAlloc_AllocAligned( size, 8 );
	return pNode;
}

template <class T, bool b> inline void CTSQueue<T, b>::Node_t::operator delete( void *p )
{
	MemAlloc_FreeAligned( p );
}

template <class T, bool b> inline CTSQueue<T, b>::CTSQueue()
{
	m_Count = 0;
	m_Head.value.sequence = m_Tail.value.sequence = 0;
	m_Head.value.pNode = m_Tail.value.pNode = new Node_t;
	m_Head.value.pNode->pNext = End();
}

template <class T, bool b> inline CTSQueue<T, b>::~CTSQueue()
{
	Purge();
	delete m_Head.value.pNode;
}

template <class T, bool b> inline void CTSQueue<T, b>::Purge()
{
	Node_t *pNode;
	while ( ( pNode = Pop() ) != NULL )
		delete pNode;

	while ( ( pNode = (Node_t *)m_FreeNodes.Pop() ) != NULL )
		delete pNode;

	m_Head.value.sequence = m_Tail.value.sequence = 0;
}

template <class T, bool b> inline void CTSQueue<T, b>::FinishPush( Node_t *pNode, const NodeLink_t &oldTail )
{
	NodeLink_t newTail;
	newTail.value.pNode = pNode;
	newTail.value.sequence = oldTail.value.sequence + 1;
	InterlockedCompareExchangeNodeLink( &m_Tail, newTail, oldTail );
}

template <class T, bool b> inline typename CTSQueue<T, b>::Node_t *CTSQueue<T, b>::Push( Node_t *pNode )
{
	pNode->pNext = End();
	NodeLink_t oldTail;
	for ( ;; )
	{
		oldTail.value.sequence = m_Tail.value.sequence;
		oldTail.value.pNode = m_Tail.value.pNode;
		if ( InterlockedCompareExchangeNode( &oldTail.value.pNode->pNext, pNode, End() ) == End() )
			break;

		FinishPush( oldTail.value.pNode->pNext, oldTail );
	}

	FinishPush( pNode, oldTail );
	m_Count++;
	return oldTail.value.pNode;
}

template <class T, bool b> inline typename CTSQueue<T, b>::Node_t *CTSQueue<T, b>::Pop()
{
	NodeLink_t *volatile pHead = &m_Head;
	NodeLink_t *volatile pTail = &m_Tail;
	Node_t *volatile *pHeadNode = &m_Head.value.pNode;
	volatile intp *volatile pHeadSequence = &m_Head.value.sequence;
	Node_t *volatile *pTailNode = &pTail->value.pNode;
	NodeLink_t head;
	NodeLink_t newHead;
	Node_t *pNext;
	int tailSequence;
	T elem;

	for ( ;; )
	{
		head.value.sequence = *pHeadSequence;
		head.value.pNode = *pHeadNode;
		tailSequence = pTail->value.sequence;
		pNext = head.value.pNode->pNext;
		if ( !pNext || head.value.sequence != *pHeadSequence )
			continue;

		if ( head.value.pNode == *pTailNode )
		{
			if ( pNext == End() )
				return NULL;
			NodeLink_t &oldTail = head;
			oldTail.value.sequence = tailSequence;
			FinishPush( pNext, oldTail );
		}
		else if ( pNext != End() )
		{
			elem = pNext->elem;
			newHead.value.pNode = pNext;
			newHead.value.sequence = head.value.sequence + 1;
			if ( InterlockedCompareExchangeNodeLink( pHead, newHead, head ) )
				break;
		}
	}

	m_Count--;
	head.value.pNode->elem = elem;
	return head.value.pNode;
}

template <class T, bool b> inline void CTSQueue<T, b>::PushItem( const T &init )
{
	Node_t *pNode = (Node_t *)m_FreeNodes.Pop();
	if ( pNode )
		pNode->elem = init;
	else
		pNode = new Node_t( init );
	Push( pNode );
}

template <class T, bool b> inline bool CTSQueue<T, b>::PopItem( T *pResult )
{
	Node_t *pNode = Pop();
	if ( !pNode )
	{
		*pResult = T();
		return false;
	}

	*pResult = pNode->elem;
	m_FreeNodes.Push( (TSLNodeBase_t *)pNode );
	return true;
}

template <class T, bool b>
inline typename CTSQueue<T, b>::Node_t *CTSQueue<T, b>::InterlockedCompareExchangeNode(
    Node_t *volatile *ppNode, Node_t *value, Node_t *comperand )
{
	return (Node_t *)ThreadInterlockedCompareExchangePointer( (void *volatile *)ppNode, value, comperand );
}

template <class T, bool b>
inline bool CTSQueue<T, b>::InterlockedCompareExchangeNodeLink(
    volatile NodeLink_t *pLink, const NodeLink_t &value, const NodeLink_t &comperand )
{
	return ThreadInterlockedAssignIf64x128( &pLink->value64x128, value.value64x128, comperand.value64x128 );
}

#endif // TIER0_TSLIST_H
