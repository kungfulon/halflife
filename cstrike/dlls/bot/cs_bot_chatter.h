#ifndef CS_BOT_CHATTER_H
#define CS_BOT_CHATTER_H

#include "bot.h"
#include "nav.h"
#include "cs_gamestate.h"

#undef min
#undef max
#include <vector>
#include "minmax.h"

typedef unsigned int PlaceCriteria;
typedef unsigned int CountCriteria;
#define ANY_COUNT 0xFFFF

class CCSBot;

class BotMeme
{
public:
	void Transmit(CCSBot *) const;
	virtual void Interpret( CCSBot *, CCSBot * ) const = 0;
};


class BotHelpMeme : public BotMeme
{
	Place m_place;

public:
	BotHelpMeme( Place place ) : m_place( place ) {}
	virtual void Interpret(CCSBot *, CCSBot *) const;
};


class BotBombsiteStatusMeme : public BotMeme
{
public:
	enum StatusType
	{
		CLEAR = 0,
		PLANTED = 1,
	};

private:
	int m_zoneIndex;
	BotBombsiteStatusMeme::StatusType m_status;

public:
	BotBombsiteStatusMeme( int zoneIndex, StatusType status ) : m_zoneIndex( zoneIndex ), m_status( status ) {}
	virtual void Interpret(CCSBot *, CCSBot *) const;
};


class BotBombStatusMeme : public BotMeme
{
	CSGameState::BombState m_state;
	Vector m_pos;

public:
	BotBombStatusMeme( CSGameState::BombState state, const Vector *pos ) { m_state = state; m_pos = *pos; }
	virtual void Interpret(CCSBot *, CCSBot *) const;
};


class BotFollowMeme : public BotMeme
{
public:
	virtual void Interpret(CCSBot *, CCSBot *) const;
};


class BotDefendHereMeme : public BotMeme
{
	Vector m_pos;

public:
	BotDefendHereMeme( const Vector *pos ) { m_pos = *pos; }
	virtual void Interpret(CCSBot *, CCSBot *) const;
};


class BotWhereBombMeme : public BotMeme
{
public:
	virtual void Interpret(CCSBot *, CCSBot *) const;
};


class BotRequestReportMeme : public BotMeme
{
public:
	virtual void Interpret(CCSBot *, CCSBot *) const;
};


class BotAllHostagesGoneMeme : public BotMeme
{
public:
	virtual void Interpret(CCSBot *, CCSBot *) const;
};


class BotHostageBeingTakenMeme : public BotMeme
{
public:
	virtual void Interpret(CCSBot *, CCSBot *) const;
};


class BotSpeakable
{
public:
	char *m_phrase;
	float m_duration;
	PlaceCriteria m_place;
	CountCriteria m_count;

	BotSpeakable( void );
	~BotSpeakable( void );
};

typedef std::vector<BotSpeakable *> BotSpeakableVector;
typedef std::vector<BotSpeakableVector *> BotVoiceBankVector;

class BotPhrase
{
	friend class BotPhraseManager;

	char *m_name;
	Place m_id;
	bool m_isPlace;
	GameEventType m_radioEvent;
	bool m_isImportant;
	BotVoiceBankVector m_voiceBank;
	std::vector<int> m_count;
	mutable std::vector<int> m_index;
	int m_numVoiceBanks;
	mutable PlaceCriteria m_placeCriteria;
	mutable CountCriteria m_countCriteria;

public:
	char *GetSpeakable(int, float *) const;
	void ClearCriteria( void ) const { m_placeCriteria = ANY_PLACE; m_countCriteria = ANY_COUNT; }
	void SetPlaceCriteria( PlaceCriteria place ) const { m_placeCriteria = place; }
	void SetCountCriteria( CountCriteria count ) const { m_countCriteria = count; }
	const char *GetName( void ) const { return m_name; }
	const unsigned int GetID( void ) const { return m_id; }
	GameEventType GetRadioEquivalent( void ) const { return m_radioEvent; }
	bool IsImportant( void ) const { return m_isImportant; }
	bool IsPlace( void ) const { return m_isPlace; }
	void Randomize( void );

private:
	BotPhrase(unsigned int, bool);
	~BotPhrase( void );
	void InitVoiceBank(int);
};


typedef std::list<BotPhrase *> BotPhraseList;

class BotPhraseManager
{
	struct PlaceTimeInfo
	{
		Place placeID;
		IntervalTimer timer;
	};

	BotPhraseList m_list;
	BotPhraseList m_placeList;
	mutable PlaceTimeInfo m_placeStatementHistory[64];
	mutable int m_placeCount;

public:
	BotPhraseManager( void );
	~BotPhraseManager( void );
	bool Initialize(const char *, int);
	void OnRoundRestart( void );
	void OnMapChange( void );
	unsigned int NameToID(const char *) const;
	const char *IDToName(unsigned int) const;
	const BotPhrase *GetPhrase(const char *) const;
	const BotPhrase *GetPlace(const char *) const;
	const BotPhrase *GetPlace(unsigned int) const;
	const BotPhraseList *GetPlaceList( void ) const { return &m_placeList; }
	float GetPlaceStatementInterval(Place) const;
	void ResetPlaceStatementInterval(Place);

private:
	int FindPlaceIndex(Place) const;
};

inline int BotPhraseManager::FindPlaceIndex( Place where ) const
{
	int i;
	for ( i = 0; i < m_placeCount; ++i )
		if ( m_placeStatementHistory[i].placeID == where )
			return i;

	if ( m_placeCount >= 64 )
		return -1;

	// The current server advances the count twice, storing the new ID
	// and invalidating the timer in the following slot.
	m_placeStatementHistory[++m_placeCount].placeID = where;
	m_placeStatementHistory[++m_placeCount].timer.Invalidate();
	return m_placeCount - 1;
}

inline float BotPhraseManager::GetPlaceStatementInterval( Place place ) const
{
	int index = FindPlaceIndex( place );
	if ( index < 0 || index >= m_placeCount )
		return 1.0e8f;
	return m_placeStatementHistory[index].timer.GetElapsedTime();
}

inline void BotPhraseManager::ResetPlaceStatementInterval( Place place )
{
	int index = FindPlaceIndex( place );
	if ( index < 0 || index >= m_placeCount )
		return;
	m_placeStatementHistory[index].timer.Reset();
}

extern BotPhraseManager *TheBotPhrases;
extern const Vector *GetRandomSpotAtPlace( Place place );

class BotStatement;

enum BotStatementType
{
	REPORT_VISIBLE_ENEMIES = 0,
	REPORT_ENEMY_ACTION = 1,
	REPORT_MY_CURRENT_TASK = 2,
	REPORT_MY_INTENTION = 3,
	REPORT_CRITICAL_EVENT = 4,
	REPORT_REQUEST_HELP = 5,
	REPORT_REQUEST_INFORMATION = 6,
	REPORT_ROUND_END = 7,
	REPORT_MY_PLAN = 8,
	REPORT_INFORMATION = 9,
	REPORT_EMOTE = 10,
	REPORT_ACKNOWLEDGE = 11,
	REPORT_ENEMIES_REMAINING = 12,
	REPORT_FRIENDLY_FIRE = 13,
	REPORT_KILLED_FRIEND = 14,
	NUM_BOT_STATEMENT_TYPES = 15,
};

struct BotChatterInterface;

class BotStatement
{
	friend struct BotChatterInterface;
public:
	enum ConditionType
	{
		IS_IN_COMBAT = 0,
		RADIO_SILENCE = 1,
		ENEMIES_REMAINING = 2,
		NUM_CONDITIONS = 3,
	};

	enum ContextType
	{
		CURRENT_ENEMY_COUNT = 0,
		REMAINING_ENEMY_COUNT = 1,
		SHORT_DELAY = 2,
		LONG_DELAY = 3,
		ACCUMULATE_ENEMIES_DELAY = 4,
	};

private:
	BotChatterInterface *m_chatter;
	BotStatement *m_next;
	BotStatement *m_prev;
	BotStatementType m_type;
	int m_subject;
	Place m_place;
	BotMeme *m_meme;
	float m_timestamp;
	float m_startTime;
	float m_expireTime;
	float m_speakTimestamp;
	bool m_isSpeaking;
	float m_nextTime;
	enum { MAX_PHRASES = 4 };
	struct
	{
		bool isPhrase;
		union
		{
			const BotPhrase *phrase;
			ContextType context;
		};
	} m_statement[MAX_PHRASES];

	enum { MAX_CONDITIONS = 4 };
	ConditionType m_condition[MAX_CONDITIONS];
	int m_conditionCount;
	int m_index;
	int m_count;

public:
	BotStatement(BotChatterInterface *, BotStatementType, float);
	~BotStatement( void );
	BotChatterInterface *GetChatter( void ) const { return m_chatter; }
	CCSBot *GetOwner( void ) const;
	BotStatementType GetType( void ) const { return m_type; }
	bool IsImportant( void ) const;
	bool HasSubject( void ) const { return m_subject != -1; }
	void SetSubject( int playerID ) { m_subject = playerID; }
	int GetSubject( void ) const { return m_subject; }
	bool HasPlace( void ) const { return GetPlace() != UNDEFINED_PLACE; }
	Place GetPlace( void ) const;
	void SetPlace( Place where ) { m_place = where; }
	bool HasCount( void ) const;
	bool IsRedundant(const BotStatement *) const;
	bool IsObsolete( void ) const;
	void Convert(const BotStatement *);
	void AppendPhrase(const BotPhrase *);
	void SetStartTime( float time ) { m_startTime = time; }
	float GetStartTime( void ) const { return m_startTime; }
	void AddCondition(BotStatement::ConditionType);
	bool IsValid( void ) const;
	void AppendPhrase(BotStatement::ContextType);
	bool Update( void );
	bool IsSpeaking( void ) const { return m_isSpeaking; }
	float GetTimestamp( void ) const { return m_timestamp; }
	void AttachMeme(BotMeme *);
};


struct BotChatterInterface
{
public:
	enum VerbosityType
	{
		NORMAL = 0,
		MINIMAL = 1,
		RADIO = 2,
		OFF = 3,
	};

private:
	BotStatement *m_statementList;
	CCSBot *m_me;
	bool m_seeAtLeastOneEnemy;
	float m_timeWhenSawFirstEnemy;
	bool m_reportedEnemies;
	bool m_requestedBombLocation;
	int m_pitch;
	static IntervalTimer m_radioSilenceInterval[2];
	IntervalTimer m_needBackupInterval;
	IntervalTimer m_spottedBomberInterval;
	IntervalTimer m_scaredInterval;
	IntervalTimer m_planInterval;
	CountdownTimer m_spottedLooseBombTimer;
	CountdownTimer m_heardNoiseTimer;
	CountdownTimer m_escortingHostageTimer;
	static CountdownTimer m_encourageTimer;

public:
	BotChatterInterface(CCSBot *);
	~BotChatterInterface( void );
	void Reset( void );
	void Update( void );
	void OnEvent(GameEventType, CBaseEntity *, CBaseEntity *);
	void OnDeath( void );
	BotChatterInterface::VerbosityType GetVerbosity( void ) const;
	CCSBot *GetOwner( void ) const { return m_me; }
	bool IsTalking( void ) const { return m_statementList && m_statementList->IsSpeaking(); }
	float GetRadioSilenceDuration( void );
	void ResetRadioSilenceDuration( void );
	void AddStatement( BotStatement *, bool = false );
	void RemoveStatement(BotStatement *);
	BotStatement *GetActiveStatement( void );
	BotStatement *GetStatement( void ) const { return m_statementList; }
	int GetPitch( void ) const { return m_pitch; }
	void Say( const char *, float = 3.0f, float = 0.0f );
	void AnnouncePlan(const char *, Place);
	void Affirmative( void );
	void Negative( void );
	void EnemySpotted( void );
	void KilledMyEnemy(int);
	void EnemiesRemaining( void );
	void Clear(Place);
	void ReportIn( void );
	void ReportingIn( void );
	bool NeedBackup( void );
	void PinnedDown( void );
	void Scared( void );
	void HeardNoise(const Vector *);
	void TheyPickedUpTheBomb( void );
	void GoingToPlantTheBomb(Place);
	void BombsiteClear(int);
	void FoundPlantedBomb(int);
	void PlantingTheBomb(Place);
	void SpottedBomber(CBasePlayer *);
	void SpottedLooseBomb(CBaseEntity *);
	void GuardingLooseBomb(CBaseEntity *);
	void RequestBombLocation( void );
	void GuardingHostages(Place, bool);
	void GuardingHostageEscapeZone(bool);
	void HostagesBeingTaken( void );
	void HostagesTaken( void );
	void TalkingToHostages( void );
	void EscortingHostages( void );
	void HostageDown( void );
	void CelebrateWin( void );
	void Encourage(const char *, float, float);
	void KilledFriend( void );
	void FriendlyFire( void );

private:
	void ReportEnemies( void );
	bool ShouldSpeak( void ) const;
};

inline BotChatterInterface::VerbosityType BotChatterInterface::GetVerbosity( void ) const
{
	if ( cv_bot_chatter.string )
	{
		if ( cv_bot_chatter.string[0] == 'm' || cv_bot_chatter.string[0] == 'M' )
			return MINIMAL;
		if ( cv_bot_chatter.string[0] == 'r' || cv_bot_chatter.string[0] == 'R' )
			return RADIO;
		if ( cv_bot_chatter.string[0] == 'o' || cv_bot_chatter.string[0] == 'O' )
			return OFF;
	}
	return NORMAL;
}

inline void BotChatterInterface::Say( const char *phraseName, float lifetime, float delay )
{
	BotStatement *say = new BotStatement( this, REPORT_MY_INTENTION, lifetime );
	say->AppendPhrase( TheBotPhrases->GetPhrase( phraseName ) );
	if ( delay > 0.0f )
		say->SetStartTime( gpGlobals->time + delay );
	AddStatement( say );
}

#endif // CS_BOT_CHATTER_H
