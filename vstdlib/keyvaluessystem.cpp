#include <vstdlib/ikeyvaluessystem.h>
#include <tier0/threadtools.h>
#include <tier1/mempool.h>
#include <tier1/utlvector.h>
#include <tier1/utlrbtree.h>
#include <string.h>
#include "../common/stricmp.h"
#include <tier1/utlbuffer.h>

class CKeyValuesSystem : public IKeyValuesSystem
{
	struct hash_item_t
	{
		int stringIndex;
		hash_item_t *next;
	};
	struct MemoryLeakTracker_t
	{
		int nameIndex;
		void *pMem;
	};

	size_t m_iMaxKeyValuesSize;
	CUtlVector<char> m_Strings;
	CMemoryPool m_HashItemMemPool;
	CUtlVector<hash_item_t> m_HashTable;
	CUtlRBTree<MemoryLeakTracker_t, int> m_KeyValuesTrackingList;
	CThreadFastMutex m_ThreadFastMutex;

public:
	CKeyValuesSystem( void );
	~CKeyValuesSystem( void );
	virtual void RegisterSizeofKeyValues( size_t );
	virtual void *AllocKeyValuesMemory( size_t );
	virtual void FreeKeyValuesMemory( void * );
	virtual HKeySymbol GetSymbolForString( const char * );
	virtual HKeySymbol GetSymbolForStringEx( const char *, const char ** );
	virtual const char *GetStringForSymbol( HKeySymbol );
	void GetLocalizedFromANSI( const char *, wchar_t *, int );
	void GetANSIFromLocalized( const wchar_t *, char *, int );
	virtual void AddKeyValuesToMemoryLeakList( void *, HKeySymbol );
	virtual void RemoveKeyValuesFromMemoryLeakList( void * );

private:
	int CaseInsensitiveHash( const char *, int );
	static bool MemoryLeakTrackerLessFunc( const MemoryLeakTracker_t &lhs, const MemoryLeakTracker_t &rhs )
	{
		return lhs.pMem < rhs.pMem;
	}
};

static CKeyValuesSystem g_KeyValuesSystem;

IKeyValuesSystem *KeyValuesSystem()
{
	return &g_KeyValuesSystem;
}

CKeyValuesSystem::CKeyValuesSystem()
    : m_Strings( 0, 32768 ), m_HashItemMemPool( sizeof( hash_item_t ), 256, CMemoryPool::GROW_FAST ),
      m_KeyValuesTrackingList( 0, 0, MemoryLeakTrackerLessFunc )
{

	CAutoLock autoLock_m_ThreadFastMutex( m_ThreadFastMutex );
	m_HashTable.AddMultipleToTail( 2047 );
	for ( int i = 0; i < m_HashTable.Count(); ++i )
	{
		m_HashTable[i].stringIndex = 0;
		m_HashTable[i].next = NULL;
	}
	m_Strings.AddToTail( 0 );
	m_iMaxKeyValuesSize = 24;
}

CKeyValuesSystem::~CKeyValuesSystem() {}

void CKeyValuesSystem::RegisterSizeofKeyValues( size_t size )
{
	if ( m_iMaxKeyValuesSize < size )
		m_iMaxKeyValuesSize = size;
}

void *CKeyValuesSystem::AllocKeyValuesMemory( size_t size )
{
	return malloc( size );
}

void CKeyValuesSystem::FreeKeyValuesMemory( void *pMem )
{
	free( pMem );
}

HKeySymbol CKeyValuesSystem::GetSymbolForStringEx( const char *name, const char **pchDebugBase )
{
	*pchDebugBase = m_Strings.Base();
	return GetSymbolForString( name );
}

HKeySymbol CKeyValuesSystem::GetSymbolForString( const char *name )
{
	if ( !name )
		return INVALID_KEY_SYMBOL;
	CAutoLock autoLock_m_ThreadFastMutex( m_ThreadFastMutex );
	int hash = CaseInsensitiveHash( name, m_HashTable.Count() );
	int i = 0;
	hash_item_t *item = &m_HashTable[hash];
	for ( ;; )
	{
		if ( !stricmp( name, &m_Strings[item->stringIndex] ) )
			return item->stringIndex;
		i++;
		if ( !item->next )
		{
			if ( item->stringIndex )
			{
				item->next = (hash_item_t *)m_HashItemMemPool.Alloc( sizeof( hash_item_t ) );
				item = item->next;
			}
			item->next = NULL;
			item->stringIndex = m_Strings.AddMultipleToTail( strlen( name ) + 1 );
			strcpy( &m_Strings[item->stringIndex], name );
			return item->stringIndex;
		}
		item = item->next;
	}
}

const char *CKeyValuesSystem::GetStringForSymbol( HKeySymbol symbol )
{
	if ( symbol == INVALID_KEY_SYMBOL )
		return NULL;
	CAutoLock autoLock_m_ThreadFastMutex( m_ThreadFastMutex );
	return &m_Strings[symbol];
}

void CKeyValuesSystem::AddKeyValuesToMemoryLeakList( void *pMem, HKeySymbol name ) {}

void CKeyValuesSystem::RemoveKeyValuesFromMemoryLeakList( void *pMem ) {}

int CKeyValuesSystem::CaseInsensitiveHash( const char *string, int iBounds )
{
	unsigned int hash = 0;
	for ( ; *string; ++string )
	{
		hash = ( hash << 1 ) + *string;
		if ( *string >= 'A' && *string <= 'Z' )
			hash += 'a' - 'A';
	}
	return hash % iBounds;
}
