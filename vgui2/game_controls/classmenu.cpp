#include "game_controls/classmenu.h"
#include "game_controls/iviewport.h"
#include "igameuifuncs.h"
#include "vgui_controls/Controls.h"
#include "FileSystem.h"
#include <stdio.h>
#include "../../common/stricmp.h"

using namespace vgui2;

extern IGameUIFuncs *gameuifuncs;

CClassMenu::CClassMenu( Panel *parent, bool loadResources ) : Frame( parent, "ClassMenu", true, false )
{
	m_pFirstButton = NULL;
	m_iScoreBoardKey = 0;
	m_iFirst = 1;

	SetTitle( "", true );
	SetScheme( "ClientScheme" );
	SetMoveable( false );
	SetSizeable( false );
	SetTitleBarVisible( false );
	SetProportional( true );

	m_pPanel = new Panel( this, "ClassInfo" );
	if ( loadResources )
		LoadControlSettings( "Resource/UI/ClassMenu.res", NULL );
	InvalidateLayout( false, false );
}

CClassMenu::~CClassMenu()
{
}

Panel *CClassMenu::CreateControlByName( const char *controlName )
{
	if ( !stricmp( "MouseOverPanelButton", controlName ) )
	{
		ClassHelperPanel *classPanel = new ClassHelperPanel( this, NULL );
		classPanel->SetVisible( false );
		int x, y, wide, tall;
		m_pPanel->GetBounds( x, y, wide, tall );
		classPanel->SetBounds( x, y, wide, tall );
		MouseOverPanelButton *newButton = new MouseOverPanelButton( this, NULL, classPanel );
		m_pClassButtons.AddToTail( newButton );
		classPanel->SetButton( newButton );
		if ( m_iFirst )
		{
			m_iFirst = 0;
			m_pFirstButton = newButton;
		}
		return newButton;
	}
	return Frame::CreateControlByName( controlName );
}

void CClassMenu::OnCommand( const char *command )
{
	if ( stricmp( command, "vguicancel" ) )
		gViewPortInterface->GetClientDllInterface()->ClientCmd( command );
	Close();
	gViewPortInterface->HideBackGround();
	Frame::OnCommand( command );
}

void CClassMenu::Activate()
{
	Frame::Activate();
	SetVisible( true );
	if ( m_pFirstButton )
		m_pFirstButton->ShowPage();
	if ( !m_iScoreBoardKey )
		m_iScoreBoardKey = gameuifuncs->GetVGUI2KeyCodeForBind( "showscores" );
}

void CClassMenu::Update( int *validClasses, int numClasses )
{
	int i;
	int teamNumber = gViewPortInterface->GetClientDllInterface()->TeamNumber();
	if ( validClasses[teamNumber] == -1 )
	{
		for ( i = 0; i < m_pClassButtons.Count(); ++i )
		{
			if ( !stricmp( m_pClassButtons[i]->GetName(), "civilian" ) )
				m_pClassButtons[i]->SetEnabled( true );
			else
				m_pClassButtons[i]->SetEnabled( false );
		}
	}
	else
	{
		for ( i = 0; i < m_pClassButtons.Count(); ++i )
		{
			if ( m_pClassButtons[i]->GetClass() == -1 ||
				 (m_pClassButtons[i]->GetClass() & validClasses[0]) ||
				 (m_pClassButtons[i]->GetClass() & validClasses[teamNumber]) )
				m_pClassButtons[i]->SetEnabled( false );
			else
				m_pClassButtons[i]->SetEnabled( true );
		}
	}
}

void CClassMenu::SetLabelText( const char *textEntryName, const char *text )
{
	Label *entry = dynamic_cast<Label *>( FindChildByName( textEntryName, false ) );
	if ( entry )
		entry->SetText( text );
}

void CClassMenu::OnKeyCodePressed( KeyCode code )
{
	if ( code == KEY_PAD_ENTER )
		OnCommand( "joinclass 6" );
	else if ( m_iScoreBoardKey && m_iScoreBoardKey == code )
	{
		if ( !gViewPortInterface->IsScoreBoardVisible() )
		{
			gViewPortInterface->HideBackGround();
			gViewPortInterface->ShowScoreBoard();
			SetVisible( false );
		}
	}
	else
		Frame::OnKeyCodePressed( code );
}

void CClassMenu::ClassHelperPanel::ApplySchemeSettings( IScheme *pScheme )
{
	const char *name = GetName();
	LoadControlSettings( GetClassPage( name ), NULL );
	EditablePanel::ApplySchemeSettings( pScheme );
}

const char *CClassMenu::ClassHelperPanel::GetClassPage( const char *className )
{
	static char classPanel[4096];
	snprintf( classPanel, sizeof(classPanel), "classes/short_%s.res", className );
	if ( !filesystem()->FileExists( classPanel ) )
	{
		if ( !filesystem()->FileExists( "classes/default.res" ) )
			return NULL;
		strcpy( classPanel, "classes/default.res" );
	}
	return classPanel;
}
