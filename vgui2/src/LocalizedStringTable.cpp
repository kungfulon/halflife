#include "vgui/ILocalize.h"
#include "../../common/compiler.h"
#include "vgui/IVGui.h"
#include "vgui/ISurface.h"
#include "vgui/ISystem.h"
#include "vgui/KeyValues.h"
#include "vgui_internal.h"
#include "FileSystem.h"
#include "UnicodeFileHelpers.h"
#include "utlsymbol.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <iconv.h>
#include "../../common/stricmp.h"

using namespace vgui2;

char *Q_strncat( char *pDest, const char *pSrc, size_t destBufferSize, int max_chars_to_copy = -1 )
{
	size_t charstocopy;
	size_t len = strlen( pDest );
	size_t srclen = strlen( pSrc );

	if ( max_chars_to_copy < 0 )
		charstocopy = srclen;
	else
		charstocopy = min( max_chars_to_copy, (int)srclen );

	if ( len + charstocopy >= destBufferSize )
		charstocopy = destBufferSize - len - 1;
	if ( !charstocopy )
		return pDest;

	char *pOut = strncat( pDest, pSrc, charstocopy );
	pOut[destBufferSize - 1] = 0;
	return pOut;
}

int Q_UCS2ToUTF8( const ucs2 *pUCS2, int cubSrcInBytes, char *pUTF8, int cubDestSizeInBytes )
{
	pUTF8[0] = 0;
	iconv_t conv_t = iconv_open( "UTF-8", "UCS-2LE" );
	size_t cchResult = (size_t)-1;
	size_t nLenUnicde = cubSrcInBytes;
	size_t nMaxUTF8 = cubDestSizeInBytes;
	char *pIn = (char *)pUCS2;
	char *pOut = pUTF8;
	// The original tests the handle for null and returns the iconv result.
	if ( conv_t )
	{
		cchResult = iconv( conv_t, &pIn, &nLenUnicde, &pOut, &nMaxUTF8 );
		iconv_close( conv_t );
	}

	pUTF8[cubDestSizeInBytes - 1] = 0;
	return cchResult;
}

class CLocalizedStringTable : public ILocalize
{
public:
	CLocalizedStringTable();
	virtual ~CLocalizedStringTable();
	virtual bool AddFile( IFileSystem *fileSystem, const char *szFileName );
	virtual bool SaveToFile( IFileSystem *fileSystem, const char *szFileName );
	virtual void AddString( const char *pString, wchar_t *pValue, const char *fileName );
	virtual wchar_t *Find( const char *pName );
	virtual StringIndex_t FindIndex( const char *pName );
	virtual void RemoveAll();
	virtual int ConvertANSIToUnicode( const char *ansi, wchar_t *unicode, int unicodeBufferSizeInBytes );
	virtual int ConvertUnicodeToANSI( const wchar_t *unicode, char *ansi, int ansiBufferSize );
	virtual void ConstructString( wchar_t *unicodeOutput, int unicodeBufferSizeInBytes, wchar_t *formatString, int numFormatParameters, ... );
	virtual StringIndex_t GetFirstStringIndex();
	virtual StringIndex_t GetNextStringIndex( StringIndex_t index );
	virtual const char *GetNameByIndex( StringIndex_t index );
	virtual wchar_t *GetValueByIndex( StringIndex_t index );
	virtual const char *GetFileNameByIndex( StringIndex_t index );
	virtual void SetValueByIndex( StringIndex_t index, wchar_t *newValue );
	virtual int GetLocalizationFileCount();
	virtual const char *GetLocalizationFileName( int index );
	void ConstructString( wchar_t *unicodeOutput, int unicodeBufferSizeInBytes, wchar_t *formatString, int numFormatParameters, va_list argList );

private:
	virtual void ReloadLocalizationFiles( IFileSystem *filesystem );
	virtual void ConstructString( wchar_t *unicodeOutput, int unicodeBufferSizeInBytes, const char *tokenName, KeyValues *localizationVariables );
	virtual void ConstructString( wchar_t *unicodeOutput, int unicodeBufferSizeInBytes, StringIndex_t unlocalizedTextSymbol, KeyValues *localizationVariables );
	bool AddAllLanguageFiles( IFileSystem *fileSystem, const char *baseFileName );
	void BuildFastValueLookup();
	void DiscardFastValueLookup();
	int FindExistingValueIndex( const wchar_t *value );

	char m_szLanguage[64];
	bool m_bUseOnlyLongestLanguageString;

	struct localizedstring_t
	{
		StringIndex_t nameIndex;
		StringIndex_t valueIndex;
		CUtlSymbol filename;
	};

	static bool SymLess( const localizedstring_t &i1, const localizedstring_t &i2 );
	CUtlRBTree<localizedstring_t, StringIndex_t> m_Lookup;
	CUtlVector<char> m_Names;
	CUtlVector<wchar_t> m_Values;
	CUtlSymbol m_CurrentFile;
	CUtlVector<CUtlSymbol> m_LocalizationFiles;

	struct fastvalue_t
	{
		int valueindex;
		const wchar_t *search;
		static CLocalizedStringTable *s_pTable;
	};

	static bool FastValueLessFunc( const fastvalue_t &lhs, const fastvalue_t &rhs );
	CUtlRBTree<fastvalue_t, int> m_FastValueLookup;
	static CLocalizedStringTable *s_pTable;
};

CLocalizedStringTable g_StringTable;

EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CLocalizedStringTable, ILocalize, VGUI_LOCALIZE_INTERFACE_VERSION, g_StringTable );

// Compatibility interface with 16-bit string indices.
namespace vgui2
{
	typedef unsigned short OldStringIndex_t;

	class CLocalizedStringTable_VGUI_Localize002 : public IBaseInterface
	{
	public:
		virtual bool AddFile( IFileSystem *fileSystem, const char *fileName )
		{
			return g_StringTable.AddFile( fileSystem, fileName );
		}

		virtual void RemoveAll()
		{
			g_StringTable.RemoveAll();
		}

		virtual wchar_t *Find( const char *tokenName )
		{
			return g_StringTable.Find( tokenName );
		}

		virtual int ConvertANSIToUnicode( const char *ansi, wchar_t *unicode, int unicodeBufferSizeInBytes )
		{
			return g_StringTable.ConvertANSIToUnicode( ansi, unicode, unicodeBufferSizeInBytes );
		}

		virtual int ConvertUnicodeToANSI( const wchar_t *unicode, char *ansi, int ansiBufferSize )
		{
			return g_StringTable.ConvertUnicodeToANSI( unicode, ansi, ansiBufferSize );
		}

		virtual OldStringIndex_t FindIndex( const char *tokenName )
		{
			return g_StringTable.FindIndex( tokenName );
		}

		virtual void ConstructString( wchar_t *unicodeOuput, int unicodeBufferSizeInBytes, wchar_t *formatString, int numFormatParameters, ... )
		{
			va_list argList;
			va_start( argList, numFormatParameters );
			g_StringTable.ConstructString( unicodeOuput, unicodeBufferSizeInBytes, formatString, numFormatParameters, argList );
			va_end( argList );
		}

		virtual const char *GetNameByIndex( OldStringIndex_t index )
		{
			return g_StringTable.GetNameByIndex( index );
		}

		virtual wchar_t *GetValueByIndex( OldStringIndex_t index )
		{
			return g_StringTable.GetValueByIndex( index );
		}

		virtual OldStringIndex_t GetFirstStringIndex()
		{
			return g_StringTable.GetFirstStringIndex();
		}

		virtual OldStringIndex_t GetNextStringIndex( OldStringIndex_t index )
		{
			return g_StringTable.GetNextStringIndex( index );
		}

		virtual void AddString( const char *tokenName, wchar_t *unicodeString, const char *fileName )
		{
			g_StringTable.AddString( tokenName, unicodeString, fileName );
		}

		virtual void SetValueByIndex( OldStringIndex_t index, wchar_t *newValue )
		{
			g_StringTable.SetValueByIndex( index, newValue );
		}

		virtual bool SaveToFile( IFileSystem *fileSystem, const char *fileName )
		{
			return g_StringTable.SaveToFile( fileSystem, fileName );
		}

		virtual int GetLocalizationFileCount()
		{
			return g_StringTable.GetLocalizationFileCount();
		}

		virtual const char *GetLocalizationFileName( int index )
		{
			return g_StringTable.GetLocalizationFileName( index );
		}

		virtual const char *GetFileNameByIndex( OldStringIndex_t index )
		{
			return g_StringTable.GetFileNameByIndex( index );
		}
	};
}

CLocalizedStringTable_VGUI_Localize002 g_StringTable_Localize002;

EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CLocalizedStringTable_VGUI_Localize002, CLocalizedStringTable_VGUI_Localize002,
	"VGUI_Localize002", g_StringTable_Localize002 );

CLocalizedStringTable::CLocalizedStringTable()
	: m_Lookup( 0, 0, SymLess ), m_Names( 1024 ), m_Values( 2048 ),
	  m_FastValueLookup( 0, 0, FastValueLessFunc )
{
	m_bUseOnlyLongestLanguageString = false;
}

CLocalizedStringTable::~CLocalizedStringTable()
{
	m_Names.Purge();
	m_Values.Purge();
	m_LocalizationFiles.Purge();
}

bool CLocalizedStringTable::AddFile( IFileSystem *fileSystem, const char *szFileName )
{
	const char *const LANGUAGE_STRING = "%language%";
	const char *const ENGLISH_STRING = "english";
	const int MAX_LANGUAGE_NAME_LENGTH = 64;
	char language[MAX_LANGUAGE_NAME_LENGTH];
	char fileName[4096];
	int offs = 0;
	bool success = false;

	memset( language, 0, sizeof( language ) );
	strncpy( fileName, szFileName, sizeof( fileName ) );

	const char *langptr = strstr( szFileName, LANGUAGE_STRING );
	if ( langptr )
	{
		offs = langptr - szFileName;
		strncpy( fileName, szFileName, offs );
		fileName[offs] = 0;

		if ( g_pSystem->CommandLineParamExists( "-all_languages" ) )
		{
			m_bUseOnlyLongestLanguageString = true;
			return AddAllLanguageFiles( fileSystem, fileName );
		}

		// English supplies the fallback entries before the selected language.
		Q_strncat( fileName, ENGLISH_STRING, sizeof( fileName ) );
		offs += strlen( LANGUAGE_STRING );
		Q_strncat( fileName, szFileName + offs, sizeof( fileName ) );
		success = AddFile( fileSystem, fileName );

		language[0] = 0;
		const char *pchLang = g_pSurface->GetLanguage();
		if ( pchLang && pchLang[0] )
			strncpy( language, pchLang, sizeof( language ) );
		if ( language[0] || g_pSystem->GetRegistryString( "HKEY_CURRENT_USER\\Software\\Valve\\Steam\\Language", language, sizeof( language ) - 1 ) )
		{
			if ( strlen( language ) > 0 && stricmp( language, ENGLISH_STRING ) )
			{
				offs = langptr - szFileName;
				strncpy( fileName, szFileName, offs );
				fileName[offs] = 0;
				Q_strncat( fileName, language, sizeof( fileName ) );
				offs += strlen( LANGUAGE_STRING );
				Q_strncat( fileName, szFileName + offs, sizeof( fileName ) );
				success &= AddFile( fileSystem, fileName );
			}
		}
		return success;
	}

	FileHandle_t file = fileSystem->Open( fileName, "rb" );
	// Inferred cold path. Scout schedules the token copy as in the original.
	if ( HLSDK_UNLIKELY( !file ) )
	{
		g_pIVgui->DPrintf( "ILocalize::AddFile() failed to load file \"%s\".\n", szFileName );
		return false;
	}

	m_CurrentFile = fileName;
	int oldindex = m_LocalizationFiles.Find( m_CurrentFile );
	if ( oldindex < m_LocalizationFiles.Count() && oldindex >= 0 )
		m_LocalizationFiles.Remove( oldindex );
	m_LocalizationFiles.AddToTail( m_CurrentFile );

	int fileSize = fileSystem->Size( file );
	ucs2 *memBlock = (ucs2 *)malloc( fileSize + sizeof( ucs2 ) );
	ucs2 *data = memBlock;
	fileSystem->Read( data, fileSize, file );
	data[fileSize / sizeof( ucs2 )] = 0;
	if ( *data != 0xfeff )
	{
		fileSystem->Close( file );
		free( memBlock );
		return false;
	}
	++data;

	enum states_e
	{
		STATE_BASE,
		STATE_TOKENS
	};

	bool bQuoted;
	bool bEnglishFile = false;
	if ( strstr( fileName, "_english.txt" ) )
		bEnglishFile = true;

	bool spew = false;
	if ( g_pSystem->CommandLineParamExists( "-ccsyntax" ) )
		spew = true;
	(void)spew;

	BuildFastValueLookup();

	states_e state = STATE_BASE;
	while ( true )
	{
		// Preserve the recorded limits. Input tokens must leave room for
		// the terminators written by ReadUnicodeToken.
		ucs2 keytoken[128];
		ucs2 *pchNewdata = ReadUnicodeToken( data, keytoken, 128, bQuoted );
		if ( !keytoken[0] )
			break;

		char key[128];
		Q_UCS2ToUTF8( keytoken, ( pchNewdata - data ) * sizeof( ucs2 ), key, sizeof( key ) );
		data = pchNewdata;
		if ( !strnicmp( key, "//", 2 ) )
		{
			data = ReadToEndOfLine( data );
			continue;
		}

		ucs2 valuetoken[2048];
		data = ReadUnicodeToken( data, valuetoken, 2048, bQuoted );
		if ( !valuetoken[0] && !bQuoted )
			break;

		if ( state == STATE_BASE )
		{
			if ( !stricmp( key, "Language" ) )
			{
				char value[2048];
				Q_UCS2ToUTF8( valuetoken, sizeof( valuetoken ), value, sizeof( value ) );
				strncpy( m_szLanguage, value, sizeof( m_szLanguage ) - 1 );
			}
			else if ( !stricmp( key, "Tokens" ) )
			{
				state = STATE_TOKENS;
			}
			else if ( !stricmp( key, "}" ) )
			{
				break;
			}
		}
		else if ( state == STATE_TOKENS )
		{
			if ( !stricmp( key, "}" ) )
			{
				state = STATE_BASE;
				continue;
			}

			if ( !bEnglishFile && !strnicmp( key, "[english]", 9 ) )
				continue;

			wchar_t fullString[2049];
			int i;
			for ( i = 0; i < 2048 && valuetoken[i]; ++i )
				fullString[i] = valuetoken[i];
			fullString[i] = 0;

			AddString( key, fullString, NULL );
		}
	}

	DiscardFastValueLookup();
	fileSystem->Close( file );
	free( memBlock );
	m_CurrentFile = UTL_INVAL_SYMBOL;
	return true;
}

bool CLocalizedStringTable::AddAllLanguageFiles( IFileSystem *fileSystem, const char *baseFileName )
{
	bool success = true;

	char szFilePath[4096];
	strncpy( szFilePath, baseFileName, sizeof( szFilePath ) );
	char *lastSlash = strrchr( szFilePath, '\\' );
	if ( !lastSlash )
		lastSlash = strrchr( szFilePath, '/' );

	if ( lastSlash )
		lastSlash[1] = 0;
	else
		szFilePath[0] = 0;

	char szSearchPath[4096];
	snprintf( szSearchPath, sizeof( szSearchPath ), "%s*.txt", baseFileName );

	FileFindHandle_t hFind = 0;
	const char *file = fileSystem->FindFirst( szSearchPath, &hFind );
	while ( file )
	{
		char szFile[4096];
		snprintf( szFile, sizeof( szFile ), "%s%s", szFilePath, file );
		success &= AddFile( fileSystem, szFile );
		file = fileSystem->FindNext( hFind );
	}
	fileSystem->FindClose( hFind );
	return success;
}

bool CLocalizedStringTable::SaveToFile( IFileSystem *fileSystem, const char *szFileName )
{
	FileHandle_t file = fileSystem->Open( szFileName, "wb" );
	if ( !file )
		return false;

	CUtlSymbol fileName( szFileName );

	unsigned short marker = 0xfeff;
	fileSystem->Write( &marker, sizeof( marker ), file );

	const char *startStr = "\"lang\"\r\n{\r\n\"Language\" \"English\"\r\n\"Tokens\"\r\n{\r\n";
	const char *endStr = "}\r\n}\r\n";

	// Linux retains the two-byte marker followed by native wchar_t data.
	static wchar_t unicodeString[1024];
	int strLength = ConvertANSIToUnicode( startStr, unicodeString, sizeof( unicodeString ) );
	if ( !strLength )
		return false;

	fileSystem->Write( unicodeString, wcslen( unicodeString ) * sizeof( wchar_t ), file );

	wchar_t unicodeSpace = L' ';
	wchar_t unicodeQuote = L'"';
	wchar_t unicodeCR = L'\r';
	wchar_t unicodeNewline = L'\n';
	wchar_t unicodeTab = L'\t';

	for ( StringIndex_t idx = GetFirstStringIndex(); idx != INVALID_STRING_INDEX; idx = GetNextStringIndex( idx ) )
	{
		if ( fileName != m_Lookup[idx].filename )
			continue;

		const char *name = GetNameByIndex( idx );
		wchar_t *value = GetValueByIndex( idx );
		int nameLength = ConvertANSIToUnicode( name, unicodeString, sizeof( unicodeString ) );

		fileSystem->Write( &unicodeTab, sizeof( wchar_t ), file );

		fileSystem->Write( &unicodeQuote, sizeof( wchar_t ), file );
		fileSystem->Write( unicodeString, wcslen( unicodeString ) * sizeof( wchar_t ), file );
		fileSystem->Write( &unicodeQuote, sizeof( wchar_t ), file );

		fileSystem->Write( &unicodeTab, sizeof( wchar_t ), file );
		fileSystem->Write( &unicodeTab, sizeof( wchar_t ), file );

		fileSystem->Write( &unicodeQuote, sizeof( wchar_t ), file );
		fileSystem->Write( value, wcslen( value ) * sizeof( wchar_t ), file );
		fileSystem->Write( &unicodeQuote, sizeof( wchar_t ), file );

		fileSystem->Write( &unicodeCR, sizeof( wchar_t ), file );
		fileSystem->Write( &unicodeNewline, sizeof( wchar_t ), file );
	}

	strLength = ConvertANSIToUnicode( endStr, unicodeString, sizeof( unicodeString ) );
	fileSystem->Write( unicodeString, strLength * sizeof( wchar_t ), file );
	fileSystem->Close( file );
	return true;
}

void CLocalizedStringTable::ReloadLocalizationFiles( IFileSystem *filesystem )
{
	for ( int i = 0; i < m_LocalizationFiles.Count(); ++i )
		AddFile( filesystem, m_LocalizationFiles[i].String() );
}

struct LessCtx_t
{
	const char *m_pUserString;
	CLocalizedStringTable *m_pTable;

	LessCtx_t() : m_pUserString( NULL ), m_pTable( NULL ) {}
};

static LessCtx_t g_LessCtx;

bool CLocalizedStringTable::SymLess( const CLocalizedStringTable::localizedstring_t &i1, const CLocalizedStringTable::localizedstring_t &i2 )
{
	const char *str1 = ( i1.nameIndex == INVALID_STRING_INDEX ) ?
		g_LessCtx.m_pUserString : &g_LessCtx.m_pTable->m_Names[i1.nameIndex];
	const char *str2 = ( i2.nameIndex == INVALID_STRING_INDEX ) ?
		g_LessCtx.m_pUserString : &g_LessCtx.m_pTable->m_Names[i2.nameIndex];

	return stricmp( str1, str2 ) < 0;
}

wchar_t *CLocalizedStringTable::Find( const char *pName )
{
	StringIndex_t idx = FindIndex( pName );
	if ( idx == INVALID_STRING_INDEX )
		return NULL;

	return &m_Values[m_Lookup[idx].valueIndex];
}

StringIndex_t CLocalizedStringTable::FindIndex( const char *pName )
{
	if ( !pName )
		return 0;

	if ( pName[0] == '#' )
		++pName;

	g_LessCtx.m_pUserString = pName;
	g_LessCtx.m_pTable = this;

	localizedstring_t invalidItem;
	invalidItem.nameIndex = INVALID_STRING_INDEX;
	invalidItem.valueIndex = INVALID_STRING_INDEX;
	return m_Lookup.Find( invalidItem );
}

void CLocalizedStringTable::AddString( const char *pString, wchar_t *pValue, const char *fileName )
{
	if ( !pString )
		return;

	int valueIndex = FindExistingValueIndex( pValue );
	if ( valueIndex == -1 )
	{
		int len = wcslen( pValue ) + 1;
		valueIndex = m_Values.AddMultipleToTail( len );
		memcpy( &m_Values[valueIndex], pValue, len * sizeof( wchar_t ) );
	}

	StringIndex_t stridx = FindIndex( pString );
	localizedstring_t item;
	item.nameIndex = stridx;

	if ( stridx == INVALID_STRING_INDEX )
	{
		int len = strlen( pString ) + 1;
		stridx = m_Names.AddMultipleToTail( len );
		memcpy( &m_Names[stridx], pString, len );

		item.nameIndex = stridx;
		item.valueIndex = valueIndex;
		item.filename = fileName ? CUtlSymbol( fileName ) : m_CurrentFile;
		m_Lookup.Insert( item );
	}
	else
	{
		if ( m_bUseOnlyLongestLanguageString )
		{
			wchar_t *newValue = pValue;
			wchar_t *oldValue = GetValueByIndex( stridx );

			int newWide, oldWide, tall;
			g_pSurface->GetTextSize( 1, newValue, newWide, tall );
			g_pSurface->GetTextSize( 1, oldValue, oldWide, tall );
			if ( newWide < oldWide )
				return;
		}

		item.nameIndex = GetNameByIndex( stridx ) - m_Names.Base();
		item.valueIndex = valueIndex;
		item.filename = fileName ? CUtlSymbol( fileName ) : m_CurrentFile;
		m_Lookup[stridx] = item;
	}
}

void CLocalizedStringTable::RemoveAll()
{
	m_Lookup.RemoveAll();
	m_Names.RemoveAll();
	m_Values.RemoveAll();
	m_LocalizationFiles.RemoveAll();
}

StringIndex_t CLocalizedStringTable::GetFirstStringIndex()
{
	return m_Lookup.FirstInorder();
}

StringIndex_t CLocalizedStringTable::GetNextStringIndex( StringIndex_t index )
{
	index = m_Lookup.NextInorder( index );
	return index == m_Lookup.InvalidIndex() ? INVALID_STRING_INDEX : index;
}

const char *CLocalizedStringTable::GetNameByIndex( StringIndex_t index )
{
	localizedstring_t &lstr = m_Lookup[index];
	return &m_Names[lstr.nameIndex];
}

wchar_t *CLocalizedStringTable::GetValueByIndex( StringIndex_t index )
{
	if ( index == INVALID_STRING_INDEX )
		return NULL;

	localizedstring_t &lstr = m_Lookup[index];
	return &m_Values[lstr.valueIndex];
}

CLocalizedStringTable *CLocalizedStringTable::s_pTable = NULL;

bool CLocalizedStringTable::FastValueLessFunc( const CLocalizedStringTable::fastvalue_t &lhs, const CLocalizedStringTable::fastvalue_t &rhs )
{
	const wchar_t *w1 = lhs.search ? lhs.search : &s_pTable->m_Values[lhs.valueindex];
	const wchar_t *w2 = rhs.search ? rhs.search : &s_pTable->m_Values[rhs.valueindex];
	return wcscmp( w1, w2 ) < 0;
}

void CLocalizedStringTable::BuildFastValueLookup()
{
	m_FastValueLookup.RemoveAll();
	s_pTable = this;

	int c = m_Lookup.Count();
	for ( int i = 0; i < c; ++i )
	{
		fastvalue_t val;
		val.valueindex = m_Lookup[i].valueIndex;
		val.search = NULL;
		m_FastValueLookup.Insert( val );
	}
}

void CLocalizedStringTable::DiscardFastValueLookup()
{
	m_FastValueLookup.RemoveAll();
	s_pTable = NULL;
}

int CLocalizedStringTable::FindExistingValueIndex( const wchar_t *value )
{
	if ( !s_pTable )
		return -1;

	fastvalue_t val;
	val.valueindex = -1;
	val.search = value;
	int idx = m_FastValueLookup.Find( val );
	if ( idx != m_FastValueLookup.InvalidIndex() )
		return m_FastValueLookup[idx].valueindex;
	return -1;
}

const char *CLocalizedStringTable::GetFileNameByIndex( StringIndex_t index )
{
	localizedstring_t &lstr = m_Lookup[index];
	return lstr.filename.String();
}

void CLocalizedStringTable::SetValueByIndex( StringIndex_t index, wchar_t *newValue )
{
	localizedstring_t &lstr = m_Lookup[index];
	wchar_t *wstr = &m_Values[lstr.valueIndex];

	int newLen = wcslen( newValue );
	int oldLen = wcslen( wstr );
	if ( newLen > oldLen )
	{
		lstr.valueIndex = m_Values.AddMultipleToTail( newLen + 1 );
		memcpy( &m_Values[lstr.valueIndex], newValue, ( newLen + 1 ) * sizeof( wchar_t ) );
	}
	else
	{
		wcscpy( wstr, newValue );
	}
}

int CLocalizedStringTable::GetLocalizationFileCount()
{
	return m_LocalizationFiles.Count();
}

const char *CLocalizedStringTable::GetLocalizationFileName( int index )
{
	return m_LocalizationFiles[index].String();
}

int CLocalizedStringTable::ConvertANSIToUnicode( const char *ansi, wchar_t *unicode, int unicodeBufferSizeInBytes )
{
	if ( !ansi || !unicode )
		return -1;

	int chars = mbstowcs( unicode, ansi, unicodeBufferSizeInBytes / sizeof( wchar_t ) );
	unicode[unicodeBufferSizeInBytes / sizeof( wchar_t ) - 1] = 0;
	return chars;
}

int CLocalizedStringTable::ConvertUnicodeToANSI( const wchar_t *unicode, char *ansi, int ansiBufferSize )
{
	if ( !ansi || !unicode )
		return -1;

	int result = wcstombs( ansi, unicode, ansiBufferSize );
	ansi[ansiBufferSize - 1] = 0;
	return result;
}

void CLocalizedStringTable::ConstructString( wchar_t *unicodeOutput, int unicodeBufferSizeInBytes, wchar_t *formatString, int numFormatParameters, ... )
{
	if ( !formatString )
	{
		*unicodeOutput = 0;
		return;
	}

	va_list argList;
	va_start( argList, numFormatParameters );
	ConstructString( unicodeOutput, unicodeBufferSizeInBytes, formatString, numFormatParameters, argList );
	va_end( argList );
}

void CLocalizedStringTable::ConstructString( wchar_t *unicodeOutput, int unicodeBufferSizeInBytes, wchar_t *formatString, int numFormatParameters, va_list argList )
{
	int unicodeBufferSize = unicodeBufferSizeInBytes / sizeof( wchar_t );
	wchar_t *searchPos = formatString;
	wchar_t *outputPos = unicodeOutput;

	int formatLength = wcslen( formatString );
	while ( *searchPos && unicodeBufferSize > 1 )
	{
		if ( *searchPos == L'%' && formatLength >= 3 && searchPos[1] == L's' &&
			searchPos[2] >= L'1' && searchPos[2] <= L'9' )
		{
			int argindex = searchPos[2] - L'1';
			if ( argindex < numFormatParameters )
			{
				// i386 va_list is a pointer into the argument stack. Parameters
				// must be non-null, as the original still measures their length.
				wchar_t *param = ((wchar_t **)argList)[argindex];
				if ( !param )
					*outputPos = 0;

				int paramSize = wcslen( param );
				if ( paramSize > unicodeBufferSize )
					paramSize = unicodeBufferSize - 1;

				wcsncpy( outputPos, param, paramSize );
				unicodeBufferSize -= paramSize;
				outputPos += paramSize;

				searchPos += 3;
				formatLength -= 3;
			}
			else
			{
				*outputPos = *searchPos;
				++outputPos;
				--unicodeBufferSize;
				++searchPos;
				--formatLength;
			}
		}
		else
		{
			*outputPos = *searchPos;
			++outputPos;
			--unicodeBufferSize;
			++searchPos;
			--formatLength;
		}
	}
	*outputPos = 0;
}

void CLocalizedStringTable::ConstructString( wchar_t *unicodeOutput, int unicodeBufferSizeInBytes, const char *tokenName, KeyValues *localizationVariables )
{
	StringIndex_t index = FindIndex( tokenName );
	if ( index != INVALID_STRING_INDEX )
	{
		ConstructString( unicodeOutput, unicodeBufferSizeInBytes, index, localizationVariables );
	}
	else
	{
		ConvertANSIToUnicode( tokenName, unicodeOutput, unicodeBufferSizeInBytes );
	}
}

void CLocalizedStringTable::ConstructString( wchar_t *unicodeOutput, int unicodeBufferSizeInBytes, StringIndex_t unlocalizedTextSymbol, KeyValues *localizationVariables )
{
	if ( unicodeBufferSizeInBytes <= 0 )
		return;

	*unicodeOutput = 0;
	const wchar_t *searchPos = GetValueByIndex( unlocalizedTextSymbol );
	if ( !searchPos )
	{
		wcsncpy( unicodeOutput, L"[unknown string]", unicodeBufferSizeInBytes / sizeof( wchar_t ) );
		return;
	}

	wchar_t *outputPos = unicodeOutput;
	// The original counts payload characters here. Leave space for its final terminator.
	int unicodeBufferSize = unicodeBufferSizeInBytes / sizeof( wchar_t );
	while ( *searchPos && unicodeBufferSize > 0 )
	{
		bool shouldAdvance = true;
		if ( *searchPos == L'%' )
		{
			if ( searchPos[1] == L's' && searchPos[2] >= L'0' && searchPos[2] <= L'9' )
			{
				// Leave numbered arguments intact for the positional formatter.
			}
			else if ( searchPos[1] == L'%' )
			{
				searchPos++;
			}
			else if ( localizationVariables )
			{
				const wchar_t *varStart = searchPos + 1;
				const wchar_t *varEnd = wcschr( varStart, L'%' );
				if ( varEnd && *varEnd == L'%' )
				{
					char variableName[32];
					char *vset = variableName;
					for ( const wchar_t *pws = varStart; pws < varEnd && vset < variableName + sizeof( variableName ) - 1; ++pws )
					{
						*vset = (char)*pws;
						++vset;
					}
					*vset = 0;

					const wchar_t *value = localizationVariables->GetWString( variableName, L"[unknown]" );
					int paramSize = wcslen( value );
					if ( paramSize > unicodeBufferSize )
						paramSize = unicodeBufferSize;

					wcsncpy( outputPos, value, paramSize );
					unicodeBufferSize -= paramSize;
					outputPos += paramSize;
					searchPos = varEnd + 1;
					shouldAdvance = false;
				}
			}
		}
		if ( shouldAdvance )
		{
			*outputPos = *searchPos;
			++searchPos;
			++outputPos;
			--unicodeBufferSize;
		}
	}
	*outputPos = 0;
}
