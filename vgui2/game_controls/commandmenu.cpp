#include "game_controls/commandmenu.h"
#include "game_controls/CreateCommandMenu.h"
#include "game_controls/iviewport.h"
#include "vgui_controls/Menu.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"

using namespace vgui2;

CCommandMenu::CCommandMenu( Panel *pParent, const char *pszFilename ) : Panel( pParent, pszFilename )
{
	MakePopup( true, false );
	SetKeyBoardInputEnabled( false );
	SetMouseInputEnabled( false );
	SetProportional( true );
	SetPaintBackgroundEnabled( false );
	SetVisible( false );
	int screenW, screenH;
	surface()->GetScreenSize( screenW, screenH );
	SetBounds( 0, 0, screenW, screenH );

	m_iTeamNumber = gViewPortInterface->GetClientDllInterface()->TeamNumber();
	m_pMenu = NULL;
	m_flCommandMenuOpened = 0;
	m_szMap[0] = 0;
	strncpy( m_szFilename, pszFilename, sizeof(m_szFilename) - 1 );
	m_szFilename[sizeof(m_szFilename) - 1] = 0;
}

CCommandMenu::~CCommandMenu()
{
	ClearCommandMenu();
}

void CCommandMenu::ShowCommandMenu()
{
	bool bUpdate = false;
	if ( IsVisible() )
		return;

	if ( m_iTeamNumber != gViewPortInterface->GetClientDllInterface()->TeamNumber() )
	{
		m_iTeamNumber = gViewPortInterface->GetClientDllInterface()->TeamNumber();
		bUpdate = true;
	}

	const char *pszLevel = gViewPortInterface->GetClientDllInterface()->GetLevelName();
	if ( pszLevel && strcmp( pszLevel, m_szMap ) )
	{
		strncpy( m_szMap, pszLevel, sizeof(m_szMap) - 1 );
		m_szMap[sizeof(m_szMap) - 1] = 0;
		bUpdate = true;
	}

	if ( bUpdate )
		UpdateCommandMenu();
	if ( m_pMenu )
	{
		SetMenuVisible( true );
		m_flCommandMenuOpened = gViewPortInterface->GetClientDllInterface()->HudTime();
	}
}

void CCommandMenu::UpdateCommandMenu()
{
	Menu *pTemp;
	ClearCommandMenu();
	pTemp = CreateCommandCombo()->CreateCommandMenu( m_szFilename, m_iTeamNumber, this );
	if ( !pTemp )
		return;

	m_pMenu = SETUP_PANEL( pTemp );
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	PositionCommandMenu();
	m_pMenu->SetKeyBoardInputEnabled( false );
	m_pMenu->SetBgColor( pScheme ? GetSchemeColor( "WindowBG", pScheme ) : Color( 0, 0, 0, 200 ) );
	SetMenuVisible( true );
}

void CCommandMenu::HideCommandMenu()
{
	if ( !m_pMenu || m_flCommandMenuOpened + 0.3 > gViewPortInterface->GetClientDllInterface()->HudTime() )
		return;
	SetMenuVisible( false );
}

void CCommandMenu::ClearCommandMenu()
{
	if ( m_pMenu )
	{
		m_pMenu->MarkForDeletion();
		SetMenuVisible( false );
		m_pMenu = NULL;
	}
}

void CCommandMenu::PositionCommandMenu()
{
	int iWide, iTall, screenW, screenH;
	if ( !m_pMenu )
		return;
	m_pMenu->GetSize( iWide, iTall );
	surface()->GetScreenSize( screenW, screenH );
	int y = ( screenH - iTall ) / 2;
	if ( y < 0 )
		y = 0;
	m_pMenu->SetPos( 0, y );
}

void CCommandMenu::SetMenuVisible( bool bVisible )
{
	SetVisible( bVisible );
	m_pMenu->SetVisible( bVisible );
}

bool CCommandMenu::SlotInput( int iSlot )
{
	return false;
}

void CCommandMenu::OnCommand( const char *pszCommand )
{
	if ( !strcmp( pszCommand, "MAPBRIEFING" ) )
		gViewPortInterface->ShowVGUIMenu( MENU_MAPBRIEFING );
	else if ( !strcmp( pszCommand, "CLASSDESC" ) )
		gViewPortInterface->ShowVGUIMenu( MENU_CLASSHELP );
	else if ( !strcmp( pszCommand, "SERVERINFO" ) )
		gViewPortInterface->ShowVGUIMenu( MENU_INTRO );
	else
		gViewPortInterface->GetClientDllInterface()->ClientCmd( pszCommand );
	SetMenuVisible( false );
}
