#ifndef IVIEWPORTMSGS_H
#define IVIEWPORTMSGS_H

class IViewPortMsgs
{
public:
	virtual int MsgFunc_ValClass(const char *, int, void *) = 0;
	virtual int MsgFunc_TeamNames(const char *, int, void *) = 0;
	virtual int MsgFunc_Feign(const char *, int, void *) = 0;
	virtual int MsgFunc_Detpack(const char *, int, void *) = 0;
	virtual int MsgFunc_VGUIMenu(const char *, int, void *) = 0;
	virtual int MsgFunc_TutorText(const char *, int, void *) = 0;
	virtual int MsgFunc_TutorLine(const char *, int, void *) = 0;
	virtual int MsgFunc_TutorState(const char *, int, void *) = 0;
	virtual int MsgFunc_TutorClose(const char *, int, void *) = 0;
	virtual int MsgFunc_MOTD(const char *, int, void *) = 0;
	virtual int MsgFunc_BuildSt(const char *, int, void *) = 0;
	virtual int MsgFunc_RandomPC(const char *, int, void *) = 0;
	virtual int MsgFunc_ServerName(const char *, int, void *) = 0;
	virtual int MsgFunc_ScoreInfo(const char *, int, void *) = 0;
	virtual int MsgFunc_TeamScore(const char *, int, void *) = 0;
	virtual int MsgFunc_TeamInfo(const char *, int, void *) = 0;
	virtual int MsgFunc_Spectator(const char *, int, void *) = 0;
	virtual int MsgFunc_AllowSpec(const char *, int, void *) = 0;
	virtual int MsgFunc_SpecFade(const char *, int, void *) = 0;
	virtual int MsgFunc_ResetFade(const char *, int, void *) = 0;
};

extern IViewPortMsgs *gViewPortMsgs;

#endif // IVIEWPORTMSGS_H
