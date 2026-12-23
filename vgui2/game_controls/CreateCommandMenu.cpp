#include <stdio.h>
#include <cstdlib>
#include "game_controls/CreateCommandMenu.h"
#include "game_controls/iviewport.h"
#include "vgui_controls/ComboBox.h"
#include "vgui_controls/Menu.h"
#include "vgui_controls/MenuItem.h"
#include <string.h>
#include "../../common/stricmp.h"

using namespace vgui2;

void CCreateCommandComboMenu::CreateCommandComboMenu( char *menuFile, ComboBox *parent, int player_team )
{
	m_iDepth = m_iIgnoring = m_iIgnoreDepth = 0;
	Menu *commandMenu = CreateCommandMenu( menuFile, player_team, parent );
	if ( commandMenu )
	{
		parent->SetMenu( commandMenu );
		commandMenu->AddActionSignalTarget( parent );
	}
}

Menu *CCreateCommandComboMenu::CreateCommandMenu( char *menuFile, int player_team, Panel *parent )
{
	Menu *commandMenu = new Menu( parent, menuFile );
	commandMenu->SetVisible( false );
	Menu *currentMenu = commandMenu;
	Menu *oldMenu = NULL;
	char token[1024];
	char *pfile = (char *)gViewPortInterface->GetClientDllInterface()->COM_LoadFile( menuFile, 5, NULL );
	if ( !pfile )
		return NULL;

	char szLastButtonText[32] = "file start";
	pfile = gViewPortInterface->GetClientDllInterface()->COM_ParseFile( pfile, token );
	while ( strlen( token ) > 0 )
	{
		while ( token[0] != '}' && strlen( token ) > 0 )
		{
			char cText[32] = "";
			char cBoundKey[32] = "";
			char cCustom[32] = "";
			const int cCommandLength = 128;
			char cCommand[cCommandLength] = "";
			char szMap[256] = "";
			int iCustom = 0;
			int iTeamOnly = -1;
			int iToggle = 0;
			int bToggleState = 0;
			bool bGetExtraToken = true;

			strncpy( cCustom, token, sizeof(cCustom) );
			cCustom[sizeof(cCustom) - 1] = 0;
			if ( !strcmp( cCustom, "CUSTOM" ) )
			{
				iCustom = 1;
				pfile = gViewPortInterface->GetClientDllInterface()->COM_ParseFile( pfile, token );
			}
			else if ( !strcmp( cCustom, "MAP" ) )
			{
				pfile = gViewPortInterface->GetClientDllInterface()->COM_ParseFile( pfile, token );
				strncpy( szMap, token, sizeof(szMap) );
				szMap[sizeof(szMap) - 1] = 0;
				pfile = gViewPortInterface->GetClientDllInterface()->COM_ParseFile( pfile, token );
			}
			else if ( !strncmp( cCustom, "TEAM", 4 ) )
			{
				iTeamOnly = atoi( cCustom + 4 );
				pfile = gViewPortInterface->GetClientDllInterface()->COM_ParseFile( pfile, token );
			}
			else if ( !strncmp( cCustom, "TOGGLE", 6 ) )
			{
				iToggle = 1;
				pfile = gViewPortInterface->GetClientDllInterface()->COM_ParseFile( pfile, token );
				bToggleState = !strnicmp( token, "true", 4 );
				pfile = gViewPortInterface->GetClientDllInterface()->COM_ParseFile( pfile, token );
			}
			else if ( IsCustomToken( token ) )
			{
				pfile = gViewPortInterface->GetClientDllInterface()->COM_ParseFile( pfile, token );
				break;
			}

			strncpy( cBoundKey, token, sizeof(cBoundKey) );
			cText[sizeof(cText) - 1] = 0;
			pfile = gViewPortInterface->GetClientDllInterface()->COM_ParseFile( pfile, token );
			strncpy( cText, token, sizeof(cText) );
			cText[sizeof(cText) - 1] = 0;
			strcpy( szLastButtonText, cText );
			pfile = gViewPortInterface->GetClientDllInterface()->COM_ParseFile( pfile, token );
			strncpy( cCommand, token, cCommandLength );
			cCommand[cCommandLength - 1] = 0;

			if ( iCustom )
			{
				pfile = gViewPortInterface->GetClientDllInterface()->COM_ParseFile( pfile, token );
				Menu *returnMenu = CreateCustomButton( parent, currentMenu, cBoundKey, cText, cCommand, token[0] == '{' );
				if ( !returnMenu )
				{
					++m_iIgnoreDepth;
					while ( m_iIgnoreDepth )
					{
						pfile = gViewPortInterface->GetClientDllInterface()->COM_ParseFile( pfile, token );
						if ( token[0] == '{' )
							++m_iIgnoreDepth;
						else if ( token[0] == '}' )
							--m_iIgnoreDepth;
					}
				}
				else
					currentMenu = returnMenu;
				if ( token[0] != '{' )
					bGetExtraToken = false;
			}
			else if ( cCommand[0] == '{' )
			{
				bool bAdd = true;
				if ( szMap[0] )
				{
					const char *pszLevel = gViewPortInterface->GetClientDllInterface()->GetLevelName();
					if ( pszLevel )
					{
						char szMapName[256];
						snprintf( szMapName, sizeof(szMapName) - 1, "maps/%s.bsp", szMap );
						szMapName[sizeof(szMapName) - 1] = 0;
						if ( strcmp( szMapName, pszLevel ) )
						{
							bAdd = false;

							++m_iIgnoreDepth;
							while ( m_iIgnoreDepth )
							{
								pfile = gViewPortInterface->GetClientDllInterface()->COM_ParseFile( pfile, token );
								if ( token[0] == '{' )
									++m_iIgnoreDepth;
								else if ( token[0] == '}' )
									--m_iIgnoreDepth;
							}
						}
					}
				}

				if ( bAdd )
				{
					oldMenu = currentMenu;
					currentMenu = new Menu( parent, "SubMenu" );
					oldMenu->AddCascadingMenuItem( cText, parent, currentMenu, NULL );
					m_pMenuStack.Push( oldMenu );
					++m_iDepth;
				}
			}
			else if ( iTeamOnly != -1 )
			{
				if ( iTeamOnly == player_team )
					currentMenu->AddMenuItem( cText, cCommand, parent, NULL );
			}
			else if ( iToggle )
			{
				currentMenu->AddCheckableMenuItem( cText, cCommand, parent, NULL );
				int numMenuItems = currentMenu->GetItemCount();
				currentMenu->GetMenuItem( currentMenu->GetMenuID( numMenuItems - 1 ) )->SetChecked( bToggleState );
			}
			else
				currentMenu->AddMenuItem( cText, cCommand, parent, NULL );

			if ( bGetExtraToken )
				pfile = gViewPortInterface->GetClientDllInterface()->COM_ParseFile( pfile, token );
		}

		if ( currentMenu != commandMenu )
		{
			if ( m_iDepth > 0 )
			{
				currentMenu = m_pMenuStack.Top();
				m_pMenuStack.Pop();
				--m_iDepth;
			}
			else
				currentMenu = commandMenu;
		}
		pfile = gViewPortInterface->GetClientDllInterface()->COM_ParseFile( pfile, token );
	}

	gViewPortInterface->GetClientDllInterface()->COM_FreeFile( pfile );
	return commandMenu;
}

Menu *CCreateCommandComboMenu::CreateCustomButton( Panel *pParent, Menu *pMenu, char *pszBoundKey,
	char *pszText, char *pszCommand, bool bIsMenu )
{
	int i;
	Menu *currentMenu, *oldMenu, *returnMenu;
	currentMenu = returnMenu = pMenu;
	if ( !strcmp( pszCommand, "!CHANGETEAM" ) )
	{
		oldMenu = currentMenu;
		currentMenu = new Menu( pParent, "SubMenu" );
		oldMenu->AddCascadingMenuItem( pszText, pParent, currentMenu, NULL );
		int iTeams = gViewPortInterface->GetNumberOfTeams();
		for ( i = 0; i < 4; ++i )
		{
			char szCommand[256];
			if ( i <= iTeams && i != gViewPortInterface->GetClientDllInterface()->TeamNumber() )
			{
				sprintf( szCommand, "jointeam %d", i + 1 );
				currentMenu->AddMenuItem( gViewPortInterface->GetTeamName( i ), szCommand, pParent, NULL );
			}
		}
		currentMenu->AddMenuItem( "#Team_AutoAssign", "jointeam 5", pParent, NULL );
		currentMenu->AddMenuItem( "#Menu_Spectate", "spectate", pParent, NULL );
	}
	else if ( !strcmp( pszCommand, "!CHANGECLASS" ) )
	{
		if ( gViewPortInterface->GetValidClasses( gViewPortInterface->GetClientDllInterface()->TeamNumber() ) != -1 )
		{
			oldMenu = currentMenu;
			currentMenu = new Menu( pParent, "SubMenu" );
			oldMenu->AddCascadingMenuItem( pszText, pParent, currentMenu, NULL );
		}
	}
	else if ( !strcmp( pszCommand, "!MAPBRIEFING" ) )
		currentMenu->AddMenuItem( pszText, pszCommand + 1, pParent, NULL );
	else if ( !strcmp( pszCommand, "!CLASSDESC" ) )
		currentMenu->AddMenuItem( pszText, pszCommand + 1, pParent, NULL );
	else if ( !strcmp( pszCommand, "!SERVERINFO" ) )
		currentMenu->AddMenuItem( pszText, pszCommand + 1, pParent, NULL );

	return returnMenu;
}
