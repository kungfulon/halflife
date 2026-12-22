#ifndef CS_BOT_H
#define CS_BOT_H

#include "weapons.h"
#include "bot.h"
#include "bot_profile.h"
#include "nav_area.h"
#include "nav_path.h"
#include "cs_gamestate.h"
#include "cs_bot_manager.h"
#include "cs_bot_chatter.h"

class CCSBot;
class CNavNode;

enum InventorySlotType
{
	PRIMARY_WEAPON_SLOT = 1,
	PISTOL_SLOT = 2,
	KNIFE_SLOT = 3,
	GRENADE_SLOT = 4,
	C4_SLOT = 5,
};

class BotState
{
public:
	virtual void OnEnter(CCSBot *) { }
	virtual void OnUpdate(CCSBot *) { }
	virtual void OnExit(CCSBot *) { }
	virtual const char *GetName( void ) const = 0;
};

class IdleState : public BotState
{
public:
	virtual void OnEnter(CCSBot *);
	virtual void OnUpdate(CCSBot *);
	virtual const char *GetName( void ) const { return "Idle"; }
};

class HuntState : public BotState
{
	CNavArea *m_huntArea;

public:
	virtual void OnEnter(CCSBot *);
	virtual void OnUpdate(CCSBot *);
	virtual void OnExit(CCSBot *);
	virtual const char *GetName( void ) const { return "Hunt"; }
	void ClearHuntArea( void ) { m_huntArea = NULL; }
};

class AttackState : public BotState
{
public:
	enum DodgeStateType
	{
		STEADY_ON = 0,
		SLIDE_LEFT = 1,
		SLIDE_RIGHT = 2,
		JUMP = 3,
		NUM_ATTACK_STATES = 4,
	};

protected:
	AttackState::DodgeStateType m_dodgeState;
	float m_nextDodgeStateTimestamp;
	CountdownTimer m_repathTimer;
	float m_scopeTimestamp;
	bool m_haveSeenEnemy;
	bool m_isEnemyHidden;
	float m_reacquireTimestamp;
	float m_shieldToggleTimestamp;
	bool m_shieldForceOpen;
	float m_pinnedDownTimestamp;
	bool m_crouchAndHold;
	bool m_didAmbushCheck;
	bool m_dodge;
	bool m_firstDodge;
	bool m_isCoward;
	CountdownTimer m_retreatTimer;

public:
	virtual void OnEnter(CCSBot *);
	virtual void OnUpdate(CCSBot *);
	virtual void OnExit(CCSBot *);
	virtual const char *GetName( void ) const { return "Attack"; }
	void SetCrouchAndHold( bool hold ) { m_crouchAndHold = hold; }

protected:
	void StopAttacking(CCSBot *);
};

class InvestigateNoiseState : public BotState
{
	Vector m_checkNoisePosition;

public:
	virtual void OnEnter(CCSBot *);
	virtual void OnUpdate(CCSBot *);
	virtual void OnExit(CCSBot *);
	virtual const char *GetName( void ) const { return "InvestigateNoise"; }

private:
	void AttendCurrentNoise(CCSBot *);
};

class BuyState : public BotState
{
	bool m_isInitialDelay;
	int m_prefRetries;
	int m_prefIndex;
	int m_retries;
	bool m_doneBuying;
	bool m_buyDefuseKit;
	bool m_buyGrenade;
	bool m_buyShield;
	bool m_buyPistol;

public:
	virtual void OnEnter(CCSBot *);
	virtual void OnUpdate(CCSBot *);
	virtual void OnExit(CCSBot *);
	virtual const char *GetName( void ) const { return "Buy"; }
};

class MoveToState : public BotState
{
	Vector m_goalPosition;
	RouteType m_routeType;
	bool m_radioedPlan;
	bool m_askedForCover;

public:
	virtual void OnEnter(CCSBot *);
	virtual void OnUpdate(CCSBot *);
	virtual void OnExit(CCSBot *);
	virtual const char *GetName( void ) const { return "MoveTo"; }
	void SetGoalPosition( const Vector *pos ) { m_goalPosition = *pos; }
	void SetRouteType( RouteType route ) { m_routeType = route; }
};

class FetchBombState : public BotState
{
public:
	virtual void OnEnter(CCSBot *);
	virtual void OnUpdate(CCSBot *);
	virtual const char *GetName( void ) const { return "FetchBomb"; }
};

class PlantBombState : public BotState
{
public:
	virtual void OnEnter(CCSBot *);
	virtual void OnUpdate(CCSBot *);
	virtual void OnExit(CCSBot *);
	virtual const char *GetName( void ) const { return "PlantBomb"; }
};

class DefuseBombState : public BotState
{
public:
	virtual void OnEnter(CCSBot *);
	virtual void OnUpdate(CCSBot *);
	virtual void OnExit(CCSBot *);
	virtual const char *GetName( void ) const { return "DefuseBomb"; }
};

class HideState : public BotState
{
	CNavArea *m_searchFromArea;
	float m_range;
	Vector m_hidingSpot;
	bool m_isAtSpot;
	float m_duration;
	bool m_isHoldingPosition;
	float m_holdPositionTime;
	bool m_heardEnemy;
	float m_firstHeardEnemyTime;
	int m_retry;
	Vector m_leaderAnchorPos;

public:
	virtual void OnEnter(CCSBot *);
	virtual void OnUpdate(CCSBot *);
	virtual void OnExit(CCSBot *);
	virtual const char *GetName( void ) const { return "Hide"; }
	void SetHidingSpot( const Vector *pos ) { m_hidingSpot = *pos; }
	const Vector *GetHidingSpot( void ) const { return &m_hidingSpot; }
	void SetSearchArea( CNavArea *area ) { m_searchFromArea = area; }
	void SetSearchRange( float range ) { m_range = range; }
	void SetDuration( float duration ) { m_duration = duration; }
	void SetHoldPosition( bool hold ) { m_isHoldingPosition = hold; }
	bool IsAtSpot( void ) const { return m_isAtSpot; }
};

class EscapeFromBombState : public BotState
{
public:
	virtual void OnEnter(CCSBot *);
	virtual void OnUpdate(CCSBot *);
	virtual void OnExit(CCSBot *);
	virtual const char *GetName( void ) const { return "EscapeFromBomb"; }
};

class FollowState : public BotState
{
public:
	enum LeaderMotionStateType
	{
		INVALID = 0,
		STOPPED = 1,
		WALKING = 2,
		RUNNING = 3,
	};

private:
	EHANDLE m_leader;
	Vector m_lastLeaderPos;
	bool m_isStopped;
	float m_stoppedTimestamp;
	FollowState::LeaderMotionStateType m_leaderMotionState;
	IntervalTimer m_leaderMotionStateTime;
	bool m_isSneaking;
	float m_lastSawLeaderTime;
	CountdownTimer m_repathInterval;
	IntervalTimer m_walkTime;
	bool m_isAtWalkSpeed;
	float m_waitTime;
	CountdownTimer m_idleTimer;

public:
	virtual void OnEnter(CCSBot *);
	virtual void OnUpdate(CCSBot *);
	virtual void OnExit(CCSBot *);
	virtual const char *GetName( void ) const { return "Follow"; }
	void SetLeader( CBasePlayer *leader ) { m_leader = leader; }

private:
	void ComputeLeaderMotionState(float);
};

class UseEntityState : public BotState
{
	EHANDLE m_entity;

public:
	virtual void OnEnter(CCSBot *);
	virtual void OnUpdate(CCSBot *);
	virtual void OnExit(CCSBot *);
	virtual const char *GetName( void ) const { return "UseEntity"; }
	void SetEntity( CBaseEntity *entity ) { m_entity = entity; }
};

class CCSBot : public CBot
{
	friend class BuyState;
	friend class AttackState;

public:
	enum { MAX_PATH_LENGTH = 256 };
	enum { MAX_APPROACH_POINTS = 16 };
	enum { MAX_CHECKED_SPOTS = 64 };
	enum { MAX_ENEMY_QUEUE = 20 };
	enum { MAX_VEL_SAMPLES = 5 };

	enum TaskType
	{
		SEEK_AND_DESTROY = 0,
		PLANT_BOMB = 1,
		FIND_TICKING_BOMB = 2,
		DEFUSE_BOMB = 3,
		GUARD_TICKING_BOMB = 4,
		GUARD_BOMB_DEFUSER = 5,
		GUARD_LOOSE_BOMB = 6,
		GUARD_BOMB_ZONE = 7,
		ESCAPE_FROM_BOMB = 8,
		HOLD_POSITION = 9,
		FOLLOW = 10,
		VIP_ESCAPE = 11,
		GUARD_VIP_ESCAPE_ZONE = 12,
		COLLECT_HOSTAGES = 13,
		RESCUE_HOSTAGES = 14,
		GUARD_HOSTAGES = 15,
		GUARD_HOSTAGE_RESCUE_ZONE = 16,
		MOVE_TO_LAST_KNOWN_ENEMY_POSITION = 17,
		MOVE_TO_SNIPER_SPOT = 18,
		SNIPING = 19,
	};

	enum DispositionType
	{
		ENGAGE_AND_INVESTIGATE = 0,
		OPPORTUNITY_FIRE = 1,
		SELF_DEFENSE = 2,
		IGNORE_ENEMIES = 3,
	};

	enum MoraleType
	{
		TERRIBLE = -3,
		BAD = -2,
		NEGATIVE = -1,
		NEUTRAL = 0,
		POSITIVE = 1,
		GOOD = 2,
		EXCELLENT = 3,
	};

	enum PathResult
	{
		PROGRESSING = 0,
		END_OF_PATH = 1,
		PATH_FAILURE = 2,
	};

	enum ZoomType
	{
		NO_ZOOM = 0,
		LOW_ZOOM = 1,
		HIGH_ZOOM = 2,
	};

	struct ConnectInfo
	{
		CNavArea *area;
		NavTraverseType how;
		Vector pos;
		const CNavLadder *ladder;
	};

	enum LadderNavState
	{
		APPROACH_ASCENDING_LADDER = 0,
		APPROACH_DESCENDING_LADDER = 1,
		FACE_ASCENDING_LADDER = 2,
		FACE_DESCENDING_LADDER = 3,
		MOUNT_ASCENDING_LADDER = 4,
		MOUNT_DESCENDING_LADDER = 5,
		ASCEND_LADDER = 6,
		DESCEND_LADDER = 7,
		DISMOUNT_ASCENDING_LADDER = 8,
		DISMOUNT_DESCENDING_LADDER = 9,
		MOVE_TO_DESTINATION = 10,
	};

	enum LookAtSpotState
	{
		NOT_LOOKING_AT_SPOT = 0,
		LOOK_TOWARDS_SPOT = 1,
		LOOK_AT_SPOT = 2,
		NUM_LOOK_AT_SPOT_STATES = 3,
	};

	struct HidingSpotCheckInfo
	{
		HidingSpot *spot;
		float timestamp;
	};

	struct WatchInfo
	{
		float timestamp;
		bool isEnemy;
	};

	struct ReactionState
	{
		EHANDLE player;
		bool isReloading;
		bool isProtectedByShield;
	};

	enum ProcessType
	{
		PROCESS_NORMAL = 0,
		PROCESS_LEARN = 1,
		PROCESS_ANALYZE_ALPHA = 2,
		PROCESS_ANALYZE_BETA = 3,
		PROCESS_SAVE = 4,
	};

private:
	char m_name[64];
	float m_combatRange;
	mutable bool m_isRogue;
	mutable CountdownTimer m_rogueTimer;
	CCSBot::MoraleType m_morale;
	bool m_diedLastRound;
	float m_safeTime;
	bool m_wasSafe;
	NavRelativeDirType m_blindMoveDir;
	bool m_blindFire;
	float m_surpriseDelay;
	float m_surpriseTimestamp;
	bool m_isFollowing;
	EHANDLE m_leader;
	float m_followTimestamp;
	float m_allowAutoFollowTime;
	CountdownTimer m_hurryTimer;
	IdleState m_idleState;
	HuntState m_huntState;
	AttackState m_attackState;
	InvestigateNoiseState m_investigateNoiseState;
	BuyState m_buyState;
	MoveToState m_moveToState;
	FetchBombState m_fetchBombState;
	PlantBombState m_plantBombState;
	DefuseBombState m_defuseBombState;
	HideState m_hideState;
	EscapeFromBombState m_escapeFromBombState;
	FollowState m_followState;
	UseEntityState m_useEntityState;
	BotState *m_state;
	float m_stateTimestamp;
	bool m_isAttacking;
	CCSBot::TaskType m_task;
	EHANDLE m_taskEntity;
	Vector m_goalPosition;
	EHANDLE m_goalEntity;
	CNavArea *m_currentArea;
	CNavArea *m_lastKnownArea;
	EHANDLE m_avoid;
	float m_avoidTimestamp;
	bool m_isJumpCrouching;
	bool m_isJumpCrouched;
	float m_jumpCrouchTimestamp;
	CCSBot::ConnectInfo m_path[256];
	int m_pathLength;
	int m_pathIndex;
	float m_areaEnteredTimestamp;
	CountdownTimer m_repathTimer;
	mutable CountdownTimer m_avoidFriendTimer;
	mutable bool m_isFriendInTheWay;
	CountdownTimer m_politeTimer;
	bool m_isWaitingBehindFriend;
	CCSBot::LadderNavState m_pathLadderState;
	bool m_pathLadderFaceIn;
	const CNavLadder *m_pathLadder;
	NavRelativeDirType m_pathLadderDismountDir;
	float m_pathLadderDismountTimestamp;
	float m_pathLadderEnd;
	float m_pathLadderTimestamp;
	CountdownTimer m_mustRunTimer;
	CSGameState m_gameState;
	byte m_hostageEscortCount;
	float m_hostageEscortCountTimestamp;
	bool m_isWaitingForHostage;
	CountdownTimer m_inhibitWaitingForHostageTimer;
	CountdownTimer m_waitForHostageTimer;
	Vector m_noisePosition;
	float m_noiseTimestamp;
	CNavArea *m_noiseArea;
	float m_noiseCheckTimestamp;
	PriorityType m_noisePriority;
	bool m_isNoiseTravelRangeChecked;
	float m_lookAroundStateTimestamp;
	float m_lookAheadAngle;
	float m_forwardAngle;
	float m_inhibitLookAroundTimestamp;
	CCSBot::LookAtSpotState m_lookAtSpotState;
	Vector m_lookAtSpot;
	PriorityType m_lookAtSpotPriority;
	float m_lookAtSpotDuration;
	float m_lookAtSpotTimestamp;
	float m_lookAtSpotAngleTolerance;
	bool m_lookAtSpotClearIfClose;
	const char *m_lookAtDesc;
	float m_peripheralTimestamp;
	Vector m_approachPoint[16];
	unsigned char m_approachPointCount;
	Vector m_approachPointViewPosition;
	bool m_isWaitingToTossGrenade;
	CountdownTimer m_tossGrenadeTimer;
	SpotEncounter *m_spotEncounter;
	float m_spotCheckTimestamp;
	CCSBot::HidingSpotCheckInfo m_checkedHidingSpot[64];
	int m_checkedHidingSpotCount;
	float m_lookPitch;
	float m_lookPitchVel;
	float m_lookYaw;
	float m_lookYawVel;
	mutable Vector m_eyePos;
	Vector m_aimOffset;
	Vector m_aimOffsetGoal;
	float m_aimOffsetTimestamp;
	float m_aimSpreadTimestamp;
	Vector m_aimSpot;
	CCSBot::DispositionType m_disposition;
	CountdownTimer m_ignoreEnemiesTimer;
	mutable EHANDLE m_enemy;
	bool m_isEnemyVisible;
	unsigned char m_visibleEnemyParts;
	Vector m_lastEnemyPosition;
	float m_lastSawEnemyTimestamp;
	float m_firstSawEnemyTimestamp;
	float m_currentEnemyAcquireTimestamp;
	float m_enemyDeathTimestamp;
	bool m_isLastEnemyDead;
	int m_nearbyEnemyCount;
	unsigned int m_enemyPlace;
	CCSBot::WatchInfo m_watchInfo[32];
	EHANDLE m_bomber;
	int m_nearbyFriendCount;
	EHANDLE m_closestVisibleFriend;
	mutable EHANDLE m_closestVisibleHumanFriend;
	CBasePlayer *m_attacker;
	float m_attackedTimestamp;
	int m_lastVictimID;
	bool m_isAimingAtEnemy;
	bool m_isRapidFiring;
	IntervalTimer m_equipTimer;
	float m_fireWeaponTimestamp;
	CCSBot::ReactionState m_enemyQueue[20];
	byte m_enemyQueueIndex;
	byte m_enemyQueueCount;
	byte m_enemyQueueAttendIndex;
	bool m_isStuck;
	float m_stuckTimestamp;
	Vector m_stuckSpot;
	NavRelativeDirType m_wiggleDirection;
	float m_wiggleTimestamp;
	float m_stuckJumpTimestamp;
	float m_avgVel[5];
	int m_avgVelIndex;
	int m_avgVelCount;
	Vector m_lastOrigin;
	GameEventType m_lastRadioCommand;
	float m_lastRadioRecievedTimestamp;
	float m_lastRadioSentTimestamp;
	EHANDLE m_radioSubject;
	Vector m_radioPosition;
	float m_voiceFeedbackStartTimestamp;
	float m_voiceFeedbackEndTimestamp;
	BotChatterInterface m_chatter;
	const CNavNode *m_navNodeList;
	CNavNode *m_currentNode;
	NavDirType m_generationDir;
	NavAreaList::iterator m_analyzeIter;
	CCSBot::ProcessType m_processMode;
	CountdownTimer m_mumbleTimer;
	CountdownTimer m_booTimer;
	CountdownTimer m_relocateTimer;

public:
	CCSBot( void );
	virtual bool Initialize(const BotProfile *);
	virtual void SpawnBot( void );
	virtual void Upkeep( void );
	virtual void Update( void );
	void Disconnect( void );
	virtual void Walk( void );
	virtual bool Jump(bool);
	float GetCombatRange( void ) const { return m_combatRange; }
	bool IsRogue( void ) const;
	void SetRogue( bool rogue ) { m_isRogue = rogue; }
	bool IsHurrying( void ) const;
	void Hurry( float duration ) { m_hurryTimer.Start( duration ); }
	bool IsSafe( void ) const;
	bool IsWellPastSafe( void ) const;
	bool IsEndOfSafeTime( void ) const;
	float GetSafeTimeRemaining( void ) const;
	float GetSafeTime( void ) const { return m_safeTime; }
	virtual void Blind(float, float, float, int);
	bool IsUnhealthy( void ) const;
	void Idle( void );
	void Hide( CNavArea * = NULL, float = -1.0f, float = 750.0f, bool = false );
	bool TryToHide(CNavArea *, float, float, bool, bool);
	bool TryToRetreat( void );
	void Hide( const Vector *, float = -1.0f, bool = false );
	bool IsHiding( void ) const;
	bool IsAtHidingSpot( void ) const;
	void Hunt( void );
	bool IsHunting( void ) const;
	void Attack(CBasePlayer *);
	void FireWeaponAtEnemy( void );
	void StopAttacking( void );
	bool IsAttacking( void ) const;
	void MoveTo( const Vector *, RouteType = SAFEST_ROUTE );
	bool IsMovingTo( void ) const;
	void PlantBomb( void );
	void FetchBomb( void );
	bool NoticeLooseBomb( void ) const;
	bool CanSeeLooseBomb( void ) const;
	bool IsCarryingBomb( void ) const { return m_bHasC4; }
	void DefuseBomb( void );
	bool IsDefusingBomb( void ) const;
	bool CanSeePlantedBomb( void ) const;
	void EscapeFromBomb( void );
	bool IsEscapingFromBomb( void ) const;
	void RescueHostages( void );
	void UseEntity(CBaseEntity *);
	bool IsBuying( void ) const;
	void Panic(CBasePlayer *);
	void Follow(CBasePlayer *);
	void ContinueFollowing( void );
	void StopFollowing( void );
	bool IsFollowing( void ) const { return m_isFollowing; }
	CBasePlayer *GetFollowLeader( void ) { return (CBasePlayer *)(CBaseEntity *)m_leader; }
	float GetFollowDuration( void ) const { return gpGlobals->time - m_followTimestamp; }
	bool CanAutoFollow( void ) const { return gpGlobals->time > m_allowAutoFollowTime; }
	bool IsNotMoving( void ) const
	{
		const float stillSpeed = 10.0f;
		return Vector( pev->velocity.x, pev->velocity.y, pev->velocity.z ).IsLengthLessThan( stillSpeed );
	}
	void AimAtEnemy( void ) { m_isAimingAtEnemy = true; }
	void StopAiming( void ) { m_isAimingAtEnemy = false; }
	bool IsAimingAtEnemy( void ) const { return m_isAimingAtEnemy; }
	bool IsSurprised( void ) const { return gpGlobals->time - m_surpriseTimestamp < 5.0f; }
	float GetSurpriseDelay( void ) const { return IsSurprised() ? m_surpriseDelay : 0.0f; }
	void ClearSurpriseDelay( void ) { m_surpriseDelay = 0.0f; m_surpriseTimestamp = 0.0f; }
	float GetStateTimestamp( void ) const { return m_stateTimestamp; }
	bool IsDoingScenario( void ) const;
	CSGameState *GetGameState( void ) { return &m_gameState; }
	const CSGameState *GetGameState( void ) const { return &m_gameState; }
	bool IsAtBombsite( void ) { return (m_signals.GetState() & SIGNAL_BOMB) != 0; }
	bool GuardRandomZone(float);
	bool IsBusy( void ) const;
	void SetTask( TaskType task, CBaseEntity *entity = NULL ) { m_task = task; m_taskEntity = entity; }
	CCSBot::TaskType GetTask( void ) const { return m_task; }
	CBaseEntity *GetTaskEntity( void ) { return m_taskEntity; }
	void SetDisposition(CCSBot::DispositionType);
	CCSBot::DispositionType GetDisposition( void ) const;
	void IgnoreEnemies(float);
	CCSBot::MoraleType GetMorale( void ) const { return m_morale; }
	void IncreaseMorale( void );
	void DecreaseMorale( void );
	bool IsNoiseHeard( void ) const
	{
		if ( m_noiseTimestamp <= 0.0f )
			return false;

		if ( gpGlobals->time - m_noiseTimestamp >= GetProfile()->GetReactionTime() )
			return true;

		return false;
	}
	bool ShouldInvestigateNoise( float * = NULL );
	void InvestigateNoise( void );
	const Vector *GetNoisePosition( void ) const { return m_noiseTimestamp > 0.0f ? &m_noisePosition : NULL; }
	CNavArea *GetNoiseArea( void ) const { return m_noiseArea; }
	void ForgetNoise( void ) { m_noiseTimestamp = 0.0f; }
	bool CanSeeNoisePosition( void ) const;
	float GetNoiseRange( void ) const;
	bool CanHearNearbyEnemyGunfire(float) const;
	PriorityType GetNoisePriority( void ) const { return m_noisePriority; }
	void SendRadioMessage(GameEventType);
	BotChatterInterface *GetChatter( void ) { return &m_chatter; }
	virtual int TakeDamage(entvars_t *, entvars_t *, float, int);
	virtual void Killed(entvars_t *, int);
	virtual void OnTouchingWeapon(CWeaponBox *);
	virtual void OnEvent(GameEventType, CBaseEntity *, CBaseEntity *);
	bool RespondToHelpRequest(CBasePlayer *, Place, float);
	void StartVoiceFeedback(float);
	bool IsUsingVoice( void ) const { return m_voiceFeedbackEndTimestamp != 0.0f; }
	void SetEnemy(CBasePlayer *);
	CBasePlayer *GetEnemy( void ) { return (CBasePlayer *)(CBaseEntity *)m_enemy; }
	int GetNearbyEnemyCount( void ) const { return min( m_nearbyEnemyCount, GetEnemiesRemaining() ); }
	unsigned int GetEnemyPlace( void ) const { return m_enemyPlace; }
	bool CanSeeBomber( void ) const;
	CBasePlayer *GetBomber( void ) { return (CBasePlayer *)(CBaseEntity *)m_bomber; }
	int GetNearbyFriendCount( void ) const { return min( m_nearbyFriendCount, GetFriendsRemaining() ); }
	CBasePlayer *GetClosestVisibleFriend( void ) const;
	CBasePlayer *GetClosestVisibleHumanFriend( void ) const { return (CBasePlayer *)(CBaseEntity *)m_closestVisibleHumanFriend; }
	bool IsOutnumbered( void ) const;
	int OutnumberedCount( void ) const;
	CBasePlayer *GetImportantEnemy(bool) const;
	void UpdateReactionQueue( void );
	CBasePlayer *GetRecognizedEnemy( void );
	bool IsRecognizedEnemyReloading( void );
	bool IsRecognizedEnemyProtectedByShield( void );
	float GetRangeToNearestRecognizedEnemy( void );
	CBasePlayer *GetAttacker( void ) const;
	float GetTimeSinceAttacked( void ) const { return gpGlobals->time - m_attackedTimestamp; }
	float GetFirstSawEnemyTimestamp( void ) const;
	float GetLastSawEnemyTimestamp( void ) const { return m_lastSawEnemyTimestamp; }
	float GetTimeSinceLastSawEnemy( void ) const { return gpGlobals->time - m_lastSawEnemyTimestamp; }
	float GetTimeSinceAcquiredCurrentEnemy( void ) const { return gpGlobals->time - m_currentEnemyAcquireTimestamp; }
	bool HasNotSeenEnemyForLongTime( void ) const;
	const Vector *GetLastKnownEnemyPosition( void ) const { return &m_lastEnemyPosition; }
	bool IsEnemyVisible( void ) const { return m_isEnemyVisible; }
	float GetEnemyDeathTimestamp( void ) const { return m_enemyDeathTimestamp; }
	bool IsFriendInLineOfFire( void );
	bool IsAwareOfEnemyDeath( void ) const;
	int GetLastVictimID( void ) const { return m_lastVictimID; }
	bool HasPath( void ) const { return m_pathLength != 0; }
	void DestroyPath( void ) { m_pathLength = 0; m_pathLadder = NULL; }
	float GetFeetZ( void ) const { return IsCrouching() ? pev->origin.z - 18.0f : pev->origin.z - HalfHumanHeight; }
	CCSBot::PathResult UpdatePathMovement( bool = true );
	bool AStarSearch(CNavArea *, CNavArea *);
	bool ComputePath(CNavArea *, const Vector *, RouteType);
	bool StayOnNavMesh( void );
	CNavArea *GetLastKnownArea( void ) const { return m_lastKnownArea; }
	const Vector *GetPathEndpoint( void ) const { return &m_path[m_pathLength - 1].pos; }
	float GetPathDistanceRemaining( void ) const;
	void ResetStuckMonitor( void );
	bool IsAreaVisible(const CNavArea *) const;
	const Vector *GetPathPosition(int) const;
	bool GetSimpleGroundHeightWithFloor(const Vector *, float *, Vector *);
	Place GetPlace( void ) const;
	bool IsUsingLadder( void ) const { return m_pathLadder != NULL; }
	void GetOffLadder( void );
	void SetGoalEntity( CBaseEntity *goal ) { m_goalEntity = goal; }
	CBaseEntity *GetGoalEntity( void ) { return m_goalEntity; }
	bool IsNearJump( void ) const;
	float GetApproximateFallDamage(float) const;
	void ForceRun( float duration ) { Run(); m_mustRunTimer.Start( duration ); }
	void Wiggle( void );
	bool IsFriendInTheWay(const Vector *) const;
	void FeelerReflexAdjustment(Vector *);
	void SetLookAngles( float yaw, float pitch ) { m_lookYaw = yaw; m_lookPitch = pitch; }
	void UpdateLookAngles( void );
	void UpdateLookAround( bool = false );
	void InhibitLookAround(float);
	void SetForwardAngle( float angle ) { m_forwardAngle = angle; }
	void SetLookAheadAngle( float angle ) { m_lookAheadAngle = angle; }
	void SetLookAt( const char *, const Vector *, PriorityType, float = 0.0f, bool = false, float = 5.0f );
	void ClearLookAt( void ) { m_lookAtSpotState = NOT_LOOKING_AT_SPOT; m_lookAtDesc = NULL; }
	bool IsLookingAtSpot( PriorityType pri ) const { return m_lookAtSpotState != NOT_LOOKING_AT_SPOT && m_lookAtSpotPriority >= pri; }
	bool IsViewMoving( float angleVelThreshold ) const
	{
		return !(m_lookYawVel < angleVelThreshold && m_lookYawVel > -angleVelThreshold &&
			m_lookPitchVel < angleVelThreshold && m_lookPitchVel > -angleVelThreshold);
	}
	const Vector *GetEyePosition( void ) const { m_eyePos = pev->origin + pev->view_ofs; return &m_eyePos; }
	virtual bool IsVisible(const Vector *, bool = false) const;
	virtual bool IsVisible(CBasePlayer *, bool = false, unsigned char * = NULL) const;
	virtual bool IsEnemyPartVisible( CBot::VisiblePartType part ) const
	{
		if ( !m_isEnemyVisible )
			return false;
		return (m_visibleEnemyParts & part) != 0;
	}
	float ComputeWeaponSightRange( void );
	void ComputeApproachPoints( void );
	void UpdateApproachPoints( void );
	void ClearApproachPoints( void ) { m_approachPointCount = 0; }
	void DrawApproachPoints( void );
	float GetHidingSpotCheckTimestamp(HidingSpot *) const;
	void SetHidingSpotCheckTimestamp(HidingSpot *);
	void EquipBestWeapon( bool = false );
	void EquipPistol( void );
	void EquipKnife( void );
	bool EquipGrenade( bool = false );
	bool IsUsingKnife( void ) const;
	bool IsUsingPistol( void ) const;
	bool IsUsingGrenade( void ) const;
	bool IsUsingSniperRifle( void ) const;
	bool IsUsingAWP( void ) const;
	bool IsSniper( void ) const;
	bool IsSniping( void ) const;
	bool IsUsingShotgun( void ) const;
	bool IsUsingMachinegun( void ) const;
	void ThrowGrenade(const Vector *);
	bool IsThrowingGrenade( void ) const { return m_isWaitingToTossGrenade; }
	bool HasGrenade( void ) const;
	bool DoesActiveWeaponHaveSilencer( void ) const;
	bool IsUsingHEGrenade( void ) const;
	void StartRapidFire( void ) { m_isRapidFiring = true; }
	void StopRapidFire( void ) { m_isRapidFiring = false; }
	bool IsRapidFiring( void ) const { return m_isRapidFiring; }
	CCSBot::ZoomType GetZoomLevel( void ) const { return m_iFOV > 60.0f ? NO_ZOOM : (m_iFOV > 25.0f ? LOW_ZOOM : HIGH_ZOOM); }
	bool AdjustZoom(float);
	bool IsPrimaryWeaponEmpty( void ) const;
	bool IsPistolEmpty( void ) const;
	int GetHostageEscortCount( void ) const { return m_hostageEscortCount; }
	void IncreaseHostageEscortCount( void ) { ++m_hostageEscortCount; }
	float GetRangeToFarthestEscortedHostage( void ) const;
	void ResetWaitForHostagePatience( void ) { m_isWaitingForHostage = false; m_inhibitWaitingForHostageTimer.Invalidate(); }

private:
	void ResetValues( void );
	void BotDeathThink( void );
	CBasePlayer *FindNearbyPlayer( void );
	void AdjustSafeTime( void );
	void SetState(BotState *);
	void MoveTowardsPosition(const Vector *);
	void MoveAwayFromPosition(const Vector *);
	void StrafeAwayFromPosition(const Vector *);
	void StuckCheck( void );
	void BuildTrivialPath(const Vector *);
	bool ComputePathPositions( void );
	void SetupLadderMovement( void );
	void SetPathIndex(int);
	void DrawPath( void );
	int FindOurPositionOnPath(Vector *, bool) const;
	int FindPathPoint(float, Vector *, int *);
	bool FindClosestPointOnPath(const Vector *, int, int, Vector *) const;
	bool IsStraightLinePathWalkable(const Vector *) const;
	bool DiscontinuityJump(float, bool, bool);
	bool UpdateLadderMovement( void );
	void ComputeLadderEndpoint(bool);
	void UpdateHostageEscortCount( void );
	bool UpdateLookAtNoise( void );
	void UpdateLookAt( void );
	void UpdatePeripheralVision( void );
	bool BendLineOfSight(const Vector *, const Vector *, Vector *) const;
	bool FindApproachPointNearestPath(Vector *);
	bool FindGrenadeTossPathTarget(Vector *);
	void SetAimOffset(float);
	void UpdateAimOffset( void );
	bool DoEquip(CBasePlayerWeapon *);
	void ReloadCheck( void );
	void SilencerCheck( void );
	CBasePlayer *FindMostDangerousThreat( void );
	void RespondToRadioCommands( void );
	bool IsRadioCommand(GameEventType) const;
	void EndVoiceFeedback(bool);
	virtual void RoundRespawn( void );
	CNavNode *AddNode(const Vector *, const Vector *, NavDirType, CNavNode *);
	void StartLearnProcess( void );
	void UpdateLearnProcess( void );
	bool LearnStep( void );
	void StartAnalyzeAlphaProcess( void );
	void UpdateAnalyzeAlphaProcess( void );
	bool AnalyzeAlphaStep( void );
	void StartAnalyzeBetaProcess( void );
	void UpdateAnalyzeBetaProcess( void );
	bool AnalyzeBetaStep( void );
	void StartSaveProcess( void );
	void UpdateSaveProcess( void );
	void StartNormalProcess( void );
	void EXPORT BotTouch(CBaseEntity *);
};

inline bool CCSBot::IsAwareOfEnemyDeath( void ) const
{
	if ( GetEnemyDeathTimestamp() == 0.0f )
		return false;
	if ( !m_enemy )
		return true;
	if ( !m_enemy->IsAlive() && gpGlobals->time - GetEnemyDeathTimestamp() > 1.0f - GetProfile()->GetSkill() )
		return true;
	return false;
}

class PathCost
{
	CCSBot *m_bot;
	RouteType m_route;

public:
	PathCost( CCSBot *bot, RouteType route = FASTEST_ROUTE )
	{
		m_bot = bot;
		m_route = route;
	}

	float operator()( CNavArea *area, CNavArea *fromArea, const CNavLadder *ladder )
	{
		float baseDangerFactor = 100.0f;
		float dangerFactor = baseDangerFactor * (1.0f - 0.95f * m_bot->GetProfile()->GetAggression());

		if ( !fromArea )
		{
			if ( m_route == FASTEST_ROUTE )
				return 0.0f;
			return dangerFactor * area->GetDanger( m_bot->m_iTeam - 1 );
		}

		if ( (fromArea->GetAttributes() & NAV_JUMP) && (area->GetAttributes() & NAV_JUMP) )
			return -1.0f;

		float dist;
		if ( ladder )
		{
			const float ladderPenalty = 1.0f;
			dist = ladderPenalty * ladder->m_length;
		}
		else
		{
			dist = (*area->GetCenter() - *fromArea->GetCenter()).Length();
		}

		float cost = fromArea->GetCostSoFar() + dist;

		if ( cv_bot_zombie.value > 0.0f )
			return cost;

		if ( !area->IsConnected( fromArea, NUM_DIRECTIONS ) )
		{
			float fallDistance = -fromArea->ComputeHeightChange( area );
			float fallDamage = m_bot->GetApproximateFallDamage( fallDistance );

			if ( fallDamage > 0.0f )
			{
				const float deathFallMargin = 10.0f;
				if ( fallDamage + deathFallMargin >= m_bot->pev->health )
					return -1.0f;

				const float painTolerance = 10.0f + 15.0f * m_bot->GetProfile()->GetAggression();
				if ( m_route != FASTEST_ROUTE || fallDamage > painTolerance )
					cost += 100.0f * fallDamage * fallDamage;
			}
		}

		if ( area->GetAttributes() & NAV_CROUCH )
		{
			float crouchPenalty = (m_route == FASTEST_ROUTE) ? 20.0f : 5.0f;
			if ( m_bot->GetHostageEscortCount() )
				crouchPenalty *= 3.0f;
			cost += crouchPenalty * dist;
		}

		if ( area->GetAttributes() & NAV_JUMP )
		{
			const float jumpPenalty = 1.0f;
			cost += jumpPenalty * dist;
		}

		if ( m_route == SAFEST_ROUTE )
			cost += dist * dangerFactor * area->GetDanger( m_bot->m_iTeam - 1 );

		if ( !m_bot->IsAttacking() )
		{
			float size = (area->GetSizeX() + area->GetSizeY()) * 0.5f;
			if ( size >= 1.0f )
			{
				const float costPerFriendPerUnit = 50000.0f;
				cost += costPerFriendPerUnit * area->GetPlayerCount( m_bot->m_iTeam, m_bot ) / size;
			}
		}

		return cost;
	}
};

extern int GetBotFollowCount( CBasePlayer *leader );
extern const Vector *FindNearbyRetreatSpot( CCSBot *me, float maxRange );

#endif // CS_BOT_H
