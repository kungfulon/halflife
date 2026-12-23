#include "hud.h"
#include "cl_util.h"
#include "buy_presets.h"
#include "vgui_controls/WizardSubPanel.h"
#include "vgui_controls/Button.h"
#include "buysubmenu.h"
#include "buymenu.h"
#include "buymouseoverpanelbutton.h"
#include "vgui_controls/WizardPanel.h"
#include "vgui_controls/Controls.h"
#include "game_controls/iviewport.h"
#include "FileSystem.h"
#include <stdio.h>
#include "../../../common/stricmp.h"

using namespace vgui2;

void MaintainBuyPresetInputFocus();

bool IsASMapType()
{
	const char *pszLevel = gEngfuncs.pfnGetLevelName();
	if ( !strnicmp( pszLevel, "maps/as_", 8 ) )
		return true;

	return false;
}

bool IsDEMapType()
{
	const char *pszLevel = gEngfuncs.pfnGetLevelName();
	if ( !strnicmp( pszLevel, "maps/de_", 8 ) )
		return true;

	return false;
}

CBuySubMenu::CBuySubMenu( Panel *parent, const char *name ) : WizardSubPanel( parent, name )
{
	_nextPanel = NULL;
	m_pFirstButton = NULL;
	m_pPanel = new Panel( this, "ItemInfo" );
}

CBuySubMenu::~CBuySubMenu()
{
}

Panel *CBuySubMenu::CreateControlByName( const char *controlName )
{
	if ( !stricmp( "MouseOverPanelButton", controlName ) )
	{
		ClassHelperPanel *classPanel = new ClassHelperPanel( this, NULL );
		classPanel->SetVisible( false );
		int x, y, wide, tall;
		m_pPanel->GetBounds( x, y, wide, tall );
		classPanel->SetBounds( x, y, wide, tall );
		BuyMouseOverPanelButton *newButton = new BuyMouseOverPanelButton( this, NULL, classPanel );
		classPanel->SetAssociatedButton( newButton );
		if ( !m_pFirstButton )
			m_pFirstButton = newButton;
		return newButton;
	}
	return WizardSubPanel::CreateControlByName( controlName );
}

void CBuySubMenu::SetVisible( bool state )
{
	WizardSubPanel::SetVisible( state );
	for ( int i = 0; i < GetChildCount(); ++i )
	{
		BuyMouseOverPanelButton *buyButton = dynamic_cast<BuyMouseOverPanelButton *>( GetChild( i ) );
		if ( buyButton )
		{
			buyButton->InvalidateLayout( false, false );
			buyButton->HidePage();
		}
	}
	if ( state && m_pFirstButton )
		m_pFirstButton->ShowPage();
}

void CBuySubMenu::OnCommand( const char *command )
{
	if ( strstr( command, ".res" ) )
	{
		char tmpname[256];
		strncpy( tmpname, command, sizeof(tmpname) );
		char *res = strstr( tmpname, ".res" );
		*res = 0;
		switch ( g_iTeamNumber )
		{
		case 1:
			strcat( tmpname, "_TER.res" );
			break;
		default:
			strcat( tmpname, "_CT.res" );
			break;
		}

		int i;
		for ( i = 0; i < m_SubMenus.Count(); ++i )
		{
			if ( !stricmp( m_SubMenus[i].filename, tmpname ) )
			{
				_nextPanel = m_SubMenus[i].panel;
				_nextPanel->InvalidateLayout( false, false );
				break;
			}
		}
		if ( i == m_SubMenus.Count() )
		{
			SubMenuEntry_t newEntry;
			memset( &newEntry, 0, sizeof(newEntry) );
			CBuySubMenu *newMenu = new CBuySubMenu( this, "BuySubMenu" );
			newMenu->LoadControlSettings( tmpname, NULL );
			_nextPanel = newMenu;
			strncpy( newEntry.filename, tmpname, sizeof(newEntry.filename) );
			newEntry.panel = newMenu;
			m_SubMenus.AddToTail( newEntry );
		}
		GetWizardPanel()->OnNextButton();
	}
	else
	{
		MaintainBuyPresetInputFocus();
		gEngfuncs.pfnServerCmd( "client_buy_close\n" );
		GetWizardPanel()->Close();
		gViewPortInterface->HideBackGround();
		WizardSubPanel::OnCommand( command );
		if ( !stricmp( command, "buy_preset_edit" ) && gHUD.IsGame( "czero" ) )
			ShowBuyPresetMainMenu( true, 0 );
		else if ( stricmp( command, "vguicancel" ) )
			gEngfuncs.pfnClientCmd( (char *)command );
	}
}

void CBuySubMenu::DeleteSubPanels()
{
	if ( _nextPanel )
	{
		_nextPanel->SetVisible( false );
		_nextPanel = NULL;
	}
}

WizardSubPanel *CBuySubMenu::GetNextSubPanel()
{
	return _nextPanel;
}

void CBuySubMenu::ClassHelperPanel::ApplySchemeSettings( IScheme *pScheme )
{
	if ( (IsASMapType() && GetAssociatedButton()->GetASRestrict()) ||
		 (!IsDEMapType() && GetAssociatedButton()->GetDEUseOnly()) )
		LoadControlSettings( GetClassPage( "not_available" ), NULL );
	else
		LoadControlSettings( GetClassPage( GetAssociatedButton()->GetName() ), NULL );

	EditablePanel::ApplySchemeSettings( pScheme );
}

const char *CBuySubMenu::ClassHelperPanel::GetClassPage( const char *className )
{
	static char classPanel[4096];
	snprintf( classPanel, sizeof(classPanel), "classes/%s.res", className );
	if ( !filesystem()->FileExists( classPanel ) )
	{
		if ( !filesystem()->FileExists( "classes/default.res" ) )
			return NULL;
		snprintf( classPanel, sizeof(classPanel), "classes/default.res" );
	}
	return classPanel;
}

void CBuySubMenu::OnDisplay()
{
	FitToFullScreen( this );
}
