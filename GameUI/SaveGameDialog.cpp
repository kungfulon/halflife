#include "SaveGameDialog.h"
#include "vgui_controls/ListPanel.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Controls.h"
#include "vgui/KeyValues.h"
#include "FileSystem.h"
#include "EngineInterface.h"
#include "BaseUI/IBaseUI.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>

using namespace vgui2;

extern IBaseUI *baseuifuncs;

const int CSaveGameDialog::SAVEGAME_MAPNAME_LEN;
const int CSaveGameDialog::SAVEGAME_COMMENT_LEN;
const int CSaveGameDialog::SAVEGAME_ELAPSED_LEN;

int TimeStampSortFunc( ListPanel *pPanel, const ListPanelItem &p1, const ListPanelItem &p2 );

CSaveGameDialog::CSaveGameDialog( Panel *parent ) : CTaskFrame( parent, "SaveGameDialog", true, false )
{
	SetHDProportional( true );
	int tall = GetProportionalScaledValue( 300 );
	int wide = GetProportionalScaledValue( 300 );
	SetMinimumSize( wide, tall );
	tall = GetProportionalScaledValue( 384 );
	wide = GetProportionalScaledValue( 512 );
	SetBounds( 0, 0, wide, tall );
	SetSizeable( true );
	MakePopup( true, false );
	g_pTaskbar->AddTask( GetVPanel() );
	SetTitle( "#GameUI_SaveGame", true );
	new Label( this, "HelpText", "#GameUI_SaveGameHelp" );
	Button *save = new Button( this, "Save", "#GameUI_Save" );
	save->SetCommand( "Save" );
	Button *cancel = new Button( this, "Cancel", "#GameUI_Cancel" );
	cancel->SetCommand( "Close" );
	CreateSavedGamesList();
	ScanSavedGames();
	LoadControlSettings( "Resource/SaveGameDialog.res", NULL );
}

CSaveGameDialog::~CSaveGameDialog() {}

void CSaveGameDialog::OnCommand( const char *command )
{
	if ( !strcasecmp( command, "Save" ) )
	{
		KeyValues *item = m_pGameList->GetItem( m_pGameList->GetSelectedItem( 0 ) );
		if ( item )
		{
			const char *shortName = item->GetString( "ShortName", "" );
			if ( shortName && *shortName )
			{
				char sz[256];
				sprintf( sz, "save %s\n", shortName );
				engine->pfnClientCmd( sz );
				if ( baseuifuncs ) baseuifuncs->HideGameUI();
				OnClose();
			}
		}
	}
	else Frame::OnCommand( command );
}

void CSaveGameDialog::OnClose() { Frame::OnClose(); MarkForDeletion(); }
void CSaveGameDialog::CreateSavedGamesList()
{
	m_pGameList = new ListPanel( this, "listpanel_loadgame" );
	m_pGameList->AddColumnHeader( 0, "Game", "#GameUI_SavedGame", GetProportionalScaledValue( 175 ), 0 );
	m_pGameList->AddColumnHeader( 1, "Type", "#GameUI_Type", GetProportionalScaledValue( 100 ), 0 );
	m_pGameList->AddColumnHeader( 2, "Elapsed Time", "#GameUI_ElapsedTime", GetProportionalScaledValue( 75 ), 0 );
	m_pGameList->AddColumnHeader( 3, "Time", "#GameUI_TimeStamp", GetProportionalScaledValue( 175 ), 0 );
	m_pGameList->SetSortFunc( 3, TimeStampSortFunc );
	m_pGameList->SetSortColumn( 3 );
}

int SaveReadNameAndComment( FileHandle_t f, char *name, char *comment )
{
	int i, tag, size, tokenSize, tokenCount;
	char *pSaveData, *pFieldName, **pTokenList;
	filesystem()->Read( &tag, sizeof( tag ), f );
	if ( tag != 0x5641534a ) return 0;
	filesystem()->Read( &tag, sizeof( tag ), f );
	if ( tag != 113 ) return 0;

	name[0] = 0;
	comment[0] = 0;
	filesystem()->Read( &size, sizeof( size ), f );
	filesystem()->Read( &tokenCount, sizeof( tokenCount ), f );
	filesystem()->Read( &tokenSize, sizeof( tokenSize ), f );
	size += tokenSize;
	if ( (unsigned int)tokenCount > 0x2000000 ) return 0;
	if ( (unsigned int)tokenSize > 0x2000000 ) return 0;
	pSaveData = new char[size];
	filesystem()->Read( pSaveData, size, f );
	int nNumberOfFields;
	pTokenList = NULL;
	char *pData = pSaveData;
	int nFieldSize;
	if ( tokenSize > 0 )
	{
		pTokenList = new char *[tokenCount];
		for ( i = 0; i < tokenCount; i++ )
		{
			pTokenList[i] = *pData ? pData : NULL;
			while ( *pData++ ) {}
		}
	}
	pFieldName = pTokenList[((short *)pData)[1]];
	if ( strcasecmp( pFieldName, "GameHeader" ) )
	{
		// The original mismatched-header branch leaks the token list.
		delete[] pSaveData;
		return 0;
	}
	nNumberOfFields = pData[4];
	pData += *(short *)pData + 4;
	for ( i = 0; i < nNumberOfFields; i++ )
	{
		nFieldSize = *(short *)pData;
		pFieldName = pTokenList[((short *)pData)[1]];
		pData += 4;
		if ( !strcasecmp( pFieldName, "comment" ) ) strncpy( comment, pData, nFieldSize );
		else if ( !strcasecmp( pFieldName, "mapName" ) ) strncpy( name, pData, nFieldSize );
		pData += nFieldSize;
	}
	delete[] pTokenList;
	delete[] pSaveData;
	if ( name[0] && comment[0] ) return 1;
	return 0;
}

int TimeStampSortFunc( ListPanel *pPanel, const ListPanelItem &p1, const ListPanelItem &p2 )
{
	int time1 = p1.kv->GetInt( "timestamp", 0 );
	int time2 = p2.kv->GetInt( "timestamp", 0 );
	return time1 < time2 ? 1 : -1;
}

bool CSaveGameDialog::ParseSaveData( const char *pszFileName, const char *pszShortName, KeyValues *kv )
{
	char szMapName[SAVEGAME_MAPNAME_LEN];
	char szComment[SAVEGAME_COMMENT_LEN];
	char szElapsedTime[SAVEGAME_ELAPSED_LEN];
	if ( !pszFileName || !pszShortName || !kv ) return false;
	kv->SetString( "ShortName", pszShortName );
	kv->SetString( "FileName", pszFileName );
	FileHandle_t fh = filesystem()->Open( pszFileName, "rb", NULL );
	if ( !fh ) return false;
	int readok = SaveReadNameAndComment( fh, szMapName, szComment );
	filesystem()->Close( fh );
	if ( !readok ) return false;
	kv->SetString( "Map", szMapName );
	kv->SetInt( "Quick", strstr( pszFileName, "quick" ) != NULL );
	kv->SetInt( "Autosave", strstr( pszFileName, "autosave" ) != NULL );
	int i = strlen( szComment );
	sprintf( szElapsedTime, "??" );
	if ( i > 5 )
	{
		strncpy( szElapsedTime, &szComment[i - 5], 5 );
		szElapsedTime[5] = 0;
		szComment[i - 5] = 0;
		for ( int n = i - 6; n > 0 && szComment[n] == ' '; n-- ) szComment[n] = 0;
	}
	const char *pszType = NULL;
	if ( strstr( pszFileName, "quick" ) ) pszType = "#GameUI_QuickSave";
	else if ( strstr( pszFileName, "autosave" ) ) pszType = "#GameUI_AutoSave";
	kv->SetString( "Type", pszType );
	kv->SetString( "Game", szComment );
	kv->SetString( "Elapsed Time", szElapsedTime );
	long fileTime = filesystem()->GetFileTime( pszFileName );
	char szFileTime[32];
	filesystem()->FileTimeToString( szFileTime, sizeof( szFileTime ), fileTime );
	char *newline = strstr( szFileTime, "\n" );
	if ( newline ) *newline = 0;
	kv->SetString( "Time", szFileTime );
	kv->SetInt( "timestamp", fileTime );
	return true;
}


void CSaveGameDialog::ScanSavedGames()
{
	char szFileName[4096];
	char szDirectory[4096];
	sprintf( szDirectory, "save/*.sav" );
	FileFindHandle_t handle;
	const char *pFileName = filesystem()->FindFirst( szDirectory, &handle, "GAMECONFIG" );
	while ( pFileName )
	{
		if ( !strncasecmp( pFileName, "HLSave", 6 ) )
		{
			pFileName = filesystem()->FindNext( handle );
			continue;
		}
		sprintf( szFileName, "save/%s", pFileName );
		KeyValues *item = new KeyValues( "SavedGame" );
		if ( ParseSaveData( szFileName, pFileName, item ) ) m_pGameList->AddItem( item, 0, false, false );
		item->deleteThis();
		pFileName = filesystem()->FindNext( handle );
	}
	filesystem()->FindClose( handle );
	KeyValues *dummy = new KeyValues( "SavedGame" );
	dummy->SetString( "Game", "#GameUI_SaveGame_NewSavedGame" );
	dummy->SetString( "Elapsed Time", "#GameUI_SaveGame_New" );
	dummy->SetString( "Time", "#GameUI_SaveGame_Current" );
	dummy->SetInt( "timestamp", 0x7fffffff );
	dummy->SetString( "ShortName", FindSaveSlot() );
	m_pGameList->AddItem( dummy, 0, false, false );
	m_pGameList->SortList();
	m_pGameList->SetSingleSelectedItem( m_pGameList->GetItemIDFromRow( 0 ) );
}

const char *CSaveGameDialog::FindSaveSlot()
{
	static char szFileName[512];
	for ( int i = 0; i < 1000; i++ )
	{
		sprintf( szFileName, "save/Half-Life-%03i.sav", i );
		FileHandle_t f = filesystem()->Open( szFileName, "rb", "GAMECONFIG" );
		if ( !f ) return szFileName + 5;
		filesystem()->Close( f );
	}
	return "error.sav";
}
