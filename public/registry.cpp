#include "iregistry.h"
#if defined( HW_ENGINE ) || defined( LAUNCHER )
#define USE_FILE_REGISTRY
#include "UtlVector.h"
#include <stdio.h>
#include <limits.h>
#endif

class CRegistry : public IRegistry
{
	bool m_bValid;
	int m_hKey;
#ifdef USE_FILE_REGISTRY
	FILE *m_fConfig;
	struct KV
	{
		char key[64];
		char value[64];
	};
	CUtlVector<KV> m_vecValues;
#endif

public:
	CRegistry( void );
	virtual ~CRegistry( void );
	virtual void Init( void );
	virtual void Shutdown( void );
	virtual int ReadInt( const char *key, int defaultValue );
	virtual void WriteInt( const char *key, int value );
	virtual const char *ReadString( const char *key, const char *defaultValue );
	virtual void WriteString( const char *key, const char *value );
#ifdef USE_FILE_REGISTRY
private:
	void LoadKeyValuesFromDisk( void );
	void WriteKeyValuesToDisk( void );
	void GetKeyValues( void );
#endif
};

static CRegistry g_Registry;
IRegistry *registry = &g_Registry;

CRegistry::CRegistry( void )
{
	m_bValid = false;
	m_hKey = 0;
#ifdef USE_FILE_REGISTRY
	m_fConfig = NULL;
#endif
}

#ifdef USE_FILE_REGISTRY
static char *GetPlatformName( void )
{
	return "hl";
}
#endif

CRegistry::~CRegistry( void )
{
	Shutdown();
}

#ifdef USE_FILE_REGISTRY
void CRegistry::LoadKeyValuesFromDisk( void )
{
	char szFileName[PATH_MAX];

	if ( m_fConfig )
		fclose( m_fConfig );
	m_vecValues.RemoveAll();

	snprintf( szFileName, sizeof( szFileName ), "%s.conf", GetPlatformName() );
	m_fConfig = fopen( szFileName, "r" );
	if ( !m_fConfig )
		return;

	while ( !feof( m_fConfig ) )
	{
		char szLine[256];
		if ( !fgets( szLine, sizeof( szLine ), m_fConfig ) )
			break;

		char *pszVal = strchr( szLine, '=' );
		if ( pszVal )
		{
			*pszVal++ = 0;
			int len = strlen( pszVal );
			if ( pszVal[len - 1] == '\n' )
				pszVal[len - 1] = 0;

			KV val;
			strncpy( val.key, szLine, sizeof( val.key ) );
			strncpy( val.value, pszVal, sizeof( val.value ) );
			m_vecValues.AddToTail( val );
		}
	}

	fclose( m_fConfig );
	m_fConfig = NULL;
}

void CRegistry::WriteKeyValuesToDisk( void )
{
#ifdef HW_ENGINE
	if ( m_vecValues.Count() )
	{
		char szFileName[PATH_MAX];
		snprintf( szFileName, sizeof( szFileName ), "%s.conf", GetPlatformName() );
		m_fConfig = fopen( szFileName, "w+" );
		for ( int i = 0; i < m_vecValues.Count(); ++i )
			fprintf( m_fConfig, "%s=%s\n", m_vecValues[i].key, m_vecValues[i].value );
		fclose( m_fConfig );
		m_fConfig = NULL;
	}
#endif
}

void CRegistry::GetKeyValues( void )
{
	// The launcher rereads hl.conf on every lookup and never saves its changes.
#ifdef HW_ENGINE
	if ( m_vecValues.Count() )
		return;
#endif
	LoadKeyValuesFromDisk();
}

#endif

int CRegistry::ReadInt( const char *key, int defaultValue )
{
#ifdef USE_FILE_REGISTRY
	GetKeyValues();
	for ( int i = 0; i < m_vecValues.Count(); i++ )
		if ( !strnicmp( key, m_vecValues[i].key, strlen( key ) ) )
			return atoi( m_vecValues[i].value );
#endif
	return defaultValue;
}

void CRegistry::WriteInt( const char *key, int value )
{
#ifdef USE_FILE_REGISTRY
	LoadKeyValuesFromDisk();
	bool bFound = false;
	char szVal[32];
	snprintf( szVal, sizeof( szVal ), "%d", value );

	int i;
	for ( i = 0; i < m_vecValues.Count(); ++i )
	{
		if ( !strnicmp( key, m_vecValues[i].key, strlen( key ) ) )
		{
			strncpy( m_vecValues[i].value, szVal, sizeof( m_vecValues[i].value ) );
			bFound = true;
		}
	}

	if ( !bFound )
	{
		i = m_vecValues.AddToTail();
		strncpy( m_vecValues[i].key, key, sizeof( m_vecValues[i].key ) );
		strncpy( m_vecValues[i].value, szVal, sizeof( m_vecValues[i].value ) );
	}
	WriteKeyValuesToDisk();
#endif
}

const char *CRegistry::ReadString( const char *key, const char *defaultValue )
{
#ifdef USE_FILE_REGISTRY
	GetKeyValues();
	for ( int i = 0; i < m_vecValues.Count(); i++ )
		if ( !strnicmp( key, m_vecValues[i].key, strlen( key ) ) )
			return m_vecValues[i].value;
#endif
	return defaultValue;
}

void CRegistry::WriteString( const char *key, const char *value )
{
#ifdef USE_FILE_REGISTRY
	LoadKeyValuesFromDisk();
	bool bFound = false;

	int i;
	for ( i = 0; i < m_vecValues.Count(); ++i )
	{
		if ( !strnicmp( key, m_vecValues[i].key, strlen( key ) ) )
		{
			strncpy( m_vecValues[i].value, value, sizeof( m_vecValues[i].value ) );
			bFound = true;
		}
	}

	if ( !bFound )
	{
		i = m_vecValues.AddToTail();
		strncpy( m_vecValues[i].key, key, sizeof( m_vecValues[i].key ) );
		strncpy( m_vecValues[i].value, value, sizeof( m_vecValues[i].value ) );
	}
	WriteKeyValuesToDisk();
#endif
}

void CRegistry::Init( void )
{
#ifdef USE_FILE_REGISTRY
	LoadKeyValuesFromDisk();
#endif
}

void CRegistry::Shutdown( void )
{
}
