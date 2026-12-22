#include "IKeyValues.h"
#include "vgui_internal.h"
#include "vgui/ILocalize.h"
#include "UtlVector.h"
#include "utlrbtree.h"
#include "MemPool.h"
#include <string.h>

using namespace vgui2;

class CVGuiKeyValues : public IKeyValues
{
public:
	CVGuiKeyValues();
	virtual ~CVGuiKeyValues();
	virtual void RegisterSizeofKeyValues( int size );
	virtual void *AllocKeyValuesMemory( int size );
	virtual void FreeKeyValuesMemory( void *pMem );
	virtual HKeySymbol GetSymbolForString( const char *name );
	virtual const char *GetStringForSymbol( HKeySymbol symbol );
	virtual void GetLocalizedFromANSI( const char *ansi, wchar_t *outBuf, int unicodeBufferSizeInBytes );
	virtual void GetANSIFromLocalized( const wchar_t *wchar, char *outBuf, int ansiBufferSizeInBytes );
	virtual void AddKeyValuesToMemoryLeakList( void *pMem, HKeySymbol name );
	virtual void RemoveKeyValuesFromMemoryLeakList( void *pMem );

private:
	int CaseInsensitiveHash( const char *string, int iBounds );

	CMemoryPool *m_pMemPool;
	int m_iMaxKeyValuesSize;

	CUtlVector<char> m_Strings;
	struct hash_item_t
	{
		int stringIndex;
		hash_item_t *next;
	};

	CMemoryPool m_HashItemMemPool;
	CUtlVector<hash_item_t> m_HashTable;

	struct MemoryLeakTracker_t
	{
		int nameIndex;
		void *pMem;
	};
	static bool MemoryLeakTrackerLessFunc( const MemoryLeakTracker_t &lhs, const MemoryLeakTracker_t &rhs )
	{
		return lhs.pMem < rhs.pMem;
	}
	CUtlRBTree<MemoryLeakTracker_t, int> m_KeyValuesTrackingList;
};

EXPOSE_SINGLE_INTERFACE( CVGuiKeyValues, IKeyValues, "KeyValues003" );

CVGuiKeyValues::CVGuiKeyValues()
	: m_Strings( 1024 ), m_HashItemMemPool( sizeof( hash_item_t ), 64 ),
	  m_KeyValuesTrackingList( 0, 0, MemoryLeakTrackerLessFunc )
{
	m_HashTable.AddMultipleToTail( 2047 );
	for ( int i = 0; i < m_HashTable.Count(); i++ )
	{
		m_HashTable[i].stringIndex = 0;
		m_HashTable[i].next = NULL;
	}

	m_Strings.AddToTail( 0 );
	m_pMemPool = NULL;
	m_iMaxKeyValuesSize = sizeof( void * );
}

CVGuiKeyValues::~CVGuiKeyValues()
{
	delete m_pMemPool;
}

void CVGuiKeyValues::RegisterSizeofKeyValues( int size )
{
	if ( size > m_iMaxKeyValuesSize )
		m_iMaxKeyValuesSize = size;
}

void *CVGuiKeyValues::AllocKeyValuesMemory( int size )
{
	if ( !m_pMemPool )
		m_pMemPool = new CMemoryPool( m_iMaxKeyValuesSize, 1024 );

	return m_pMemPool->Alloc( size );
}

void CVGuiKeyValues::FreeKeyValuesMemory( void *pMem )
{
	m_pMemPool->Free( pMem );
}

void CVGuiKeyValues::AddKeyValuesToMemoryLeakList( void *pMem, HKeySymbol name )
{
}

void CVGuiKeyValues::RemoveKeyValuesFromMemoryLeakList( void *pMem )
{
}

HKeySymbol CVGuiKeyValues::GetSymbolForString( const char *name )
{
	int hash = CaseInsensitiveHash( name, m_HashTable.Count() );
	int i;
	hash_item_t *item = &m_HashTable.Element( hash );
	for ( ;; )
	{
		if ( !stricmp( name, &m_Strings[item->stringIndex] ) )
			return item->stringIndex;

		if ( !item->next )
			break;

		item = item->next;
	}

	if ( item->stringIndex )
	{
		item->next = (hash_item_t *)m_HashItemMemPool.Alloc( sizeof( hash_item_t ) );
		item = item->next;
	}

	item->next = NULL;
	i = m_Strings.AddMultipleToTail( strlen( name ) + 1 );
	item->stringIndex = i;
	strcpy( &m_Strings[i], name );

	return item->stringIndex;
}

const char *CVGuiKeyValues::GetStringForSymbol( HKeySymbol symbol )
{
	return &m_Strings.Element( symbol );
}

void CVGuiKeyValues::GetLocalizedFromANSI( const char *ansi, wchar_t *outBuf, int unicodeBufferSizeInBytes )
{
	if ( ansi[0] == '#' )
	{
		wchar_t *localizedSymbol = g_pLocalize->Find( ansi );
		if ( localizedSymbol )
		{
			g_pLocalize->ConstructString( outBuf, unicodeBufferSizeInBytes, (wchar_t *)L"%s1", 1, localizedSymbol );
		}
		else
		{
			g_pLocalize->ConvertANSIToUnicode( ansi, outBuf, unicodeBufferSizeInBytes );
		}
	}
	else
	{
		g_pLocalize->ConvertANSIToUnicode( ansi, outBuf, unicodeBufferSizeInBytes );
	}
}

void CVGuiKeyValues::GetANSIFromLocalized( const wchar_t *wchar, char *outBuf, int ansiBufferSizeInBytes )
{
	g_pLocalize->ConvertUnicodeToANSI( wchar, outBuf, ansiBufferSizeInBytes );
}

int CVGuiKeyValues::CaseInsensitiveHash( const char *string, int iBounds )
{
	unsigned int hash = 0;

	for ( ; *string; string++ )
	{
		if ( *string >= 'A' && *string <= 'Z' )
			hash = ( hash << 1 ) + *string + ( 'a' - 'A' );
		else
			hash = ( hash << 1 ) + *string;
	}

	return hash % iBounds;
}
