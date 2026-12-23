#define VGUI_ANIMATINGIMAGEPANEL_DEFER_MESSAGE_MAP
#include "vgui_controls/AnimatingImagePanel.h"
#include "../../common/compiler.h"
#include "vgui_controls/Controls.h"
#include "vgui/IImage.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui/ISystem.h"
#include "vgui/IVGui.h"
#include "vgui/KeyValues.h"
#include <stdio.h>
#include <string.h>

using namespace vgui2;

AnimatingImagePanel::AnimatingImagePanel( Panel *parent, const char *name )
	: Panel( parent, name )
{
	m_iCurrentImage = 0;
	m_iNextFrameTime = 0;
	m_iFrameTimeMillis = 100;
	m_pImageName = NULL;
	m_bFiltered = false;
	ivgui()->AddTickSignal( GetVPanel(), 0 );
}

void AnimatingImagePanel::PerformLayout()
{
	Panel::PerformLayout();
	Repaint();
}



void AnimatingImagePanel::LoadAnimation( const char *baseName, int frameCount )
{
	m_Frames.RemoveAll();
	for ( int i = 1; i <= frameCount; ++i )
	{
		char imageName[512];
		sprintf( imageName, "%s%d", baseName, i );
		AddImage( scheme()->GetImage( imageName, m_bFiltered ) );
	}
}





void AnimatingImagePanel::GetSettings( KeyValues *outResourceData )
{
	Panel::GetSettings( outResourceData );
	if ( m_pImageName )
	{
		outResourceData->SetString( "image", m_pImageName );
	}
}

void AnimatingImagePanel::ApplySettings( KeyValues *inResourceData )
{
	Panel::ApplySettings( inResourceData );
	const char *imageName = inResourceData->GetString( "image", NULL );
	if ( imageName )
	{
		delete [] m_pImageName;
		m_pImageName = new char[strlen( imageName ) + 1];
		strcpy( m_pImageName, imageName );
		LoadAnimation( m_pImageName, inResourceData->GetInt( "frames", 0 ) );
	}
}

const char *AnimatingImagePanel::GetDescription()
{
	static char buf[1024];
	snprintf( buf, sizeof( buf ), "%s, string image", Panel::GetDescription() );
	return buf;
}








HLSDK_NO_REORDER void AnimatingImagePanel::StartAnimation()
{
	m_bAnimating = true;
}

HLSDK_NO_REORDER void AnimatingImagePanel::StopAnimation()
{
	m_bAnimating = false;
}

HLSDK_NO_REORDER void AnimatingImagePanel::ResetAnimation( int frame )
{
	m_iCurrentImage = m_Frames.IsValidIndex( frame ) ? frame : 0;
	Repaint();
}

#include "vgui_controls/AnimatingImagePanelMessageMapInline.h"
#undef VGUI_ANIMATINGIMAGEPANEL_DEFER_MESSAGE_MAP

HLSDK_NO_REORDER void AnimatingImagePanel::AddImage( IImage *image )
{
	m_Frames.AddToTail( image );
	if ( image )
	{
		int wide, tall;
		image->GetSize( wide, tall );
		SetSize( wide, tall );
	}
}

HLSDK_NO_REORDER void AnimatingImagePanel::OnTick()
{
	if ( m_bAnimating && system()->GetTimeMillis() >= m_iNextFrameTime )
	{
		m_iNextFrameTime = system()->GetTimeMillis() + 100;
		++m_iCurrentImage;
		if ( !m_Frames.IsValidIndex( m_iCurrentImage ) )
		{
			m_iCurrentImage = 0;
		}
		Repaint();
	}
}

HLSDK_NO_REORDER void AnimatingImagePanel::PaintBackground()
{
	if ( m_Frames.IsValidIndex( m_iCurrentImage ) && m_Frames[m_iCurrentImage] )
	{
		surface()->DrawSetColor( 255, 255, 255, 255 );
		m_Frames[m_iCurrentImage]->Paint();
	}
}
