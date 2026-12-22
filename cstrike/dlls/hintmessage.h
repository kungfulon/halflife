#ifndef HINTMESSAGE_H
#define HINTMESSAGE_H

#include "UtlVector.h"

class CHintMessage
{
	const char *m_hintString;
	bool m_isHint;
	CUtlVector<char*> m_args;
	float m_duration;

public:
	CHintMessage( const char *, bool, CUtlVector<char const*> *, float );
	~CHintMessage( void );
	float GetDuration( void ) const { return m_duration; }
	void Send( CBaseEntity & );
};

class CHintMessageQueue
{
	float m_tmMessageEnd;
	CUtlVector<CHintMessage*> m_messages;

public:
	void Reset( void );
	void Update( CBaseEntity & );
	bool AddMessage( const char *, float, bool, CUtlVector<char const*> * );
	bool IsEmpty( void ) const { return m_messages.Count() == 0; }
};

#endif // HINTMESSAGE_H
