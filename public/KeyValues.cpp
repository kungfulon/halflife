#include "../common/compiler.h"
#include "vgui/KeyValues.h"
#include "IKeyValues.h"
#include "color.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <ctype.h>
#include "FileSystem.h"
#include "UtlBuffer.h"
#include HLSDK_ALLOCA_HEADER
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

extern IKeyValues *keyvalues();

KeyValues::KeyValues( const char *SetName )
{
	Init( SetName );
}

KeyValues::KeyValues( const char *SetName, const char *firstKey, const char *firstValue )
{
	Init( SetName );
	SetString( firstKey, firstValue );
}

KeyValues::KeyValues( const char *SetName, const char *firstKey, const wchar_t *firstValue )
{
	Init( SetName );
	SetWString( firstKey, firstValue );
}

KeyValues::KeyValues( const char *SetName, const char *firstKey, int firstValue )
{
	Init( SetName );
	SetInt( firstKey, firstValue );
}

KeyValues::KeyValues( const char *SetName, const char *firstKey, const char *firstValue, const char *secondKey, const char *secondValue )
{
	Init( SetName );
	SetString( firstKey, firstValue );
	SetString( secondKey, secondValue );
}

KeyValues::KeyValues( const char *SetName, const char *firstKey, int firstValue, const char *secondKey, int secondValue )
{
	Init( SetName );
	SetInt( firstKey, firstValue );
	SetInt( secondKey, secondValue );
}

void KeyValues::Init( const char *setName )
{
	m_iKeyName = keyvalues()->GetSymbolForString( setName );
	m_iDataType = TYPE_NONE;
	m_pSub = NULL;
	m_pPeer = NULL;
	m_iValue = 0;
	m_iAllocationSize = 0;
}

KeyValues::~KeyValues()
{
	{
		KeyValues *datNext;
		for ( KeyValues *dat = m_pSub; dat; dat = datNext )
		{
			datNext = dat->m_pPeer;
			delete dat;
		}
	}
	FreeAllocatedValue();
}

const char *KeyValues::GetName() const
{
	return keyvalues()->GetStringForSymbol( m_iKeyName );
}

int KeyValues::GetNameSymbol() const
{
	return m_iKeyName;
}

static char *ReadToken( char **buffer )
{
	// The returned string is overwritten by the next token.
	// The cursor always follows the bytes consumed from the input.

	static char buf[512];

	int bufC = 0;
	char c = 0;
	bool skipWhitespace = true;

	// Skip whitespace and line comments.
	while ( skipWhitespace )
	{
		// Find the first non-space byte.

		do
		{
			c = **buffer;
			(*buffer)++;
		} while ( isspace( c ) );

		// A single slash starts a token. Two slashes start a comment.

		if ( c == '/' )
		{
			c = **buffer;
			(*buffer)++;

			if ( c != '/' )
			{
				// Keep the slash as a prefix. The next byte has already
				// been consumed and is still in c.
				if ( bufC < sizeof( buf ) )
					buf[bufC++] = '/';
				skipWhitespace = false;
			}
			else
			{
				while ( c > 0 && c != '\n' )
				{
					c = **buffer;
					(*buffer)++;
				}
			}
		}
		else
			skipWhitespace = false;
	}

	if ( c == '"' )
	{
		// Quoted strings can contain whitespace.
		while ( true )
		{
			c = **buffer;
			(*buffer)++;

			// Stop at a closing quote or NUL.
			if ( c == '"' )
				break;
			if ( c == 0 )
				break;

			// Process backslash escapes.
			if ( c == '\\' )
			{
				// Take the next character literally, except for n and t.
				c = **buffer;
				(*buffer)++;

				switch ( c ) {
				case '"':  c = '"';  break;
				case 'n':  c = '\n'; break;
				case '\\': c = '\\'; break;
				case 't':  c = '\t'; break;
				default:
					break;
				}
			}

			if ( bufC < sizeof( buf ) )
			{
				buf[bufC++] = c;
			}
		}
	}
	else
	{
		// Unquoted token.
		while ( **buffer )
		{
			if ( c < 0 )
				break;

			if ( isspace( c ) )
				break;

			if ( bufC < 512 )
			{
				buf[bufC++] = c;
			}

			c = **buffer;
			(*buffer)++;
		}
	}

	// Only an initial negative byte is an end marker.
	if ( !bufC && c < 0 )
		return NULL;

	// Reserve room for the terminator.
	if ( bufC == sizeof( buf ) )
	{
		bufC = sizeof( buf ) - 1;
	}
	buf[bufC] = 0;
	return buf;
}

bool KeyValues::LoadFromFile( IFileSystem *filesystem, const char *resourceName, const char *pathID )
{
	FileHandle_t f = filesystem->Open( resourceName, "rb", pathID );
	if ( !f )
	{
		return false;
	}
	int fileSize = filesystem->Size( f );
	void *bufStart = malloc( fileSize + 1 );
	char *buffer = (char *)bufStart;
	if ( !buffer )
	{
		return false;
	}
	buffer[fileSize] = 0;
	filesystem->Read( buffer, fileSize, f );
	LoadFromBuffer( buffer );
	filesystem->Close( f );
	free( bufStart );
	return true;
}

void KeyValues::LoadFromBuffer( const char *buffer )
{
	char *bufStart = (char *)buffer;
	char *s = ReadToken( &bufStart );
	if ( s )
	{
		int newName = keyvalues()->GetSymbolForString( s );
		m_iKeyName = newName;
	}
	s = ReadToken( &bufStart );
	if ( m_iKeyName >= 0 && s && s[0] == '{' )
	{
		RecursiveLoadFromBuffer( &bufStart );
	}
}

void KeyValues::RecursiveLoadFromBuffer( char **buffer )
{
	while ( true )
	{
		char *s = ReadToken( buffer );
		if ( !s || !s[0] || !strcmp( s, "}" ) )
		{
			break;
		}
		KeyValues *dat = FindKey( s, true );
		s = ReadToken( buffer );
		if ( !s || !strcmp( s, "}" ) )
		{
			break;
		}
		if ( !strcmp( s, "{" ) )
		{
			dat->RecursiveLoadFromBuffer( buffer );
		}
		else
		{
			int len = strlen( s ) + 1;
			// The original frees the current node's value before allocating the child.
			FreeAllocatedValue();
			dat->AllocateValueBlock( len );
			memcpy( dat->m_sValue, s, len );
			dat->m_iDataType = TYPE_STRING;
		}
	}
}

bool KeyValues::SaveToFile( IFileSystem *filesystem, const char *resourceName, const char *pathID )
{
	FileHandle_t f = filesystem->Open( resourceName, "wb", pathID );
	if ( !f )
	{
		const char *currentFileName = resourceName;
		char szBuf[1024] = "";
		while ( true )
		{
			const char *fileSlash = strchr( currentFileName, '\\' );
			if ( !fileSlash )
			{
				break;
			}
			int pathSize = fileSlash - currentFileName;
			if ( szBuf[0] )
			{
				strcat( szBuf, "\\" );
			}
			strncat( szBuf, currentFileName, pathSize );
#ifdef _WIN32
			_mkdir( szBuf );
#else
			mkdir( szBuf, 0777 );
#endif
			currentFileName += pathSize + 1;
		}
		f = filesystem->Open( resourceName, "wb", pathID );
	}
	if ( !f )
	{
		return false;
	}
	CUtlBuffer buffer( 0, 4096, true );
	RecursiveSaveToFile( filesystem, buffer, 0 );
	buffer.PutChar( 0 );
	filesystem->Write( buffer.Base(), buffer.TellPut(), f );
	filesystem->Close( f );
	return true;
}

static inline void WriteIndents( CUtlBuffer &buffer, int indentLevel )
{
	for ( int i = 0; i < indentLevel; i++ )
	{
		buffer.Put( "\t", 1 );
	}
}

void KeyValues::WriteConvertedString( CUtlBuffer &buffer, const char *pszString )
{
	int len = strlen( pszString );
	char *convertedString = (char *)HLSDK_ALLOCA( ( len + 1 ) * 2 );
	int j = 0;
	for ( int i = 0; i <= len; i++ )
	{
		if ( pszString[i] == '"' )
		{
			convertedString[j] = '\\';
			j++;
		}
		else if ( pszString[i] == '\\' )
		{
			convertedString[j] = '\\';
			j++;
		}
		convertedString[j] = pszString[i];
		j++;
	}
	buffer.Put( convertedString, strlen( convertedString ) );
}

void KeyValues::RecursiveSaveToFile( IFileSystem *filesystem, CUtlBuffer &buffer, int indentLevel )
{
	WriteIndents( buffer, indentLevel );
	buffer.Put( "\"", 1 );
	buffer.Put( GetName(), strlen( GetName() ) );
	buffer.Put( "\"\n", 2 );
	WriteIndents( buffer, indentLevel );
	buffer.Put( "{\n", 2 );
	for ( KeyValues *dat = m_pSub; dat; dat = dat->m_pPeer )
	{
		if ( dat->m_pSub )
		{
			dat->RecursiveSaveToFile( filesystem, buffer, indentLevel + 1 );
			continue;
		}
		switch ( dat->m_iDataType )
		{
		case TYPE_STRING:
			if ( dat->m_sValue && dat->m_sValue[0] )
			{
				WriteIndents( buffer, indentLevel + 1 );
				buffer.Put( "\"", 1 );
				buffer.Put( dat->GetName(), strlen( dat->GetName() ) );
				buffer.Put( "\"\t\t\"", 4 );
				WriteConvertedString( buffer, dat->m_sValue );
				buffer.Put( "\"\n", 2 );
			}
			break;
		case TYPE_WSTRING:
			if ( dat->m_pValue )
			{
				char buf[1024];
				keyvalues()->GetANSIFromLocalized( (wchar_t *)dat->m_pValue, buf, sizeof( buf ) );
				WriteIndents( buffer, indentLevel + 1 );
				buffer.Put( "\"", 1 );
				buffer.Put( dat->GetName(), strlen( dat->GetName() ) );
				buffer.Put( "\"\t\t\"", 4 );
				WriteConvertedString( buffer, buf );
				buffer.Put( "\"\n", 2 );
			}
			break;
		case TYPE_INT:
			{
				WriteIndents( buffer, indentLevel + 1 );
				buffer.Put( "\"", 1 );
				buffer.Put( dat->GetName(), strlen( dat->GetName() ) );
				buffer.Put( "\"\t\t\"", 4 );
				char buf[32];
				snprintf( buf, sizeof( buf ), "%d", dat->m_iValue );
				buffer.Put( buf, strlen( buf ) );
				buffer.Put( "\"\n", 2 );
			}
			break;
		case TYPE_FLOAT:
			{
				WriteIndents( buffer, indentLevel + 1 );
				buffer.Put( "\"", 1 );
				buffer.Put( dat->GetName(), strlen( dat->GetName() ) );
				buffer.Put( "\"\t\t\"", 4 );
				char buf[48];
				snprintf( buf, sizeof( buf ), "%f", dat->m_flValue );
				buffer.Put( buf, strlen( buf ) );
				buffer.Put( "\"\n", 2 );
			}
			break;
		default:
			break;
		}
	}
	WriteIndents( buffer, indentLevel );
	buffer.Put( "}\n", 2 );
}

KeyValues *KeyValues::FindKey( int keySymbol ) const
{
	for ( KeyValues *dat = m_pSub; dat; dat = dat->m_pPeer )
	{
		if ( dat->m_iKeyName == keySymbol )
		{
			return dat;
		}
	}
	return NULL;
}

KeyValues *KeyValues::FindKey( const char *keyName, bool bCreate )
{
	if ( !keyName || !keyName[0] )
	{
		return this;
	}

	char szBuf[256] = { 0 };
	const char *subStr = strchr( keyName, '/' );
	const char *searchStr = keyName;
	if ( subStr )
	{
		int size = min( (int)( subStr - keyName ), 256 );
		memcpy( szBuf, keyName, size );
		szBuf[size] = 0;
		searchStr = szBuf;
	}

	HKeySymbol iSearchStr = keyvalues()->GetSymbolForString( searchStr );
	KeyValues *lastItem = NULL;
	KeyValues *dat;
	for ( dat = m_pSub; dat; dat = dat->m_pPeer )
	{
		if ( dat->m_iKeyName == iSearchStr )
		{
			break;
		}
		lastItem = dat;
	}
	if ( !dat )
	{
		if ( bCreate )
		{
			dat = new KeyValues( searchStr );
			if ( lastItem )
			{
				lastItem->m_pPeer = dat;
			}
			else
			{
				m_pSub = dat;
			}
			dat->m_pPeer = NULL;
			m_iDataType = TYPE_NONE;
		}
		else
		{
			return NULL;
		}
	}
	if ( subStr )
	{
		return dat->FindKey( subStr + 1, bCreate );
	}
	return dat;
}

KeyValues *KeyValues::CreateNewKey()
{
	int newID = 1;
	for ( KeyValues *dat = m_pSub; dat; dat = dat->m_pPeer )
	{
		int val = atoi( dat->GetName() );
		if ( val >= newID )
		{
			newID = val + 1;
		}
	}
	char buf[12];
	snprintf( buf, sizeof( buf ), "%d", newID );
	return FindKey( buf, true );
}

void KeyValues::AddSubKey( KeyValues *pSubkey )
{
	if ( !m_pSub )
	{
		m_pSub = pSubkey;
	}
	else
	{
		KeyValues *pTempDat = m_pSub;
		while ( pTempDat->GetNextKey() )
		{
			pTempDat = pTempDat->GetNextKey();
		}
		pTempDat->SetNextKey( pSubkey );
	}
}

void KeyValues::SetNextKey( KeyValues *pDat )
{
	m_pPeer = pDat;
}

void KeyValues::RemoveSubKey( KeyValues *subKey )
{
	if ( !subKey )
	{
		return;
	}
	if ( m_pSub == subKey )
	{
		m_pSub = subKey->m_pPeer;
	}
	else
	{
		for ( KeyValues *kv = m_pSub; kv->m_pPeer; kv = kv->m_pPeer )
		{
			if ( kv->m_pPeer == subKey )
			{
				kv->m_pPeer = subKey->m_pPeer;
				break;
			}
		}
	}
	subKey->m_pPeer = NULL;
}

KeyValues *KeyValues::GetFirstSubKey()
{
	return m_pSub;
}

KeyValues *KeyValues::GetNextKey()
{
	return m_pPeer;
}

int KeyValues::GetInt( const char *keyName, int defaultValue )
{
	KeyValues *dat = FindKey( keyName );
	if ( !dat )
	{
		return defaultValue;
	}
	switch ( dat->m_iDataType )
	{
	case TYPE_STRING: return atoi( dat->m_sValue );
	case TYPE_FLOAT: return (int)dat->m_flValue;
	case TYPE_WSTRING: return wcstol( (wchar_t *)dat->m_pValue, NULL, 10 );
	case TYPE_UINT64: return 0;
	default: return dat->m_iValue;
	}
}

uint64 KeyValues::GetUint64( const char *keyName, uint64 defaultValue )
{
	KeyValues *dat = FindKey( keyName );
	if ( !dat )
	{
		return defaultValue;
	}
	switch ( dat->m_iDataType )
	{
	case TYPE_STRING: return atoi( dat->m_sValue );
	case TYPE_FLOAT: return (int)dat->m_flValue;
	case TYPE_WSTRING: return wcstol( (wchar_t *)dat->m_pValue, NULL, 10 );
	case TYPE_UINT64: return *((uint64 *)dat->m_pValue);
	default: return dat->m_iValue;
	}
}

void *KeyValues::GetPtr( const char *keyName, void *defaultValue )
{
	KeyValues *dat = FindKey( keyName );
	if ( dat )
	{
		switch ( dat->m_iDataType )
		{
		case TYPE_PTR: return dat->m_pValue;
		default: return NULL;
		}
	}
	return defaultValue;
}

float KeyValues::GetFloat( const char *keyName, float defaultValue )
{
	KeyValues *dat = FindKey( keyName );
	if ( !dat )
	{
		return defaultValue;
	}
	switch ( dat->m_iDataType )
	{
	case TYPE_STRING: return atof( dat->m_sValue );
	case TYPE_INT: return (float)dat->m_iValue;
	case TYPE_FLOAT: return dat->m_flValue;
	case TYPE_UINT64: return (float)*((int64 *)dat->m_pValue);
	default: return 0.0f;
	}
}

const char *KeyValues::GetString( const char *keyName, const char *defaultValue )
{
	KeyValues *dat = FindKey( keyName );
	if ( dat )
	{
		char buf[64];
		switch ( dat->m_iDataType )
		{
		case TYPE_FLOAT:
			snprintf( buf, sizeof( buf ), "%f", dat->m_flValue );
			SetString( keyName, buf );
			break;
		case TYPE_INT:
		case TYPE_PTR:
			snprintf( buf, sizeof( buf ), "%d", dat->m_iValue );
			SetString( keyName, buf );
			break;
		case TYPE_WSTRING:
			{
				char buf[512];
				keyvalues()->GetANSIFromLocalized( (wchar_t *)dat->m_pValue, buf, sizeof( buf ) );
				SetString( keyName, buf );
				break;
			}
		case TYPE_UINT64:
			snprintf( buf, sizeof( buf ), "%I64i", *((uint64 *)dat->m_pValue) );
			SetString( keyName, buf );
			break;
		case TYPE_STRING:
			break;
		default:
			return defaultValue;
		}
		return dat->m_sValue;
	}
	return defaultValue;
}

const wchar_t *KeyValues::GetWString( const char *keyName, const wchar_t *defaultValue )
{
	KeyValues *dat = FindKey( keyName );
	if ( dat )
	{
		wchar_t wbuf[64];
		switch ( dat->m_iDataType )
		{
		case TYPE_FLOAT:
			swprintf( wbuf, 64, L"%f", dat->m_flValue );
			SetWString( keyName, wbuf );
			break;
		case TYPE_INT:
		case TYPE_PTR:
			swprintf( wbuf, 64, L"%d", dat->m_iValue );
			SetWString( keyName, wbuf );
			break;
		case TYPE_UINT64:
			swprintf( wbuf, 64, L"%I64i", *((uint64 *)dat->m_pValue) );
			SetWString( keyName, wbuf );
			break;
		case TYPE_STRING:
			{
				wchar_t wbuftemp[512];
				keyvalues()->GetLocalizedFromANSI( dat->m_sValue, wbuftemp, sizeof( wbuftemp ) );
				SetWString( keyName, wbuftemp );
				break;
			}
		case TYPE_WSTRING:
			break;
		default:
			return defaultValue;
		}
		return (wchar_t *)dat->m_pValue;
	}
	return defaultValue;
}

Color KeyValues::GetColor( const char *keyName )
{
	Color color( 0, 0, 0, 0 );
	KeyValues *dat = FindKey( keyName );
	if ( dat )
	{
		if ( dat->m_iDataType == TYPE_COLOR )
		{
			color[0] = dat->m_Color[0];
			color[1] = dat->m_Color[1];
			color[2] = dat->m_Color[2];
			color[3] = dat->m_Color[3];
		}
		else if ( dat->m_iDataType == TYPE_FLOAT )
		{
			color[0] = (int)dat->m_flValue;
		}
		else if ( dat->m_iDataType == TYPE_INT )
		{
			color[0] = dat->m_iValue;
		}
		else if ( dat->m_iDataType == TYPE_STRING )
		{
			float a = 0, b = 0, c = 0, d = 0;
			sscanf( dat->m_sValue, "%f %f %f %f", &a, &b, &c, &d );
			color[0] = (int)a;
			color[1] = (int)b;
			color[2] = (int)c;
			color[3] = (int)d;
		}
	}
	return color;
}

void KeyValues::SetColor( const char *keyName, Color value )
{
	KeyValues *dat = FindKey( keyName, true );
	if ( dat )
	{
		dat->FreeAllocatedValue();
		dat->m_Color[0] = value[0];
		dat->m_Color[1] = value[1];
		dat->m_iDataType = TYPE_COLOR;
		dat->m_Color[2] = value[2];
		dat->m_Color[3] = value[3];
	}
}

void KeyValues::SetString( const char *keyName, const char *value )
{
	KeyValues *dat = FindKey( keyName, true );
	if ( dat )
	{
		dat->FreeAllocatedValue();
		if ( !value )
		{
			value = "";
		}
		int len = strlen( value ) + 1;
		dat->AllocateValueBlock( len );
		memcpy( dat->m_sValue, value, len );
		dat->m_iDataType = TYPE_STRING;
	}
}

void KeyValues::SetWString( const char *keyName, const wchar_t *value )
{
	KeyValues *dat = FindKey( keyName, true );
	if ( dat )
	{
		dat->FreeAllocatedValue();
		if ( !value )
		{
			value = L"";
		}
		int len = ( wcslen( value ) + 1 ) * sizeof( wchar_t );
		dat->AllocateValueBlock( len );
		memcpy( dat->m_sValue, value, len );
		dat->m_iDataType = TYPE_WSTRING;
	}
}

void KeyValues::SetInt( const char *keyName, int value )
{
	KeyValues *dat = FindKey( keyName, true );
	if ( dat )
	{
		dat->FreeAllocatedValue();
		dat->m_iDataType = TYPE_INT;
		dat->m_iValue = value;
	}
}

void KeyValues::SetUint64( const char *keyName, uint64 value )
{
	KeyValues *dat = FindKey( keyName, true );
	if ( dat )
	{
		dat->FreeAllocatedValue();
		dat->AllocateValueBlock( sizeof( uint64 ) );
		*((uint64 *)dat->m_pValue) = value;
		dat->m_iDataType = TYPE_UINT64;
	}
}

void KeyValues::SetFloat( const char *keyName, float value )
{
	KeyValues *dat = FindKey( keyName, true );
	if ( dat )
	{
		dat->FreeAllocatedValue();
		dat->m_iDataType = TYPE_FLOAT;
		dat->m_flValue = value;
	}
}

void KeyValues::SetPtr( const char *keyName, void *value )
{
	KeyValues *dat = FindKey( keyName, true );
	if ( dat )
	{
		dat->FreeAllocatedValue();
		dat->m_iDataType = TYPE_PTR;
		dat->m_pValue = value;
	}
}

void KeyValues::AllocateValueBlock( int iAllocSize )
{
	if ( (unsigned int)iAllocSize <= sizeof( KeyValues ) )
	{
		m_pValue = keyvalues()->AllocKeyValuesMemory( iAllocSize );
	}
	else
	{
		m_pValue = new char[iAllocSize];
	}
	m_iAllocationSize = iAllocSize;
}

void KeyValues::FreeAllocatedValue()
{
	if ( m_iAllocationSize )
	{
		if ( (unsigned int)m_iAllocationSize <= sizeof( KeyValues ) )
		{
			keyvalues()->FreeKeyValuesMemory( m_pValue );
		}
		else
		{
			delete[] m_sValue;
		}
		m_iAllocationSize = 0;
	}
}

KeyValues *KeyValues::MakeCopy() const
{
	KeyValues *newKeyValue = new KeyValues( GetName() );
	newKeyValue->m_iDataType = m_iDataType;
	switch ( m_iDataType )
	{
	case TYPE_STRING:
		if ( m_sValue )
		{
			int len = strlen( m_sValue ) + 1;
			newKeyValue->AllocateValueBlock( len );
			memcpy( newKeyValue->m_sValue, m_sValue, len );
		}
		break;
	case TYPE_WSTRING:
		if ( m_sValue )
		{
			int len = ( wcslen( (wchar_t *)m_sValue ) + 1 ) * sizeof( wchar_t );
			newKeyValue->AllocateValueBlock( len );
			memcpy( newKeyValue->m_sValue, m_sValue, len );
		}
		break;
	case TYPE_INT:
		newKeyValue->m_iValue = m_iValue;
		break;
	case TYPE_UINT64:
		newKeyValue->AllocateValueBlock( sizeof( uint64 ) );
		memcpy( newKeyValue->m_pValue, m_pValue, sizeof( uint64 ) );
		break;
	case TYPE_FLOAT:
		newKeyValue->m_flValue = m_flValue;
		break;
	case TYPE_PTR:
		newKeyValue->m_pValue = m_pValue;
		break;
	case TYPE_COLOR:
		newKeyValue->m_Color[0] = m_Color[0];
		newKeyValue->m_Color[1] = m_Color[1];
		newKeyValue->m_Color[2] = m_Color[2];
		newKeyValue->m_Color[3] = m_Color[3];
		break;
	}
	KeyValues *pPrev = NULL;
	for ( KeyValues *sub = m_pSub; sub; sub = sub->m_pPeer )
	{
		KeyValues *dat = sub->MakeCopy();
		if ( pPrev )
		{
			pPrev->m_pPeer = dat;
		}
		else
		{
			newKeyValue->m_pSub = dat;
		}
		pPrev = dat;
		dat->m_pPeer = NULL;
	}
	return newKeyValue;
}

bool KeyValues::IsEmpty( const char *keyName )
{
	KeyValues *dat = FindKey( keyName );
	return !dat || ( dat->m_iDataType == TYPE_NONE && !dat->m_pSub );
}

void KeyValues::Clear()
{
	KeyValues *datNext;
	for ( KeyValues *dat = m_pSub; dat; dat = datNext )
	{
		datNext = dat->m_pPeer;
		delete dat;
	}
	m_pSub = NULL;
	FreeAllocatedValue();
	m_iDataType = TYPE_NONE;
}

KeyValues::types_t KeyValues::GetDataType( const char *keyName )
{
	KeyValues *dat = FindKey( keyName );
	return dat ? (types_t)dat->m_iDataType : TYPE_NONE;
}

void KeyValues::deleteThis()
{
	delete this;
}

void *KeyValues::operator new( size_t iAllocSize )
{
	return keyvalues()->AllocKeyValuesMemory( iAllocSize );
}

void *KeyValues::operator new( size_t iAllocSize, int nBlockUse, const char *pFileName, int nLine )
{
	return keyvalues()->AllocKeyValuesMemory( iAllocSize );
}

void KeyValues::operator delete( void *pMem )
{
	keyvalues()->FreeKeyValuesMemory( pMem );
}

void KeyValues::operator delete( void *pMem, int nBlockUse, const char *pFileName, int nLine )
{
	keyvalues()->FreeKeyValuesMemory( pMem );
}
