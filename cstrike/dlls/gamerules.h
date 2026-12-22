#ifndef GAMERULES_H
#define GAMERULES_H

#include "voice_gamemgr.h"

class CBasePlayerItem;
class CBasePlayer;
class CItem;
class CBasePlayerAmmo;

// weapon respawning return codes
enum
{
	GR_NONE = 0,

	GR_WEAPON_RESPAWN_YES,
	GR_WEAPON_RESPAWN_NO,

	GR_AMMO_RESPAWN_YES,
	GR_AMMO_RESPAWN_NO,

	GR_ITEM_RESPAWN_YES,
	GR_ITEM_RESPAWN_NO,

	GR_PLR_DROP_GUN_ALL,
	GR_PLR_DROP_GUN_ACTIVE,
	GR_PLR_DROP_GUN_NO,

	GR_PLR_DROP_AMMO_ALL,
	GR_PLR_DROP_AMMO_ACTIVE,
	GR_PLR_DROP_AMMO_NO,
};

// Player relationship return codes
enum
{
	GR_NOTTEAMMATE = 0,
	GR_TEAMMATE,
	GR_ENEMY,
	GR_ALLY,
	GR_NEUTRAL,
};

class CGameRules
{
public:
	BOOL m_bFreezePeriod;
	BOOL m_bBombDropped;

	virtual void RefreshSkillData( void );
	virtual void Think( void ) = 0;
	virtual BOOL IsAllowedToSpawn(CBaseEntity *) = 0;
	virtual BOOL FAllowFlashlight( void ) = 0;
	virtual BOOL FShouldSwitchWeapon(CBasePlayer *, CBasePlayerItem *) = 0;
	virtual BOOL GetNextBestWeapon(CBasePlayer *, CBasePlayerItem *) = 0;
	virtual BOOL IsMultiplayer( void ) = 0;
	virtual BOOL IsDeathmatch( void ) = 0;
	virtual BOOL IsTeamplay( void ) { return FALSE; }
	virtual BOOL IsCoOp( void ) = 0;
	virtual const char *GetGameDescription( void ) { return "Counter-Strike"; }
	virtual BOOL ClientConnected(edict_t *, const char *, const char *, char *) = 0;
	virtual void InitHUD(CBasePlayer *) = 0;
	virtual void ClientDisconnected(edict_t *) = 0;
	virtual void UpdateGameMode(CBasePlayer *) { }
	virtual float FlPlayerFallDamage(CBasePlayer *) = 0;
	virtual BOOL FPlayerCanTakeDamage(CBasePlayer *, CBaseEntity *) { return TRUE; }
	virtual BOOL ShouldAutoAim(CBasePlayer *, edict_t *) { return TRUE; }
	virtual void PlayerSpawn(CBasePlayer *) = 0;
	virtual void PlayerThink(CBasePlayer *) = 0;
	virtual BOOL FPlayerCanRespawn(CBasePlayer *) = 0;
	virtual float FlPlayerSpawnTime(CBasePlayer *) = 0;
	virtual edict_t *GetPlayerSpawnSpot(CBasePlayer *);
	virtual BOOL AllowAutoTargetCrosshair( void ) { return TRUE; }
	virtual BOOL ClientCommand_DeadOrAlive(CBasePlayer *, const char *) { return FALSE; }
	virtual BOOL ClientCommand(CBasePlayer *, const char *) { return FALSE; }
	virtual void ClientUserInfoChanged(CBasePlayer *, char *) { }
	virtual int IPointsForKill(CBasePlayer *, CBasePlayer *) = 0;
	virtual void PlayerKilled(CBasePlayer *, entvars_t *, entvars_t *) = 0;
	virtual void DeathNotice(CBasePlayer *, entvars_t *, entvars_t *) = 0;
	virtual BOOL CanHavePlayerItem(CBasePlayer *, CBasePlayerItem *);
	virtual void PlayerGotWeapon(CBasePlayer *, CBasePlayerItem *) = 0;
	virtual int WeaponShouldRespawn(CBasePlayerItem *) = 0;
	virtual float FlWeaponRespawnTime(CBasePlayerItem *) = 0;
	virtual float FlWeaponTryRespawn(CBasePlayerItem *) = 0;
	virtual Vector VecWeaponRespawnSpot(CBasePlayerItem *) = 0;
	virtual BOOL CanHaveItem(CBasePlayer *, CItem *) = 0;
	virtual void PlayerGotItem(CBasePlayer *, CItem *) = 0;
	virtual int ItemShouldRespawn(CItem *) = 0;
	virtual float FlItemRespawnTime(CItem *) = 0;
	virtual Vector VecItemRespawnSpot(CItem *) = 0;
	virtual BOOL CanHaveAmmo(CBasePlayer *, const char *, int);
	virtual void PlayerGotAmmo(CBasePlayer *, char *, int) = 0;
	virtual int AmmoShouldRespawn(CBasePlayerAmmo *) = 0;
	virtual float FlAmmoRespawnTime(CBasePlayerAmmo *) = 0;
	virtual Vector VecAmmoRespawnSpot(CBasePlayerAmmo *) = 0;
	virtual float FlHealthChargerRechargeTime( void ) = 0;
	virtual float FlHEVChargerRechargeTime( void ) { return 0; }
	virtual int DeadPlayerWeapons(CBasePlayer *) = 0;
	virtual int DeadPlayerAmmo(CBasePlayer *) = 0;
	virtual const char *GetTeamID(CBaseEntity *) = 0;
	virtual int PlayerRelationship(CBasePlayer *, CBaseEntity *) = 0;
	virtual int GetTeamIndex(const char *) { return -1; }
	virtual const char *GetIndexedTeamName(int) { return ""; }
	virtual BOOL IsValidTeam(const char *) { return TRUE; }
	virtual void ChangePlayerTeam(CBasePlayer *, const char *, BOOL, BOOL) { }
	virtual const char *SetDefaultPlayerTeam(CBasePlayer *) { return ""; }
	virtual BOOL PlayTextureSounds( void ) { return TRUE; }
	virtual BOOL FAllowMonsters( void ) = 0;
	virtual void EndMultiplayerGame( void ) { }
	virtual BOOL IsFreezePeriod( void ) { return m_bFreezePeriod; }
	virtual void ServerDeactivate( void ) { }
	virtual void CheckMapConditions( void ) { }
};


class CHalfLifeRules : public CGameRules
{
public:
	CHalfLifeRules( void );
	virtual void Think( void );
	virtual BOOL IsAllowedToSpawn(CBaseEntity *);
	virtual BOOL FAllowFlashlight( void ) { return TRUE; }
	virtual BOOL FShouldSwitchWeapon(CBasePlayer *, CBasePlayerItem *);
	virtual BOOL GetNextBestWeapon(CBasePlayer *, CBasePlayerItem *);
	virtual BOOL IsMultiplayer( void );
	virtual BOOL IsDeathmatch( void );
	virtual BOOL IsCoOp( void );
	virtual BOOL ClientConnected(edict_t *, const char *, const char *, char *);
	virtual void InitHUD(CBasePlayer *);
	virtual void ClientDisconnected(edict_t *);
	virtual float FlPlayerFallDamage(CBasePlayer *);
	virtual void PlayerSpawn(CBasePlayer *);
	virtual void PlayerThink(CBasePlayer *);
	virtual BOOL FPlayerCanRespawn(CBasePlayer *);
	virtual float FlPlayerSpawnTime(CBasePlayer *);
	virtual BOOL AllowAutoTargetCrosshair( void );
	virtual int IPointsForKill(CBasePlayer *, CBasePlayer *);
	virtual void PlayerKilled(CBasePlayer *, entvars_t *, entvars_t *);
	virtual void DeathNotice(CBasePlayer *, entvars_t *, entvars_t *);
	virtual void PlayerGotWeapon(CBasePlayer *, CBasePlayerItem *);
	virtual int WeaponShouldRespawn(CBasePlayerItem *);
	virtual float FlWeaponRespawnTime(CBasePlayerItem *);
	virtual float FlWeaponTryRespawn(CBasePlayerItem *);
	virtual Vector VecWeaponRespawnSpot(CBasePlayerItem *);
	virtual edict_t *GetPlayerSpawnSpot(CBasePlayer *);
	virtual BOOL CanHaveItem(CBasePlayer *, CItem *);
	virtual void PlayerGotItem(CBasePlayer *, CItem *);
	virtual int ItemShouldRespawn(CItem *);
	virtual float FlItemRespawnTime(CItem *);
	virtual Vector VecItemRespawnSpot(CItem *);
	virtual void PlayerGotAmmo(CBasePlayer *, char *, int);
	virtual int AmmoShouldRespawn(CBasePlayerAmmo *);
	virtual float FlAmmoRespawnTime(CBasePlayerAmmo *);
	virtual Vector VecAmmoRespawnSpot(CBasePlayerAmmo *);
	virtual float FlHealthChargerRechargeTime( void );
	virtual int DeadPlayerWeapons(CBasePlayer *);
	virtual int DeadPlayerAmmo(CBasePlayer *);
	virtual BOOL FAllowMonsters( void );
	virtual const char *GetTeamID(CBaseEntity *) { return ""; }
	virtual int PlayerRelationship(CBasePlayer *, CBaseEntity *);
};


class CHalfLifeMultiplay : public CGameRules
{
public:
	CVoiceGameMgr m_VoiceGameMgr;
	float m_fTeamCount;
	float m_flCheckWinConditions;
	float m_fRoundCount;
	int m_iRoundTime;
	int m_iRoundTimeSecs;
	int m_iIntroRoundTime;
	float m_fIntroRoundCount;
	int m_iAccountTerrorist;
	int m_iAccountCT;
	int m_iNumTerrorist;
	int m_iNumCT;
	int m_iNumSpawnableTerrorist;
	int m_iNumSpawnableCT;
	int m_iSpawnPointCount_Terrorist;
	int m_iSpawnPointCount_CT;
	int m_iHostagesRescued;
	int m_iHostagesTouched;
	int m_iRoundWinStatus;
	short int m_iNumCTWins;
	short int m_iNumTerroristWins;
	bool m_bTargetBombed;
	bool m_bBombDefused;
	bool m_bMapHasBombTarget;
	bool m_bMapHasBombZone;
	bool m_bMapHasBuyZone;
	bool m_bMapHasRescueZone;
	bool m_bMapHasEscapeZone;
	int m_iMapHasVIPSafetyZone;
	int m_bMapHasCameras;
	int m_iC4Timer;
	int m_iC4Guy;
	int m_iLoserBonus;
	int m_iNumConsecutiveCTLoses;
	int m_iNumConsecutiveTerroristLoses;
	float m_fMaxIdlePeriod;
	int m_iLimitTeams;
	bool m_bLevelInitialized;
	bool m_bRoundTerminating;
	bool m_bCompleteReset;
	float m_flRequiredEscapeRatio;
	int m_iNumEscapers;
	int m_iHaveEscaped;
	bool m_bCTCantBuy;
	bool m_bTCantBuy;
	float m_flBombRadius;
	int m_iConsecutiveVIP;
	int m_iTotalGunCount;
	int m_iTotalGrenadeCount;
	int m_iTotalArmourCount;
	int m_iUnBalancedRounds;
	int m_iNumEscapeRounds;
	int m_iMapVotes[100];
	int m_iLastPick;
	int m_iMaxMapTime;
	int m_iMaxRounds;
	int m_iTotalRoundsPlayed;
	int m_iMaxRoundsWon;
	int m_iStoredSpectValue;
	float m_flForceCameraValue;
	float m_flForceChaseCamValue;
	float m_flFadeToBlackValue;
	CBasePlayer *m_pVIP;
	CBasePlayer *VIPQueue[5];

protected:
	float m_flIntermissionEndTime;
	float m_flIntermissionStartTime;
	BOOL m_iEndIntermissionButtonHit;
	float m_tmNextPeriodicThink;
	bool m_bFirstConnected;
	bool m_bInCareerGame;
	float m_fCareerRoundMenuTime;
	int m_iCareerMatchWins;
	int m_iRoundWinDifference;
	float m_fCareerMatchMenuTime;
	bool m_bSkipSpawn;

public:
	CHalfLifeMultiplay( void );
	virtual void Think( void );
	virtual void RefreshSkillData( void );
	virtual BOOL IsAllowedToSpawn(CBaseEntity *);
	virtual BOOL FAllowFlashlight( void );
	virtual BOOL FShouldSwitchWeapon(CBasePlayer *, CBasePlayerItem *);
	virtual BOOL GetNextBestWeapon(CBasePlayer *, CBasePlayerItem *);
	virtual BOOL IsMultiplayer( void );
	virtual BOOL IsDeathmatch( void );
	virtual BOOL IsCoOp( void );
	BOOL IsCareer( void );
	void QueueCareerRoundEndMenu(float, int);
	void SetCareerMatchLimit(int, int);
	bool IsInCareerRound( void );
	void CareerRestart( void );
	bool ShouldSkipSpawn( void ) const { return m_bSkipSpawn; }
	void MarkSpawnSkipped( void ) { m_bSkipSpawn = false; }
	virtual BOOL ClientConnected(edict_t *, const char *, const char *, char *);
	virtual void InitHUD(CBasePlayer *);
	virtual void ClientDisconnected(edict_t *);
	virtual void UpdateGameMode(CBasePlayer *);
	virtual float FlPlayerFallDamage(CBasePlayer *);
	virtual BOOL FPlayerCanTakeDamage(CBasePlayer *, CBaseEntity *);
	virtual void PlayerSpawn(CBasePlayer *);
	virtual void PlayerThink(CBasePlayer *);
	virtual BOOL FPlayerCanRespawn(CBasePlayer *);
	virtual float FlPlayerSpawnTime(CBasePlayer *);
	virtual edict_t *GetPlayerSpawnSpot(CBasePlayer *);
	virtual BOOL AllowAutoTargetCrosshair( void );
	virtual int IPointsForKill(CBasePlayer *, CBasePlayer *);
	virtual void PlayerKilled(CBasePlayer *, entvars_t *, entvars_t *);
	virtual void DeathNotice(CBasePlayer *, entvars_t *, entvars_t *);
	virtual void PlayerGotWeapon(CBasePlayer *, CBasePlayerItem *);
	virtual BOOL CanHavePlayerItem(CBasePlayer *, CBasePlayerItem *);
	virtual int WeaponShouldRespawn(CBasePlayerItem *);
	virtual float FlWeaponRespawnTime(CBasePlayerItem *);
	virtual float FlWeaponTryRespawn(CBasePlayerItem *);
	virtual Vector VecWeaponRespawnSpot(CBasePlayerItem *);
	virtual BOOL CanHaveItem(CBasePlayer *, CItem *);
	virtual void PlayerGotItem(CBasePlayer *, CItem *);
	virtual int ItemShouldRespawn(CItem *);
	virtual float FlItemRespawnTime(CItem *);
	virtual Vector VecItemRespawnSpot(CItem *);
	virtual void PlayerGotAmmo(CBasePlayer *, char *, int);
	virtual int AmmoShouldRespawn(CBasePlayerAmmo *);
	virtual float FlAmmoRespawnTime(CBasePlayerAmmo *);
	virtual Vector VecAmmoRespawnSpot(CBasePlayerAmmo *);
	virtual float FlHealthChargerRechargeTime( void );
	virtual float FlHEVChargerRechargeTime( void );
	virtual int DeadPlayerWeapons(CBasePlayer *);
	virtual int DeadPlayerAmmo(CBasePlayer *);
	virtual const char *GetTeamID(CBaseEntity *) { return ""; }
	virtual int PlayerRelationship(CBasePlayer *, CBaseEntity *);
	virtual BOOL PlayTextureSounds( void ) { return FALSE; }
	virtual BOOL FAllowMonsters( void );
	virtual void EndMultiplayerGame( void ) { GoToIntermission(); }
	virtual void ServerDeactivate( void );
	virtual BOOL ClientCommand_DeadOrAlive(CBasePlayer *, const char *);
	virtual BOOL ClientCommand(CBasePlayer *, const char *);
	virtual void ClientUserInfoChanged(CBasePlayer *, char *);
	void PlayerJoinedTeam(CBasePlayer *);
	virtual void CleanUpMap( void );
	virtual void RestartRound( void );
	virtual void CheckWinConditions( void );
	virtual void CheckMapConditions( void );
	virtual void RemoveGuns( void );
	virtual void GiveC4( void );
	float TimeRemaining( void ) { return m_iRoundTimeSecs - gpGlobals->time + m_fRoundCount; }
	BOOL TeamFull(int);
	BOOL TeamStacked(int, int);
	bool IsVIPQueueEmpty( void );
	bool AddToVIPQueue(CBasePlayer *);
	void PickNextVIP( void );
	void StackVIPQueue( void );
	void ResetCurrentVIP( void );
	void BalanceTeams( void );
	void SwapAllPlayers( void );
	void UpdateTeamScores( void );
	void DisplayMaps(CBasePlayer *, int);
	void ResetAllMapVotes( void );
	void ProcessMapVote(CBasePlayer *, int);
	BOOL IsThereABomber( void );
	BOOL IsThereABomb( void );
	bool IsMatchStarted( void );

protected:
	virtual void ChangeLevel( void );
	virtual void GoToIntermission( void );
	void SendMOTDToClient(edict_t *);

private:
	bool HasRoundTimeExpired( void );
	bool IsBombPlanted( void );
	void MarkLivingPlayersOnTeamAsNotReceivingMoneyNextRound(int);
};


class CHalfLifeTraining : public CHalfLifeMultiplay
{
public:
	float FillAccountTime;
	float ServerRestartTime;
	BOOL fInBuyArea;
	BOOL fVisitedBuyArea;
	bool fVGUIMenus;

	void HostageDied( void );
	bool PlayerCanBuy(CBasePlayer *);
	CHalfLifeTraining( void );
	virtual BOOL IsMultiplayer( void ) { return FALSE; }
	virtual BOOL IsDeathmatch( void );
	virtual void InitHUD(CBasePlayer *);
	virtual edict_t *GetPlayerSpawnSpot(CBasePlayer *);
	virtual void PlayerSpawn(CBasePlayer *);
	virtual BOOL ItemShouldRespawn(CItem *);
	virtual BOOL FPlayerCanRespawn(CBasePlayer *);
	virtual void PlayerThink(CBasePlayer *);
	virtual void PlayerKilled(CBasePlayer *, entvars_t *, entvars_t *);
	virtual void CheckWinConditions( void );
	virtual void CheckMapConditions( void ) { }
};


char *MP_COM_GetToken( void );
char *MP_COM_Parse( char *data );
int MP_COM_TokenWaiting( char *buffer );

extern CGameRules *g_pGameRules;
CGameRules *InstallGameRules( void );

#endif // GAMERULES_H
