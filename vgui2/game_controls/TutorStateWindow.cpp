#include "game_controls/TutorStateWindow.h"
#include "vgui_controls/MessageBox.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"

using namespace vgui2;

static void GetScreenSize( int &wide, int &tall )
{
	int wx, wy, ww, wt;
	surface()->GetWorkspaceBounds( wx, wy, ww, wt );
	wide = ww;
	tall = wt;
}

CTutorStateWindow::CTutorStateWindow()
{
	m_messageBox = NULL;
}

CTutorStateWindow::~CTutorStateWindow()
{
	if ( m_messageBox )
	{
		int wide = 0, tall = 0;
		m_messageBox->GetSize( wide, tall );
		delete m_messageBox;
		m_messageBox = NULL;
	}
}

void CTutorStateWindow::Activate( const char *message )
{
	int screenwidth, screenheight;
	GetScreenSize( screenwidth, screenheight );

	m_messageBox = new MessageBox( "", message, NULL );
	if ( !m_messageBox )
		return;
	m_messageBox->SetOKButtonVisible( false );
	m_messageBox->SetMouseInputEnabled( false );
	m_messageBox->SetKeyBoardInputEnabled( false );
	m_messageBox->SetScheme( "TutorScheme" );
	m_messageBox->SetMenuButtonVisible( false );
	m_messageBox->ShowWindow( NULL );

	int wide = 0, tall = 0;
	m_messageBox->GetSize( wide, tall );
	int xpos = 0, ypos = 0;
	ComputeWindowPos( screenwidth, screenheight, xpos, ypos );
	m_messageBox->SetPos( xpos, ypos );
}

void CTutorStateWindow::Activate( const wchar_t *message )
{
	int screenwidth, screenheight;
	GetScreenSize( screenwidth, screenheight );

	m_messageBox = new MessageBox( L"", message, NULL );
	if ( !m_messageBox )
		return;
	m_messageBox->SetOKButtonVisible( false );
	m_messageBox->SetMouseInputEnabled( false );
	m_messageBox->SetKeyBoardInputEnabled( false );
	m_messageBox->SetScheme( "TutorScheme" );
	m_messageBox->SetMenuButtonVisible( false );
	m_messageBox->ShowWindow( NULL );

	int wide = 0, tall = 0;
	m_messageBox->GetSize( wide, tall );
	int xpos = 0, ypos = 0;
	ComputeWindowPos( screenwidth, screenheight, xpos, ypos );
	m_messageBox->SetPos( xpos, ypos );
}

void CTutorStateWindow::UpdatePosition()
{
	if ( !m_messageBox )
		return;
	int screenwidth, screenheight;
	GetScreenSize( screenwidth, screenheight );
	int xpos = 0, ypos = 0;
	ComputeWindowPos( screenwidth, screenheight, xpos, ypos );
	int wide = 0, tall = 0;
	m_messageBox->GetSize( wide, tall );
	int x = 0, y = 0;
	m_messageBox->GetPos( x, y );
	if ( x != xpos || y != ypos )
		m_messageBox->SetPos( xpos, ypos );
}

void CTutorStateWindow::GetPosition( int &x, int &y )
{
	if ( !m_messageBox )
	{
		x = -1;
		y = -1;
		return;
	}

	m_messageBox->GetPos( x, y );
}

void CTutorStateWindow::ComputeWindowPos( int screenwidth, int screenheight, int &xpos, int &ypos )
{
	int wide = 0, tall = 0;
	if ( !m_messageBox )
		return;
	m_messageBox->GetSize( wide, tall );
	ypos = 10;
	xpos = screenwidth / 2 - wide / 2;
}
