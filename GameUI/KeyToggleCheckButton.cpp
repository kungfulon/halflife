#include "KeyToggleCheckButton.h"
#include "EngineInterface.h"
#include "igameuifuncs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

CKeyToggleCheckButton::CKeyToggleCheckButton( vgui2::Panel *parent, const char *panelName, const char *text, const char *key, const char *cmdname )
	: vgui2::CheckButton( parent, panelName, text )
{
	m_pszKeyName = key ? strdup( key ) : NULL;
	m_pszCmdName = cmdname ? strdup( cmdname ) : NULL;
	if ( m_pszKeyName )
	{
		gameuifuncs->IsKeyDown( m_pszKeyName, m_bStartValue );
		if ( IsSelected() != m_bStartValue ) SetSelected( m_bStartValue );
	}
}

CKeyToggleCheckButton::~CKeyToggleCheckButton()
{
	free( m_pszKeyName );
	free( m_pszCmdName );
}

void CKeyToggleCheckButton::Reset()
{
	gameuifuncs->IsKeyDown( m_pszKeyName, m_bStartValue );
	if ( IsSelected() != m_bStartValue ) SetSelected( m_bStartValue );
}

void CKeyToggleCheckButton::ApplyChanges()
{
	if ( !m_pszCmdName || !m_pszCmdName[0] ) return;
	char szCommand[256];
	sprintf( szCommand, "%c%s\n", IsSelected() ? '+' : '-', m_pszCmdName );
	engine->pfnClientCmd( szCommand );
}

bool CKeyToggleCheckButton::HasBeenModified()
{
	return IsSelected() != m_bStartValue;
}

void CKeyToggleCheckButton::Paint()
{
	vgui2::Button::Paint();
	bool isdown;
	if ( m_pszKeyName && gameuifuncs->IsKeyDown( m_pszKeyName, isdown ) && m_bStartValue != isdown )
	{
		SetSelected( isdown );
		m_bStartValue = isdown;
	}
}
