#include "ImageButton.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/TextImage.h"
#include "vgui/ISurface.h"
#include <string.h>

using namespace vgui2;

CImageButton::CImageButton( Panel *parent, const char *panelName, const char *text )
	: Button( parent, panelName, text )
{
	m_szTexture[0] = 0;
	m_bUploaded = false;
	m_nTextureId = -1;
	m_padFill = 1;
	m_padImage = 1;
}

Color CImageButton::GetImageColor()
{
	return GetBgColor();
}

void CImageButton::ForceUpload()
{
	if ( m_szTexture[0] )
	{
		m_bUploaded = true;
		m_nTextureId = surface()->CreateNewTextureID( false );
		surface()->DrawSetTextureFile( m_nTextureId, m_szTexture, 0, true );
	}
}

void CImageButton::ForceReload()
{
	if ( m_bUploaded ) surface()->DrawSetTextureFile( m_nTextureId, m_szTexture, 0, true );
}

void CImageButton::SetTexture( const char *filename )
{
	strcpy( m_szTexture, filename );
	if ( m_bUploaded ) ForceReload();
	else ForceUpload();
}

void CImageButton::PaintBackground()
{
	int w, h;
	GetSize( w, h );
	Color col = GetBgColor();
	surface()->DrawSetColor( col );
	surface()->DrawFilledRect( m_padFill, m_padFill, w - m_padFill, h - m_padFill );
	if ( m_szTexture[0] )
	{
		if ( !m_bUploaded ) ForceUpload();
		col = GetImageColor();
		surface()->DrawSetColor( col );
		surface()->DrawSetTexture( m_nTextureId );
		surface()->DrawTexturedRect( m_padImage, m_padImage, w - m_padImage, h - m_padImage );
		TextImage *textImage = GetTextImage();
		int x, y;
		textImage->GetPos( x, y );
		textImage->SetPos( x + 1, y + 1 );
		textImage->SetColor( Color( 0, 0, 0, 192 ) );
		textImage->Paint();
		textImage->SetPos( x, y );
	}
}

void CImageButton::SetImagePadding( int pad )
{
	m_padImage = pad;
	InvalidateLayout( false, false );
}

void CImageButton::SetFillPadding( int pad )
{
	m_padFill = pad;
	InvalidateLayout( false, false );
}
