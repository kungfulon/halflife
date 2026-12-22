#include <tier0/dbg.h>
#include <tier0/threadtools.h>
#include <string.h>
#include <stdio.h>

class CDialogInitInfo
{
public:
	const tchar *m_pFilename;
	int m_iLine;
	const tchar *m_pExpression;
};
class CAssertDisable
{
public:
	tchar m_Filename[512];
	int m_LineMin;
	int m_LineMax;
	int m_nIgnoreTimes;
	CAssertDisable *m_pNext;
};

static bool g_bAssertsEnabled = true;
static CAssertDisable *g_pAssertDisables;
static int g_iLastLineRange = 5;
static int g_nLastIgnoreNumTimes = 1;
static bool g_bBreak;
static CDialogInitInfo g_Info;
bool s_bInAssert;

static bool IsDebugBreakEnabled()
{
	return strstr( Plat_GetCommandLine(), "-debugbreak" ) != NULL;
}
static bool AreAssertsDisabled()
{
	return strstr( Plat_GetCommandLine(), "-noassert" ) || strstr( Plat_GetCommandLine(), "-nocrashdialog" );
}

static bool AreAssertsEnabledInFileLine( const tchar *pFilename, int iLine )
{
	CAssertDisable **pPrev = &g_pAssertDisables;
	CAssertDisable *pNext;
	for ( CAssertDisable *pCur = g_pAssertDisables; pCur; pCur = pNext )
	{
		pNext = pCur->m_pNext;
		if ( !stricmp( pFilename, pCur->m_Filename ) )
		{
			bool bAssertsEnabled = true;
			if ( pCur->m_LineMin == -1 && pCur->m_LineMax == -1 )
				bAssertsEnabled = false;
			if ( iLine >= pCur->m_LineMin && iLine <= pCur->m_LineMax )
				bAssertsEnabled = false;
			if ( !bAssertsEnabled )
			{
				if ( pCur->m_nIgnoreTimes > 0 && --pCur->m_nIgnoreTimes == 0 )
				{
					*pPrev = pNext;
					delete pCur;
					continue;
				}
				return false;
			}
		}
		pPrev = &pCur->m_pNext;
	}
	return true;
}

CAssertDisable *CreateNewAssertDisable( const tchar *pFilename )
{
	CAssertDisable *pDisable = new CAssertDisable;
	pDisable->m_pNext = g_pAssertDisables;
	g_pAssertDisables = pDisable;
	pDisable->m_LineMin = pDisable->m_LineMax = -1;
	pDisable->m_nIgnoreTimes = -1;
	strncpy( pDisable->m_Filename, g_Info.m_pFilename, sizeof( pDisable->m_Filename ) - 1 );
	pDisable->m_Filename[sizeof( pDisable->m_Filename ) - 1] = 0;
	return pDisable;
}

void IgnoreAssertsInCurrentFile()
{
	CreateNewAssertDisable( g_Info.m_pFilename );
}

CAssertDisable *IgnoreAssertsNearby( int nRange )
{
	CAssertDisable *pDisable = CreateNewAssertDisable( g_Info.m_pFilename );
	pDisable->m_LineMin = g_Info.m_iLine - nRange;
	pDisable->m_LineMax = g_Info.m_iLine - nRange;
	return pDisable;
}

bool ShouldUseNewAssertDialog()
{
	Plat_GetCommandLine();
	return false;
}

bool DoNewAssertDialog( const tchar *pFilename, int line, const tchar *pExpression )
{
	if ( AreAssertsDisabled() )
		return false;
	if ( !ThreadInMainThread() )
		return true;
	if ( IsDebugBreakEnabled() )
		return true;
	if ( !g_bAssertsEnabled || !AreAssertsEnabledInFileLine( pFilename, line ) )
		return false;
	g_Info.m_pFilename = pFilename;
	g_Info.m_iLine = line;
	g_Info.m_pExpression = pExpression;
	g_bBreak = false;
	fprintf( stderr, "%s %i %s", pFilename, line, pExpression );
	return g_bBreak;
}

void SetInAssert( bool bState )
{
	s_bInAssert = bState;
}

bool IsInAssert()
{
	return s_bInAssert;
}
