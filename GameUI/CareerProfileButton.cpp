#include "CareerProfileButton.h"
#include "CareerProfileFrame.h"
#include "vgui_controls/TextImage.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"
#include "vgui/IImage.h"
#include <stdio.h>
#include <string.h>

using namespace vgui2;

extern char *UTIL_va( char *format, ... );

CProfileButton::CProfileButton( CCareerProfileFrame *parent, const char *name, const wchar_t *text, bool *medals ) : Button( NULL, name, "" )
{
	SetSize( GetWide(), 30 );
	m_textImage = new TextImage( text );
	const int BufLen = 64;
	char buf[BufLen];
	for ( int i = 0; i < 4; ++i )
	{
		snprintf( buf, BufLen, "gfx/career/medals/Medal.0%d_%s_small", i + 1, medals[i] ? "Active" : "Inactive" );
		m_image[i] = scheme()->GetImage( buf, false );
	}
	m_name[0] = 0;
	m_active = false;
	m_pParent = parent;
}

void CProfileButton::SetProfileName( const char *name )
{
	strncpy( m_name, name, sizeof( m_name ) );
	m_name[sizeof( m_name ) - 1] = 0;
}

void CProfileButton::OnMouseDoublePressed( MouseCode mouseCode )
{
	if ( !IsEnabled() )
		return;
	if ( mouseCode == MOUSE_LEFT && m_pParent )
	{
		m_pParent->OnCommand( UTIL_va( "SelectProfile %s", m_name ) );
		m_pParent->OnCommand( "ResumeProfile" );
	}
	else
	{
		Button::OnMouseDoublePressed( mouseCode );
	}
}

void CProfileButton::ApplySchemeSettings( IScheme *pScheme )
{
	Button::ApplySchemeSettings( pScheme );
	m_preTextPad = 10;
	m_postTextPad = 10;
	m_interImagePad = 2;
	m_postImagePad = 10;
	m_textImage->SetColor( pScheme->GetColor( "ProfileButtonFG", Color( 0, 0, 0, 0 ) ) );
	m_textImage->SetFont( pScheme->GetFontEx( "DefaultShadow", true, IsHDProportional() ) );
	m_textImage->ResizeImageToContent();
	m_bgColor = pScheme->GetColor( "ProfileButtonBG", Color( 0, 0, 0, 0 ) );
	m_activeBgColor = pScheme->GetColor( "ProfileButtonActiveBG", Color( 0, 0, 0, 0 ) );
	SetArmedSound( "sound/UI/buttonrollover.wav" );
	SetDepressedSound( "sound/UI/buttonclick.wav" );
	SetReleasedSound( "sound/UI/buttonclickrelease.wav" );
	m_depressedBorder = pScheme->GetBorder( "CareerButtonDepressedBorder" );
	m_armedBorder = pScheme->GetBorder( "CareerButtonArmedBorder" );
}

IBorder *CProfileButton::GetBorder( bool depressed, bool armed, bool selected, bool keyfocus )
{
	if ( IsEnabled() )
	{
		if ( armed && !depressed )
			return m_armedBorder;
		if ( depressed )
			return m_depressedBorder;
	}
	return NULL;
}

Color CProfileButton::GetBgColor()
{
	if ( m_active ) return m_activeBgColor;
	return m_bgColor;
}

void CProfileButton::Paint()
{
	int buttonWide, buttonTall;
	GetSize( buttonWide, buttonTall );
	int imageWide, imageTall;
	int x = buttonWide - m_postImagePad;
	for ( int i = 3; i >= 0; --i )
	{
		m_image[i]->GetSize( imageWide, imageTall );
		x -= imageWide;
		m_image[i]->SetPos( x, ( buttonTall - imageTall ) / 2 );
		m_image[i]->Paint();
		if ( i )
			x -= m_interImagePad;
	}
	x -= m_postTextPad;
	int textTall, textWide;
	m_textImage->GetSize( textWide, textTall );
	int textSpace = x - m_preTextPad;
	if ( textSpace < textWide )
		m_textImage->SetSize( textSpace, GetTall() );
	m_textImage->SetPos( x - textWide, ( buttonTall - textTall ) / 2 );
	m_textImage->Paint();
}
