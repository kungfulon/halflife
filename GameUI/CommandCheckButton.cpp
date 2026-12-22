#include "CommandCheckButton.h"
#include "EngineInterface.h"
#include <stdlib.h>
#include <string.h>

CCommandCheckButton::CCommandCheckButton( vgui2::Panel *parent, const char *panelName, const char *text, const char *downcmd, const char *upcmd )
	: vgui2::CheckButton( parent, panelName, text )
{
	m_pszDown = downcmd ? strdup( downcmd ) : NULL;
	m_pszUp = upcmd ? strdup( upcmd ) : NULL;
}

CCommandCheckButton::~CCommandCheckButton()
{
	free( m_pszDown );
	free( m_pszUp );
}

void CCommandCheckButton::SetSelected( bool state )
{
	vgui2::CheckButton::SetSelected( state );
	char *command;
	if ( ( IsSelected() && ( command = m_pszDown ) != NULL ) ||
		( !IsSelected() && ( command = m_pszUp ) != NULL ) )
	{
		engine->pfnClientCmd( command );
		engine->pfnClientCmd( "\n" );
	}
}
