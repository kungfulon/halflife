#include "hud.h"
#include "cstrikeclassmenu.h"
#include "GameUI/ICareerUI.h"
#include "vgui_controls/Controls.h"
#include "FileSystem.h"
#include <stdio.h>
#include "../../../common/stricmp.h"

using namespace vgui2;

extern ICareerUI *g_pCareerUI;

const char *GetResourceFile( int team )
{
	return team == 1 ? "Resource/UI/ClassMenu_TER.res" : "Resource/UI/ClassMenu_CT.res";
}

CCSClassMenu::CCSClassMenu( Panel *parent ) : CClassMenu( parent, false )
{
	m_iFirst = 1;
	if ( g_pCareerUI && g_pCareerUI->IsPlayingMatch() )
		SetScheme( "CareerClientScheme" );
	else
		SetScheme( "ClientScheme" );
}

CCSClassMenu::~CCSClassMenu()
{
}

void CCSClassMenu::Update( int *validClasses, int team )
{
	LoadControlSettings( GetResourceFile( team ), NULL );
	if ( !g_iPlayerClass )
		SetVisibleButton( "CancelButton", false );
	else
		SetVisibleButton( "CancelButton", true );

	if ( !gHUD.IsGame( "czero" ) )
	{
		SetVisibleButton( "militia", false );
		SetVisibleButton( "spetsnaz", false );
	}
}

Panel *CCSClassMenu::CreateControlByName( const char *controlName )
{
	if ( !stricmp( "MouseOverPanelButton", controlName ) )
	{
		ClassHelperPanel *classPanel = new ClassHelperPanel( this, NULL );
		classPanel->SetVisible( false );
		int x, y, wide, tall;
		m_pPanel->GetBounds( x, y, wide, tall );
		classPanel->SetBounds( x, y, wide, tall );
		MouseOverPanelButton *newButton = new MouseOverPanelButton( this, NULL, classPanel );
		classPanel->SetAssociatedButton( newButton );
		if ( m_iFirst )
		{
			m_iFirst = 0;
			m_pFirstButton = newButton;
		}
		return newButton;
	}
	return CClassMenu::CreateControlByName( controlName );
}

void CCSClassMenu::SetVisibleButton( const char *textEntryName, bool state )
{
	Button *entry = dynamic_cast<Button *>( FindChildByName( textEntryName, false ) );
	if ( entry )
		entry->SetVisible( state );
}

void CCSClassMenu::ClassHelperPanel::ApplySchemeSettings( IScheme *pScheme )
{
	LoadControlSettings( GetClassPage( GetAssociatedButton()->GetName() ), NULL );
	EditablePanel::ApplySchemeSettings( pScheme );
}

const char *CCSClassMenu::ClassHelperPanel::GetClassPage( const char *className )
{
	static char classPanel[4096];
	snprintf( classPanel, sizeof(classPanel), "classes/%s.res", className );
	if ( !filesystem()->FileExists( classPanel ) )
	{
		if ( !filesystem()->FileExists( "classes/default.res" ) )
			return NULL;
		strcpy( classPanel, "classes/default.res" );
	}
	return classPanel;
}
