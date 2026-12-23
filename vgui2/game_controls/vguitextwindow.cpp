#include "game_controls/vguitextwindow.h"
#include "game_controls/iviewport.h"
#include "vgui_controls/RichText.h"
#include "vgui_controls/Button.h"
#include "../../common/stricmp.h"

using namespace vgui2;

CVGUITextWindow::CVGUITextWindow( Panel *parent ) : Frame( parent, "VGUITextWindow", true, false )
{
	SetTitle( "", true );
	SetScheme( "ClientScheme" );
	SetMoveable( false );
	SetSizeable( false );
	SetProportional( true );
	SetTitleBarVisible( false );
	m_pMessage = new RichText( this, "Message", true );
	m_pOK = new Button( this, "ok", "#PropertyDialog_OK" );
	m_pOK->SetCommand( "okay" );
	LoadControlSettings( "Resource/UI/TextWindow.res", NULL );
	InvalidateLayout( false, false );
}

CVGUITextWindow::~CVGUITextWindow()
{
}

void CVGUITextWindow::OnCommand( const char *command )
{
	if ( !stricmp( command, "okay" ) )
	{
		Close();
		gViewPortInterface->HideBackGround();
	}
	Frame::OnCommand( command );
}

void CVGUITextWindow::Activate( const char *title, const char *msg )
{
	Frame::Activate();
	SetTitle( title, false );
	m_pMessage->SetText( msg );
	m_pMessage->GotoTextStart();
	SetVisible( true );
}

void CVGUITextWindow::Activate( const wchar_t *title, const wchar_t *msg )
{
	Frame::Activate();
	SetTitle( title, false );
	m_pMessage->SetText( msg );
	m_pMessage->GotoTextStart();
	SetVisible( true );
}
