#include "utlsymbol.h"
#include <string.h>
#include "../common/stricmp.h"

CUtlSymbolTable *CUtlSymbol::s_pSymbolTable = NULL;

void CUtlSymbol::Initialize()
{
	static bool symbolsInitialized = false;
	if ( !symbolsInitialized )
	{
		s_pSymbolTable = new CUtlSymbolTable( 0, 32 );
		symbolsInitialized = true;
	}
}

CUtlSymbolTable *CUtlSymbol::CurrTable()
{
	Initialize();
	return s_pSymbolTable;
}

CUtlSymbol::CUtlSymbol( const char *pStr )
{
	m_Id = CurrTable()->AddString( pStr );
}

const char *CUtlSymbol::String() const
{
	return CurrTable()->String( m_Id );
}

bool CUtlSymbol::operator==( const char *pStr ) const
{
	return m_Id != UTL_INVAL_SYMBOL && strcmp( String(), pStr ) == 0;
}

struct LessCtx_t
{
	LessCtx_t() : m_pUserString( NULL ), m_pTable( NULL ) {}
	const char *m_pUserString;
	CUtlSymbolTable *m_pTable;
};

static LessCtx_t g_LessCtx;

CUtlSymbolTable::CUtlSymbolTable( int growSize, int initSize, bool caseInsensitive )
	: m_Lookup( growSize, initSize, caseInsensitive ? SymLessi : SymLess ), m_Strings( 256 )
{
}

CUtlSymbolTable::~CUtlSymbolTable()
{
}

bool CUtlSymbolTable::SymLess( const unsigned int &i1, const unsigned int &i2 )
{
	const char *str1 = i1 == (unsigned int)-1 ? g_LessCtx.m_pUserString : &g_LessCtx.m_pTable->m_Strings[i1];
	const char *str2 = i2 == (unsigned int)-1 ? g_LessCtx.m_pUserString : &g_LessCtx.m_pTable->m_Strings[i2];
	return strcmp( str1, str2 ) < 0;
}

bool CUtlSymbolTable::SymLessi( const unsigned int &i1, const unsigned int &i2 )
{
	const char *str1 = i1 == (unsigned int)-1 ? g_LessCtx.m_pUserString : &g_LessCtx.m_pTable->m_Strings[i1];
	const char *str2 = i2 == (unsigned int)-1 ? g_LessCtx.m_pUserString : &g_LessCtx.m_pTable->m_Strings[i2];
	return stricmp( str1, str2 ) < 0;
}

CUtlSymbol CUtlSymbolTable::Find( const char *pString )
{
	if ( !pString )
	{
		return CUtlSymbol();
	}
	g_LessCtx.m_pUserString = pString;
	g_LessCtx.m_pTable = this;
	UtlSymId_t idx = m_Lookup.Find( (unsigned int)-1 );
	return CUtlSymbol( idx );
}

CUtlSymbol CUtlSymbolTable::AddString( const char *pString )
{
	if ( !pString )
	{
		return CUtlSymbol( UTL_INVAL_SYMBOL );
	}
	CUtlSymbol id = Find( pString );
	if ( id.IsValid() )
	{
		return id;
	}
	int len = strlen( pString ) + 1;
	int stridx = m_Strings.AddMultipleToTail( len );
	memcpy( &m_Strings[stridx], pString, len );
	UtlSymId_t idx = m_Lookup.Insert( stridx );
	return CUtlSymbol( idx );
}

const char *CUtlSymbolTable::String( CUtlSymbol id ) const
{
	return id.IsValid() ? &m_Strings[m_Lookup[id]] : "";
}

void CUtlSymbolTable::RemoveAll()
{
	m_Lookup.RemoveAll();
	m_Strings.RemoveAll();
}
