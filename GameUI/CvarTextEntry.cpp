#include "CvarTextEntry.h"
#include "EngineInterface.h"
#include "vgui/KeyValues.h"
#include <stdlib.h>
#include <string.h>
#include "../common/stricmp.h"
#include <stdio.h>

using namespace vgui2;

CCvarTextEntry::CCvarTextEntry( Panel *parent, const char *panelName, const char *cvarname )
	: TextEntry( parent, panelName )
{
	m_pszCvarName = cvarname ? strdup( cvarname ) : NULL;
	m_pszStartValue[0] = 0;
	if ( m_pszCvarName ) Reset();
	Panel::AddActionSignalTarget( this );
}

CCvarTextEntry::~CCvarTextEntry()
{
	if ( m_pszCvarName ) free( m_pszCvarName );
}

void CCvarTextEntry::OnTextChanged()
{
	if ( m_pszCvarName )
	{
		if ( HasBeenModified() ) PostActionSignal( new KeyValues( "ControlModified" ) );
	}
}

void CCvarTextEntry::ApplyChanges( bool immediate )
{
	if ( m_pszCvarName )
	{
		char szText[64];
		GetText( szText, sizeof( szText ) );
		if ( szText[0] )
		{
			if ( immediate ) engine->Cvar_Set( m_pszCvarName, szText );
			else
			{
				char szCommand[256];
				sprintf( szCommand, "%s \"%s\"\n", m_pszCvarName, szText );
				engine->pfnClientCmd( szCommand );
			}
			strncpy( m_pszStartValue, szText, sizeof( m_pszStartValue ) );
			m_pszStartValue[63] = 0;
		}
	}
}

void CCvarTextEntry::Reset()
{
	const char *value = engine->pfnGetCvarString( m_pszCvarName );
	if ( value && value[0] )
	{
		SetText( value );
		strncpy( m_pszStartValue, value, sizeof( m_pszStartValue ) );
		m_pszStartValue[63] = 0;
	}
}

bool CCvarTextEntry::HasBeenModified()
{
	char szText[64];
	GetText( szText, sizeof( szText ) );
	return stricmp( szText, m_pszStartValue ) != 0;
}

void CCvarTextEntry::ApplySchemeSettings( IScheme *pScheme )
{
	TextEntry::ApplySchemeSettings( pScheme );
	if ( GetMaximumCharCount() < 0 || GetMaximumCharCount() > 64 ) SetMaximumCharCount( 63 );
}
