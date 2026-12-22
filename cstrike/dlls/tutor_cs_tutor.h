#ifndef TUTOR_CS_TUTOR_H
#define TUTOR_CS_TUTOR_H

#include <map>
#include <string>
#include <vector>

#include "tutor_base_tutor.h"

enum TutorMessageID
{
	YOU_FIRED_A_SHOT = 0,
	YOU_SHOULD_RELOAD = 1,
	YOU_ARE_OUT_OF_AMMO = 2,
	YOU_KILLED_A_TEAMMATE = 3,
	YOU_KILLED_PLAYER = 4,
	YOU_KILLED_PLAYER_ONE_LEFT = 5,
	YOU_KILLED_LAST_ENEMY = 6,
	YOU_KILLED_PLAYER_HEADSHOT = 7,
	YOU_KILLED_PLAYER_HEADSHOT_ONE_LEFT = 8,
	YOU_KILLED_LAST_ENEMY_HEADSHOT = 9,
	YOU_DIED = 10,
	YOU_DIED_HEADSHOT = 11,
	YOU_FELL_TO_YOUR_DEATH = 12,
	YOU_WERE_JUST_HURT = 13,
	YOU_ARE_BLIND_FROM_FLASHBANG = 14,
	YOU_ATTACKED_TEAMMATE = 15,
	BUY_TIME_BEGIN = 16,
	BOMB_PLANTED_T = 17,
	BOMB_PLANTED_CT = 18,
	TEAMMATE_KILLED = 19,
	TEAMMATE_KILLED_ONE_LEFT = 20,
	LAST_TEAMMATE_KILLED = 21,
	ENEMY_KILLED = 22,
	ENEMY_KILLED_ONE_LEFT = 23,
	LAST_ENEMY_KILLED = 24,
	YOU_SPAWNED = 25,
	YOU_SEE_FRIEND = 26,
	YOU_SEE_ENEMY = 27,
	YOU_SEE_FRIEND_CORPSE = 28,
	YOU_SEE_ENEMY_CORPSE = 29,
	YOU_SEE_LOOSE_BOMB_T = 30,
	YOU_SEE_LOOSE_BOMB_CT = 31,
	YOU_SEE_BOMB_CARRIER_T = 32,
	YOU_SEE_BOMB_CARRIER_CT = 33,
	YOU_SEE_PLANTED_BOMB_T = 34,
	YOU_SEE_PLANTED_BOMB_CT = 35,
	YOU_ARE_BOMB_CARRIER = 36,
	YOU_SEE_LOOSE_WEAPON = 37,
	YOU_SEE_LOOSE_DEFUSER = 38,
	YOU_SEE_BOMBSITE_T = 39,
	YOU_SEE_BOMBSITE_CT = 40,
	YOU_SEE_BOMBSITE_T_BOMB = 41,
	YOU_SEE_HOSTAGE_T = 42,
	YOU_SEE_HOSTAGE_CT = 43,
	YOU_SEE_HOSTAGE_CT_EXAMINE = 44,
	YOU_USED_HOSTAGE_MORE_LEFT = 45,
	YOU_USED_HOSTAGE_NO_MORE_LEFT = 46,
	ALL_HOSTAGES_FOLLOWING_T = 47,
	ALL_HOSTAGES_FOLLOWING_CT = 48,
	HOSTAGE_RESCUED_T = 49,
	HOSTAGE_RESCUED_CT = 50,
	YOU_RESCUED_HOSTAGE = 51,
	YOU_ARE_IN_BOMBSITE_T = 52,
	YOU_ARE_IN_BOMBSITE_CT = 53,
	YOU_ARE_IN_BOMBSITE_T_BOMB = 54,
	ALL_HOSTAGES_RESCUED_T = 55,
	ALL_HOSTAGES_RESCUED_CT = 56,
	YOU_DAMAGED_HOSTAGE = 57,
	YOU_KILLED_HOSTAGE = 58,
	ALL_HOSTAGES_DEAD = 59,
	YOU_HAVE_BEEN_SHOT_AT = 60,
	TIME_RUNNING_OUT_DE_T = 61,
	TIME_RUNNING_OUT_DE_CT = 62,
	TIME_RUNNING_OUT_CS_T = 63,
	TIME_RUNNING_OUT_CS_CT = 64,
	DEFUSING_WITHOUT_KIT = 65,
	BOMB_DEFUSED_T = 66,
	BOMB_DEFUSED_CT = 67,
	YOU_DEFUSED_BOMB = 68,
	BOMB_EXPLODED_T = 69,
	BOMB_EXPLODED_CT = 70,
	ROUND_START_DE_T = 71,
	ROUND_START_DE_CT = 72,
	ROUND_START_CS_T = 73,
	ROUND_START_CS_CT = 74,
	ROUND_OVER = 75,
	ROUND_DRAW = 76,
	CT_WIN = 77,
	T_WIN = 78,
	DEATH_CAMERA_START = 79,
	RADIO_COVER_ME = 80,
	RADIO_YOU_TAKE_THE_POINT = 81,
	RADIO_HOLD_THIS_POSITION = 82,
	RADIO_REGROUP_TEAM = 83,
	RADIO_FOLLOW_ME = 84,
	RADIO_TAKING_FIRE = 85,
	RADIO_GO_GO_GO = 86,
	RADIO_TEAM_FALL_BACK = 87,
	RADIO_STICK_TOGETHER_TEAM = 88,
	RADIO_GET_IN_POSITION_AND_WAIT = 89,
	RADIO_STORM_THE_FRONT = 90,
	RADIO_REPORT_IN_TEAM = 91,
	RADIO_AFFIRMATIVE = 92,
	RADIO_ENEMY_SPOTTED = 93,
	RADIO_NEED_BACKUP = 94,
	RADIO_SECTOR_CLEAR = 95,
	RADIO_IN_POSITION = 96,
	RADIO_REPORTING_IN = 97,
	RADIO_GET_OUT_OF_THERE = 98,
	RADIO_NEGATIVE = 99,
	RADIO_ENEMY_DOWN = 100,
	BUY_NEED_PRIMARY = 101,
	BUY_NEED_PRIMARY_AMMO = 102,
	BUY_NEED_SECONDARY_AMMO = 103,
	BUY_NEED_ARMOR = 104,
	BUY_NEED_DEFUSE_KIT = 105,
	BUY_NEED_GRENADE = 106,
	CAREER_TASK_DONE_MORE_LEFT = 107,
	CAREER_TASK_DONE_ONE_LEFT = 108,
	CAREER_TASK_DONE_ALL_DONE = 109,
	HINT_BEGIN = 110,
	HINT_1 = 111,
	HINT_2 = 112,
	HINT_3 = 113,
	HINT_4 = 114,
	HINT_5 = 115,
	HINT_10 = 116,
	HINT_11 = 117,
	HINT_12 = 118,
	HINT_13 = 119,
	HINT_14 = 120,
	HINT_15 = 121,
	HINT_20 = 122,
	HINT_21 = 123,
	HINT_22 = 124,
	HINT_23 = 125,
	HINT_24 = 126,
	HINT_25 = 127,
	HINT_26 = 128,
	HINT_30 = 129,
	HINT_31 = 130,
	HINT_32 = 131,
	HINT_33 = 132,
	HINT_34 = 133,
	HINT_40 = 134,
	HINT_50 = 135,
	HINT_51 = 136,
	HINT_52 = 137,
	HINT_53 = 138,
	HINT_BOMB_START = 139,
	HINT_60 = 139,
	HINT_61 = 140,
	HINT_BOMB_END = 140,
	HINT_HOSTAGE_START = 141,
	HINT_70 = 141,
	HINT_71 = 142,
	HINT_72 = 143,
	HINT_73 = 144,
	HINT_HOSTAGE_END = 144,
	HINT_END = 145,
	INGAME_HINT_BEGIN = 146,
	INGAME_HINT_1 = 147,
	INGAME_HINT_2 = 148,
	INGAME_HINT_END = 149,
	TUTOR_NUM_MESSAGES = 150,
};

typedef std::map<std::string, TutorMessage *> TutorMessageMap;
typedef TutorMessageMap::iterator TutorMessageMapIter;

struct ClientCorpseStruct
{
	Vector m_position;
	int m_team;
};

typedef std::vector<ClientCorpseStruct *> ClientCorpseList;
typedef ClientCorpseList::iterator ClientCorpseListIter;

class CCSTutor : public CBaseTutor
{
protected:
	struct PlayerDeathStruct
	{
		bool m_hasBeenShown;
		TutorMessageEvent *m_event;
	};

	float m_nextViewableCheckTime;
	TutorMessageMap m_messageMap;
	TutorMessageID m_currentlyShownMessageID;
	float m_currentlyShownMessageCloseTime;
	float m_currentlyShownMessageStartTime;
	float m_currentlyShownMessageMinimumCloseTime;
	TutorMessageEvent *m_currentMessageEvent;
	TutorMessageEvent *m_lastScenarioEvent;
	TutorMessageID m_lastHintShown;
	TutorMessageID m_lastInGameHintShown;
	ClientCorpseList m_clientCorpseList;
	int m_messageTypeMask;
	bool m_haveSpawned;
	CCSTutor::PlayerDeathStruct m_playerDeathInfo[32];

public:
	CCSTutor( void );
	virtual ~CCSTutor( void );
	virtual void TutorThink(float);
	virtual void PurgeMessages( void );

protected:
	void CreateAndAddEventToList(TutorMessageID, CBaseEntity *, CBaseEntity *);
	TutorMessageEvent *CreateTutorMessageEvent(TutorMessageID, CBaseEntity *, CBaseEntity *);
	void AddToEventList(TutorMessageEvent *);
	void DeleteEventFromEventList(TutorMessageEvent *);
	void ClearEventList( void );
	void ClearCurrentEvent(bool, bool);
	void DeleteEvent(TutorMessageEvent *);
	virtual void ShowTutorMessage(TutorMessageEvent *);
	bool ShouldShowMessageEvent(TutorMessageEvent *, float);
	bool ShouldUpdateCurrentMessage(TutorMessageID);
	void ComputeDisplayTimesForMessage( void );
	void UpdateCurrentMessage(TutorMessageEvent *);
	void ConstructMessageAndDisplay( void );
	void LookupHotKey(TutorMessageID, int, wchar_t *, int);
	void CheckForWindowClose(float);
	void CheckForContentUpdate( void );
	bool HasCurrentWindowBeenActiveLongEnough(float);
	void CheckForInterruptingMessageEvent(float);
	void CheckForInactiveEvents(float);
	void CancelEvent(TutorMessageID);
	void ProcessShownDeathsForEvent(TutorMessageEvent *);
	void TransferDeathEvents(TutorMessageEvent *, TutorMessageEvent *);
	TutorMessageEvent *GetTutorMessageUpdateEvent( void );
	bool GetDuplicateMessagesFromEventList(TutorMessageEvent *&, TutorMessageEvent *&);
	virtual void CallEventHandler(GameEventType, CBaseEntity *, CBaseEntity *);
	bool IsBombMap( void );
	bool IsHostageMap( void );
	void HandleWeaponFired(CBaseEntity *, CBaseEntity *);
	void HandleWeaponFiredOnEmpty(CBaseEntity *, CBaseEntity *);
	void HandleWeaponReloaded(CBaseEntity *, CBaseEntity *);
	void HandlePlayerDied(CBaseEntity *, CBaseEntity *);
	void HandlePlayerSpawned(CBaseEntity *, CBaseEntity *);
	void HandleClientCorpseSpawned(CBaseEntity *, CBaseEntity *);
	void HandlePlayerTookDamage(CBaseEntity *, CBaseEntity *);
	void HandlePlayerBlindedByFlashbang(CBaseEntity *, CBaseEntity *);
	void HandleBuyTimeStart(CBaseEntity *, CBaseEntity *);
	void HandlePlayerLeftBuyZone(CBaseEntity *, CBaseEntity *);
	void HandleBombPlanted(CBaseEntity *, CBaseEntity *);
	void HandleRoundStart(CBaseEntity *, CBaseEntity *);
	void HandleBombDefused(CBaseEntity *, CBaseEntity *);
	void HandleBombExploded(CBaseEntity *, CBaseEntity *);
	void HandleHostageUsed(CBaseEntity *, CBaseEntity *);
	void HandleHostageRescued(CBaseEntity *, CBaseEntity *);
	void HandleHostageDamaged(CBaseEntity *, CBaseEntity *);
	void HandleHostageKilled(CBaseEntity *, CBaseEntity *);
	void HandleAllHostagesRescued(CBaseEntity *, CBaseEntity *);
	void HandleBeingShotAt(CBaseEntity *, CBaseEntity *);
	void HandleRoundDraw(CBaseEntity *, CBaseEntity *);
	void HandleCTWin(CBaseEntity *, CBaseEntity *);
	void HandleTWin(CBaseEntity *, CBaseEntity *);
	void HandleDeathCameraStart(CBaseEntity *, CBaseEntity *);
	void HandleBombDefusing(CBaseEntity *, CBaseEntity *);
	void HandleRadioCoverMe(CBaseEntity *, CBaseEntity *);
	void HandleRadioYouTakeThePoint(CBaseEntity *, CBaseEntity *);
	void HandleRadioHoldThisPosition(CBaseEntity *, CBaseEntity *);
	void HandleRadioRegroupTeam(CBaseEntity *, CBaseEntity *);
	void HandleRadioFollowMe(CBaseEntity *, CBaseEntity *);
	void HandleRadioTakingFire(CBaseEntity *, CBaseEntity *);
	void HandleRadioGoGoGo(CBaseEntity *, CBaseEntity *);
	void HandleRadioTeamFallBack(CBaseEntity *, CBaseEntity *);
	void HandleRadioStickTogetherTeam(CBaseEntity *, CBaseEntity *);
	void HandleRadioGetInPositionAndWait(CBaseEntity *, CBaseEntity *);
	void HandleRadioStormTheFront(CBaseEntity *, CBaseEntity *);
	void HandleRadioReportInTeam(CBaseEntity *, CBaseEntity *);
	void HandleRadioAffirmative(CBaseEntity *, CBaseEntity *);
	void HandleRadioEnemySpotted(CBaseEntity *, CBaseEntity *);
	void HandleRadioNeedBackup(CBaseEntity *, CBaseEntity *);
	void HandleRadioSectorClear(CBaseEntity *, CBaseEntity *);
	void HandleRadioInPosition(CBaseEntity *, CBaseEntity *);
	void HandleRadioReportingIn(CBaseEntity *, CBaseEntity *);
	void HandleRadioGetOutOfThere(CBaseEntity *, CBaseEntity *);
	void HandleRadioNegative(CBaseEntity *, CBaseEntity *);
	void HandleRadioEnemyDown(CBaseEntity *, CBaseEntity *);
	void HandleBuyMenuOpenned(CBaseEntity *, CBaseEntity *);
	void HandleAutoBuy(CBaseEntity *, CBaseEntity *);
	void HandleNotBuyingAnything(CBaseEntity *, CBaseEntity *);
	void HandleNeedToBuyPrimaryWeapon(CBaseEntity *, CBaseEntity *);
	void HandleNeedToBuyPrimaryAmmo(CBaseEntity *, CBaseEntity *);
	void HandleNeedToBuySecondaryAmmo(CBaseEntity *, CBaseEntity *);
	void HandleNeedToBuyArmor(CBaseEntity *, CBaseEntity *);
	void HandleNeedToBuyDefuseKit(CBaseEntity *, CBaseEntity *);
	void HandleNeedToBuyGrenade(CBaseEntity *, CBaseEntity *);
	void HandleCareerTaskDone(CBaseEntity *, CBaseEntity *);
	virtual void HandleShotFired(Vector, Vector);
	void GetNumPlayersAliveOnTeams(int &, int &);
	void CheckForBombViewable( void );
	void CheckForLooseWeaponViewable( void );
	void CheckForLooseDefuserViewable( void );
	void CheckForBombsiteViewable( void );
	TutorMessageID CheckForInBombZone( void );
	void CheckForHostageViewable( void );
	void CheckForTimeRunningOut( void );
	void CheckForAllHostagesDead( void );
	bool CheckForAllHostagesFollowingSomeone( void );
	void CheckHintMessages(float);
	void CheckInGameHintMessages(float);
	void CheckExamineMessages(float);
	void CheckForNeedToReload(bool);
	bool CanLocalPlayerBuyStuff( void );
	void CheckBuyZoneMessages( void );
	bool IsBombPlantedInBombsite(CBaseEntity *);
	void ReadTutorMessageFile( void );
	void ApplyPersistentDecay( void );
	virtual TutorMessage *GetTutorMessageDefinition(int);
	CBaseEntity *GetEntityForMessageID(int, CBaseEntity *);
	void ResetPlayerDeathInfo( void );
	void ConstructRecentDeathsList(TeamName, char *, int, TutorMessageEvent *);
};

#endif // TUTOR_CS_TUTOR_H
