#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"

void CHintMessageQueue::Reset()
{
	m_iCount = 0;
	m_iCurrentMessage = 0;
	m_iLastMessage = 1;
	m_tmMessageEnd = 0;
	memset( m_aszMessage, 0, sizeof(m_aszMessage) );
}

void CHintMessageQueue::Update( CBaseEntity &client )
{
	if ( !( gpGlobals->time > m_tmMessageEnd ) )
		return;

	if ( !IsEmpty() )
	{
		m_aszMessage[m_iCurrentMessage] = NULL;
		--m_iCount;
		m_iCurrentMessage = ( m_iCurrentMessage + 1 ) % 8;
		m_tmMessageEnd = gpGlobals->time + 6;

		if ( m_aszMessage[m_iCurrentMessage] )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgHudText, NULL, client.edict() );
				if ( strlen( m_aszMessage[m_iCurrentMessage] ) <= 499 )
					WRITE_STRING( m_aszMessage[m_iCurrentMessage] );
				else
				{
					char tmp[500];
					strncpy( tmp, m_aszMessage[m_iCurrentMessage], 499 );
					tmp[499] = 0;
					WRITE_STRING( tmp );
				}
				WRITE_BYTE( 1 );
			MESSAGE_END();
		}
	}
}

bool CHintMessageQueue::AddMessage( const char *message )
{
	if ( m_iCount >= 8 )
		return false;

	m_aszMessage[m_iLastMessage] = message;
	m_iLastMessage = ( m_iLastMessage + 1 ) % 8;
	++m_iCount;
	return true;
}
