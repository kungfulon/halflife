#define GAMEUI_CVARNEGATECHECKBUTTON_DEFER_MESSAGE_MAP
#include "CvarNegateCheckButton.h"
#include "EngineInterface.h"
#include "vgui/KeyValues.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

__attribute__((no_reorder)) CCvarNegateCheckButton::~CCvarNegateCheckButton()
{
	free( m_pszCvarName );
}

__attribute__((no_reorder)) void CCvarNegateCheckButton::OnButtonChecked()
{
	if ( HasBeenModified() ) PostActionSignal( new KeyValues( "ControlModified" ) );
}

#include "CvarNegateCheckButtonMessageMapInline.h"
#undef GAMEUI_CVARNEGATECHECKBUTTON_DEFER_MESSAGE_MAP

__attribute__((no_reorder)) bool CCvarNegateCheckButton::HasBeenModified()
{
	return IsSelected() != m_bStartState;
}

__attribute__((no_reorder)) void CCvarNegateCheckButton::ApplyChanges()
{
	if ( !m_pszCvarName || !m_pszCvarName[0] ) return;
	float value = engine->pfnGetCvarFloat( m_pszCvarName );
	value = fabs( value );
	if ( value < 0.00001 ) value = 0.022f;
	value = -value;
	m_bStartState = IsSelected();
	engine->Cvar_SetValue( m_pszCvarName, m_bStartState ? value : -value );
}

__attribute__((no_reorder)) void CCvarNegateCheckButton::SetSelected( bool state )
{
	vgui2::CheckButton::SetSelected( state );
}

__attribute__((no_reorder)) CCvarNegateCheckButton::CCvarNegateCheckButton( vgui2::Panel *parent, const char *panelName, const char *text, const char *cvarname )
	: vgui2::CheckButton( parent, panelName, text )
{
	m_pszCvarName = cvarname ? strdup( cvarname ) : NULL;
	Reset();
	vgui2::Panel::AddActionSignalTarget( this );
}

__attribute__((no_reorder)) void CCvarNegateCheckButton::Paint()
{
	float value;
	if ( !m_pszCvarName )
	{
		vgui2::Button::Paint();
		return;
	}
	value = engine->pfnGetCvarFloat( m_pszCvarName );
	if ( value < 0.0f )
	{
		if ( !m_bStartState )
		{
			SetSelected( true );
			m_bStartState = true;
		}
	}
	else if ( m_bStartState )
	{
		SetSelected( false );
		m_bStartState = false;
	}
	vgui2::Button::Paint();
}

__attribute__((no_reorder)) void CCvarNegateCheckButton::Reset()
{
	float value = engine->pfnGetCvarFloat( m_pszCvarName );
	m_bStartState = value < 0.0f;
	SetSelected( m_bStartState );
}

