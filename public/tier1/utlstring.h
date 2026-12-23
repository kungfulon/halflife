#ifndef UTLSTRING_H
#define UTLSTRING_H
#ifdef _WIN32
#pragma once
#endif

#include <stdlib.h>
#include <string.h>
#include "../../common/stricmp.h"

class CUtlString
{
private:
	char * m_pchString;
public:
	CUtlString();
	CUtlString( const char * arg1 );
	CUtlString( const CUtlString & arg1 );
	~CUtlString();
	CUtlString & operator=( const CUtlString & arg1 );
	CUtlString & operator=( const char *pchString );
	bool operator==( const CUtlString & arg1 ) const;
	bool operator==( const char *pchString ) const;
	bool operator!=( const CUtlString & arg1 ) const;
	bool operator!=( const char * arg1 ) const;
	bool operator<( const CUtlString & arg1 ) const;
	bool operator<( const char * arg1 ) const;
	bool operator>( const CUtlString & arg1 ) const;
	bool operator>( const char * arg1 ) const;
	bool IsValid() const;
	const char *String() const;
	const char * Get(  ) const { return String(); }
	void Append( const char * arg1 );
	void SetValue( const char *pchString );
};


inline CUtlString::CUtlString() : m_pchString( NULL )
{
}

inline CUtlString::CUtlString( const char *pchString ) : m_pchString( NULL )
{
	SetValue( pchString );
}

inline CUtlString::CUtlString( const CUtlString &src ) : m_pchString( NULL )
{
	SetValue( src.String() );
}

inline CUtlString::~CUtlString()
{
	free( m_pchString );
}

inline CUtlString &CUtlString::operator=( const CUtlString &src )
{
	SetValue( src.String() );
	return *this;
}

inline CUtlString &CUtlString::operator=( const char *pchString )
{
	SetValue( pchString );
	return *this;
}

inline bool CUtlString::operator==( const CUtlString &src ) const
{
	return stricmp( String(), src.String() ) == 0;
}

inline bool CUtlString::operator==( const char *pchString ) const
{
	return stricmp( String(), pchString ) == 0;
}

inline bool CUtlString::operator!=( const char *pchString ) const
{
	return !( *this == pchString );
}

inline bool CUtlString::IsValid() const
{
	return m_pchString != NULL;
}

inline const char *CUtlString::String() const
{
	return m_pchString ? m_pchString : "";
}

inline void CUtlString::SetValue( const char *pchString )
{
	free( m_pchString );
	if ( pchString && *pchString )
	{
		m_pchString = strdup( pchString );
	}
	else
	{
		m_pchString = NULL;
	}
}

#endif // UTLSTRING_H
