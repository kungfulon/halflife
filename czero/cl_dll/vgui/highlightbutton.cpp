#include "highlightbutton.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"

using namespace vgui2;

CHighlightButton::CHighlightButton( Panel *parent, const char *panelName, const char *text ) :
	Button( parent, panelName, text )
{
	m_armedBorder = NULL;
}

CHighlightButton::~CHighlightButton()
{
}

void CHighlightButton::ApplySchemeSettings( IScheme *pScheme )
{
	Button::ApplySchemeSettings( pScheme );
	SetDefaultBorder( pScheme->GetBorder( "HighlightButtonBorder" ) );
	SetDepressedBorder( pScheme->GetBorder( "HighlightButtonDepressedBorder" ) );
	m_armedBorder = pScheme->GetBorder( "HighlightButtonArmedBorder" );
	SetFgColor( GetSchemeColor( "WorldMap/ResumeTextColor", pScheme ) );
	SetDisabledFgColor1( GetSchemeColor( "WorldMap/ResumeDisabledFgColor1", pScheme ) );
	SetDisabledFgColor2( GetSchemeColor( "WorldMap/ResumeDisabledFgColor2", pScheme ) );
	SetDefaultColor( GetSchemeColor( "WorldMap/ResumeTextColor", pScheme ), GetSchemeColor( "WorldMap/ResumeDefaultBgColor", pScheme ) );
	SetArmedColor( GetSchemeColor( "WorldMap/ResumeTextColor", pScheme ), GetSchemeColor( "WorldMap/ResumeArmedBgColor", pScheme ) );
	SetDepressedColor( GetSchemeColor( "WorldMap/ResumeTextColor", pScheme ), GetSchemeColor( "WorldMap/ResumeDepressedBgColor", pScheme ) );
}

void CHighlightButton::SetArmedBorder( IBorder *border )
{
	m_armedBorder = border;
	InvalidateLayout( false, false );
}

IBorder *CHighlightButton::GetBorder( bool depressed, bool armed, bool selected, bool keyfocus )
{
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	SetKeyFocusBorder( pScheme->GetBorder( "WorldMapMissionButtonKeyFocusBorder" ) );

	if ( !depressed && armed && IsEnabled() )
		return m_armedBorder;
	return Button::GetBorder( depressed, armed, selected, keyfocus );
}
