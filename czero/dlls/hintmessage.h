#ifndef HINTMESSAGE_H
#define HINTMESSAGE_H

class CHintMessageQueue
{
public:
	void Reset();
	void Update(CBaseEntity &);
	bool AddMessage(const char *);
	bool IsEmpty() { return m_iCount == 0; }

	int m_iCount;
	int m_iCurrentMessage;
	int m_iLastMessage;
	float m_tmMessageEnd;
	const char *m_aszMessage[8];
};

#endif
