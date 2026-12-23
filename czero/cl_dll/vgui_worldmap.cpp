#include "hud.h"
#include "../../common/compiler.h"
#include "vgui_worldmap_missionselect.h"
#include "highlightbutton.h"
#include "vgui_worldmap.h"
#include "vgui_controls/ImageList.h"
#include "vgui_controls/TextImage.h"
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
#include "../../common/stricmp.h"

using namespace vgui2;

CWorldMap::CWorldMap( Panel *parent ) : Frame( parent, "WorldMap", true, false )
{
	SetTitle( "", false );
	SetMoveable( false );
	SetSizeable( false );
	SetTitleBarVisible( false );
	SetProportional( true );

	m_pPanel = new Panel( this, "ItemInfo" );
	m_pMissionSelect = new CWorldMapMissionSelect( this );
	m_pMissionLabel = new Label( this, "MissionLabel", "" );
	m_pResumeButton = new CHighlightButton( this, "Resume", "" );
	m_pResumeButton->SetTextInset( 0, 0 );

	LoadControlSettings( "resource/UI/WorldMap.res", NULL );
}

CWorldMap::~CWorldMap()
{
}

Panel *CWorldMap::CreateControlByName( const char *controlName )
{
	if ( !stricmp( "MissionButton", controlName ) )
	{
		ClassHelperPanel *classPanel = new ClassHelperPanel( this, NULL );
		classPanel->SetVisible( false );

		int x, y, wide, tall;
		m_pPanel->GetBounds( x, y, wide, tall );
		classPanel->SetBounds( x, y, wide, tall );

		CMissionButton *newButton = new CMissionButton( this, "MissionButton", classPanel );
		return newButton;
	}
	return Frame::CreateControlByName( controlName );
}

void CWorldMap::ApplySchemeSettings( IScheme *pScheme )
{
	Frame::ApplySchemeSettings( pScheme );
	SetBgColor( GetSchemeColor( "WorldMap/BgColor", pScheme ) );
	m_pMissionLabel->SetFgColor( GetSchemeColor( "WorldMap/MissionLabelFgTextColor", pScheme ) );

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
			sprintf( filename, "gfx/vgui/worldmap_%d_%d", x, y );
			surface()->DrawSetTextureFile( bimage.imageID, filename, hardwareFilter, false );
			surface()->DrawGetTextureSize( bimage.imageID, bimage.width, bimage.height );
		}
	}
}

void CWorldMap::PaintBackground()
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

void CWorldMap::UnlockMission( const char *mapName )
{
	MissionStatusHelper( mapName, MISSION_UNLOCKED );
}

void CWorldMap::LockMission( const char *mapName )
{
	MissionStatusHelper( mapName, MISSION_LOCKED );
}

void CWorldMap::CurrentMission( const char *mapName )
{
	MissionStatusHelper( mapName, MISSION_CURRENT );
}

void CWorldMap::MissionStatusHelper( const char *mapName, MissionType_E status )
{
	for ( int i = 0; i < GetChildCount(); i++ )
	{
		CMissionButton *missionButton = dynamic_cast<CMissionButton *>( GetChild( i ) );
		if ( !missionButton )
			continue;
		if ( strstr( missionButton->GetMapName(), mapName ) )
		{
			missionButton->SetMissionStatus( status );
			missionButton->InvalidateLayout( false, false );
		}
	}
}

CWorldMap::MissionType_E CWorldMap::GetMissionStatus( const char *mapName )
{
	for ( int i = 0; i < GetChildCount(); i++ )
	{
		CMissionButton *missionButton = dynamic_cast<CMissionButton *>( GetChild( i ) );
		if ( missionButton && strstr( missionButton->GetMapName(), mapName ) )
			return missionButton->GetMissionStatus();
	}
	return MISSION_LOCKED;
}

CWorldMap::CMissionButton::CMissionButton( Panel *parent, const char *name, Panel *helper )
	: MouseOverPanelButton( parent, name, helper )
{
	m_pHelperPanel = dynamic_cast<ClassHelperPanel *>( helper );
	m_Status = MISSION_LOCKED;
	m_pMissionImageList = new ImageList( true );
	m_pMissionImageList->SetImageAtIndex( MISSION_UNLOCKED, scheme()->GetImage( "gfx/vgui/missionunlocked", false ) );
	m_pMissionImageList->SetImageAtIndex( MISSION_LOCKED, scheme()->GetImage( "gfx/vgui/missionlocked", false ) );
	m_pMissionImageList->SetImageAtIndex( MISSION_CURRENT, scheme()->GetImage( "gfx/vgui/missioncurrent", false ) );
}

void CWorldMap::CMissionButton::ApplySchemeSettings( IScheme *pScheme )
{
	SetFont( pScheme->GetFont( "MissionFont", IsProportional() ) );
	MouseOverPanelButton::ApplySchemeSettings( pScheme );
	SetDefaultBorder( pScheme->GetBorder( "WorldMapMissionButtonBorder" ) );
	SetDepressedBorder( pScheme->GetBorder( "WorldMapMissionButtonDepressedBorder" ) );
	SetKeyFocusBorder( pScheme->GetBorder( "WorldMapMissionButtonKeyFocusBorder" ) );

	Color _defaultBgColor = GetBgColor();
	Color _defaultFgColor = GetFgColor();
	SetDefaultColor( GetSchemeColor( "WorldMap/MissionButtonFgColor", _defaultFgColor, pScheme ),
		GetSchemeColor( "WorldMap/MissionButtonBgColor", _defaultBgColor, pScheme ) );
	SetArmedColor( GetSchemeColor( "WorldMap/ButtonArmedFgColor", _defaultFgColor, pScheme ),
		GetSchemeColor( "WorldMap/ButtonArmedBgColor", _defaultBgColor, pScheme ) );
	SetDepressedColor( GetSchemeColor( "WorldMap/ButtonDepressedFgColor", _defaultFgColor, pScheme ),
		GetSchemeColor( "WorldMap/ButtonDepressedBgColor", _defaultBgColor, pScheme ) );
}

void CWorldMap::CMissionButton::PerformLayout()
{
	MouseOverPanelButton::PerformLayout();
	SetTextImageIndex( 1 );
	switch ( m_Status )
	{
	case MISSION_UNLOCKED:
		SetImageAtIndex( 0, m_pMissionImageList->GetImage( MISSION_UNLOCKED ), 0 );
		SetEnabled( true );
		break;
	case MISSION_CURRENT:
		SetImageAtIndex( 0, m_pMissionImageList->GetImage( MISSION_CURRENT ), 0 );
		SetEnabled( true );
		break;
	default:
		SetImageAtIndex( 0, m_pMissionImageList->GetImage( MISSION_LOCKED ), 0 );
		SetEnabled( false );
		break;
	}
}

void CWorldMap::CMissionButton::ApplySettings( KeyValues *resourceData )
{
	MouseOverPanelButton::ApplySettings( resourceData );
	KeyValues *kv = resourceData->FindKey( "map", false );
	if ( kv )
		strncpy( m_sMapName, kv->GetString(), sizeof( m_sMapName ) );
	else
		m_sMapName[0] = 0;

	char buttonCommand[64];
	sprintf( buttonCommand, "%s:%s", GetMissionName(), GetMapName() );
	SetCommand( buttonCommand );
}

void CWorldMap::CMissionButton::Paint()
{
	IImage *missionImage = GetImageAtIndex( 0 );
	TextImage *missionText = dynamic_cast<TextImage *>( GetImageAtIndex( 1 ) );

	wchar_t text[2];
	missionText->GetText( text, 2 );

	int textHeight = surface()->GetFontTall( missionText->GetFont() );
	int textAscent = surface()->GetFontAscent( missionText->GetFont(), text[0] );
	int textDescent = textHeight - textAscent;
	int textWidth;
	missionText->GetDrawWidth( textWidth );

	int imageHeight, imageWide;
	missionImage->GetSize( imageWide, imageHeight );

	int labelHeight, labelWide;
	GetSize( labelWide, labelHeight );

	int scaledImageWide, scaledImageHeight;
	scaledImageHeight = (int)(textHeight * 0.6f);
	scaledImageWide = (int)(textHeight * 0.6f / (double)imageHeight * imageWide);

	int ImageToTextOffset = scheme()->GetProportionalScaledValue( 3 );
	missionImage->SetPos( 0, labelHeight - scaledImageHeight - textDescent * 0.9 );
	missionImage->SetSize( scaledImageWide, scaledImageHeight );
	missionImage->Paint();

	int textX = scaledImageWide + ImageToTextOffset;
	int textY = labelHeight - textHeight - 1;
	missionText->SetPos( textX, textY );
	if ( IsEnabled() )
	{
		missionText->SetColor( GetFgColor() );
	}
	else
	{
		missionText->SetPos( textX + 1, textY + 1 );
		missionText->SetColor( GetDisabledFgColor1() );
		missionText->Paint();
		surface()->DrawFlushText();
		missionText->SetPos( textX, textY );
		missionText->SetColor( GetDisabledFgColor2() );
	}

	missionText->Paint();
}

void CWorldMap::OnCommand( const char *buttonCommand )
{
	const char *curMap = gEngfuncs.pfnGetLevelName();
	char command[64];
	char combined[64];
	char *colon;
	char *mission = NULL;
	char *map = NULL;

	memset( command, 0, sizeof( command ) );
	strcpy( combined, buttonCommand );
	colon = strstr( combined, ":" );
	if ( colon )
	{
		*colon = 0;
		mission = combined;
		map = colon + 1;
	}

	if ( !stricmp( buttonCommand, "resume" ) || ( curMap && strstr( curMap, buttonCommand ) ) )
		snprintf( command, sizeof( command ), "unpause\n" );
	// Inferred cold path for selection from the mission list.
	else if ( HLSDK_UNLIKELY( map != NULL ) && mission )
		m_pMissionSelect->Open( mission, map );

	if ( command[0] )
	{
		gEngfuncs.pfnClientCmd( command );
		Close();
	}
}

void CWorldMap::Open()
{
	Button *resumeButton = dynamic_cast<Button *>( FindChildByName( "Resume", false ) );
	if ( resumeButton )
	{
		if ( !stricmp( gEngfuncs.pfnGetLevelName(), "maps/cz_worldmap.bsp" ) )
			resumeButton->SetEnabled( false );
		else
			resumeButton->SetEnabled( true );
	}

	gEngfuncs.pfnClientCmd( "setpause\n" );
	SetVisible( true );
}

const char *CWorldMap::CMissionButton::GetMapName()
{
	return m_sMapName;
}

const char *CWorldMap::CMissionButton::GetMissionName()
{
	return GetName();
}

void CWorldMap::CMissionButton::SetMissionStatus( MissionType_E status )
{
	m_Status = status;
	if ( m_pHelperPanel )
		m_pHelperPanel->SetMissionStatus( status );
}

CWorldMap::MissionType_E CWorldMap::CMissionButton::GetMissionStatus()
{
	return m_Status;
}

CWorldMap::ClassHelperPanel::ClassHelperPanel( Panel *parent, const char *panelName )
	: EditablePanel( parent, panelName )
{
	m_pMissionTitle = NULL;
	m_pMissionOverview = NULL;
	m_Status = MISSION_LOCKED;
	m_pMissionTitle = new Label( this, "MissionTitle", "" );
	m_pMissionOverview = new Label( this, "MissionOverview", "" );
}

void CWorldMap::ClassHelperPanel::ApplySchemeSettings( IScheme *pScheme )
{
	LoadControlSettings( GetClassPage( GetName() ), NULL );
	m_pMissionTitle->SetFgColor( GetSchemeColor( "WorldMap/MissionTitleFgColor", pScheme ) );
	m_pMissionOverview->SetFgColor( GetSchemeColor( "WorldMap/MSLabelFgColor", pScheme ) );
	EditablePanel::ApplySchemeSettings( pScheme );
}

const char *CWorldMap::ClassHelperPanel::GetClassPage( const char *className )
{
	static char classPanel[4096];

	snprintf( classPanel, sizeof( classPanel ), "classes/%s.res", className );
	if ( !filesystem()->FileExists( classPanel ) )
	{
		if ( !filesystem()->FileExists( "classes/default.res" ) )
			return NULL;
		strcpy( classPanel, "classes/default.res" );
	}
	return classPanel;
}

void CWorldMap::ClassHelperPanel::SetMissionStatus( MissionType_E status )
{
	m_Status = status;
}

void CWorldMap::ClassHelperPanel::PerformLayout()
{
	EditablePanel::PerformLayout();

	ImagePanel *panelUnlocked = dynamic_cast<ImagePanel *>( FindChildByName( "Unlocked", false ) );
	ImagePanel *panelLocked = dynamic_cast<ImagePanel *>( FindChildByName( "Locked", false ) );
	switch ( m_Status )
	{
	case MISSION_UNLOCKED:
		if ( panelUnlocked )
			panelUnlocked->SetVisible( true );
		if ( panelLocked )
			panelLocked->SetVisible( false );
		break;
	case MISSION_CURRENT:
		if ( panelUnlocked )
			panelUnlocked->SetVisible( true );
		if ( panelLocked )
			panelLocked->SetVisible( false );
		break;
	default:
		if ( panelUnlocked )
			panelUnlocked->SetVisible( false );
		if ( panelLocked )
			panelLocked->SetVisible( true );
		break;
	}
}
