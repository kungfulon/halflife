#include "ipratelimit.h"
#include "cvardef.h"
#include <time.h>
#include <string.h>

extern cvar_t max_queries_sec;
extern cvar_t max_queries_window;
extern cvar_t max_queries_sec_global;

CIPRateLimit::CIPRateLimit() : m_IPTree( 0, START_TREE_SIZE, LessIP )
{
	m_iGlobalCount = 0;
	m_lLastTime = -1;
}

CIPRateLimit::~CIPRateLimit()
{
}

bool CIPRateLimit::LessIP( const iprate_s &lhs, const iprate_s &rhs )
{
	return lhs.ip < rhs.ip;
}

bool CIPRateLimit::CheckIP( netadr_t adr )
{
	long curTime = time( NULL );
	ip_t clientIP;
	memcpy( &clientIP, adr.ip, sizeof( clientIP ) );

	if ( m_IPTree.Count() > MAX_TREE_SIZE )
	{
		ip_t tmp = m_IPTree.LastInorder();
		int i = 0;
		while ( m_IPTree.Count() > MAX_TREE_SIZE * 2 / 3 && i < m_IPTree.MaxElement() )
		{
			if ( m_IPTree.IsValidIndex( tmp ) &&
				curTime - m_IPTree[tmp].lastTime > FLUSH_TIMEOUT && clientIP != m_IPTree[tmp].ip )
			{
				ip_t removeIPT = tmp;
				tmp = m_IPTree.PrevInorder( tmp );
				m_IPTree.RemoveAt( removeIPT );
			}
			else
			{
				tmp = m_IPTree.PrevInorder( tmp );
				i++;
			}
		}
	}

	iprate_s findEntry = { clientIP, 0, 0 };
	ip_t entry = m_IPTree.Find( findEntry );
	if ( m_IPTree.IsValidIndex( entry ) )
	{
		m_IPTree[entry].count++;
		if ( curTime - m_IPTree[entry].lastTime > max_queries_window.value )
		{
			m_IPTree[entry].lastTime = curTime;
			m_IPTree[entry].count = 1;
		}
		else
		{
			float query_rate = m_IPTree[entry].count / max_queries_window.value;
			if ( query_rate > max_queries_sec.value )
				return false;
		}
	}
	else
	{
		iprate_s newEntry;
		newEntry.count = 1;
		newEntry.lastTime = curTime;
		newEntry.ip = clientIP;
		m_IPTree.Insert( newEntry );
	}

	m_iGlobalCount++;
	if ( curTime - m_lLastTime > max_queries_window.value )
	{
		m_iGlobalCount = 1;
		m_lLastTime = curTime;
	}
	else
	{
		float query_rate = m_iGlobalCount / max_queries_window.value;
		if ( query_rate > max_queries_sec_global.value )
			return false;
	}
	return true;
}

// The shared SDK declares this traversal. Its only engine instantiation is here.
template< class T, class I >
I CUtlRBTree<T, I>::PrevInorder( I i ) const
{
	if ( LeftChild( i ) != InvalidIndex() )
	{
		i = LeftChild( i );
		while ( RightChild( i ) != InvalidIndex() )
			i = RightChild( i );
		return i;
	}

	I parent = Parent( i );
	while ( IsLeftChild( i ) )
	{
		if ( parent == InvalidIndex() )
			return InvalidIndex();
		i = parent;
		parent = Parent( i );
	}
	return parent;
}
