#ifndef CS_BOT_MANAGER_H
#define CS_BOT_MANAGER_H

#include "bot.h"
#include "game.h"
#include "bot_profile.h"
#include "nav_area.h"

class CCSBotManager : public CBotManager
{
public:
	enum GameScenarioType
	{
		SCENARIO_DEATHMATCH = 0,
		SCENARIO_DEFUSE_BOMB = 1,
		SCENARIO_RESCUE_HOSTAGES = 2,
		SCENARIO_ESCORT_VIP = 3,
	};

	struct Zone
	{
		CBaseEntity *m_entity;
		CNavArea *m_area[16];
		int m_areaCount;
		Vector m_center;
		bool m_isLegacy;
		int m_index;
		Extent m_extent;
	};

private:
	enum SkillType
	{
		LOW = 0,
		AVERAGE = 1,
		HIGH = 2,
		RANDOM = 3,
	};

	static float m_flNextCVarCheck;
	static bool m_isMapDataLoaded;
	static bool m_isLearningMap;
	static bool m_isAnalysisRequested;
	GameScenarioType m_gameScenario;
	Zone m_zone[4];
	int m_zoneCount;
	bool m_isBombPlanted;
	float m_bombPlantTimestamp;
	float m_earliestBombPlantTimestamp;
	CBasePlayer *m_bombDefuser;
	EHANDLE m_looseBomb;
	CNavArea *m_looseBombArea;
	bool m_isRoundOver;
	float m_radioMsgTimestamp[24][2];
	float m_lastSeenEnemyTimestamp;
	float m_roundStartTimestamp;
	bool m_isDefenseRushing;
	static NavEditCmdType m_editCmd;
	unsigned int m_navPlace;
	CountdownTimer m_respawnTimer;
	bool m_isRespawnStarted;
	bool m_canRespawn;
	bool m_bServerActive;

public:
	CCSBotManager( void );
	virtual void ClientDisconnect(CBasePlayer *);
	virtual BOOL ClientCommand(CBasePlayer *, const char *);
	virtual void ServerActivate( void );
	virtual void ServerDeactivate( void );
	virtual void ServerCommand(const char *);
	virtual void AddServerCommand(const char *);
	virtual void AddServerCommands( void );
	virtual void RestartRound( void );
	virtual void StartFrame( void );
	virtual void OnEvent( GameEventType, CBaseEntity * = NULL, CBaseEntity * = NULL );
	virtual unsigned int GetPlayerPriority(CBasePlayer *) const;
	virtual bool IsImportantPlayer(CBasePlayer *) const;
	void ValidateMapData( void );
	bool IsLearningMap( void ) const { return m_isLearningMap; }
	void SetLearningMapFlag( void ) { m_isLearningMap = true; }
	bool IsAnalysisRequested( void ) const { return m_isAnalysisRequested; }
	void RequestAnalysis( void ) { m_isAnalysisRequested = true; }
	void AckAnalysisRequest( void ) { m_isAnalysisRequested = false; }
	static BotDifficultyType GetDifficultyLevel( void )
	{
		if ( cv_bot_difficulty.value < 0.9f )
			return BOT_EASY;
		if ( cv_bot_difficulty.value < 1.9f )
			return BOT_NORMAL;
		if ( cv_bot_difficulty.value < 2.9f )
			return BOT_HARD;
		return BOT_EXPERT;
	}
	GameScenarioType GetScenario( void ) const { return m_gameScenario; }
	const Zone *GetZone( int i ) const { return &m_zone[i]; }
	const Zone *GetZone(const Vector *) const;
	const Zone *GetClosestZone(const Vector *) const;
	const Zone *GetClosestZone( const CBaseEntity *entity ) const { return GetClosestZone( &entity->pev->origin ); }
	int GetZoneCount( void ) const { return m_zoneCount; }
	const Vector *GetRandomPositionInZone(const Zone *) const;
	CNavArea *GetRandomAreaInZone(const Zone *) const;
	template <typename CostFunctor>
	const Zone *GetClosestZone( CNavArea *startArea, CostFunctor costFunc, float *travelDistance = NULL ) const
	{
		const Zone *closeZone = NULL;
		float closeDist = 1e8f;

		if ( !startArea )
			return NULL;

		for ( int i = 0; i < m_zoneCount; ++i )
		{
			if ( m_zone[i].m_areaCount == 0 )
				continue;

			float dist = NavAreaTravelDistance( startArea, m_zone[i].m_area[0], costFunc );
			if ( dist < closeDist )
			{
				closeDist = dist;
				closeZone = &m_zone[i];
			}
		}

		if ( travelDistance )
			*travelDistance = closeDist;
		return closeZone;
	}

	const Zone *GetRandomZone( void ) const
	{
		if ( !m_zoneCount )
			return NULL;
		return &m_zone[RANDOM_LONG( 0, m_zoneCount - 1 )];
	}
	bool IsBombPlanted( void ) const { return m_isBombPlanted; }
	float GetBombPlantTimestamp( void ) const { return m_bombPlantTimestamp; }
	bool IsTimeToPlantBomb( void ) const { return gpGlobals->time >= m_earliestBombPlantTimestamp; }
	CBasePlayer *GetBombDefuser( void ) const { return m_bombDefuser; }
	float GetBombTimeLeft( void ) const;
	CBaseEntity *GetLooseBomb( void ) { return m_looseBomb; }
	CNavArea *GetLooseBombArea( void ) const { return m_looseBombArea; }
	void SetLooseBomb(CBaseEntity *);
	float GetRadioMessageTimestamp(GameEventType, int) const;
	float GetRadioMessageInterval(GameEventType, int) const;
	void SetRadioMessageTimestamp(GameEventType, int);
	void ResetRadioMessageTimestamps( void );
	float GetLastSeenEnemyTimestamp( void ) const;
	void SetLastSeenEnemyTimestamp( void ) { m_lastSeenEnemyTimestamp = gpGlobals->time; }
	float GetRoundStartTime( void ) const { return m_roundStartTimestamp; }
	float GetElapsedRoundTime( void ) const { return gpGlobals->time - m_roundStartTimestamp; }
	bool AllowRogues( void ) const { return cv_bot_allow_rogues.value > 0.0f; }
	bool AllowPistols( void ) const { return cv_bot_allow_pistols.value > 0.0f; }
	bool AllowShotguns( void ) const { return cv_bot_allow_shotguns.value > 0.0f; }
	bool AllowSubMachineGuns( void ) const { return cv_bot_allow_sub_machine_guns.value > 0.0f; }
	bool AllowRifles( void ) const { return cv_bot_allow_rifles.value > 0.0f; }
	bool AllowMachineGuns( void ) const { return cv_bot_allow_machine_guns.value > 0.0f; }
	bool AllowGrenades( void ) const { return cv_bot_allow_grenades.value > 0.0f; }
	bool AllowSnipers( void ) const { return cv_bot_allow_snipers.value > 0.0f; }
	bool AllowTacticalShield( void ) const { return cv_bot_allow_shield.value > 0.0f; }
	bool AllowFriendlyFireDamage( void ) const { return friendlyfire.value > 0.0f; }
	bool IsWeaponUseable(CBasePlayerItem *);
	bool IsDefenseRushing( void ) const { return m_isDefenseRushing; }
	bool IsOnDefense(const CBasePlayer *) const;
	bool IsOnOffense(const CBasePlayer *) const;
	bool IsRoundOver( void ) const { return m_isRoundOver; }
	unsigned int GetNavPlace( void ) const { return m_navPlace; }
	void SetNavPlace( unsigned int place ) { m_navPlace = place; }

private:
	static void MonitorBotCVars( void );
	static void MaintainBotQuota( void );
	static const char *GetRandomBotName(SkillType);
	static bool AddBot(const BotProfile *, BotProfileTeamType);
	static bool BotAddCommand(BotProfileTeamType, bool);
};

inline CCSBotManager *TheCSBots( void )
{
	return static_cast<CCSBotManager *>( TheBots );
}

#endif // CS_BOT_MANAGER_H
