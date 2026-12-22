#include "basecareermenu.h"
#include "GameUI/ICareerUI.h"
#include "vgui_controls/BuildGroup.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"
#include "UtlVector.h"

using namespace vgui2;

extern ICareerUI *g_pCareerUI;
int GetAlternateProportionalValueFromScaled( int scaledValue );
void RepositionControl( Panel *pPanel );

CCSCareerBaseMenu::CCSCareerBaseMenu( Panel *parent, const char *name, bool showTaskBar )
	: Frame( parent, name, showTaskBar, false )
{
	if ( g_pCareerUI && g_pCareerUI->IsPlayingMatch() )
		SetScheme( "CareerClientScheme" );
	else
		SetScheme( "ClientScheme" );

	SetProportional( true );
	SetTitle( "", true );
	SetMoveable( false );
	SetSizeable( false );
	SetTitleBarVisible( false );
	m_offsetX = m_offsetY = 0;
}

CCSCareerBaseMenu::~CCSCareerBaseMenu()
{
}

void CCSCareerBaseMenu::ActivateBuildMode()
{
	Frame::ActivateBuildMode();
}

void CCSCareerBaseMenu::UpdateScheme()
{
	if ( g_pCareerUI && g_pCareerUI->IsPlayingMatch() )
		SetScheme( "CareerClientScheme" );
	else
		SetScheme( "ClientScheme" );

	InvalidateLayout( false, true );
}

void CCSCareerBaseMenu::Activate()
{
	SetPos( 0, 0 );
	Frame::Activate();
	if ( IsProportional() )
	{
		int screenW, screenH;
		surface()->GetScreenSize( screenW, screenH );
		int wide, tall;
		GetSize( wide, tall );
		if ( wide == screenW && tall == screenH )
			return;

		SetSize( screenW, screenH );
		wide = GetAlternateProportionalValueFromScaled( wide );
		tall = GetAlternateProportionalValueFromScaled( tall );
		m_offsetX = ( screenW - wide ) / 2;
		m_offsetY = ( screenH - tall ) / 2;

		if ( !GetBuildGroup() || !GetBuildGroup()->GetPanelList() )
			return;

		CUtlVector<PHandle> *panelList = GetBuildGroup()->GetPanelList();
		CUtlVector<Panel *> resizedPanels;
		CUtlVector<Panel *> movedPanels;
		for ( int i = 0; i < panelList->Count(); ++i )
		{
			PHandle handle = (*panelList)[i];
			Panel *panel = handle.Get();
			bool found = false;
			for ( int j = 0; j < resizedPanels.Count(); ++j )
			{
				if ( resizedPanels[j] == panel )
					found = true;
			}
			if ( panel )
			{
				if ( !found )
				{
					resizedPanels.AddToTail( panel );
					if ( this != panel )
					{
						RepositionControl( panel );
					}
				}
			}
		}
		for ( int i = 0; i < panelList->Count(); ++i )
		{
			PHandle handle = (*panelList)[i];
			Panel *panel = handle.Get();
			bool found = false;
			for ( int j = 0; j < movedPanels.Count(); ++j )
			{
				if ( movedPanels[j] == panel )
					found = true;
			}
			if ( panel )
			{
				if ( !found )
				{
					movedPanels.AddToTail( panel );
					if ( this != panel )
					{
						int x, y;
						panel->GetPos( x, y );
						panel->SetPos( x + m_offsetX, y + m_offsetY );
					}
				}
			}
		}
	}
}
