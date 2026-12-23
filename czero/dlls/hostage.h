#ifndef HOSTAGE_H
#define HOSTAGE_H
#pragma once

class CLocalNav;

enum state
{
	FOLLOW = 0,
	STAND = 1,
	DUCK = 2,
	SCARED = 3,
	IDLE = 4,
	FOLLOWPATH = 5,
};

class CHostage : public CBaseMonster
{
public:
	CHostage() : m_rescueTarget( 0 ) {}
	virtual void Spawn();
	virtual void Precache();
	void EXPORT IdleThink();
	void EXPORT Remove();
	void RePosition();
	void SetActivity(int);
	virtual int ObjectCaps();
	virtual void Restart();
	virtual void KeyValue(KeyValueData *);
	virtual Schedule_t *GetSchedule();
	void EXPORT FollowUse(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	virtual int TakeDamage(entvars_t *, entvars_t *, float, int);
	virtual void Touch(CBaseEntity *);
	virtual int Classify() { return CLASS_HUMAN_PASSIVE; }
	int GetActivity() { return m_Activity; }
	virtual int BloodColor() { return BLOOD_COLOR_RED; }
	float GetModifiedDamage(float, int);
	void SetFlinchActivity();
	void SetDeathActivity();
	void PlayPainSound();
	void DoFollow();
	BOOL IsOnLadder();
	void PointAt(Vector &);
	void MoveToward(Vector &);
	void NavReady();
	void Wiggle();
	void PreThink();
	virtual void SetYawSpeed();
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	static TYPEDESCRIPTION m_SaveData[];
	int m_Activity;
	BOOL m_bTouched;
	BOOL m_bRescueMe;
	BOOL m_rescued;
	float m_flFlinchTime;
	float m_flNextChange;
	float m_flMarkPosition;
	int m_iModel;
	int m_iSkin;
	float m_flNextRadarTime;
	state m_State;
	Vector m_vStart;
	Vector m_vStartAngles;
	Vector m_vPathToFollow[20];
	CBasePlayer *m_target;
	float m_flNextPainTime;
	CLocalNav *m_LocalNav;
	int nTargetNode;
	Vector vecNodes[100];
	EHANDLE m_hStoppedTargetEnt;
	float m_flNextFullThink;
	float m_flPathCheckInterval;
	float m_flLastPathCheck;
	int m_nPathNodes;
	BOOL m_fHasPath;
	float m_flPathAcquired;
	string_t m_rescueTarget;
	string_t m_rescueAnim;
	BOOL m_noAutoRemove;
	float m_voicePitch;
	Vector m_vOldPos;
	int m_iHostageIndex;
};

#endif // HOSTAGE_H
