#include "../common/compiler.h"
#include "BasePanel.h"
#include "Taskbar.h"
#include "ModInfo.h"
#include "EngineInterface.h"
#include "FileSystem.h"
#include "vgui/ISurface.h"
#include "vgui_controls/Controls.h"
#include HLSDK_ALLOCA_HEADER
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "../common/stricmp.h"

using namespace vgui2;

CBasePanel::CBasePanel() : Panel( NULL, "BasePanel" )
{
	m_eBackgroundState = BACKGROUND_NONE;
}

void CBasePanel::OnChildAdded( VPANEL child )
{
	if ( g_pTaskbar ) g_pTaskbar->AddTask( child );
}

VPANEL CBasePanel::IsWithinTraverse( int x, int y, bool traversePopups )
{
	if ( IsVisible() ) return Panel::IsWithinTraverse( x, y, false );
	return 0;
}

void CBasePanel::PaintBackground()
{
	const char *levelName = engine->pfnGetLevelName();
	if ( levelName && levelName[0] && m_eBackgroundState != BACKGROUND_CAREERLOAD )
	{
		int swide, stall;
		surface()->GetScreenSize( swide, stall );
		surface()->DrawSetColor( 0, 0, 0, 128 );
		surface()->DrawFilledRect( 0, 0, swide, stall );
		return;
	}
	switch ( m_eBackgroundState )
	{
	case BACKGROUND_DESKTOPIMAGE:
		DrawBackgroundImage();
		return;
	case BACKGROUND_LOADING:
		DrawBackgroundImage();
		return;
	case BACKGROUND_BLACK:
	case BACKGROUND_CAREERLOAD:
	{
		int swide, stall;
		surface()->GetScreenSize( swide, stall );
		surface()->DrawSetColor( 0, 0, 0, 255 );
		surface()->DrawFilledRect( 0, 0, swide, stall );
		return;
	}
	default:
		return;
	}
}

void CBasePanel::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	const char *pszLayout = ModInfo().BHasHDBackground() ? "resource/HD_BackgroundLayout.txt" : "resource/BackgroundLayout.txt";
	FileHandle_t file = filesystem()->Open( pszLayout, "rt", NULL );
	if ( !file ) return;
	int fileSize = filesystem()->Size( file );
	char *buffer = (char *)HLSDK_ALLOCA( fileSize + 1 );
	filesystem()->Read( buffer, fileSize, file );
	filesystem()->Close( file );
	buffer[fileSize] = 0;
	char token[512];
	while ( buffer && buffer[0] && ( buffer = filesystem()->ParseFile( buffer, token, NULL ) ) && token[0] )
	{
		if ( !stricmp( token, "resolution" ) )
		{
			buffer = filesystem()->ParseFile( buffer, token, NULL );
			m_iBaseResX = atoi( token );
			buffer = filesystem()->ParseFile( buffer, token, NULL );
			m_iBaseResY = atoi( token );
		}
		else
		{
			bimage_t &bimage = m_ImageID[m_ImageID.AddToTail()];
			bimage.imageID = surface()->CreateNewTextureID( false );
			char *ext = strstr( token, ".tga" );
			if ( ext ) *ext = 0;
			surface()->DrawSetTextureFile( bimage.imageID, token, 1, false );
			surface()->DrawGetTextureSize( bimage.imageID, bimage.width, bimage.height );
			buffer = filesystem()->ParseFile( buffer, token, NULL );
			bimage.scaled = !stricmp( token, "scaled" );
			bimage.fit = !stricmp( token, "fit" );
			buffer = filesystem()->ParseFile( buffer, token, NULL );
			bimage.x = atoi( token );
			buffer = filesystem()->ParseFile( buffer, token, NULL );
			bimage.y = atoi( token );
		}
	}
}

void CBasePanel::SetBackgroundRenderState( EBackgroundState state ) { m_eBackgroundState = state; }

void CBasePanel::DrawBackgroundImage()
{
	int wide, tall;
	Panel::GetSize( wide, tall );
	int swide, stall;
	surface()->GetScreenSize( swide, stall );
	float xScale, yScale;
	float aspectRatio = (float)m_iBaseResX / m_iBaseResY;
	xScale = (float)swide / m_iBaseResX;
	yScale = (float)stall / m_iBaseResY;
	float fitScale = yScale;
	float fitAdjWidth = m_iBaseResX * fitScale;
	float fitAdjHeight = m_iBaseResY * fitScale;
	if ( swide > fitAdjWidth )
	{
		fitScale = xScale;
		fitAdjWidth = m_iBaseResX * fitScale;
		fitAdjHeight = m_iBaseResY * fitScale;
	}
	int fitOffsetX = swide / 2 - (int)( fitAdjWidth * 0.5f );
	int fitOffsetY = stall / 2 - (int)( fitAdjHeight * 0.5f );
	for ( int x = 0; x < m_ImageID.Count(); ++x )
	{
		bimage_t &bimage = m_ImageID[x];
		int dx, dy, dw, dt;
		if ( bimage.scaled )
		{
			dx = bimage.x ? (int)ceilf( bimage.x * xScale ) : 0;
			dy = bimage.y ? (int)ceilf( bimage.y * yScale ) : 0;
			dw = (int)ceilf( ( bimage.x + bimage.width ) * xScale );
			dt = (int)ceilf( ( bimage.y + bimage.height ) * yScale );
		}
		else if ( bimage.fit )
		{
			dx = fitOffsetX + ( bimage.x ? (int)ceilf( bimage.x * fitScale ) : 0 );
			dy = fitOffsetY + ( bimage.y ? (int)ceilf( bimage.y * fitScale ) : 0 );
			dw = dx + (int)ceilf( bimage.width * fitScale );
			dt = dy + (int)ceilf( bimage.height * fitScale );
		}
		else
		{
			dx = bimage.x ? (int)ceil( (double)bimage.x ) : 0;
			dy = bimage.y ? (int)ceil( (double)bimage.y ) : 0;
			dw = dx + bimage.width;
			dt = dy + bimage.height;
		}
		surface()->DrawSetColor( 255, 255, 255, 255 );
		surface()->DrawSetTexture( bimage.imageID );
		surface()->DrawTexturedRect( dx, dy, dw, dt );
	}
}
