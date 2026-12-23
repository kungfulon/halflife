#include "CreateCommandMenu.h"
#include <stdio.h>
#include <cstdlib>
#include "vgui_controls/ComboBox.h"
#include "vgui_controls/Menu.h"
#include "vgui_controls/MenuItem.h"
#include <string.h>
#include "../../../../common/stricmp.h"

#include "hud.h"
#include "vgui/KeyValues.h"

using namespace vgui2;

char *sTFClasses[11] =
{
	"", "SCOUT", "SNIPER", "SOLDIER", "DEMOMAN", "MEDIC",
	"HWGUY", "PYRO", "SPY", "ENGINEER", "CIVILIAN"
};

void CreateCommandComboMenu( char *menuFile, ComboBox *parent, int player_team )
{
	Menu *commandMenu = CreateCommandMenu( menuFile, player_team, parent );
	parent->SetMenu( commandMenu );
	commandMenu->AddActionSignalTarget( parent );
}

Menu *CreateCommandMenu( char *menuFile, int player_team, Panel *parent )
{
	Menu *commandMenu = new Menu( parent, menuFile );
	commandMenu->SetVisible( false );
	Menu *currentMenu = commandMenu;
	char token[1024];
	char *pfile = (char *)gEngfuncs.COM_LoadFile( menuFile, 5, NULL );
	if ( !pfile )
		gEngfuncs.Con_DPrintf( "Unable to open %s\n", menuFile );

	char szLastButtonText[32] = "file start";
	pfile = gEngfuncs.COM_ParseFile( pfile, token );
	while ( strlen( token ) > 0 )
	{
		while ( token[0] != '}' && strlen( token ) > 0 )
		{
			char cText[32] = "";
			char cBoundKey[32] = "";
			char cCustom[32] = "";
			const int cCommandLength = 128;
			char cCommand[cCommandLength] = "";
			char szMap[64] = "";
			int iPlayerClass = 0;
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
				pfile = gEngfuncs.COM_ParseFile( pfile, token );
			}
			else if ( !strcmp( cCustom, "MAP" ) )
			{
				pfile = gEngfuncs.COM_ParseFile( pfile, token );
				strncpy( szMap, token, sizeof(szMap) );
				szMap[sizeof(szMap) - 1] = 0;
				pfile = gEngfuncs.COM_ParseFile( pfile, token );
			}
			else if ( !strncmp( cCustom, "TEAM", 4 ) )
			{
				iTeamOnly = atoi( cCustom + 4 );
				pfile = gEngfuncs.COM_ParseFile( pfile, token );
			}
			else if ( !strncmp( cCustom, "TOGGLE", 6 ) )
			{
				iToggle = 1;
				pfile = gEngfuncs.COM_ParseFile( pfile, token );
				bToggleState = !strnicmp( token, "true", 4 );
				pfile = gEngfuncs.COM_ParseFile( pfile, token );
			}
			else
			{
				for ( int i = 1; i <= 9; i++ )
				{
					if ( !strcmp( token, sTFClasses[i] ) )
					{
						iPlayerClass = i;
						pfile = gEngfuncs.COM_ParseFile( pfile, token );
						break;
					}
				}
			}

			strncpy( cBoundKey, token, sizeof(cBoundKey) );
			cText[sizeof(cText) - 1] = 0;
			pfile = gEngfuncs.COM_ParseFile( pfile, token );
			strncpy( cText, token, sizeof(cText) );
			cText[sizeof(cText) - 1] = 0;
			strcpy( szLastButtonText, cText );
			pfile = gEngfuncs.COM_ParseFile( pfile, token );
			strncpy( cCommand, token, cCommandLength );
			cCommand[cCommandLength - 1] = 0;

			if ( cCommand[0] == '{' )
			{
				Menu *oldMenu = currentMenu;
				currentMenu = new Menu( parent, "SubMenu" );
				oldMenu->AddCascadingMenuItem( cText, parent, currentMenu, NULL );
			}
			else if ( szMap[0] )
			{
				currentMenu->AddMenuItem( cText, new KeyValues( "SetText", "text", cText ), parent,
					new KeyValues( "Command", "command", cCommand, "map", szMap ) );
			}
			else if ( iTeamOnly != -1 )
			{
				if ( iTeamOnly == player_team )
				{
					currentMenu->AddMenuItem( cText, new KeyValues( "SetText", "text", cText ), parent,
						new KeyValues( "Command", "command", cCommand, "map", szMap ) );
				}
			}
			else if ( iToggle )
			{
				currentMenu->AddCheckableMenuItem( cText, new KeyValues( "SetText", "text", cText ), parent,
					new KeyValues( "Command", "command", cCommand ) );
				int numMenuItems = currentMenu->GetItemCount();
				currentMenu->GetMenuItem( currentMenu->GetMenuID( numMenuItems - 1 ) )->SetChecked( bToggleState );
			}
			else
			{
				currentMenu->AddMenuItem( cText, new KeyValues( "SetText", "text", cText ), parent,
					new KeyValues( "Command", "command", cCommand ) );
			}

			if ( bGetExtraToken )
				pfile = gEngfuncs.COM_ParseFile( pfile, token );
		}
		if ( currentMenu != commandMenu )
		{
			currentMenu = dynamic_cast<Menu *>( currentMenu->GetParent() );
			if ( !currentMenu )
				currentMenu = commandMenu;
		}
		pfile = gEngfuncs.COM_ParseFile( pfile, token );
	}
	gEngfuncs.COM_FreeFile( pfile );
	return commandMenu;
}
