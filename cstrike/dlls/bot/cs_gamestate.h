#ifndef CS_GAMESTATE_H
#define CS_GAMESTATE_H

#include "bot_util.h"
#include "GameEvent.h"

class CCSBot;
class CHostage;

class CSGameState
{
public:
	enum { UNKNOWN = -1 };

	enum BombState
	{
		MOVING = 0,
		LOOSE = 1,
		PLANTED = 2,
		DEFUSED = 3,
		EXPLODED = 4,
	};

	enum ValidateStatusType
	{
		NO_CHANGE = 0,
		HOSTAGE_DIED = 1,
		HOSTAGE_GONE = 2,
		HOSTAGES_ALL_GONE = 4,
	};

	struct HostageInfo
	{
		CHostage *hostage;
		Vector knownPos;
		bool isValid;
		bool isAlive;
		bool isFree;
	};

private:
	CCSBot *m_owner;
	bool m_isRoundOver;
	CSGameState::BombState m_bombState;
	IntervalTimer m_lastSawBomber;
	Vector m_bomberPos;
	IntervalTimer m_lastSawLooseBomb;
	Vector m_looseBombPos;
	bool m_isBombsiteClear[4];
	int m_bombsiteSearchOrder[4];
	int m_bombsiteCount;
	int m_bombsiteSearchIndex;
	int m_plantedBombsite;
	bool m_isPlantedBombPosKnown;
	Vector m_plantedBombPos;
	CSGameState::HostageInfo m_hostage[12];
	int m_hostageCount;
	CountdownTimer m_validateInterval;
	bool m_allHostagesRescued;
	bool m_haveSomeHostagesBeenTaken;

public:
	CSGameState(CCSBot *);
	void Reset( void );
	void OnEvent(GameEventType, CBaseEntity *, CBaseEntity *);
	bool IsRoundOver( void ) const;
	bool IsBombMoving( void ) const { return GetBombState() == MOVING; }
	bool IsBombLoose( void ) const { return GetBombState() == LOOSE; }
	bool IsBombPlanted( void ) const { return GetBombState() == PLANTED; }
	bool IsBombDefused( void ) const { return GetBombState() == DEFUSED; }
	bool IsBombExploded( void ) const { return GetBombState() == EXPLODED; }
	void UpdateLooseBomb(const Vector *);
	float TimeSinceLastSawLooseBomb( void ) const;
	bool IsLooseBombLocationKnown( void ) const;
	void UpdateBomber(const Vector *);
	float TimeSinceLastSawBomber( void ) const;
	void UpdatePlantedBomb(const Vector *);
	bool IsPlantedBombLocationKnown( void ) const;
	void MarkBombsiteAsPlanted(int);
	int GetPlantedBombsite( void ) const;
	bool IsAtPlantedBombsite( void ) const;
	int GetNextBombsiteToSearch( void );
	bool IsBombsiteClear(int) const;
	void ClearBombsite(int);
	const Vector *GetBombPosition( void ) const;
	CHostage *GetNearestFreeHostage(Vector *) const;
	const Vector *GetRandomFreeHostagePosition( void ) const;
	bool AreAllHostagesBeingRescued( void ) const;
	bool AreAllHostagesGone( void ) const;
	void AllHostagesGone( void );
	bool HaveSomeHostagesBeenTaken( void ) const { return m_haveSomeHostagesBeenTaken; }
	void HostageWasTaken( void ) { m_haveSomeHostagesBeenTaken = true; }
	CHostage *GetNearestVisibleFreeHostage( void ) const;
	unsigned char ValidateHostagePositions( void );

private:
	void SetBombState(CSGameState::BombState);
	CSGameState::BombState GetBombState( void ) const { return m_bombState; }
	CBaseEntity *GetNearestHostage( void ) const;
	void InitializeHostageInfo( void );
};

#endif // CS_GAMESTATE_H
