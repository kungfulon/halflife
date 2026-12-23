#include "hud.h"
#include "vgui_worldmap_missionselect.h"
#include "highlightbutton.h"
#include "missionradiobutton.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/ImagePanel.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui/IVGui.h"
#include "vgui/KeyValues.h"
#include "FileSystem.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../../../common/stricmp.h"

using namespace vgui2;

CWorldMapMissionSelect::CWorldMapMissionSelect( Panel *parent ) : Frame( parent, "MissionSelect", true, false )
{
	SetHDProportional( HD_PROPORTIONAL_FORCE_DISABLED );
	SetTitle( "", false );
	SetMoveable( false );
	SetSizeable( false );
	SetTitleBarVisible( false );
	SetProportional( true );

	m_pWorldMapImage00 = new ImagePanel( this, "WorldMapImage00" );
	m_pWorldMapImage10 = new ImagePanel( this, "WorldMapImage10" );
	m_pWorldMapImage20 = new ImagePanel( this, "WorldMapImage20" );
	m_pWorldMapImage01 = new ImagePanel( this, "WorldMapImage01" );
	m_pWorldMapImage11 = new ImagePanel( this, "WorldMapImage11" );
	m_pWorldMapImage21 = new ImagePanel( this, "WorldMapImage21" );

	m_pMissionLabel = new Label( this, "MissionLabel", "" );
	m_pLocaleLabel = new Label( this, "LocaleLabel", "" );
	m_pTimeLabel = new Label( this, "TimeLabel", "" );
	m_pOrganizationLabel = new Label( this, "Organizationlabel", "" );
	m_pOverviewLabel = new Label( this, "OverviewLabel", "" );
	m_pObjectiveLabel = new Label( this, "ObjectiveLabel", "" );

	m_pInfoPanel = new DataPanel( this, "ItemInfo" );
	m_pEasyButton = new CMissionRadioButton( this, "Easy", "" );
	m_pNormalButton = new CMissionRadioButton( this, "Normal", "" );
	m_pHardButton = new CMissionRadioButton( this, "Hard", "" );
	m_pOkayButton = new CHighlightButton( this, "Okay", "" );
	m_pCancelButton = new CHighlightButton( this, "Cancel", "" );
	m_pOkayButton->SetTextInset( 0, 0 );
	m_pCancelButton->SetTextInset( 0, 0 );

	LoadControlSettings( "resource/UI/WorldMapMissionSelect.res", NULL );
}

CWorldMapMissionSelect::~CWorldMapMissionSelect()
{
}

void CWorldMapMissionSelect::ApplySchemeSettings( IScheme *pScheme )
{
	Frame::ApplySchemeSettings( pScheme );
	Color _defaultBgColor = GetBgColor();
	Color _defaultFgColor = GetFgColor();
	m_pMissionLabel->SetFgColor( GetSchemeColor( "Mission/MissionLabelFgTextColor", pScheme ) );
	m_pLocaleLabel->SetFgColor( GetSchemeColor( "Mission/MSLabelFgColor", pScheme ) );
	m_pTimeLabel->SetFgColor( GetSchemeColor( "Mission/MSLabelFgColor", pScheme ) );
	m_pOrganizationLabel->SetFgColor( GetSchemeColor( "Mission/MSLabelFgColor", pScheme ) );
	m_pOverviewLabel->SetFgColor( GetSchemeColor( "Mission/MSLabelFgColor", pScheme ) );
	m_pObjectiveLabel->SetFgColor( GetSchemeColor( "Mission/MSLabelFgColor", pScheme ) );
	SetBgColor( GetSchemeColor( "Mission/BgColorMission", pScheme ) );

	int wide, tall;
	surface()->GetScreenSize( wide, tall );
	bool hardwareFilter = false;
	for ( int y = 0; y < 2; y++ )
	{
		for ( int x = 0; x < 3; x++ )
		{
			bimage_t &bimage = m_ImageID[y][x];
			bimage.imageID = surface()->CreateNewTextureID( false );

			char filename[512];
			sprintf( filename, "gfx/vgui/worldmap2_%d_%d", x, y );
			surface()->DrawSetTextureFile( bimage.imageID, filename, hardwareFilter, false );
			surface()->DrawGetTextureSize( bimage.imageID, bimage.width, bimage.height );
		}
	}
}

void CWorldMapMissionSelect::PaintBackground()
{
	Frame::PaintBackground();

	int xpos = 0, ypos = 0;
	int wide, tall;
	GetSize( wide, tall );

	int swide, stall;
	surface()->GetScreenSize( swide, stall );
	double xScale = (double)swide / 640;
	double yScale = (double)stall / 480;

	for ( int y = 0; y < 2; y++ )
	{
		xpos = 0;
		for ( int x = 0; x < 3; x++ )
		{
			bimage_t &bimage = m_ImageID[y][x];
			int dx = xpos;
			int dy = ypos;
			int dw = xpos + (int)ceil( bimage.width * xScale );
			int dt = ypos + (int)ceil( bimage.height * yScale );

			if ( !x )
				dx = 0;
			if ( !y )
				dy = 0;

			surface()->DrawSetColor( 255, 255, 255, 255 );
			surface()->DrawSetTexture( bimage.imageID );
			surface()->DrawTexturedRect( dx, dy, dw, dt );
			xpos += (int)ceil( bimage.width * xScale );
		}
		ypos += (int)ceil( m_ImageID[y][0].height * yScale );
	}
}

void CWorldMapMissionSelect::Open( const char *missionName, const char *mapName )
{
	strncpy( m_szMapName, mapName, sizeof( m_szMapName ) );

	int skill = (int)gEngfuncs.pfnGetCvarFloat( "skill" );
	m_pEasyButton->SetSelected( skill <= 1 );
	m_pNormalButton->SetSelected( skill == 2 );
	m_pHardButton->SetSelected( skill >= 3 );

	m_pInfoPanel->LoadControlSettings( GetClassPage( missionName ), NULL );
	m_pInfoPanel->InvalidateLayout( false, true );
	Activate();
}

void CWorldMapMissionSelect::OnCommand( const char *command )
{
	if ( !stricmp( command, "okay" ) )
	{
		int difficultyLevel = 0;
		if ( m_pEasyButton->IsSelected() )
			difficultyLevel = 1;
		else if ( m_pNormalButton->IsSelected() )
			difficultyLevel = 2;
		else if ( m_pHardButton->IsSelected() )
			difficultyLevel = 3;

		const char *curMap = gEngfuncs.pfnGetLevelName();
		char command[64];
		memset( command, 0, sizeof( command ) );
		if ( curMap )
			snprintf( command, sizeof( command ), "skill %i\nchangelevel %s\n", difficultyLevel, m_szMapName );
		else
			snprintf( command, sizeof( command ), "skill %i\nmap %s\n", difficultyLevel, m_szMapName );
		gEngfuncs.pfnClientCmd( command );
		ivgui()->PostMessage( GetParent()->GetVPanel(), new KeyValues( "Close" ), GetVPanel(), 0 );
	}
	Close();
}

const char *CWorldMapMissionSelect::GetClassPage( const char *className )
{
	static char classPanel[4096];

	snprintf( classPanel, sizeof( classPanel ), "classes/%s_detailed.res", className );
	if ( !filesystem()->FileExists( classPanel ) )
	{
		if ( !filesystem()->FileExists( "classes/default_detailed.res" ) )
			return NULL;
		strcpy( classPanel, "classes/default_detailed.res" );
	}
	return classPanel;
}

CWorldMapMissionSelect::DataPanel::DataPanel( Panel *parent, const char *panelName ) : EditablePanel( parent, panelName )
{
	m_pMissionTitle = new Label( this, "MissionTitle", "" );
	m_pMissionTime = new Label( this, "MissionTime", "" );
	m_pMissionLocation = new Label( this, "MissionLocale", "" );
	m_pMissionOrganization = new Label( this, "MissionOrganization", "" );
	m_pMissionOverview = new Label( this, "MissionOverview", "" );
	m_pMissionObjective = new Label( this, "MissionObjective", "" );
}

void CWorldMapMissionSelect::DataPanel::ApplySchemeSettings( IScheme *pScheme )
{
	m_pMissionTitle->SetFgColor( GetSchemeColor( "Mission/MissionTitleFgColor", pScheme ) );
	m_pMissionTime->SetFgColor( GetSchemeColor( "Mission/MSLabelFgColor", pScheme ) );
	m_pMissionLocation->SetFgColor( GetSchemeColor( "Mission/MSLabelFgColor", pScheme ) );
	m_pMissionOrganization->SetFgColor( GetSchemeColor( "Mission/MSLabelFgColor", pScheme ) );
	m_pMissionOverview->SetFgColor( GetSchemeColor( "Mission/MSLabelFgColor", pScheme ) );
	m_pMissionObjective->SetFgColor( GetSchemeColor( "Mission/MSLabelFgColor", pScheme ) );
	EditablePanel::ApplySchemeSettings( pScheme );
}
