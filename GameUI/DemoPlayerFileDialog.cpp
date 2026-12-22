#include "DemoPlayerFileDialog.h"
#include "vgui_controls/ListPanel.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"
#include "vgui/KeyValues.h"
#include "FileSystem.h"
#include "utlsymbol.h"
#include <string.h>

using namespace vgui2;

bool CaselessStringLessThan( const CUtlSymbol &lhs, const CUtlSymbol &rhs );

CDemoPlayerFileDialog::CDemoPlayerFileDialog( Panel *parent, const char *name ) : Frame( parent, name, true, false )
{
	SetHDProportional( true );
	SetBounds( 0, 0, GetProportionalScaledValue( 278 ), GetProportionalScaledValue( 380 ) );
	SetSizeable( false );
	surface()->CreatePopup( GetVPanel(), false, true, false, true, true );
	SetTitle( "#GameUI_LoadDemo", true );
	m_pDemoList = new ListPanel( this, "DemoList" );
	Button *load = new Button( this, "LoadButton", "#GameUI_Load" );
	Button *cancel = new Button( this, "CancelButton", "#GameUI_Cancel" );
	LoadControlSettings( "Resource/DemoPlayerFileDialog.res", NULL );
	m_pDemoList->AddColumnHeader( 0, "demoname", "#GameUI_DemoFile", m_pDemoList->GetWide(), 0 );
	LoadDemoList();
}

CDemoPlayerFileDialog::~CDemoPlayerFileDialog() {}

void CDemoPlayerFileDialog::LoadDemoList()
{
	CUtlRBTree<CUtlSymbol, short> treeMapNames( 0, 0 );
	treeMapNames.SetLessFunc( CaselessStringLessThan );
	m_pDemoList->DeleteAllItems();
	FileFindHandle_t findHandle = 0;
	const char *filename = filesystem()->FindFirst( "*.dem", &findHandle, NULL );
	while ( filename )
	{
		if ( treeMapNames.Find( filename ) == treeMapNames.InvalidIndex() ) treeMapNames.Insert( filename );
		filename = filesystem()->FindNext( findHandle );
	}
	filesystem()->FindClose( findHandle );
	for ( int i = treeMapNames.FirstInorder(); i != treeMapNames.InvalidIndex(); i = treeMapNames.NextInorder( i ) )
	{
		m_pDemoList->AddItem( new KeyValues( "data", "demoname", treeMapNames[i].String() ), 0, false, false );
	}
	treeMapNames.RemoveAll();
	if ( m_pDemoList->GetItemCount() > 0 )
	{
		int itemID = m_pDemoList->GetItemIDFromRow( 0 );
		m_pDemoList->SetSingleSelectedItem( itemID );
	}
}

void CDemoPlayerFileDialog::OnCommand( const char *command )
{
	if ( !strcmp( command, "load" ) )
	{
		int itemID = m_pDemoList->GetSelectedItem( 0 );
		if ( m_pDemoList->IsValidItemID( itemID ) )
		{
			KeyValues *kv = m_pDemoList->GetItem( itemID );
			PostActionSignal( new KeyValues( "DemoSelected", "demoname", kv->GetString( "demoname", "" ) ) );
		}
		OnClose();
	}
	Frame::OnCommand( command );
}

void CDemoPlayerFileDialog::OnClose()
{
	Frame::OnClose();
	MarkForDeletion();
}

void CDemoPlayerFileDialog::OnItemDoubleClicked()
{
	OnCommand( "load" );
}
