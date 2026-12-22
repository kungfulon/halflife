#include "CvarToggleCheckButton.h"
#include "EngineInterface.h"
#include "vgui/KeyValues.h"
#include <stdlib.h>
#include <string.h>

CCvarToggleCheckButton::CCvarToggleCheckButton( vgui2::Panel *parent, const char *panelName, const char *text, const char *cvarname )
	: vgui2::CheckButton( parent, panelName, text )
{
	m_pszCvarName = cvarname ? strdup( cvarname ) : NULL;
	if ( m_pszCvarName )
	{
		Reset();
	}
	vgui2::Panel::AddActionSignalTarget( this );
}

CCvarToggleCheckButton::~CCvarToggleCheckButton()
{
	free( m_pszCvarName );
}

void CCvarToggleCheckButton::Paint()
{
	if ( m_pszCvarName && m_pszCvarName[0] )
	{
		bool state = engine->pfnGetCvarFloat( m_pszCvarName ) > 0.0f;
		if ( state != m_bStartValue )
		{
			SetSelected( state );
			m_bStartValue = state;
		}
	}
	vgui2::Button::Paint();
}

void CCvarToggleCheckButton::ApplyChanges()
{
	m_bStartValue = IsSelected();
	engine->Cvar_SetValue( m_pszCvarName, m_bStartValue ? 1.0f : 0.0f );
}

void CCvarToggleCheckButton::Reset()
{
	m_bStartValue = engine->pfnGetCvarFloat( m_pszCvarName ) > 0.0f;
	SetSelected( m_bStartValue );
}

bool CCvarToggleCheckButton::HasBeenModified()
{
	return IsSelected() != m_bStartValue;
}

void CCvarToggleCheckButton::SetSelected( bool state )
{
	vgui2::CheckButton::SetSelected( state );
}

void CCvarToggleCheckButton::OnButtonChecked()
{
	if ( HasBeenModified() ) PostActionSignal( new KeyValues( "ControlModified" ) );
}
