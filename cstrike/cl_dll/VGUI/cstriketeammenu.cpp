#include "hud.h"
#include "cl_util.h"
#include "cl_entity.h"
#include "cstriketeammenu.h"
#include "vgui_controls/Button.h"
#include "game_controls/iviewport.h"
#include "../../../common/stricmp.h"

using namespace vgui2;

extern int g_iFreezeTimeOver;
bool IsASMapType();

CCSTeamMenu::CCSTeamMenu( Panel *parent ) : CTeamMenu( parent )
{
}

CCSTeamMenu::~CCSTeamMenu()
{
}

void CCSTeamMenu::Update( const char *mapName, bool allowSpectators, const char **teamNames, int numTeams )
{
	CTeamMenu::Update( mapName, allowSpectators, NULL, 0 );

	if ( gViewPortInterface->GetAllowSpectators() )
	{
		cl_entity_t *pPlayer = gEngfuncs.GetLocalPlayer();
		if ( !g_iTeamNumber || !g_iFreezeTimeOver || ( pPlayer && g_PlayerExtraInfo[pPlayer->index].dead ) )
			SetVisibleButton( "specbutton", true );
		else
			SetVisibleButton( "specbutton", false );
	}
	else
		SetVisibleButton( "specbutton", false );

	m_bVIPMap = IsASMapType();
	if ( m_bVIPMap && g_iTeamNumber == 2 )
		SetVisibleButton( "vipbutton", true );
	else
		SetVisibleButton( "vipbutton", false );

	if ( !g_iTeamNumber )
		SetVisibleButton( "CancelButton", false );
	else
		SetVisibleButton( "CancelButton", true );
}

void CCSTeamMenu::OnCommand( const char *command )
{
	if ( stricmp( command, "vguicancel" ) )
		gEngfuncs.pfnClientCmd( (char *)command );

	if ( !stricmp( command, "jointeam 6" ) )
	{
		gViewPortInterface->HideBackGround();
		gViewPortInterface->ShowSpectatorGUI();
	}
	else if ( !stricmp( command, "vguicancel" ) )
		gViewPortInterface->HideBackGround();

	OnClose();
	CTeamMenu::OnCommand( command );
}

void CCSTeamMenu::SetVisibleButton( const char *textEntryName, bool state )
{
	Button *entry = dynamic_cast<Button *>( FindChildByName( textEntryName, false ) );
	if ( entry )
		entry->SetVisible( state );
}
