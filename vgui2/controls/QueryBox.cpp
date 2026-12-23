#define VGUI_QUERYBOX_DEFER_MESSAGE_MAP
#include "vgui/ILocalize.h"
#include "vgui_controls/QueryBox.h"
#undef VGUI_QUERYBOX_DEFER_MESSAGE_MAP
#include "vgui_controls/QueryBoxMessageMapInline.h"
#include "vgui_controls/Button.h"
#include "vgui/KeyValues.h"
#include "../../common/stricmp.h"
#include <algorithm>

using namespace vgui2;

void QueryBox::PerformLayout()
{
	MessageBox::PerformLayout();
	int boxWidth, boxTall, x, y, wide, tall, oldWide, oldTall, btnWide, btnTall;
	Panel::GetSize( boxWidth, boxTall );
	GetClientArea( x, y, wide, tall );
	wide += x;
	tall += y;
	m_pCancelButton->Panel::GetSize( oldWide, oldTall );
	m_pCancelButton->GetContentSize( btnWide, btnTall );
	btnWide += Panel::GetProportionalScaledValue( 10 );
	btnWide = std::max( btnWide, oldWide );
	btnTall += Panel::GetProportionalScaledValue( 10 );
	btnTall = std::max( btnTall, oldTall );
	m_pCancelButton->Panel::SetSize( btnWide, btnTall );
	Panel::GetSize( boxWidth, boxTall );
	m_pOkButton->Panel::SetPos( x + ( wide / 2 - m_pOkButton->Panel::GetWide() - Panel::GetProportionalScaledValue( 1 ) ),
		tall - m_pOkButton->Panel::GetTall() - Panel::GetProportionalScaledValue( 15 ) );
	m_pCancelButton->Panel::SetPos( x + wide / 2 + Panel::GetProportionalScaledValue( 16 ),
		tall - m_pCancelButton->Panel::GetTall() - Panel::GetProportionalScaledValue( 15 ) );
}

void QueryBox::OnCommand( const char *command )
{
	if ( !stricmp( command, "OK" ) )
	{
		OnCommand( "Close" );
		if ( m_pOkCommand ) PostActionSignal( m_pOkCommand->MakeCopy() );
		MarkForDeletion();
	}
	else if ( !stricmp( command, "Cancel" ) )
	{
		OnCommand( "Close" );
		if ( m_pCancelCommand ) PostActionSignal( m_pCancelCommand->MakeCopy() );
		MarkForDeletion();
	}
	Frame::OnCommand( command );
}

void QueryBox::OnKeyCodeTyped( KeyCode code )
{
	if ( code == KEY_ESCAPE ) OnCommand( "Cancel" );
	else Frame::OnKeyCodeTyped( code );
}

QueryBox::QueryBox( const char *title, const char *queryText, Panel *parent )
	: MessageBox( title, queryText, parent )
{
	Panel::SetHDProportional( true );
	m_pCancelButton = new Button( this, "CancelButton", "#QueryBox_Cancel" );
	m_pCancelButton->Button::SetCommand( "Cancel" );
	m_pOkButton->SetCommand( "OK" );
	m_pCancelCommand = NULL;
	m_pOkCommand = NULL;
	m_pOkButton->SetTabPosition( 1 );
	m_pCancelButton->SetTabPosition( 2 );
}

QueryBox::QueryBox( const wchar_t *wszTitle, const wchar_t *wszQueryText, Panel *parent )
	: MessageBox( wszTitle, wszQueryText, parent )
{
	Panel::SetHDProportional( true );
	m_pCancelButton = new Button( this, "CancelButton", "#QueryBox_Cancel" );
	m_pCancelButton->Button::SetCommand( "Cancel" );
	m_pOkButton->SetCommand( "OK" );
	m_pCancelCommand = NULL;
	m_pOkCommand = NULL;
	m_pOkButton->SetTabPosition( 1 );
	m_pCancelButton->SetTabPosition( 2 );
}

QueryBox::~QueryBox()
{
	delete m_pCancelButton;
	if ( m_pOkCommand ) m_pOkCommand->deleteThis();
	if ( m_pCancelCommand ) m_pCancelCommand->deleteThis();
}





void QueryBox::SetOKCommand( KeyValues *keyValues )
{
	if ( m_pOkCommand ) m_pOkCommand->deleteThis();
	m_pOkCommand = keyValues;
}

void QueryBox::SetOKCommandValue( const char *keyName, int value )
{
	if ( !m_pOkCommand ) m_pOkCommand = new KeyValues( "Command" );
	m_pOkCommand->SetInt( keyName, value );
}

void QueryBox::SetCancelCommand( KeyValues *keyValues )
{
	if ( m_pCancelCommand ) m_pCancelCommand->deleteThis();
	m_pCancelCommand = keyValues;
}

void QueryBox::SetCancelButtonText( const char *buttonText )
{
	m_pCancelButton->SetText( buttonText );
	InvalidateLayout( false, false );
}

void QueryBox::SetCancelButtonText( const wchar_t *wszButtonText )
{
	m_pCancelButton->SetText( wszButtonText );
	InvalidateLayout( false, false );
}



void QueryBox::SetKeyFocusOnCancelButton() { m_pCancelButton->RequestFocus( 0 ); }
