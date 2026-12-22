#ifndef UTLDICT_H
#define UTLDICT_H
#ifdef _WIN32
#pragma once
#endif

#include "utlsymbol.h"

template< class T, class I = unsigned short >
class CUtlDict
{
protected:
	struct DictElement_t
	{
		CUtlSymbol m_Name;
		T m_Data;
	};
	typedef CUtlRBTree<DictElement_t, I> DictElementMap_t;

public:
	CUtlDict( bool caseInsensitive = true, int growSize = 0, int initSize = 0 );
	~CUtlDict();
	T & Element( I arg1 );
	const T & Element( I arg1 ) const;
	T & operator[]( I arg1 );
	const T & operator[]( I arg1 ) const;
	char * GetElementName( I arg1 );
	const char * GetElementName( I arg1 ) const;
	void SetElementName( I arg1, const char * arg2 );
	unsigned int Count() const;
	bool IsValidIndex( I arg1 ) const;
	static I InvalidIndex();
	I Insert( const char * arg1, const T & arg2 );
	I Find( const char * arg1 ) const;
	void RemoveAt( I arg1 );
	void Remove( const char * arg1 );
	void RemoveAll();
	void Purge();
	I First() const;
	I Next( I arg1 ) const;
protected:
	static bool DictLessFunc( const DictElement_t & arg1, const DictElement_t & arg2 );

protected:
	DictElementMap_t m_Elements;
	CUtlSymbolTable m_SymbolTable;
};

// Core operations recovered from the native symbol/message dictionary.
// Remaining declarations are implemented as their binary callers are recovered.
template< class T, class I >
CUtlDict<T, I>::CUtlDict( bool caseInsensitive, int growSize, int initSize )
	: m_Elements( growSize, initSize, DictLessFunc ), m_SymbolTable( growSize, initSize, caseInsensitive )
{
}

template< class T, class I >
CUtlDict<T, I>::~CUtlDict() {}

template< class T, class I >
inline bool CUtlDict<T, I>::DictLessFunc( const DictElement_t &src1, const DictElement_t &src2 )
{
	return (UtlSymId_t)src1.m_Name < (UtlSymId_t)src2.m_Name;
}

template< class T, class I >
inline T &CUtlDict<T, I>::Element( I elem ) { return m_Elements[elem].m_Data; }

template< class T, class I >
inline const T &CUtlDict<T, I>::Element( I elem ) const { return m_Elements[elem].m_Data; }

template< class T, class I >
inline T &CUtlDict<T, I>::operator[]( I elem ) { return Element( elem ); }

template< class T, class I >
inline const T &CUtlDict<T, I>::operator[]( I elem ) const { return Element( elem ); }

template< class T, class I >
inline I CUtlDict<T, I>::InvalidIndex() { return DictElementMap_t::InvalidIndex(); }

template< class T, class I >
I CUtlDict<T, I>::Find( const char *pName ) const
{
	DictElement_t elem;
	elem.m_Name = const_cast<CUtlSymbolTable &>( m_SymbolTable ).AddString( pName );
	return m_Elements.Find( elem );
}

template< class T, class I >
I CUtlDict<T, I>::Insert( const char *pName, const T &element )
{
	DictElement_t elem;
	elem.m_Name = m_SymbolTable.AddString( pName );
	I idx = m_Elements.Insert( elem );
	Element( idx ) = element;
	return idx;
}

template< class T, class I >
void CUtlDict<T, I>::RemoveAll() { m_Elements.RemoveAll(); }

#endif // UTLDICT_H
