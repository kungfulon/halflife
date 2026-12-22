#ifndef HTML_HTMLPROTOBUF_H
#define HTML_HTMLPROTOBUF_H
#ifdef _WIN32
#pragma once
#endif

#include "htmlmessages.h"

class CUtlBuffer;

class CHTMLBaseProtoBufMsg
{
public:
	void SerializeCrossProc( CUtlBuffer *pBuffer ) const;
	bool BDeserializeCrossProc( CUtlBuffer *pBuffer );

protected:
	void *m_pMsg;
	bool m_bIsValid;
};

template <class T> class CHTMLProtoBufMsg : public CHTMLBaseProtoBufMsg
{
public:
	explicit CHTMLProtoBufMsg( EHTMLCommands eCommand )
	{
		m_pMsg = new T;
		m_bIsValid = true;
	}

	explicit CHTMLProtoBufMsg( CUtlBuffer *pBuffer )
	{
		m_pMsg = new T;
		m_bIsValid = BDeserializeCrossProc( pBuffer );
	}

	virtual ~CHTMLProtoBufMsg()
	{
		delete (T *)m_pMsg;
	}

	bool BIsValid() { return m_bIsValid; }
	T &Body() { return *(T *)m_pMsg; }
	const T &BodyConst() const { return *(const T *)m_pMsg; }
};

#endif // HTML_HTMLPROTOBUF_H
