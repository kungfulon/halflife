#include "hud.h"
#include "classmenu.h"
#include "iviewport.h"
#include "vgui_controls/Controls.h"
#include "FileSystem.h"
#include <stdio.h>
#include "../../../../common/stricmp.h"

using namespace vgui2;

extern int g_iTeamNumber;

CClassMenu::CClassMenu( Panel *parent ) : Frame( parent, "ClassMenu", true, false )
{
	m_pFirstButton = NULL;

	MakePopup( true, false );
	SetVisible( false );
	SetTitle( "", true );
	SetScheme( "ClientScheme" );
	SetMoveable( false );
	SetSizeable( false );
	SetTitleBarVisible( false );
	SetProportional( true );

	m_pPanel = new Panel( this, "ClassInfo" );
	LoadControlSettings( "Resource/UI/ClassMenu.res", NULL );
	InvalidateLayout( false, false );
}

CClassMenu::~CClassMenu()
{
}

Panel *CClassMenu::CreateControlByName( const char *controlName )
{
	static int first = 1;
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
		if ( first )
		{
			first = 0;
			m_pFirstButton = newButton;
		}
		return newButton;
	}
	return Frame::CreateControlByName( controlName );
}

void CClassMenu::OnCommand( const char *command )
{
	if ( stricmp( command, "vguicancel" ) )
		gEngfuncs.pfnClientCmd( (char *)command );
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
}

void CClassMenu::Update( int *validClasses, int numClasses )
{
	int i;
	
	if ( validClasses[g_iTeamNumber] == -1 )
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
				 (m_pClassButtons[i]->GetClass() & validClasses[g_iTeamNumber]) )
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

void CClassMenu::ClassHelperPanel::ApplySchemeSettings( IScheme *pScheme )
{
	const char *name = GetName();
	LoadControlSettings( GetClassPage( name ), NULL );
	if ( m_pButton )
	{
		if ( !stricmp( "scout", name ) )
			m_pButton->SetClass( 1 );
		else if ( !stricmp( "sniper", name ) )
			m_pButton->SetClass( 2 );
		else if ( !stricmp( "soldier", name ) )
			m_pButton->SetClass( 4 );
		else if ( !stricmp( "demoman", name ) )
			m_pButton->SetClass( 8 );
		else if ( !stricmp( "medic", name ) )
			m_pButton->SetClass( 16 );
		else if ( !stricmp( "hwguy", name ) )
			m_pButton->SetClass( 32 );
		else if ( !stricmp( "pyro", name ) )
			m_pButton->SetClass( 64 );
		else if ( !stricmp( "spy", name ) )
			m_pButton->SetClass( 256 );
		else if ( !stricmp( "engineer", name ) )
			m_pButton->SetClass( 512 );
		else if ( !stricmp( "randompc", name ) )
			m_pButton->SetClass( 128 );
		else
			m_pButton->SetClass( -1 );
	}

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
