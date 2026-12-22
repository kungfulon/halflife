#include "vgui_controls/ImagePanel.h"
#include "vgui_controls/Controls.h"
#include "vgui/IImage.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui/KeyValues.h"
#include <stdio.h>
#include <string.h>

using namespace vgui2;

ImagePanel::ImagePanel( Panel *parent, const char *name )
	: Panel( parent, name )
{
	m_pImage = NULL;
	m_pszImageName = NULL;
	m_pszColorName = NULL;
	m_bScaleImage = false;
	SetImage( NULL );
}

ImagePanel::~ImagePanel()
{
	delete [] m_pszImageName;
	delete [] m_pszColorName;
}

void ImagePanel::OnSizeChanged( int newWide, int newTall )
{
	if ( m_bScaleImage && m_pImage )
	{
		m_pImage->SetSize( newWide, newTall );
	}
	Panel::OnSizeChanged( newWide, newTall );
}

void ImagePanel::SetImage( IImage *image, bool bScale )
{
	m_bScaleImage = bScale;
	SetImage( image );
}

void ImagePanel::SetImage( IImage *image )
{
	m_pImage = image;
	if ( m_pImage )
	{
		int wide, tall;
		if ( m_bScaleImage )
		{
			GetSize( wide, tall );
			m_pImage->SetSize( wide, tall );
		}
		else
		{
			m_pImage->GetSize( wide, tall );
			SetSize( wide, tall );
		}
	}
	Repaint();
}

IImage *ImagePanel::GetImage()
{
	return m_pImage;
}

void ImagePanel::GetImageSize( int &width, int &height )
{
	if ( m_pImage )
	{
		m_pImage->GetSize( width, height );
	}
	else
	{
		width = 0;
		height = 0;
	}
}

void ImagePanel::SetImageSize( int width, int height )
{
	if ( m_pImage )
	{
		m_pImage->SetSize( width, height );
	}
}

void ImagePanel::PaintBackground()
{
	if ( m_FillColor[3] )
	{
		int wide, tall;
		GetSize( wide, tall );
		surface()->DrawSetColor( m_FillColor );
		surface()->DrawFilledRect( 0, 0, wide, tall );
	}
	if ( m_pImage )
	{
		surface()->DrawSetColor( 255, 255, 255, 255 );
		m_pImage->SetPos( 0, 0 );
		m_pImage->Paint();
	}
}

void ImagePanel::GetSettings( KeyValues *outResourceData )
{
	Panel::GetSettings( outResourceData );
	if ( m_pszImageName )
	{
		outResourceData->SetString( "image", m_pszImageName );
	}
	if ( m_pszColorName )
	{
		outResourceData->SetString( "fillcolor", m_pszColorName );
	}
	if ( GetBorder() )
	{
		outResourceData->SetString( "border", GetBorder()->GetName() );
	}
	outResourceData->SetInt( "scaleImage", m_bScaleImage );
}

void ImagePanel::ApplySettings( KeyValues *inResourceData )
{
	delete [] m_pszImageName;
	delete [] m_pszColorName;
	m_pszImageName = NULL;
	m_pszColorName = NULL;
	m_bScaleImage = inResourceData->GetInt( "scaleImage", 0 ) != 0;
	const char *imageName = inResourceData->GetString( "image", "" );
	if ( imageName[0] )
	{
		m_pszImageName = new char[strlen( imageName ) + 1];
		strcpy( m_pszImageName, imageName );
		InvalidateLayout( false, true );
	}
	const char *pszFillColor = inResourceData->GetString( "fillcolor", "" );
	if ( pszFillColor[0] )
	{
		int r = 0, g = 0, b = 0, a = 0;
		m_pszColorName = new char[strlen( pszFillColor ) + 1];
		strcpy( m_pszColorName, pszFillColor );
		if ( sscanf( pszFillColor, "%d %d %d %d", &r, &g, &b, &a ) >= 3 )
		{
			m_FillColor = Color( r, g, b, a );
		}
		else
		{
			IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
			m_FillColor = pScheme->GetColor( pszFillColor, Color( 0, 0, 0, 0 ) );
		}
	}
	const char *pszBorder = inResourceData->GetString( "border", "" );
	if ( pszBorder[0] )
	{
		IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
		SetBorder( pScheme->GetBorder( pszBorder ) );
	}
	Panel::ApplySettings( inResourceData );
}

void ImagePanel::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	if ( m_pszImageName && m_pszImageName[0] )
	{
		SetImage( scheme()->GetImage( m_pszImageName, m_bScaleImage ) );
	}
}

const char *ImagePanel::GetDescription()
{
	static char buf[1024];
	snprintf( buf, sizeof( buf ), "%s, string image, string border, string fillcolor, bool scaleImage", Panel::GetDescription() );
	return buf;
}
