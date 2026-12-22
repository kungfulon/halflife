#ifndef TUTOR_BASE_TUTOR_H
#define TUTOR_BASE_TUTOR_H

#include "GameEvent.h"

class CBaseTutorStateSystem;
enum TutorMessageClass
{
	TUTORMESSAGECLASS_NORMAL = 0,
	TUTORMESSAGECLASS_EXAMINE = 1,
};

enum TutorMessageType
{
	TUTORMESSAGETYPE_DEFAULT = 1,
	TUTORMESSAGETYPE_FRIEND_DEATH = 2,
	TUTORMESSAGETYPE_ENEMY_DEATH = 4,
	TUTORMESSAGETYPE_SCENARIO = 8,
	TUTORMESSAGETYPE_BUY = 16,
	TUTORMESSAGETYPE_CAREER = 32,
	TUTORMESSAGETYPE_HINT = 64,
	TUTORMESSAGETYPE_INGAME_HINT = 128,
	TUTORMESSAGETYPE_END_GAME = 256,
	TUTORMESSAGETYPE_LAST = 257,
	TUTORMESSAGETYPE_ALL = 511,
};

enum TutorMessageInterruptFlag
{
	TUTORMESSAGEINTERRUPTFLAG_DEFAULT = 0,
	TUTORMESSAGEINTERRUPTFLAG_NOW_DAMMIT = 1,
};

enum TutorMessageKeepOldType
{
	TUTORMESSAGEKEEPOLDTYPE_DONT_KEEP_OLD = 0,
	TUTORMESSAGEKEEPOLDTYPE_KEEP_OLD = 1,
	TUTORMESSAGEKEEPOLDTYPE_UPDATE_CONTENT = 2,
};

struct TutorMessage
{
	char *m_text;
	unsigned char m_priority;
	unsigned char m_duration;
	TutorMessageKeepOldType m_keepOld;
	TutorMessageClass m_class;
	unsigned char m_decay;
	TutorMessageType m_type;
	int m_lifetime;
	TutorMessageInterruptFlag m_interruptFlag;
	int m_duplicateID;
	float m_examineStartTime;
	int m_timesShown;
	float m_minDisplayTimeOverride;
	float m_minRepeatInterval;
	float m_lastCloseTime;
};

struct TutorMessageEventParam
{
	char *m_data;
	TutorMessageEventParam *m_next;
};

class TutorMessageEvent
{
protected:
	int m_messageID;
	int m_duplicateID;
	float m_activationTime;
	float m_lifetime;
	int m_priority;
	int m_numParameters;
	TutorMessageEventParam *m_paramList;
	TutorMessageEvent *m_next;

public:
	TutorMessageEvent(int, int, float, float, int);
	virtual ~TutorMessageEvent( void );
	bool IsActive(float);
	int GetPriority( void );
	float GetTimeActive(float);
	void SetActivationTime(float);
	int GetID( void );
	int GetDuplicateID( void );
	void AddParameter(char *);
	char *GetNextParameter(char *, int);
	int GetNumParameters( void );
	void SetNext(TutorMessageEvent *);
	TutorMessageEvent *GetNext( void );
};

class CBaseTutor
{
protected:
	CBaseTutorStateSystem *m_stateSystem;
	TutorMessageEvent *m_eventList;
	float m_deadAirStartTime;
	float m_roundStartTime;

public:
	CBaseTutor( void );
	virtual ~CBaseTutor( void );
	void StartFrame(float);
	virtual void TutorThink(float) = 0;
	void OnEvent(GameEventType, CBaseEntity *, CBaseEntity *);
	void ShotFired(Vector, Vector);
	virtual void PurgeMessages( void ) = 0;

protected:
	void DisplayMessageToPlayer(CBasePlayer *, int, const char *, TutorMessageEvent *);
	void DrawLineToEntity(CBasePlayer *, int, int);
	void DisplayNewStateDescriptionToPlayer( void );
	void CloseCurrentWindow( void );
	virtual void CallEventHandler(GameEventType, CBaseEntity *, CBaseEntity *) = 0;
	void CheckForStateTransition(GameEventType, CBaseEntity *, CBaseEntity *);
	virtual void ShowTutorMessage(TutorMessageEvent *) = 0;
	void CalculatePathForObjective(CBaseEntity *);
	virtual bool IsEntityInViewOfPlayer(CBaseEntity *, CBasePlayer *);
	virtual bool IsBombsiteInViewOfPlayer(CBaseEntity *, CBasePlayer *);
	virtual bool IsEntityInBombsite(CBaseEntity *, CBaseEntity *);
	virtual bool IsPlayerLookingAtPosition(Vector *, CBasePlayer *);
	virtual bool IsPlayerLookingAtEntity(CBaseEntity *, CBasePlayer *);
	virtual void HandleShotFired(Vector, Vector) = 0;
	virtual TutorMessage *GetTutorMessageDefinition(int) = 0;
	bool DoMessagesHaveSameID(int, int);
};

#endif // TUTOR_BASE_TUTOR_H
