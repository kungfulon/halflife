#include "TextEntryBox.h"
#include "CvarTextEntry.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/TextEntry.h"
#include "../common/stricmp.h"

using namespace vgui2;

CTextEntryBox::CTextEntryBox( const char *title, const char *queryText, const char *entryText, bool isCvar, Panel *parent )
	: QueryBox( title, queryText, parent )
{
	if ( isCvar )
	{
		m_pCvarEntry = new CCvarTextEntry( this, "TextEntry", entryText );
		m_pEntry = m_pCvarEntry;
	}
	else
	{
		m_pEntry = new TextEntry( this, "TextEntry" );
		m_pCvarEntry = NULL;
	}
	m_pEntry->SetTabPosition( 3 );
	m_pEntry->RequestFocus( 0 );
	m_pEntry->GotoTextEnd();
}

CTextEntryBox::~CTextEntryBox() { delete m_pEntry; }

void CTextEntryBox::ShowWindow( Frame *pFrameOver )
{
	MessageBox::ShowWindow( pFrameOver );
	m_pEntry->RequestFocus( 0 );
	InvalidateLayout( false, false );
}

void CTextEntryBox::PerformLayout()
{
	QueryBox::PerformLayout();
	int x, y, wide, tall;
	GetClientArea( x, y, wide, tall );
	wide += x;
	tall += y;
	const int borderW = 10;
	int labelW, labelH;
	int entryW, entryH;
	m_pMessageLabel->Panel::GetSize( labelW, labelH );
	entryW = wide - borderW * 3 - labelW < 120 ? 120 : wide - borderW * 3 - labelW;
	entryH = labelH < 24 ? 24 : labelH;
	m_pEntry->Panel::SetSize( entryW, entryH );
	int boxWidth, boxTall;
	Panel::GetSize( boxWidth, boxTall );
	if ( labelW + entryW + borderW * 3 > boxWidth ) Panel::SetSize( labelW + entryW + borderW * 3, boxTall );
	m_pMessageLabel->Panel::GetPos( x, y );
	m_pMessageLabel->Panel::SetPos( borderW, y - ( entryH - labelH ) / 2 );
	m_pEntry->Panel::SetPos( m_pMessageLabel->Panel::GetWide() + borderW * 2, y - ( entryH - labelH ) );
}

void CTextEntryBox::OnCommand( const char *command )
{
	if ( !stricmp( command, "Ok" ) && m_pCvarEntry ) m_pCvarEntry->ApplyChanges( true );
	QueryBox::OnCommand( command );
}

void CTextEntryBox::OnKeyCodeTyped( KeyCode code )
{
	if ( code == KEY_ESCAPE ) OnCommand( "Cancel" );
	if ( code == KEY_ENTER )
	{
		OnCommand( "Ok" );
		return;
	}
	QueryBox::OnKeyCodeTyped( code );
}
