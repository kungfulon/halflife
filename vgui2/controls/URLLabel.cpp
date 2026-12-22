#include "vgui_controls/URLLabel.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"
#include "vgui/Cursor.h"
#include "vgui/ISystem.h"
#include "vgui/ILocalize.h"
#include "vgui/KeyValues.h"
#include <stdio.h>
#include <string.h>

using namespace vgui2;

URLLabel::URLLabel( Panel *parent, const char *panelName, const char *text, const char *pszURL )
	: Label( parent, panelName, text )
{
	m_pszURL = NULL;
	m_bUnderline = false;
	m_iURLSize = 0;
	if ( pszURL && pszURL[0] ) SetURL( pszURL );
}

URLLabel::URLLabel( Panel *parent, const char *panelName, const wchar_t *wszText, const char *pszURL )
	: Label( parent, panelName, wszText )
{
	m_pszURL = NULL;
	m_bUnderline = false;
	m_iURLSize = 0;
	if ( pszURL && pszURL[0] ) SetURL( pszURL );
}

URLLabel::~URLLabel()
{
	delete [] m_pszURL;
}

void URLLabel::SetURL( const char *pszURL )
{
	int iNewURLSize = strlen( pszURL );
	if ( iNewURLSize > m_iURLSize || !m_pszURL )
	{
		delete [] m_pszURL;
		m_pszURL = new char[iNewURLSize + 1];
	}
	strcpy( m_pszURL, pszURL );
	m_iURLSize = iNewURLSize;
}

void URLLabel::OnMousePressed( MouseCode code )
{
	if ( code == MOUSE_LEFT && m_pszURL ) system()->ShellExecute( "open", m_pszURL );
}

void URLLabel::ApplySettings( KeyValues *inResourceData )
{
	Label::ApplySettings( inResourceData );
	const char *pszURL = inResourceData->GetString( "URLText", NULL );
	if ( pszURL )
	{
		if ( pszURL[0] == '#' )
		{
			const wchar_t *ws = localize()->Find( pszURL + 1 );
			if ( ws )
			{
				char localizedUrl[512];
				localize()->ConvertUnicodeToANSI( ws, localizedUrl, sizeof( localizedUrl ) );
				SetURL( localizedUrl );
			}
		}
		else
		{
			SetURL( pszURL );
		}
	}
}

void URLLabel::GetSettings( KeyValues *outResourceData )
{
	Label::GetSettings( outResourceData );
	if ( m_pszURL ) outResourceData->SetString( "URLText", m_pszURL );
}

const char *URLLabel::GetDescription()
{
	static char buf[1024];
	snprintf( buf, sizeof( buf ), "%s, string URLText", Label::GetDescription() );
	return buf;
}

void URLLabel::ApplySchemeSettings( IScheme *pScheme )
{
	SetFont( pScheme->GetFontEx( "DefaultUnderline", IsProportional(), IsHDProportional() ) );
	Label::ApplySchemeSettings( pScheme );
	SetCursor( dc_hand );
}
