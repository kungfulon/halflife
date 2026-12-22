#ifndef UTLSYMBOL_H
#define UTLSYMBOL_H
#ifdef _WIN32
#pragma once
#endif

#include "utlrbtree.h"
#include "UtlVector.h"

typedef unsigned short UtlSymId_t;
#define UTL_INVAL_SYMBOL ((UtlSymId_t)-1)

class CUtlSymbolTable;

class CUtlSymbol
{
public:
	CUtlSymbol() : m_Id( UTL_INVAL_SYMBOL ) {}
	CUtlSymbol( UtlSymId_t id ) : m_Id( id ) {}
	CUtlSymbol( const char *pStr );
	CUtlSymbol( const CUtlSymbol &sym ) : m_Id( sym.m_Id ) {}
	CUtlSymbol &operator=( const CUtlSymbol &src ) { m_Id = src.m_Id; return *this; }
	bool operator==( const CUtlSymbol &src ) const { return m_Id == src.m_Id; }
	bool operator==( const char *pStr ) const;
	bool IsValid() const { return m_Id != UTL_INVAL_SYMBOL; }
	operator const UtlSymId_t() const { return m_Id; }
	const char *String() const;

protected:
	static void Initialize();
	static CUtlSymbolTable *CurrTable();
	UtlSymId_t m_Id;
	static CUtlSymbolTable *s_pSymbolTable;
};

class CUtlSymbolTable
{
public:
	CUtlSymbolTable( int growSize = 0, int initSize = 0, bool caseInsensitive = false );
	~CUtlSymbolTable();
	CUtlSymbol AddString( const char *pString );
	CUtlSymbol Find( const char *pString );
	const char *String( CUtlSymbol id ) const;
	void RemoveAll();

protected:
	static bool SymLess( const unsigned int &i1, const unsigned int &i2 );
	static bool SymLessi( const unsigned int &i1, const unsigned int &i2 );
	CUtlRBTree<unsigned int, unsigned short> m_Lookup;
	CUtlVector<char> m_Strings;
};

#endif // UTLSYMBOL_H
