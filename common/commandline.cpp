#include <steam/steamtypes.h>
#include "icommandline.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

const int MAX_PARAMETER_LEN = 128;

class CCommandLine : public ICommandLine
{
public:
	CCommandLine( void );
	virtual ~CCommandLine( void );

	virtual void CreateCmdLine( const char *commandline );
	virtual void CreateCmdLine( int argc, const char **argv );
	virtual const char *GetCmdLine( void );

	virtual char *CheckParm( const char *psz, char **ppszValue );
	virtual void RemoveParm( const char *pszParm );
	virtual void AppendParm( const char *pszParm, const char *pszValues );
	virtual void SetParm( const char *pszParm, const char *pszValues );
	virtual void SetParm( const char *pszParm, int iValue );

private:
	char *m_pszCmdLine;
};

static CCommandLine g_CmdLine;
ICommandLine *cmdline = &g_CmdLine;

CCommandLine::CCommandLine( void )
{
	m_pszCmdLine = NULL;
}

CCommandLine::~CCommandLine( void )
{
	if ( m_pszCmdLine )
		delete[] m_pszCmdLine;
}

static char *CopyString( const char *src )
{
	if ( !src )
		return NULL;

	int l = strlen( src ) + 1;
	char *p = new char[l];
	strcpy( p, src );
	return p;
}

void CCommandLine::CreateCmdLine( int argc, const char **argv )
{
	// The original passes the full array size to strncat. The complete
	// quoted command, trailing space and terminator must fit this buffer.
	char szFull[4096];
	szFull[0] = 0;
	int i;
	for ( i = 0; i < argc; i++ )
	{
		if ( strchr( argv[i], ' ' ) )
		{
			strncat( szFull, "\"", sizeof( szFull ) );
			strncat( szFull, argv[i], sizeof( szFull ) );
			strncat( szFull, "\"", sizeof( szFull ) );
		}
		else
			strncat( szFull, argv[i], sizeof( szFull ) );
		strncat( szFull, " ", sizeof( szFull ) );
	}

	if ( i > 0 )
		szFull[strlen( szFull ) - 1] = 0;

	CreateCmdLine( szFull );
}

void CCommandLine::CreateCmdLine( const char *commandline )
{
	// The input must be non-null and independent of the previous buffer.
	if ( m_pszCmdLine )
		delete[] m_pszCmdLine;

	char szFull[4096];
	char *pOrig = CopyString( commandline );
	char *pSrc, *pDst;
	FILE *fp;

	pSrc = pOrig;
	pDst = szFull;
	bool allowAtSign = true;

	while ( *pSrc )
	{
		if ( pDst - szFull >= sizeof( szFull ) - 1 )
			break;

		if ( allowAtSign && *pSrc == '@' )
		{
			char szFileName[4096];
			size_t len;

			pSrc++;

			// The launcher takes the entire suffix as the filename. After
			// copying it, the normal path skips just one source character.
			len = strlen( pSrc );
			if ( len >= sizeof( szFileName ) - 1 )
			{
				printf( "Parameter filename too long, skipping\n" );
				pSrc += len;
				if ( *pSrc )
					pSrc++;
				continue;
			}

			memcpy( szFileName, pSrc, len );
			szFileName[len] = 0;

			if ( *pSrc )
				pSrc++;

			fp = fopen( szFileName, "r" );
			if ( fp )
			{
				char c;
				c = fgetc( fp );
				while ( c != EOF )
				{
					if ( pDst - szFull >= sizeof( szFull ) - 2 )
						break;

					if ( c == '\n' )
						c = ' ';

					*pDst++ = c;
					c = fgetc( fp );
				}

				*pDst++ = ' ';
				fclose( fp );
			}
			else
			{
				printf( "Parameter file '%s' not found, skipping...", szFileName );
			}
			continue;
		}

		if ( isspace( *pSrc ) )
			allowAtSign = true;
		else
			allowAtSign = false;

		*pDst++ = *pSrc++;
	}

	*pDst = 0;
	delete[] pOrig;
	m_pszCmdLine = CopyString( szFull );
}

void CCommandLine::RemoveParm( const char *pszParm )
{
	if ( !m_pszCmdLine )
		return;

	if ( !pszParm || !*pszParm )
		return;

	char *p, *found;
	char *pnextparam;
	int n;
	int curlen;
	int curpos;

	while ( 1 )
	{
		p = m_pszCmdLine;
		curlen = strlen( p );

		found = strstr( p, pszParm );
		if ( !found )
			break;

		pnextparam = found + 1;
		while ( pnextparam && *pnextparam != '+' && *pnextparam != '-' && *pnextparam )
			pnextparam++;

		if ( pnextparam && *pnextparam )
		{
			curpos = pnextparam - p;
			n = curlen - curpos;
			memmove( found, pnextparam, n );
			found[n] = 0;
		}
		else
		{
			n = pnextparam - found;
			memset( found, 0, n );
		}
	}

	// The original assumes the executable name remains after removal.
	while ( m_pszCmdLine[strlen( m_pszCmdLine ) - 1] == ' ' )
		m_pszCmdLine[strlen( m_pszCmdLine ) - 1] = 0;
}

void CCommandLine::AppendParm( const char *pszParm, const char *pszValues )
{
	int nNewLength;
	char *pCmdString;

	nNewLength = strlen( pszParm );
	if ( pszValues )
		nNewLength += strlen( pszValues ) + 1;
	nNewLength++;

	if ( !m_pszCmdLine )
	{
		m_pszCmdLine = new char[nNewLength];
		strcpy( m_pszCmdLine, pszParm );
		if ( pszValues )
		{
			strcat( m_pszCmdLine, " " );
			strcat( m_pszCmdLine, pszValues );
		}
		return;
	}

	RemoveParm( pszParm );

	nNewLength += strlen( m_pszCmdLine ) + 2;

	pCmdString = new char[nNewLength];
	memset( pCmdString, 0, nNewLength );

	strcpy( pCmdString, m_pszCmdLine );
	strcat( pCmdString, " " );
	strcat( pCmdString, pszParm );
	if ( pszValues )
	{
		strcat( pCmdString, " " );
		strcat( pCmdString, pszValues );
	}

	if ( m_pszCmdLine )
		delete[] m_pszCmdLine;

	m_pszCmdLine = pCmdString;
}

void CCommandLine::SetParm( const char *pszParm, const char *pszValues )
{
	RemoveParm( pszParm );
	AppendParm( pszParm, pszValues );
}

void CCommandLine::SetParm( const char *pszParm, int iValue )
{
	char buf[64];
	snprintf( buf, sizeof( buf ), "%d", iValue );
	SetParm( pszParm, buf );
}

const char *CCommandLine::GetCmdLine( void )
{
	return m_pszCmdLine;
}

char *CCommandLine::CheckParm( const char *psz, char **ppszValue )
{
	static char sz[MAX_PARAMETER_LEN];
	char *pret;

	if ( !m_pszCmdLine )
		return NULL;

	pret = strstr( m_pszCmdLine, psz );

	if ( pret && ppszValue )
	{
		char *p1 = pret;
		*ppszValue = NULL;

		while ( *p1 && *p1 != ' ' )
		{
			p1++;
		}

		if ( p1 )
		{
			// Preserve the launcher's value lookup. The caller must supply
			// a space and a value shorter than MAX_PARAMETER_LEN.
			char *p2 = p1 + 1;

			int i;
			for ( i = 0; i < MAX_PARAMETER_LEN; i++ )
			{
				if ( !*p2 || *p2 == ' ' )
					break;
				sz[i] = *p2++;
			}
			sz[i] = 0;
			*ppszValue = sz;
		}
	}
	return pret;
}
