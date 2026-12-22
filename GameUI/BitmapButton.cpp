#include "BitmapButton.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"
#include "vgui/ISystem.h"
#include "vgui/IScheme.h"
#include <stdlib.h>

using namespace vgui2;

CBitmapButton::CBitmapButton( Panel *parent, const char *panelName, const char *text,
	const char *normalImage, const char *armedImage, const char *clickedImage, const char *disabledImage )
	: Button( parent, panelName, text )
{
	for ( int i = 0; i < IMAGE_MAX; ++i )
	{
		bimage_t &bimage = m_ImageID[i];
		bimage.imageID = surface()->CreateNewTextureID( false );
		const char *filename = "";
		switch ( i )
		{
		case IMAGE_NORMAL:
			if ( normalImage ) filename = normalImage;
			break;
		case IMAGE_ARMED:
			if ( armedImage ) filename = armedImage;
			break;
		case IMAGE_CLICKED:
			if ( clickedImage ) filename = clickedImage;
			break;
		case IMAGE_DISABLED:
			if ( disabledImage ) filename = disabledImage;
			else if ( normalImage ) filename = normalImage;
			break;
		}

		surface()->DrawSetTextureFile( bimage.imageID, filename, 1, false );
		surface()->DrawGetTextureSize( bimage.imageID, bimage.width, bimage.height );
	}
	m_shouldFlash = false;
	m_isFlashColor = false;
	m_transitionsLeft = 0;
	m_totalTransitions = 0;
}

void CBitmapButton::PaintBackground()
{
	int imageNum = 0;
	if ( IsEnabled() )
	{
		imageNum = 2;
		if ( !IsDepressed() )
		{
			imageNum = IsArmed();
			if ( m_shouldFlash && (unsigned int)imageNum < m_isFlashColor ) imageNum = 1;
		}
	}
	else
	{
		imageNum = 3;
	}
	int w, h;
	GetSize( w, h );
	surface()->DrawSetColor( 255, 255, 255, 255 );
	surface()->DrawSetTexture( m_ImageID[imageNum].imageID );
	surface()->DrawTexturedRect( 0, 0, w, h );
}

void CBitmapButton::ApplySchemeSettings( IScheme *pScheme )
{
	Button::ApplySchemeSettings( pScheme );
	SetBorder( NULL );
	SetDefaultBorder( NULL );
	SetDepressedBorder( NULL );
	SetKeyFocusBorder( NULL );
	m_interval = atof( pScheme->GetResourceString( "JumpButtonFlashPeriod" ) );
	m_totalTransitions = atoi( pScheme->GetResourceString( "JumpButtonNumFlashes" ) );
}

void CBitmapButton::OnThink()
{
	if ( m_shouldFlash )
	{
		if ( m_transitionsLeft < 0 && m_totalTransitions ) m_transitionsLeft = m_totalTransitions;
		float now = system()->GetCurrentTime();
		if ( now >= m_lastTransition + m_interval && m_transitionsLeft > 0 )
		{
			m_isFlashColor = !m_isFlashColor;
			m_lastTransition = now;
			--m_transitionsLeft;
			return;
		}
		if ( m_transitionsLeft <= 0 ) m_isFlashColor = false;
	}
}

void CBitmapButton::Flash()
{
	m_shouldFlash = true;
	m_transitionsLeft = -1;
}
