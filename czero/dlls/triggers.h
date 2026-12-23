#ifndef TRIGGERS_H
#define TRIGGERS_H
#pragma once

#define	SF_TRIGGER_PUSH_START_OFF	2//spawnflag that makes trigger_push spawn turned OFF
#define SF_TRIGGER_HURT_TARGETONCE	1// Only fire hurt target once
#define	SF_TRIGGER_HURT_START_OFF	2//spawnflag that makes trigger_push spawn turned OFF
#define	SF_TRIGGER_HURT_NO_CLIENTS	8//spawnflag that makes trigger_push spawn turned OFF
#define SF_TRIGGER_HURT_CLIENTONLYFIRE	16// trigger hurt will only fire its target if it is hurting a client
#define SF_TRIGGER_HURT_CLIENTONLYTOUCH 32// only clients may touch this trigger.
#define SF_AUTO_FIREONCE		0x0001
#define SF_RELAY_FIREONCE		0x0001
#define SF_MULTIMAN_CLONE		0x80000000
#define SF_MULTIMAN_THREAD		0x00000001
#define SF_RENDER_MASKFX	(1<<0)
#define SF_RENDER_MASKAMT	(1<<1)
#define SF_RENDER_MASKMODE	(1<<2)
#define SF_RENDER_MASKCOLOR	(1<<3)
#define SF_CHANGELEVEL_USEONLY		0x0002
#define SF_ENDSECTION_USEONLY		0x0001
#define SF_CAMERA_PLAYER_POSITION	1
#define SF_CAMERA_PLAYER_TARGET		2
#define SF_CAMERA_PLAYER_TAKECONTROL 4

class CBaseTrigger : public CBaseToggle
{
public:
	CBaseTrigger();
	void EXPORT TeleportTouch(CBaseEntity *);
	virtual void KeyValue(KeyValueData *);
	void EXPORT MultiTouch(CBaseEntity *);
	void EXPORT HurtTouch(CBaseEntity *);
	void CDAudioTouch(CBaseEntity *);
	void ActivateMultiTrigger(CBaseEntity *);
	void EXPORT MultiWaitOver();
	void EXPORT CounterUse(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	void EXPORT ToggleUse(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	void InitTrigger();
	virtual int ObjectCaps() { return CBaseToggle::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	BOOL CheckConditions(CBaseEntity *);
	BOOL IsViewObjectVisible(CBaseEntity *);
	CBaseEntity *GetQueryTarget(CBaseEntity *);
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	static TYPEDESCRIPTION m_SaveData[];
	int m_cTargets;
	int m_iKey[32];
	int m_iValue[32];
	int m_iQueryTarget;
	int m_iViewTargetName;
	float m_fViewConeDegrees;
};

class CFrictionModifier : public CBaseEntity
{
public:
	virtual void Spawn();
	virtual void KeyValue(KeyValueData *);
	void EXPORT ChangeFriction(CBaseEntity *);
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
	virtual int ObjectCaps() { return CBaseEntity::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	static TYPEDESCRIPTION m_SaveData[];
	float m_frictionFraction;
};

class CAutoTrigger : public CBaseDelay
{
public:
	virtual void KeyValue(KeyValueData *);
	virtual void Spawn();
	virtual void Precache();
	virtual void Think();
	virtual int ObjectCaps() { return CBaseDelay::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	static TYPEDESCRIPTION m_SaveData[];
	int m_globalstate;
	USE_TYPE triggerType;
};

class CTriggerRelay : public CBaseDelay
{
public:
	virtual void KeyValue(KeyValueData *);
	virtual void Spawn();
	virtual void Use(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	virtual int ObjectCaps() { return CBaseDelay::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	static TYPEDESCRIPTION m_SaveData[];
	USE_TYPE triggerType;
};

class CMultiManager : public CBaseToggle
{
public:
	virtual void KeyValue(KeyValueData *);
	virtual void Spawn();
	void EXPORT ManagerThink();
	void EXPORT ManagerUse(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	virtual BOOL HasTarget(string_t);
	virtual int ObjectCaps() { return CBaseToggle::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
	BOOL IsClone() { return (pev->spawnflags & SF_MULTIMAN_CLONE) ? TRUE : FALSE; }
	BOOL ShouldClone()
	{
		if ( IsClone() )
			return FALSE;

		return (pev->spawnflags & SF_MULTIMAN_THREAD) ? TRUE : FALSE;
	}
	CMultiManager *Clone();

	static TYPEDESCRIPTION m_SaveData[];
	int m_cTargets;
	int m_index;
	float m_startTime;
	int m_iTargetName[16];
	float m_flTargetDelay[16];
};

class CRenderFxManager : public CBaseEntity
{
public:
	virtual void Spawn();
	virtual void Use(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
};

class CTriggerHurt : public CBaseTrigger
{
public:
	virtual void Spawn();
	void EXPORT RadiationThink();
};

class CTriggerKillTarget : public CBaseTrigger
{
public:
	virtual void Spawn();
	void EXPORT KillEmAll(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
};

class CTriggerFreezePlayer : public CBaseTrigger
{
public:
	virtual void Spawn();
	void EXPORT FreezeUse(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
};

class CTriggerZipline : public CBaseTrigger
{
public:
	virtual void KeyValue(KeyValueData *);
	virtual void Spawn();
	void EXPORT ZiplineTouch(CBaseEntity *);
	void EXPORT ZiplineUse(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	void DoZipline(CBaseEntity *, CBasePlayer *);
	CBaseEntity *FindZiplineTarget();
	void TeleportPlayer(CBaseEntity *, CBaseEntity *);
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	static TYPEDESCRIPTION m_SaveData[];
	string_t m_ziplinetarget;
	BOOL m_location;
};

class CTriggerIncognito : public CBaseTrigger
{
public:
	virtual void Spawn();
	void EXPORT IncognitoUse(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
};

class CTriggerMonsterJump : public CBaseTrigger
{
public:
	virtual void Spawn();
	virtual void Touch(CBaseEntity *);
	virtual void Think();
};

class CTriggerCDAudio : public CBaseTrigger
{
public:
	CTriggerCDAudio();
	virtual void Spawn();
	virtual void KeyValue(KeyValueData *);
	virtual void Use(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	void PlayTrack();
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
	virtual void Restart();
	void EXPORT PlayThink();

	BOOL m_isMP3;
	BOOL m_loop;
	int m_action;
	string_t m_trackname;
	BOOL m_restarting;
	static TYPEDESCRIPTION m_SaveData[];
};

class CTargetCDAudio : public CPointEntity
{
public:
	virtual void Spawn();
	virtual void KeyValue(KeyValueData *);
	virtual void Use(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	virtual void Think();
	void Play();
};

class CTriggerMultiple : public CBaseTrigger
{
public:
	virtual void Spawn();
};

class CTriggerOnce : public CTriggerMultiple
{
public:
	virtual void Spawn();
};

class CTriggerCounter : public CBaseTrigger
{
public:
	virtual void Spawn();
};

class CTriggerObjective : public CBaseTrigger
{
public:
	CTriggerObjective()
	{
		objectiveState = 0;
		objectiveText = 0;
		transition = TRUE;
	}
	virtual void Spawn();
	void EXPORT ObjectiveUse(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	virtual void KeyValue(KeyValueData *);
	virtual int ObjectCaps();
	BOOL DisplayObjective(int);
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	static TYPEDESCRIPTION m_SaveData[];
	int objectiveState;
	int objectiveText;
	BOOL transition;
};

class CTriggerVolume : public CPointEntity
{
public:
	virtual void Spawn();
};

class CFireAndDie : public CBaseDelay
{
public:
	virtual void Spawn();
	virtual void Precache();
	virtual void Think();
	virtual int ObjectCaps() { return CBaseDelay::ObjectCaps() | FCAP_FORCE_TRANSITION; }
};

class CChangeLevel : public CBaseTrigger
{
public:
	virtual void Spawn();
	virtual void KeyValue(KeyValueData *);
	void EXPORT UseChangeLevel(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	void TriggerChangeLevel();
	void EXPORT ExecuteChangeLevel();
	void EXPORT TouchChangeLevel(CBaseEntity *);
	void ChangeLevelNow(CBaseEntity *);
	static edict_t *FindLandmark(const char *);
	static int ChangeList(LEVELLIST *, int);
	static int AddTransitionToList(LEVELLIST *, int, const char *, const char *, edict_t *);
	static int InTransitionVolume(CBaseEntity *, char *);
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	static TYPEDESCRIPTION m_SaveData[];
	char m_szMapName[32];
	char m_szLandmarkName[32];
	int m_changeTarget;
	float m_changeTargetDelay;
};

class CLadder : public CBaseTrigger
{
public:
	virtual void KeyValue(KeyValueData *);
	virtual void Spawn();
	virtual void Precache();
};

class CTriggerPush : public CBaseTrigger
{
public:
	virtual void Spawn();
	virtual void KeyValue(KeyValueData *);
	virtual void Touch(CBaseEntity *);
};

class CTriggerTeleport : public CBaseTrigger
{
public:
	virtual void Spawn();
	void EXPORT TeleportUse(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
};

class CTriggerSave : public CBaseTrigger
{
public:
	virtual void Spawn();
	void EXPORT SaveTouch(CBaseEntity *);
	void EXPORT SaveUse(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
};

class CTriggerEndSection : public CBaseTrigger
{
public:
	virtual void Spawn();
	void EXPORT EndSectionTouch(CBaseEntity *);
	virtual void KeyValue(KeyValueData *);
	void EXPORT EndSectionUse(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
};

class CTriggerEndMission : public CBaseTrigger
{
public:
	CTriggerEndMission()
	{
		duration = 5;
		holdtime = 3;
		alphaamt = 255;
		r = 0;
		g = 0;
		b = 0;
		mp3Name = 0;
	}
	virtual void Spawn();
	virtual void KeyValue(KeyValueData *);
	void EXPORT EndMissionTouch(CBaseEntity *);
	void EXPORT EndMissionUse(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	void EXPORT ChangeLevelThink();
	void UpdateLevelLocks(const char *);
	float Duration() { return pev->dmg_take; }
	float HoldTime() { return pev->dmg_save; }
	void SetDuration(float value) { pev->dmg_take = value; }
	void SetHoldTime(float value) { pev->dmg_save = value; }
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	static TYPEDESCRIPTION m_SaveData[];
	float duration;
	float holdtime;
	float alphaamt;
	float r;
	float g;
	float b;
	int mp3Name;
};

class CTriggerGravity : public CBaseTrigger
{
public:
	virtual void Spawn();
	void EXPORT GravityTouch(CBaseEntity *);
};

class CTriggerChangeTarget : public CBaseDelay
{
public:
	virtual void KeyValue(KeyValueData *);
	virtual void Spawn();
	virtual void Use(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	virtual int ObjectCaps() { return CBaseDelay::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	static TYPEDESCRIPTION m_SaveData[];
	int m_iszNewTarget;
};

class CTriggerChangeKeyValue : public CBaseDelay
{
public:
	virtual void KeyValue(KeyValueData *);
	virtual void Spawn();
	virtual void Use(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	virtual int ObjectCaps() { return CBaseDelay::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	static TYPEDESCRIPTION m_SaveData[];
	string_t m_changeTargetName;
	int m_cTargets;
	int m_iKey[16];
	int m_iValue[16];
};

class CTriggerCamera : public CBaseDelay
{
public:
	CTriggerCamera()
	{
		m_useOverlay = 0;
	}
	virtual void Spawn();
	virtual void KeyValue(KeyValueData *);
	virtual void Use(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	void EXPORT FollowTarget();
	void Move();
	BOOL MinimumTimeMet();
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
	virtual int ObjectCaps() { return CBaseDelay::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	static TYPEDESCRIPTION m_SaveData[];
	EHANDLE m_hPlayer;
	EHANDLE m_hTarget;
	CBaseEntity *m_pentPath;
	int m_sPath;
	float m_flWait;
	float m_flReturnTime;
	float m_flStopTime;
	float m_moveDistance;
	float m_targetSpeed;
	float m_initialSpeed;
	float m_acceleration;
	float m_deceleration;
	int m_state;
	int m_useOverlay;
	BOOL m_immediate;
	float m_flMinimumTime;
};

class CTriggerStealth : public CBaseTrigger
{
public:
	CTriggerStealth()
	{
		m_flCover = 0;
		m_flCoverTime = 0;
		m_bPlayerHidden = FALSE;
		m_showIcon = TRUE;
	}
	~CTriggerStealth();
	virtual void KeyValue(KeyValueData *);
	virtual void Spawn();
	BOOL IsPlayerHidden();
	void EXPORT TouchTriggerStealth(CBaseEntity *);
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	static TYPEDESCRIPTION m_SaveData[];
	float m_flCover;
	float m_flCoverTime;
	BOOL m_bPlayerHidden;
	BOOL m_showIcon;
};

class CTriggerUseTool : public CBaseTrigger
{
public:
	CTriggerUseTool()
	{
		m_iToolName = 0;
		m_iToolTarget = 0;
		m_iToolSet = 0;
		m_iDefuseTime = 6;
		m_iRCBombTarget = 0;
		m_bombPlanted = FALSE;
	}
	virtual void Spawn();
	void EXPORT TouchTriggerUseTool(CBaseEntity *);
	void EXPORT FireUseTarget(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	BOOL IsPlayerInPosition();
	BOOL IsPlayerInTrigger();
	int IsPlayerUsingProperTool();
	BOOL IsPlayerInPositionUsingProperTool();
	BOOL IsBombDefuseTrigger();
	int GetBombDefuseTime() { return m_iDefuseTime; }
	BOOL GetBombPlanted() { return m_bombPlanted; }
	CBaseEntity *GetRCBombTarget();
	virtual void KeyValue(KeyValueData *);
	virtual void PreKillTarget();
	void DisplayToolMessage();
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	static TYPEDESCRIPTION m_SaveData[];
	int m_iToolName;
	int m_iToolTarget;
	int m_iToolSet;
	int m_iDefuseTime;
	int m_iRCBombTarget;
	BOOL m_bombPlanted;
};

class CRainZone : public CBaseTrigger
{
public:
	virtual void Spawn();
};

class CSnowZone : public CBaseTrigger
{
public:
	virtual void Spawn();
};

class CRandomWeather : public CPointEntity
{
public:
	virtual void Spawn();
	void EXPORT WeatherToggle();

	float m_flNextSwitchTime;
};

class CTriggerSequence : public CBaseDelay
{
public:
	virtual void KeyValue(KeyValueData *);
	virtual void Spawn();
	virtual void Precache();
	virtual void Think();
	virtual void Use(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	void ExecuteSequenceCommand(sequenceCommandLine_s *);
	void StopSequence();
	void ExecuteFireTargets(char *);
	void ExecuteKillTargets(char *);
	void ExecuteTextMessage(client_textmessage_t *, int);
	void ExecuteSoundOrSpeech(char *, char *, char *, float);
	void ExecuteSpeech(char *, char *, char *, float);
	void ExecuteSound(char *);
	void AdvanceAndCheckForRepeat(int);
	virtual void Restart();
	void FastForward();
	void GoToFirstCommand();
	virtual int ObjectCaps() { return CBaseDelay::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	CTriggerSequence();
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	static TYPEDESCRIPTION m_SaveData[];
	char m_sequenceEntryName[256];
	float m_sequenceStartTime;
	sequenceEntry_s *m_sequenceEntry;
	sequenceCommandLine_s *m_nextCommand;
	CBaseEntity *m_activator;
	CBaseEntity *m_caller;
	USE_TYPE m_useType;
	float m_value;
	BOOL m_isBusy;
	BOOL m_isDisabled;
	BOOL m_fastForward;
};

class CTriggerHud : public CBaseTrigger
{
public:
	CTriggerHud()
	{
		m_display = TRUE;
	}
	virtual void KeyValue(KeyValueData *);
	virtual void Spawn();
	void EXPORT TriggerHudUse(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);

	static TYPEDESCRIPTION m_SaveData[];
	BOOL m_display;
};

#endif // TRIGGERS_H
