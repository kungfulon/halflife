#ifndef CAREER_TASKS_H
#define CAREER_TASKS_H

#include "GameEvent.h"
#undef min
#undef max
#include <list>
#include "minmax.h"

class CCareerTask
{
protected:
	bool m_isComplete;
	const char *m_name;
	int m_id;
	GameEventType m_event;
	int m_eventsNeeded;
	int m_eventsSeen;
	bool m_mustLive;
	bool m_crossRounds;
	bool m_diedThisRound;
	int m_weaponId;
	int m_weaponClassId;
	bool m_rescuer;
	bool m_defuser;
	bool m_vip;

public:
	CCareerTask(const char *, GameEventType, const char *, int, bool, bool, int, bool);
	static CCareerTask *NewTask(const char *, GameEventType, const char *, int, bool, bool, int, bool);
	virtual void OnEvent(GameEventType, CBasePlayer *, CBasePlayer *);
	void OnWeaponKill(int, int, bool, bool, CBasePlayer *, CBasePlayer *);
	void OnWeaponInjury(int, int, bool, CBasePlayer *);
	bool IsComplete( void ) { return m_isComplete; }
	const char *GetTaskName( void ) { return m_name; }
	int GetWeaponId( void ) { return m_weaponId; }
	int GetWeaponClassId( void ) { return m_weaponClassId; }
	virtual void Reset( void );
	// Inferred from the four player-side task scans. No eligibility
	// restriction survives in this build.
	bool IsValidFor( CBasePlayer *pPlayer ) const { return true; }

protected:
	void SendPartialNotification( void );
	virtual bool IsTaskCompletableThisRound( void ) const { return true; }
};

class CPreventDefuseTask : public CCareerTask
{
protected:
	bool m_bombPlantedThisRound;
	bool m_defuseStartedThisRound;

public:
	CPreventDefuseTask(const char *, GameEventType, const char *, int, bool, bool, int, bool);
	static CCareerTask *NewTask(const char *, GameEventType, const char *, int, bool, bool, int, bool);
	virtual void OnEvent(GameEventType, CBasePlayer *, CBasePlayer *);
	virtual void Reset( void );

protected:
	virtual bool IsTaskCompletableThisRound( void ) const { return m_bombPlantedThisRound && !m_defuseStartedThisRound; }
};


typedef std::list<CCareerTask *> CareerTaskList;
typedef CareerTaskList::iterator CareerTaskListIt;

class CCareerTaskManager
{
	CareerTaskList m_tasks;
	int m_nextId;
	float m_roundStartTime;
	int m_taskTime;
	int m_finishedTaskTime;
	int m_finishedTaskRound;
	GameEventType m_roundEndMessage;
	bool m_shouldLatchRoundEndMessage;

public:
	static void Create( void );
	CCareerTaskManager( void );
	void Reset(bool);
	void AddTask(const char *, const char *, int, bool, bool, bool);
	void HandleEvent( GameEventType, CBasePlayer * = NULL, CBasePlayer * = NULL );
	void HandleEnemyKill(bool, const char *, bool, bool, CBasePlayer *, CBasePlayer *);
	void HandleWeaponKill(int, int, bool, bool, CBasePlayer *, CBasePlayer *);
	void HandleDeath(int, CBasePlayer *);
	void HandleWeaponInjury(int, int, bool, CBasePlayer *);
	void HandleEnemyInjury(const char *, bool, CBasePlayer *);
	bool AreAllTasksComplete( void );
	int GetNumRemainingTasks( void );
	float GetRoundElapsedTime( void );
	int GetTaskTime( void ) { return m_taskTime; }
	void SetFinishedTaskTime(int);
	int GetFinishedTaskTime( void ) { return m_finishedTaskTime; }
	int GetFinishedTaskRound( void ) { return m_finishedTaskRound; }
	CareerTaskList *GetTasks( void ) { return &m_tasks; }
	void LatchRoundEndMessage( void );
	void UnlatchRoundEndMessage( void );
};


extern CCareerTaskManager *TheCareerTasks;

#endif // CAREER_TASKS_H
