#include "BackgroundMenuButton.h"

using namespace vgui2;

CBackgroundMenuButton::CBackgroundMenuButton( Panel *parent, const char *name )
	: Button( parent, name, "" )
{
	m_pImage = NULL;
	m_pMouseOverImage = NULL;
}

CBackgroundMenuButton::~CBackgroundMenuButton()
{
}

void CBackgroundMenuButton::OnCommand( const char *command )
{
	Panel::OnCommand( command );
}

void CBackgroundMenuButton::ApplySchemeSettings( IScheme *pScheme )
{
	Button::ApplySchemeSettings( pScheme );
	SetFgColor( Color( 255, 255, 255, 255 ) );
	SetBgColor( Color( 0, 0, 0, 0 ) );
	SetDefaultColor( Color( 255, 255, 255, 255 ), Color( 0, 0, 0, 0 ) );
	SetArmedColor( Color( 255, 255, 0, 255 ), Color( 0, 0, 0, 0 ) );
	SetDepressedColor( Color( 255, 255, 0, 255 ), Color( 0, 0, 0, 0 ) );
	SetContentAlignment( Label::a_west );
	SetBorder( NULL );
	SetDefaultBorder( NULL );
	SetDepressedBorder( NULL );
	SetKeyFocusBorder( NULL );
	SetTextInset( 0, 0 );
	SetArmedSound( "sound/UI/buttonrollover.wav" );
	SetDepressedSound( "sound/UI/buttonclick.wav" );
	SetReleasedSound( "sound/UI/buttonclickrelease.wav" );
}
