#include "ScriptObject.h"
#include "../common/compiler.h"
#include "EngineInterface.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Label.h"
#include <algorithm>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static char token[1024];
objtypedesc_t objtypes[4] =
{
	{ O_BOOL, "BOOL" },
	{ O_NUMBER, "NUMBER" },
	{ O_LIST, "LIST" },
	{ O_STRING, "STRING" },
};

void StripFloatTrailingZeros( char *str )
{
	char *decimal = strchr( str, '.' );
	if ( !decimal ) return;
	char *p = str + strlen( str ) - 1;
	while ( p > decimal && *p == '0' )
	{
		*p = 0;
		--p;
	}
	if ( *p == '.' ) *p = 0;
}

mpcontrol_t::mpcontrol_t( vgui2::Panel *parent, const char *panelName ) : vgui2::Panel( parent, panelName )
{
	type = O_BADTYPE;
	pControl = NULL;
	pPrompt = NULL;
	pScrObj = NULL;
	next = NULL;
	SetPaintBackgroundEnabled( false );
}

void mpcontrol_t::OnSizeChanged( int wide, int tall )
{
	int inset = 4;
	if ( pPrompt )
	{
		int w = wide / 2;
		if ( pControl ) pControl->SetBounds( w + 20, inset, w - 20, tall - 2 * inset );
		pPrompt->SetBounds( 0, inset, w + 20, tall - 2 * inset );
	}
	else if ( pControl ) pControl->SetBounds( 0, inset, wide, tall - 2 * inset );
}

CScriptListItem::CScriptListItem()
{
	pNext = NULL;
	memset( szItemText, 0, sizeof( szItemText ) );
	memset( szValue, 0, sizeof( szValue ) );
}

CScriptListItem::CScriptListItem( const char *strItem, const char *strValue )
{
	pNext = NULL;
	strncpy( szItemText, strItem, sizeof( szItemText ) );
	szItemText[sizeof( szItemText ) - 1] = 0;
	strncpy( szValue, strValue, sizeof( szValue ) );
	szValue[sizeof( szValue ) - 1] = 0;
}

CScriptObject::CScriptObject()
{
	type = O_BOOL;
	bSetInfo = false;
	pNext = NULL;
	pListItems = NULL;
}

CScriptObject::~CScriptObject()
{
	for ( CScriptListItem *p = pListItems; p; )
	{
		CScriptListItem *next = p->pNext;
		delete p;
		p = next;
	}
	pListItems = NULL;
}

void CScriptObject::SetCurValue( const char *strValue )
{
	strncpy( curValue, strValue, sizeof( curValue ) );
	curValue[sizeof( curValue ) - 1] = 0;
	fcurValue = atof( curValue );
	if ( type == O_BOOL || type == O_NUMBER ) StripFloatTrailingZeros( curValue );
}

void CScriptObject::AddItem( CScriptListItem *pItem )
{
	CScriptListItem *p;
	p = pListItems;
	if ( HLSDK_UNLIKELY( !p ) )
	{
		pListItems = pItem;
		pItem->pNext = NULL;
		return;
	}
	while ( p->pNext ) p = p->pNext;
	p->pNext = pItem;
	pItem->pNext = NULL;
}

void UTIL_StripInvalidCharacters( char *pszInput )
{
	char szOutput[4096];
	char *pOut = szOutput;
	szOutput[0] = 0;
	for ( char *pIn = pszInput; *pIn; ++pIn )
		if ( *pIn != '"' && *pIn != '%' ) *pOut++ = *pIn;
	*pOut = 0;
	strcpy( pszInput, szOutput );
}

void FixupString( char *inString )
{
	char szBuffer[4096];
	strncpy( szBuffer, inString, sizeof( szBuffer ) );
	szBuffer[sizeof( szBuffer ) - 1] = 0;
	UTIL_StripInvalidCharacters( szBuffer );
	strcpy( inString, szBuffer );
}

void CScriptObject::WriteToScriptFile( FileHandle_t fp )
{
	FixupString( cvarname );
	vgui2::filesystem()->FPrintf( fp, "\t\"%s\"\r\n", cvarname );
	vgui2::filesystem()->FPrintf( fp, "\t{\r\n" );
	FixupString( prompt );
	switch ( type )
	{
	case O_BOOL:
		vgui2::filesystem()->FPrintf( fp, "\t\t\"%s\"\r\n", prompt );
		vgui2::filesystem()->FPrintf( fp, "\t\t{ BOOL }\r\n" );
		vgui2::filesystem()->FPrintf( fp, "\t\t{ \"%i\" }\r\n", (int)fcurValue != 0 );
		break;
	case O_NUMBER:
		vgui2::filesystem()->FPrintf( fp, "\t\t\"%s\"\r\n", prompt );
		vgui2::filesystem()->FPrintf( fp, "\t\t{ NUMBER %f %f }\r\n", fMin, fMax );
		vgui2::filesystem()->FPrintf( fp, "\t\t{ \"%f\" }\r\n", fcurValue );
		break;
	case O_STRING:
		vgui2::filesystem()->FPrintf( fp, "\t\t\"%s\"\r\n", prompt );
		vgui2::filesystem()->FPrintf( fp, "\t\t{ STRING }\r\n" );
		FixupString( curValue );
		vgui2::filesystem()->FPrintf( fp, "\t\t{ \"%s\" }\r\n", curValue );
		break;
	case O_LIST:
		vgui2::filesystem()->FPrintf( fp, "\t\t\"%s\"\r\n", prompt );
		vgui2::filesystem()->FPrintf( fp, "\t\t{\r\n\t\t\tLIST\r\n" );
		for ( CScriptListItem *pItem = pListItems; pItem; pItem = pItem->pNext )
		{
			UTIL_StripInvalidCharacters( pItem->szItemText );
			UTIL_StripInvalidCharacters( pItem->szValue );
			vgui2::filesystem()->FPrintf( fp, "\t\t\t\"%s\" \"%s\"\r\n", pItem->szItemText, pItem->szValue );
		}
		vgui2::filesystem()->FPrintf( fp, "\t\t}\r\n" );
		vgui2::filesystem()->FPrintf( fp, "\t\t{ \"%f\" }\r\n", fcurValue );
		break;
	default: break;
	}
	if ( bSetInfo ) vgui2::filesystem()->FPrintf( fp, "\t\tSetInfo\r\n" );
	vgui2::filesystem()->FPrintf( fp, "\t}\r\n\r\n" );
}

void CScriptObject::WriteToFile( FileHandle_t fp )
{
	FixupString( cvarname );
	vgui2::filesystem()->FPrintf( fp, "\"%s\"\t\t", cvarname );
	switch ( type )
	{
	case O_BOOL:
		vgui2::filesystem()->FPrintf( fp, "\"%s\"\r\n", fcurValue != 0 ? "1" : "0" );
		break;
	case O_NUMBER:
		{
			float fVal = fcurValue;
			if ( fMin != -1 && fVal < fMin ) fVal = fMin;
			if ( fMax != -1 && fVal > fMax ) fVal = fMax;
			vgui2::filesystem()->FPrintf( fp, "\"%f\"\r\n", fVal );
		}
		break;
	case O_STRING:
		FixupString( curValue );
		vgui2::filesystem()->FPrintf( fp, "\"%s\"\r\n", curValue );
		break;
	case O_LIST:
		{
			CScriptListItem *pItem = pListItems;
			int n = (int)fcurValue;
			for ( int i = 0; i < n && pItem; ++i ) pItem = pItem->pNext;
			if ( pItem )
			{
				UTIL_StripInvalidCharacters( pItem->szValue );
				vgui2::filesystem()->FPrintf( fp, "\"%s\"\r\n", pItem->szValue );
			}
			else vgui2::filesystem()->FPrintf( fp, "\"0.0\"\r\n" );
		}
		break;
	default: break;
	}
}

void CScriptObject::WriteToConfig()
{
	char *pszKey = cvarname;
	char szValue[2048];
	CScriptListItem *pItem;
	int n;
	int i;
	float fVal;
	switch ( type )
	{
	case O_BOOL: sprintf( szValue, "%s", fcurValue != 0 ? "1" : "0" ); break;
	case O_NUMBER:
		{
			fVal = fcurValue;
			if ( fMin != -1 ) fVal = std::max( fVal, fMin );
			if ( fMax != -1 ) fVal = std::min( fVal, fMax );
			sprintf( szValue, "%f", fVal );
		}
		break;
	case O_STRING:
		sprintf( szValue, "\"%s\"", curValue );
		UTIL_StripInvalidCharacters( szValue );
		break;
	case O_LIST:
		{
			pItem = pListItems;
			n = (int)fcurValue;
			for ( i = 0; i < n && pItem; ++i ) pItem = pItem->pNext;
			if ( pItem )
			{
				sprintf( szValue, "%s", pItem->szValue );
				UTIL_StripInvalidCharacters( szValue );
			}
			else strcpy( szValue, "0.0" );
		}
		break;
	default: break;
	}
	char command[256];
	if ( bSetInfo ) sprintf( command, "setinfo %s \"%s\"\n", pszKey, szValue );
	else sprintf( command, "%s \"%s\"\n", pszKey, szValue );
	engine->pfnClientCmd( command );
}

objtype_t CScriptObject::GetType( char *pszType )
{
	int i;
	int nTypes = sizeof( objtypes ) / sizeof( objtypes[0] );
	for ( i = 0; i < nTypes; ++i )
		if ( !strcasecmp( objtypes[i].szDescription, pszType ) ) return objtypes[i].type;
	return O_BADTYPE;
}

bool CScriptObject::ReadFromBuffer( char **pBuffer )
{
	*pBuffer = engine->COM_ParseFile( *pBuffer, token );
	if ( !token[0] ) return false;
	strcpy( cvarname, token );
	*pBuffer = engine->COM_ParseFile( *pBuffer, token );
	if ( !token[0] ) return false;
	if ( strcmp( token, "{" ) )
	{
		engine->Con_Printf( "Expecting '{', got '%s'", token );
		return false;
	}
	*pBuffer = engine->COM_ParseFile( *pBuffer, token );
	if ( !token[0] ) return false;
	strcpy( prompt, token );
	*pBuffer = engine->COM_ParseFile( *pBuffer, token );
	if ( !token[0] ) return false;
	if ( strcmp( token, "{" ) )
	{
		engine->Con_Printf( "Expecting '{', got '%s'", token );
		return false;
	}
	*pBuffer = engine->COM_ParseFile( *pBuffer, token );
	if ( !token[0] ) return false;
	type = GetType( token );
	if ( type == O_BADTYPE )
	{
		engine->Con_Printf( "Type '%s' unknown", token );
		return false;
	}
	switch ( type )
	{
	case O_BOOL:
		*pBuffer = engine->COM_ParseFile( *pBuffer, token );
		if ( !token[0] ) return false;
		if ( strcmp( token, "}" ) )
		{
			engine->Con_Printf( "Expecting '{', got '%s'", token );
			return false;
		}
		break;
	case O_NUMBER:
		*pBuffer = engine->COM_ParseFile( *pBuffer, token );
		if ( !token[0] ) return false;
		fMin = atof( token );
		*pBuffer = engine->COM_ParseFile( *pBuffer, token );
		if ( !token[0] ) return false;
		fMax = atof( token );
		*pBuffer = engine->COM_ParseFile( *pBuffer, token );
		if ( !token[0] ) return false;
		if ( strcmp( token, "}" ) )
		{
			engine->Con_Printf( "Expecting '{', got '%s'", token );
			return false;
		}
		break;
	case O_STRING:
		*pBuffer = engine->COM_ParseFile( *pBuffer, token );
		if ( !token[0] ) return false;
		if ( strcmp( token, "}" ) )
		{
			engine->Con_Printf( "Expecting '{', got '%s'", token );
			return false;
		}
		break;
	case O_LIST:
		while ( true )
		{
			*pBuffer = engine->COM_ParseFile( *pBuffer, token );
			if ( !token[0] ) return false;
			if ( !strcmp( token, "}" ) ) break;
			char strItem[128];
			char strValue[128];
			strncpy( strItem, token, sizeof( strItem ) );
			strItem[sizeof( strItem ) - 1] = 0;
			*pBuffer = engine->COM_ParseFile( *pBuffer, token );
			if ( !token[0] ) return false;
			strncpy( strValue, token, sizeof( strValue ) );
			strValue[sizeof( strValue ) - 1] = 0;
			CScriptListItem *pItem = new CScriptListItem( strItem, strValue );
			AddItem( pItem );
		}
		break;
	default:
		break;
	}
	*pBuffer = engine->COM_ParseFile( *pBuffer, token );
	if ( !token[0] ) return false;
	if ( strcmp( token, "{" ) )
	{
		engine->Con_Printf( "Expecting '{', got '%s'", token );
		return false;
	}
	*pBuffer = engine->COM_ParseFile( *pBuffer, token );
	strncpy( defValue, token, sizeof( defValue ) );
	defValue[sizeof( defValue ) - 1] = 0;
	fdefValue = atof( token );
	if ( type == O_NUMBER ) StripFloatTrailingZeros( defValue );
	SetCurValue( defValue );
	*pBuffer = engine->COM_ParseFile( *pBuffer, token );
	if ( !token[0] ) return false;
	if ( strcmp( token, "}" ) )
	{
		engine->Con_Printf( "Expecting '{', got '%s'", token );
		return false;
	}
	*pBuffer = engine->COM_ParseFile( *pBuffer, token );
	if ( !token[0] ) return false;
	if ( !strcasecmp( token, "SetInfo" ) )
	{
		bSetInfo = true;
		*pBuffer = engine->COM_ParseFile( *pBuffer, token );
		if ( !token[0] ) return false;
	}
	if ( strcmp( token, "}" ) )
	{
		engine->Con_Printf( "Expecting '{', got '%s'", token );
		return false;
	}
	return true;
}

CDescription::CDescription( CPanelListPanel *panel )
{
	pObjList = NULL;
	m_pListPanel = panel;
}

CDescription::~CDescription()
{
	for ( CScriptObject *pObj = pObjList; pObj; )
	{
		CScriptObject *next = pObj->pNext;
		pObj->pNext = NULL;
		delete pObj;
		pObj = next;
	}
	pObjList = NULL;
	if ( m_pszHintText ) free( m_pszHintText );
	if ( m_pszDescriptionType ) free( m_pszDescriptionType );
}

void CDescription::AddObject( CScriptObject *pObj )
{
	CScriptObject *p;
	p = pObjList;
	if ( !p )
	{
		pObjList = pObj;
		pObj->pNext = NULL;
		return;
	}

	// Append at the tail to preserve the order in the script.
	// Only pObj is added, even if it already has a next link.
	while ( p && p->pNext ) p = p->pNext;

	p->pNext = pObj;
	pObj->pNext = NULL;
}

//-----------------------------------------------------------------------------
// A failed read leaves completed objects in the description.
//-----------------------------------------------------------------------------

bool CDescription::ReadFromBuffer( char **pBuffer )
{

	// Script format starts with VERSION <number>.
	*pBuffer = engine->COM_ParseFile( *pBuffer, token );
	if ( !token[0] )
		return false;

	// Reject a missing header before consuming the version number.
	if ( strcasecmp( token, "VERSION" ) )
	{
		engine->Con_Printf( "Expecting 'VERSION', got '%s'", token );
		return false;
	}

	// Compare the parsed value so 1 and 1.0
	// denote the same version.
	*pBuffer = engine->COM_ParseFile( *pBuffer, token );
	if ( !token[0] )
	{
		engine->Con_Printf( "Expecting version #" );
		return false;
	}

	float fVer;
	fVer = atof( token );

	if ( fVer != 1.0 )
	{
		engine->Con_Printf( "Version mismatch, expecting %f, got %f", 1.0, fVer );
		return false;
	}

	// Read the description header.
	*pBuffer = engine->COM_ParseFile( *pBuffer, token );
	if ( !token[0] )
		return false;

	// DESCRIPTION <type> { ... }
	if ( strcasecmp( token, "DESCRIPTION" ) )
	{
		engine->Con_Printf( "Expecting 'DESCRIPTION', got '%s'", token );
		return false;
	}

	// The description name depends on the kind of script.
	*pBuffer = engine->COM_ParseFile( *pBuffer, token );
	if ( !token[0] )
	{
		engine->Con_Printf( "Expecting '%s'", m_pszDescriptionType );
		return false;
	}

	if ( strcasecmp( token, m_pszDescriptionType ) )
	{
		engine->Con_Printf( "Expecting %s, got %s", m_pszDescriptionType, token );
		return false;
	}

	// Read the opening brace.
	*pBuffer = engine->COM_ParseFile( *pBuffer, token );
	if ( !token[0] )
		return false;

	if ( strcmp( token, "{" ) )
	{
		engine->Con_Printf( "Expecting '{', got '%s'", token );
		return false;
	}

	char *pStart;
	CScriptObject *pObj;

	while ( true )
	{
		pStart = *pBuffer;

		// Look ahead for a closing brace.
		*pBuffer = engine->COM_ParseFile( *pBuffer, token );
		if ( !token[0] )
			return false;

		// Leave the cursor after the closing brace.
		if ( !strcasecmp( token, "}" ) )
			break;

		// Leave the cursor at this object if its parse fails.
		*pBuffer = pStart;

		// Ownership transfers to the description on success.
		pObj = new CScriptObject();
		if ( !pObj )
		{
			engine->Con_Printf( "Couldn't create script object" );
			return false;
		}

		if ( !pObj->ReadFromBuffer( &pStart ) )
		{
			delete pObj;
			return false;
		}

		*pBuffer = pStart;

		// Keep completed objects even if a later one fails
		// to parse.
		AddObject( pObj );
	}

	return true;
}

bool CDescription::InitFromFile( char *pszFileName )
{
	FileHandle_t fp = vgui2::filesystem()->Open( pszFileName, "rb", "GAMECONFIG" );
	if ( !fp ) return false;
	unsigned int size = vgui2::filesystem()->Size( fp );
	char *buffer = new char[size];
	vgui2::filesystem()->Read( buffer, size, fp );
	vgui2::filesystem()->Close( fp );
	char *pBuffer = buffer;
	ReadFromBuffer( &pBuffer );
	delete [] buffer;
	return true;
}

void CDescription::WriteToFile( FileHandle_t fp )
{
	WriteFileHeader( fp );
	for ( CScriptObject *pObj = pObjList; pObj; pObj = pObj->pNext ) pObj->WriteToFile( fp );
}

void CDescription::WriteToConfig()
{
	for ( CScriptObject *pObj = pObjList; pObj; pObj = pObj->pNext ) pObj->WriteToConfig();
}

void CDescription::WriteToScriptFile( FileHandle_t fp )
{
	WriteScriptHeader( fp );
	for ( CScriptObject *pObj = pObjList; pObj; pObj = pObj->pNext ) pObj->WriteToScriptFile( fp );
	vgui2::filesystem()->FPrintf( fp, "}\r\n" );
}

void CDescription::TransferCurrentValues( const char *pszConfigFile )
{
	for ( CScriptObject *pObj = pObjList; pObj; pObj = pObj->pNext )
	{
		const char *value = pObj->bSetInfo ? engine->LocalPlayerInfo_ValueForKey( pObj->cvarname ) : engine->pfnGetCvarString( pObj->cvarname );
		if ( !value || !value[0] ) continue;
		char szValue[1024];
		strncpy( szValue, value, sizeof( szValue ) );
		szValue[sizeof( szValue ) - 1] = 0;
		strncpy( pObj->curValue, szValue, sizeof( pObj->curValue ) );
		pObj->curValue[sizeof( pObj->curValue ) - 1] = 0;
		pObj->fcurValue = atof( szValue );
		strncpy( pObj->defValue, szValue, sizeof( pObj->defValue ) );
		pObj->defValue[sizeof( pObj->defValue ) - 1] = 0;
		pObj->fdefValue = atof( szValue );
	}
}

void CDescription::setDescription( const char *pszDesc ) { m_pszDescriptionType = strdup( pszDesc ); }

void CDescription::setHint( const char *pszHint ) { m_pszHintText = strdup( pszHint ); }
