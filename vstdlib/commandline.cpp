#include <vstdlib/icommandline.h>
#include <vstdlib/strtools.h>
#include <tier1/utllinkedlist.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

const int MAX_PARAMETER_LEN = 128;

class CCommandLine : public ICommandLine
{
	enum
	{
		MAX_PARAMETER_LEN = 128,
		MAX_PARAMETERS = 256
	};
	char *m_pszCmdLine;
	int m_nParmCount;
	char *m_ppParms[MAX_PARAMETERS];
	struct CommandLineParam_t
	{
		const char *m_pchCommand;
		const char *m_pchHelpText;

		bool operator==( const CommandLineParam_t &other ) const
		{
			return !Q_stricmp( other.m_pchCommand, m_pchCommand );
		}
	};

	CUtlLinkedList<CommandLineParam_t> m_listCommandLineOption;

public:
	CCommandLine( void );
	virtual ~CCommandLine( void );
	virtual void CreateCmdLine( const char * );
	virtual void CreateCmdLine( int, char ** );
	virtual const char *GetCmdLine( void ) const;
	virtual const char *CheckParm( HParam, const char ** ) const;
	virtual void RemoveParm( HParam );
	virtual void AppendParm( HParam, const char * );
	virtual int ParmCount( void ) const;
	virtual int FindParm( HParam ) const;
	virtual const char *GetParm( int ) const;
	virtual const char *ParmValue( HParam, const char * ) const;
	virtual int ParmValue( HParam, int ) const;
	virtual float ParmValue( HParam, float ) const;
	virtual HParam RegisterParam( const char *, const char * );
	virtual void PrintCommandHelp( void );
	virtual void Validate( CValidator &, char * );
	void UnregisterParam( HParam );

private:
	void LoadParametersFromFile( const char *&, char *&, int, bool );
	void ParseCommandLine( void );
	void RemoveParmInternal( const char * );
	void CleanUpParms( void );
	void AddArgument( const char *, const char * );
	const char *GetCommandString( HParam ) const;
};

CCommandLineParam::CCommandLineParam( const char *pchName, const char *pchHelpText )
{
	m_hParam = CommandLine()->RegisterParam( pchName, pchHelpText );
}

CCommandLineParam::~CCommandLineParam()
{
	static_cast<CCommandLine *>( CommandLine() )->UnregisterParam( m_hParam );
}

ICommandLine *CommandLine()
{
	static CCommandLine g_CmdLine;
	static bool bInitialized = false;
	if ( !bInitialized )
	{
		g_CmdLine.CreateCmdLine( Plat_GetCommandLine() );
		bInitialized = true;
	}
	return &g_CmdLine;
}

CCommandLine::CCommandLine()
{
	m_pszCmdLine = NULL;
	m_nParmCount = 0;
}

CCommandLine::~CCommandLine()
{
	CleanUpParms();
	free( m_pszCmdLine );
}

// Keeping the delimiter choice inline preserves Scout's byte comparison order.
static inline char ParameterFileTerminator( bool bInQuotes )
{
	return bInQuotes ? '"' : ' ';
}

void CCommandLine::LoadParametersFromFile( const char *&pSrc, char *&pDst, int maxDestLen, bool bInQuotes )
{
	char szFileName[4096];
	char *pOut;
	char *pDestStart = pDst;
	if ( maxDestLen <= 2 )
		return;
	pSrc++;
	char terminatingChar = ParameterFileTerminator( bInQuotes );
	pOut = szFileName;
	while ( *pSrc && *pSrc != terminatingChar )
	{
		*pOut++ = *pSrc++;
		if ( pOut - szFileName >= 4095 )
			break;
	}
	*pOut = 0;
	if ( *pSrc )
		pSrc++;
	FILE *fp = fopen( szFileName, "r" );
	if ( fp )
	{
		char c;
		c = fgetc( fp );
		while ( c != EOF )
		{
			if ( c == '\n' )
				c = ' ';
			*pDst++ = c;
			if ( pDst - pDestStart >= maxDestLen - 2 )
				break;
			c = fgetc( fp );
		}
		*pDst++ = ' ';
		fclose( fp );
	}
	else
		printf( "Parameter file '%s' not found, skipping...", szFileName );
}

void CCommandLine::CreateCmdLine( int argc, char **argv )
{
	char cmdline[2048];
	cmdline[0] = 0;
	for ( int i = 0; i < argc; i++ )
	{
		Q_strncat( cmdline, "\"", sizeof( cmdline ) );
		Q_strncat( cmdline, argv[i], sizeof( cmdline ) );
		Q_strncat( cmdline, "\"", sizeof( cmdline ) );
		Q_strncat( cmdline, " ", sizeof( cmdline ) );
	}
	CreateCmdLine( cmdline );
}

void CCommandLine::CreateCmdLine( const char *commandline )
{
	if ( m_pszCmdLine )
		free( m_pszCmdLine );
	char szFull[4096];
	char *pDst = szFull;
	const char *pSrc = commandline;
	bool bInQuotes = false;
	const char *pInQuotesStart = NULL;
	while ( *pSrc )
	{
		if ( *pSrc == '"' )
		{
			if ( pSrc == commandline || ( pSrc[-1] != '/' && pSrc[-1] != '\\' ) )
			{
				bInQuotes = !bInQuotes;
				pInQuotesStart = pSrc + 1;
			}
		}
		if ( *pSrc == '@' )
		{
			if ( pSrc == commandline || ( !bInQuotes && isspace( pSrc[-1] ) ) ||
			     ( bInQuotes && pSrc == pInQuotesStart ) )
			{
				LoadParametersFromFile( pSrc, pDst, sizeof( szFull ) - ( pDst - szFull ), bInQuotes );
				continue;
			}
		}
		if ( pDst - szFull >= sizeof( szFull ) - 1 )
			break;
		*pDst++ = *pSrc++;
	}
	*pDst = 0;
	int len = strlen( szFull ) + 1;
	m_pszCmdLine = (char *)malloc( len );
	memcpy( m_pszCmdLine, szFull, len );
	ParseCommandLine();
}

void CCommandLine::RemoveParm( const HParam hParm )
{
	const char *pszParm = GetCommandString( hParm );
	if ( !pszParm )
		return;
	RemoveParmInternal( pszParm );
}

void CCommandLine::RemoveParmInternal( const char *pszParm )
{
	if ( !m_pszCmdLine )
		return;
	char *p, *found;
	char *pnextparam;
	int n;
	int curlen;
	while ( 1 )
	{
		p = m_pszCmdLine;
		curlen = strlen( p );
		found = Q_stristr( p, pszParm );
		if ( !found )
			break;
		pnextparam = found + 1;
		while ( pnextparam && *pnextparam != '+' && *pnextparam != '-' && *pnextparam )
			pnextparam++;
		if ( pnextparam && *pnextparam )
		{
			n = curlen - ( pnextparam - p );
			// Preserve the original forward copy, including its overlap restriction.
			memcpy( found, pnextparam, n );
			found[n] = 0;
		}
		else
		{
			n = pnextparam - found;
			memset( found, 0, n );
		}
	}
	for ( ;; )
	{
		int len = strlen( m_pszCmdLine );
		if ( !len || m_pszCmdLine[len - 1] != ' ' )
			break;
		m_pszCmdLine[len - 1] = 0;
	}
	ParseCommandLine();
}

void CCommandLine::AppendParm( const HParam hParm, const char *pszValues )
{
	const char *pszParm = GetCommandString( hParm );
	if ( !pszParm )
		return;
	int nNewLength;
	char *pCmdString;
	nNewLength = strlen( pszParm );
	if ( pszValues )
		nNewLength += strlen( pszValues ) + 1;
	nNewLength++;
	if ( !m_pszCmdLine )
	{
		m_pszCmdLine = (char *)malloc( nNewLength );
		strcpy( m_pszCmdLine, pszParm );
		if ( pszValues )
		{
			strcat( m_pszCmdLine, " " );
			strcat( m_pszCmdLine, pszValues );
		}
		ParseCommandLine();
		return;
	}
	RemoveParmInternal( pszParm );
	nNewLength += Q_strlen( m_pszCmdLine ) + 2;
	pCmdString = (char *)malloc( nNewLength );
	memset( pCmdString, 0, nNewLength );
	strcpy( pCmdString, m_pszCmdLine );
	strcat( pCmdString, " " );
	strcat( pCmdString, pszParm );
	if ( pszValues )
	{
		strcat( pCmdString, " " );
		strcat( pCmdString, pszValues );
	}
	free( m_pszCmdLine );
	m_pszCmdLine = pCmdString;
	ParseCommandLine();
}

const char *CCommandLine::GetCmdLine() const
{
	return m_pszCmdLine;
}

const char *CCommandLine::CheckParm( const HParam hParm, const char **ppszValue ) const
{
	static char sz[MAX_PARAMETER_LEN];
	char *pret;
	const char *psz = GetCommandString( hParm );
	if ( !psz )
		return NULL;
	if ( ppszValue )
		*ppszValue = NULL;
	if ( !m_pszCmdLine )
		return NULL;
	pret = Q_stristr( m_pszCmdLine, psz );
	if ( pret && ppszValue )
	{
		char *p1 = pret;
		// The spelling of this test is inferred. Scout keeps the nonzero
		// result from the scan and folds the guarded step to a single byte.
		bool bHasSeparator;
		while ( ( bHasSeparator = ( *p1 != 0 ) ) && *p1 != ' ' )
			p1++;
		if ( bHasSeparator && pret )
		{
			char *p2 = p1 + bHasSeparator;
			while ( *p2 == ' ' )
				p2++;
			int i;
			for ( i = 0; i < MAX_PARAMETER_LEN - 1; i++ )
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

void CCommandLine::AddArgument( const char *pFirst, const char *pLast )
{
	if ( pLast == pFirst )
		return;
	int nLen = pLast - pFirst + 1;
	m_ppParms[m_nParmCount] = new char[nLen];
	memcpy( m_ppParms[m_nParmCount], pFirst, nLen - 1 );
	m_ppParms[m_nParmCount][nLen - 1] = 0;
	++m_nParmCount;
}

void CCommandLine::ParseCommandLine()
{
	CleanUpParms();
	if ( !m_pszCmdLine )
		return;
	const char *pChar = m_pszCmdLine;
	while ( *pChar && isspace( *pChar ) )
	{
		++pChar;
	}
	bool bInQuotes = false;
	const char *pFirstLetter = NULL;
	for ( ; *pChar; ++pChar )
	{
		if ( bInQuotes )
		{
			if ( *pChar == '"' )
			{
				AddArgument( pFirstLetter, pChar );
				pFirstLetter = NULL;
				bInQuotes = false;
			}
		}
		else
		{
			if ( !pFirstLetter )
			{
				if ( *pChar == '"' )
				{
					bInQuotes = true;
					pFirstLetter = pChar + 1;
					continue;
				}
				if ( isspace( *pChar ) )
					continue;
				pFirstLetter = pChar;
			}
			else if ( isspace( *pChar ) )
			{
				AddArgument( pFirstLetter, pChar );
				pFirstLetter = NULL;
			}
		}
	}
	if ( pFirstLetter )
		AddArgument( pFirstLetter, pChar );
}

void CCommandLine::CleanUpParms()
{
	for ( int i = 0; i < m_nParmCount; ++i )
	{
		delete[] m_ppParms[i];
		m_ppParms[i] = NULL;
	}
	m_nParmCount = 0;
}

int CCommandLine::ParmCount() const
{
	return m_nParmCount;
}

int CCommandLine::FindParm( const HParam hParm ) const
{
	const char *psz = GetCommandString( hParm );
	if ( !psz )
		return 0;
	for ( int i = 1; i < m_nParmCount; ++i )
		if ( !Q_stricmp( psz, m_ppParms[i] ) )
			return i;
	return 0;
}

const char *CCommandLine::GetParm( int nIndex ) const
{
	if ( nIndex < 0 || nIndex >= m_nParmCount )
		return "";
	return m_ppParms[nIndex];
}

const char *CCommandLine::ParmValue( const HParam hParm, const char *pDefaultVal ) const
{
	int nIndex = FindParm( hParm );
	if ( nIndex == 0 || nIndex == m_nParmCount - 1 )
		return pDefaultVal;
	if ( m_ppParms[nIndex + 1][0] == '-' || m_ppParms[nIndex + 1][0] == '+' )
		return pDefaultVal;
	return m_ppParms[nIndex + 1];
}

int CCommandLine::ParmValue( const HParam hParm, int nDefaultVal ) const
{
	int nIndex = FindParm( hParm );
	if ( nIndex == 0 || nIndex == m_nParmCount - 1 )
		return nDefaultVal;
	if ( m_ppParms[nIndex + 1][0] == '-' || m_ppParms[nIndex + 1][0] == '+' )
		return nDefaultVal;
	return atoi( m_ppParms[nIndex + 1] );
}

float CCommandLine::ParmValue( const HParam hParm, float flDefaultVal ) const
{
	int nIndex = FindParm( hParm );
	if ( nIndex == 0 || nIndex == m_nParmCount - 1 )
		return flDefaultVal;
	if ( m_ppParms[nIndex + 1][0] == '-' || m_ppParms[nIndex + 1][0] == '+' )
		return flDefaultVal;
	return atof( m_ppParms[nIndex + 1] );
}

HParam CCommandLine::RegisterParam( const char *pchName, const char *pchHelpText )
{
	if ( !pchName || !pchHelpText )
		return -1;
	CommandLineParam_t commandLineParam;
	commandLineParam.m_pchCommand = pchName;
	commandLineParam.m_pchHelpText = pchHelpText;
	int iOption = m_listCommandLineOption.Find( commandLineParam );
	if ( iOption == m_listCommandLineOption.InvalidIndex() )
		iOption = m_listCommandLineOption.AddToTail( commandLineParam );
	return iOption;
}

void CCommandLine::UnregisterParam( HParam hParam )
{
	if ( m_listCommandLineOption.IsValidIndex( hParam ) )
		m_listCommandLineOption.Remove( hParam );
}

const char *CCommandLine::GetCommandString( const HParam hParam ) const
{
	if ( !m_listCommandLineOption.IsValidIndex( hParam ) )
		return NULL;
	return m_listCommandLineOption[hParam].m_pchCommand;
}

void CCommandLine::PrintCommandHelp()
{
	_DMsg( "console", 1, "----------------------------------------\n" );
	_DMsg( "console", 1, "Command line options:\n" );
	for ( int iOption = m_listCommandLineOption.Head(); iOption != m_listCommandLineOption.InvalidIndex();
	      iOption = m_listCommandLineOption.Next( iOption ) )
		_DMsg( "console", 1, "\"%s\" : %s\n", m_listCommandLineOption[iOption].m_pchCommand,
		    m_listCommandLineOption[iOption].m_pchHelpText );
	_DMsg( "console", 1, "----------------------------------------\n" );
}

void CCommandLine::Validate( CValidator &validator, char *pchName ) {}
