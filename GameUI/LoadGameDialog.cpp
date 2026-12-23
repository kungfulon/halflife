#include "LoadGameDialog.h"
#include "vgui_controls/ListPanel.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Controls.h"
#include "vgui/KeyValues.h"
#include "FileSystem.h"
#include "EngineInterface.h"
#include <stdio.h>
#include <string.h>
#include "../common/stricmp.h"

using namespace vgui2;

const int CLoadGameDialog::SAVEGAME_MAPNAME_LEN;
const int CLoadGameDialog::SAVEGAME_COMMENT_LEN;
const int CLoadGameDialog::SAVEGAME_ELAPSED_LEN;

int SaveReadNameAndComment( FileHandle_t f, char *name, char *comment );
int TimeStampSortFunc( ListPanel *pPanel, const ListPanelItem &p1, const ListPanelItem &p2 );

CLoadGameDialog::CLoadGameDialog( Panel *parent ) : CTaskFrame( parent, "LoadGameDialog", true, false )
{
	SetHDProportional( true );
	int tall = GetProportionalScaledValue( 384 );
	int wide = GetProportionalScaledValue( 512 );
	SetBounds( 0, 0, wide, tall );
	tall = GetProportionalScaledValue( 300 );
	wide = GetProportionalScaledValue( 256 );
	SetMinimumSize( wide, tall );
	SetSizeable( true );
	MakePopup( true, false );
	SetCloseSound( "sound/UI/launch_dnmenu1.wav" );
	g_pTaskbar->AddTask( GetVPanel() );
	SetTitle( "#GameUI_LoadGame", true );
	new Label( this, "HelpText", "#GameUI_LoadGameHelp" );
	Button *load = new Button( this, "Load", "#GameUI_Load" );
	load->SetCommand( "Load" );
	Button *cancel = new Button( this, "Cancel", "#GameUI_Cancel" );
	cancel->SetCommand( "Close" );
	CreateSavedGamesList();
	ScanSavedGames();
	LoadControlSettings( "Resource\\LoadGameDialog.res", NULL );
}

CLoadGameDialog::~CLoadGameDialog() {}
void CLoadGameDialog::OnClose() { Frame::OnClose(); MarkForDeletion(); }

void CLoadGameDialog::OnCommand( const char *command )
{
	if ( !stricmp( command, "Load" ) )
	{
		KeyValues *item = m_pGameList->GetItem( m_pGameList->GetSelectedItem( 0 ) );
		if ( item )
		{
			const char *shortName = item->GetString( "ShortName", "" );
			if ( shortName && *shortName )
			{
				char sz[256];
				sprintf( sz, "load %s\n", shortName );
				engine->pfnClientCmd( sz );
				OnClose();
			}
		}
	}
	else Frame::OnCommand( command );
}

void CLoadGameDialog::CreateSavedGamesList()
{
	m_pGameList = new ListPanel( this, "listpanel_loadgame" );
	m_pGameList->AddColumnHeader( 0, "Game", "#GameUI_SavedGame", GetProportionalScaledValue( 175 ), 0 );
	m_pGameList->AddColumnHeader( 1, "Type", "#GameUI_Type", GetProportionalScaledValue( 100 ), 0 );
	m_pGameList->AddColumnHeader( 2, "Elapsed Time", "#GameUI_ElapsedTime", GetProportionalScaledValue( 75 ), 0 );
	m_pGameList->AddColumnHeader( 3, "Time", "#GameUI_TimeStamp", GetProportionalScaledValue( 175 ), 0 );
	m_pGameList->SetSortFunc( 3, TimeStampSortFunc );
	m_pGameList->SetSortColumn( 3 );
}

bool CLoadGameDialog::ParseSaveData( const char *pszFileName, const char *pszShortName, KeyValues *kv )
{
	char szMapName[SAVEGAME_MAPNAME_LEN];
	char szComment[SAVEGAME_COMMENT_LEN];
	char szElapsedTime[SAVEGAME_ELAPSED_LEN];
	if ( !pszFileName || !pszShortName || !kv ) return false;
	kv->SetString( "ShortName", pszShortName );
	kv->SetString( "FileName", pszFileName );
	FileHandle_t fh = filesystem()->Open( pszFileName, "rb", "GAMECONFIG" );
	if ( !fh ) return false;
	int readok = SaveReadNameAndComment( fh, szMapName, szComment );
	filesystem()->Close( fh );
	if ( !readok ) return false;
	kv->SetString( "Map", szMapName );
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
	long fileTime = filesystem()->GetFileModificationTime( pszFileName );
	char szFileTime[32];
	filesystem()->FileTimeToString( szFileTime, sizeof( szFileTime ), fileTime );
	char *newline = strstr( szFileTime, "\n" );
	if ( newline ) *newline = 0;
	kv->SetString( "Time", szFileTime );
	kv->SetInt( "timestamp", fileTime );
	return true;
}

void CLoadGameDialog::ScanSavedGames()
{
	char szFileName[4096];
	char szDirectory[4096];
	sprintf( szDirectory, "save/*.sav" );
	FileFindHandle_t handle;
	const char *pFileName = filesystem()->FindFirst( szDirectory, &handle, "GAMECONFIG" );
	while ( pFileName )
	{
		if ( !strnicmp( pFileName, "HLSave", 6 ) )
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
	m_pGameList->SortList();
	m_pGameList->SetSingleSelectedItem( m_pGameList->GetItemIDFromRow( 0 ) );
}
