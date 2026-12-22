#include "vgui_controls/MessageBox.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/Controls.h"
#include "vgui/IInput.h"
#include "vgui/ISurface.h"
#include "vgui/KeyValues.h"
#include <algorithm>

using namespace vgui2;

void MessageBox::ApplySchemeSettings( IScheme *pScheme )
{
	Frame::ApplySchemeSettings( pScheme );
	int wide, tall;
	m_pMessageLabel->GetContentSize( wide, tall );
	m_pMessageLabel->Panel::SetSize( wide, tall );
	wide += Panel::GetProportionalScaledValue( 100 );
	tall += Panel::GetProportionalScaledValue( 100 );
	Panel::SetSize( wide, tall );
	if ( m_pFrameOver )
	{
		int frameX, frameY;
		int frameWide, frameTall;
		m_pFrameOver->Panel::GetPos( frameX, frameY );
		m_pFrameOver->Panel::GetSize( frameWide, frameTall );
		Panel::SetPos( frameX + ( frameWide - wide ) / 2, frameY + ( frameTall - tall ) / 2 );
	}
	else
	{
		int swide, stall;
		surface()->GetScreenSize( swide, stall );
		Panel::SetPos( ( swide - wide ) / 2, ( stall - tall ) / 2 );
	}
}

void MessageBox::PerformLayout()
{
	int x, y, wide, tall, boxWidth, boxTall, oldWide, oldTall, btnWide, btnTall;
	GetClientArea( x, y, wide, tall );
	wide += x;
	tall += y;
	Panel::GetSize( boxWidth, boxTall );
	m_pOkButton->Panel::GetSize( oldWide, oldTall );
	m_pOkButton->GetContentSize( btnWide, btnTall );
	btnWide = std::max( btnWide + Panel::GetProportionalScaledValue( 10 ), oldWide );
	btnTall = std::max( btnTall + Panel::GetProportionalScaledValue( 10 ), oldTall );
	m_pOkButton->Panel::SetSize( btnWide, btnTall );
	boxWidth = std::max( std::max( 2 * btnWide + 100, boxWidth ), m_pMessageLabel->Panel::GetWide() + Panel::GetProportionalScaledValue( 100 ) );
	Panel::SetSize( boxWidth, boxTall );
	Panel::GetSize( boxWidth, boxTall );
	m_pMessageLabel->Panel::SetPos( x + ( wide / 2 - m_pMessageLabel->Panel::GetWide() / 2 ), y + Panel::GetProportionalScaledValue( 15 ) );
	m_pOkButton->Panel::SetPos( x + ( wide / 2 - m_pOkButton->Panel::GetWide() / 2 ), tall - m_pOkButton->Panel::GetTall() - Panel::GetProportionalScaledValue( 15 ) );
	Frame::PerformLayout();
	Panel::GetSize( boxWidth, boxTall );
}

void MessageBox::OnClose()
{
	Frame::OnClose();
	if ( m_OkCommand ) PostActionSignal( m_OkCommand->MakeCopy() );
	MarkForDeletion();
}

MessageBox::MessageBox( const wchar_t *wszTitle, const wchar_t *wszText, Panel *parent )
	: Frame( parent, NULL, false, false )
{
	Frame::SetTitle( wszTitle, true );
	m_pMessageLabel = new Label( this, NULL, wszText );
	Init();
}

MessageBox::MessageBox( const char *title, const char *text, Panel *parent )
	: Frame( parent, NULL, false, false )
{
	Frame::SetTitle( title, true );
	m_pMessageLabel = new Label( this, NULL, text );
	Init();
}

void MessageBox::Init()
{
	m_pFrameOver = NULL;
	Frame::SetMenuButtonResponsive( false );
	SetMinimizeButtonVisible( false );
	SetCloseButtonVisible( false );
	SetSizeable( false );
	m_pOkButton = new Button( this, "OKButton", "#MessageBox_OK" );
	m_pOkButton->Button::SetCommand( "Close" );
	m_pOkButton->AddActionSignalTarget( this );
	m_OkCommand = NULL;
}

MessageBox::~MessageBox()
{
	if ( m_OkCommand ) m_OkCommand->deleteThis();
}



void MessageBox::DoModal( Frame *pFrameOver )
{
	ShowWindow( pFrameOver );
	input()->SetAppModalSurface( GetVPanel() );
}

void MessageBox::ShowWindow( Frame *pFrameOver )
{
	m_pFrameOver = pFrameOver;
	SetVisible( true );
	SetEnabled( true );
	MoveToFront();
	if ( m_pOkButton->IsVisible() ) m_pOkButton->RequestFocus( 0 );
	else RequestFocus( 0 );
	InvalidateLayout( false, false );
}





void MessageBox::SetCommand( const char *command )
{
	if ( m_OkCommand ) m_OkCommand->deleteThis();
	m_OkCommand = new KeyValues( "Command", "command", command );
}

void MessageBox::SetCommand( KeyValues *command )
{
	if ( m_OkCommand ) m_OkCommand->deleteThis();
	m_OkCommand = command;
}

void MessageBox::OnShutdownRequest() { PostMessage( this, new KeyValues( "Close" ), 0.0f ); }

void MessageBox::SetOKButtonVisible( bool state ) { m_pOkButton->SetVisible( state ); }

void MessageBox::SetOKButtonText( const char *buttonText )
{
	m_pOkButton->SetText( buttonText );
	InvalidateLayout( false, false );
}

void MessageBox::SetOKButtonText( const wchar_t *wszButtonText )
{
	m_pOkButton->SetText( wszButtonText );
	InvalidateLayout( false, false );
}

void MessageBox::DisableCloseButton( bool state )
{
	Frame::SetCloseButtonVisible( state );
	m_pOkButton->SetCommand( "" );
}
