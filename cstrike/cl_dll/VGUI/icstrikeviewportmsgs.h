#ifndef ICSTRIKEVIEWPORTMSGS_H
#define ICSTRIKEVIEWPORTMSGS_H

class ICSViewPortMsgs
{
public:
	virtual int MsgFunc_ForceCam(const char *, int, void *) = 0;
	virtual int MsgFunc_ScoreInfo(const char *, int, void *) = 0;
	virtual int MsgFunc_Location(const char *, int, void *) = 0;
};

extern ICSViewPortMsgs *gCSViewPortMsgs;

#endif // ICSTRIKEVIEWPORTMSGS_H
