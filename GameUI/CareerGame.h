#ifndef CAREERGAME_H
#define CAREERGAME_H
#include <vector>
#include "GameUI/ICareerUI.h"
namespace vgui2 { class RichText; }
class Color;
class CvarLatch;
class CCareerCharacter;
class CCareerMap;
class CCareerProfileData;
class CCareerProfileDifficultyData;
class BufferWriter;
class BotProfile;
typedef std::vector<CvarLatch*> CvarLatchVector;

class CCareerCharacter
{
protected:
	const BotProfile * m_pProfile;
public:
	CCareerCharacter( const BotProfile * arg1 );
	void Print(  );
	char * Save( char * arg1, int & arg2, int arg3 );
	int GetPoints(  ) const;
	const char * GetName(  ) const;
	bool operator<( const CCareerCharacter & arg1 ) const;
	const BotProfile *GetProfile() const { return m_pProfile; }
	int GetRange( float arg1 ) const;
	const char * GetSkinThumbnailFname(  ) const;
	const char * GetWeaponPreferenceAsString( int arg1 ) const;
	int GetWeaponPreferenceCount(  ) const;
	float GetSkill(  ) const;
	float GetTeamwork(  ) const;
	float GetAggression(  ) const;
};

typedef std::vector<CCareerCharacter*> CharacterVec;
typedef CharacterVec::iterator CharacterVecIt;
typedef CharacterVec::const_iterator CharacterVecCIt;

class CCareerMap
{
protected:
	char m_name[64];
	bool m_defeated;
	bool m_friendlyFire;
	CharacterVec m_bots;
	ITaskVec m_tasks;
	int m_minEnemyCount;
	int m_threshold;
	char * m_extra;
	bool m_allowTeammates;
public:
	CCareerMap( const char * arg1, const CharacterVec & arg2, bool arg3 );
	~CCareerMap(  );
	const char * GetName() const { return m_name; }
	bool IsDefeated() const { return m_defeated; }
	void SetDefeated( bool defeated ) { m_defeated = defeated; }
	const CharacterVec & GetBotList() const { return m_bots; }
	virtual int GetNumBotNames(  ) const;
	virtual const char * GetBotName( int arg1 ) const;
	void SetTasks( ITaskVec tasks ) { m_tasks = tasks; }
	ITaskVec * GetTasks() { return &m_tasks; }
	void ResetTaskCompletion(  );
	void SetMinEnemyCount( int count ) { m_minEnemyCount = count; }
	int GetMinEnemyCount() const { return m_minEnemyCount; }
	void SetThreshold( int threshold ) { m_threshold = threshold; }
	int GetThreshold() const { return m_threshold; }
	int GetCurrentEnemyCount(  ) const;
	bool IsFriendlyFireOn(  ) const;
	void SetExtraInitialization( const char * arg1 );
	const char *GetExtraInitialization() const { return m_extra; }
	void SetTeammatesAllowed( bool allowed ) { m_allowTeammates = allowed; }
	bool AreTeammatesAllowed() const { return m_allowTeammates; }
};

typedef std::vector<CCareerMap*> MapVec;
typedef MapVec::iterator MapVecIt;
typedef std::vector<MapVec> MapsVec;
typedef MapsVec::iterator MapsVecIt;
typedef std::vector<int> CharCostVector;

class CCareerGame : public ICareerUI
{
protected:
	CCareerProfileData * m_currentProfile;
	BufferWriter * m_writer;
	int m_reputationPoints;
	int m_reputationPointsFlashed;
	CharCostVector m_costAvailability;
	bool m_queuedLoadMenu;
	char m_queuedName[32];
	bool m_wasMapDefeatedAtStart;
	bool m_needAutosave;
	static bool m_checksumsOk;
	CharacterVec m_hiredCharacters;
	CharacterVec m_availableCharacters;
	MapsVec m_maps;
	bool m_isPlaying;
	char m_lastMapName[64];
	CCareerMap * m_pLastMap;
	int m_basePoints;
	int m_roundTime;
	int m_bombCountdownTime;
	int m_freezeTime;
	int m_isCT;
	bool m_initDone;
	int m_botPoolSliderPosition;
	int m_matchNumWins;
	int m_matchWinBy;
	int m_matchReputationGain;
	int m_matchMapsUnlocked;
	int m_roundTimeLength;
	int m_winfastLength;
	CvarLatchVector m_savedCvars;
	CareerDifficultyType m_difficulty;
	bool m_medals[4];
	bool m_canUnpause;
	int m_ctWins;
	int m_tWins;
public:
	CCareerGame(  );
	virtual ~CCareerGame(  );
	static void Create(  );
	void Init(  );
	void Reset(  );
	void SetDifficulty( CareerDifficultyType arg1 );
	bool AreChecksumsOk() { return m_checksumsOk; }
	bool LoadProfile( CareerDifficultyType arg1 );
	bool SaveProfile( bool arg1 );
	void DeleteProfile( const char * arg1 );
	void Update(  );
	static const char * GetSaveGamePlayerName( const char * arg1 );
	CharacterVec &GetHiredCharacters() { return m_hiredCharacters; }
	CharacterVec &GetAvailableCharacters() { return m_availableCharacters; }
	void ClearRoster(  );
	void AddCharacter( CCareerCharacter * arg1 );
	bool Hire( const char * arg1 );
	bool Fire( const char * arg1 );
	int GetPoints() { return m_reputationPoints; }
	int GetPointsRemaining(  );
	void SetPoints( int arg1 );
	int GetHighestCostAvailable( int arg1 );
	void MarkJumpButtonsFlashed() { m_reputationPointsFlashed = m_reputationPoints; }
	int GetPointsFlashed() { return m_reputationPointsFlashed; }
	void AddMapTriplet( MapVec arg1 );
	void PrintMaps(  );
	char * SaveMaps( char * arg1, int & arg2 );
	void DefeatMap( const char * arg1 );
	bool DoesCurrentMapUnlockTriplet(  );
	const char * GetLastMap(  );
	bool SetLastMap( const char * arg1 );
	CCareerMap * GetLastMapPtr(  );
	CCareerMap * GetPlayableMap( const char * arg1 );
	MapsVec & GetMaps() { return m_maps; }
	CCareerMap * GetMap( const char * arg1 );
	int GetMapTripletNum( const char * arg1 );
	int GetMapTripletOffset( const char * arg1 );
	ITaskVec * GetTaskVecForMap( const char * arg1 );
	int GetNumTasksOnCurrentMap(  );
	ICareerTask * GetCurrentTask( int arg1 );
	void StartMatch(  );
	void StopMatch( int arg1, int arg2 );
	void StartLoading(  );
	void SendMatchCommand(  );
	void FinishMatchStart(  );
	virtual bool PlayAsCT() { return m_isCT != 0; }
	virtual bool IsPlayingMatch(  );
	virtual ITaskVec * GetCurrentTaskVec(  );
	virtual int GetReputationGained() { return m_matchReputationGain; }
	virtual int GetNumMapsUnlocked() { return m_matchMapsUnlocked; }
	virtual bool DoesWinUnlockAll(  );
	virtual int GetRoundTimeLength(  );
	virtual int GetWinfastLength() { return m_winfastLength; }
	virtual CareerDifficultyType GetDifficulty() const { return m_difficulty; }
	virtual int GetCurrentMapTriplet( MapInfo * arg1 );
	virtual void OnRoundEndMenuOpen( bool arg1 );
	virtual void OnMatchEndMenuOpen( bool arg1 );
	virtual void OnRoundEndMenuClose( bool arg1 );
	virtual void OnMatchEndMenuClose( bool arg1 );
	void SetBotPoolSliderPosition( int arg1 );
	int GetBotPoolSliderPosition(  );
	int GetMatchNumWins() const { return m_matchNumWins; }
	int GetMatchWinBy() const { return m_matchWinBy; }
	CCareerMap * GetFirstUndefeatedMap(  );
	void SetRoundTimeLength( int val ) { m_roundTimeLength = val; }
	void SetWinfastLength( int arg1 );
	bool IsMedalEarned( CareerDifficultyType difficulty ) { return m_medals[difficulty]; }
	std::vector<CCareerProfileData*, std::allocator<CCareerProfileData*> > BuildProfileList(  );
	CCareerProfileData * GetProfileForName( const char * arg1 );
	void CreateBlankProfile(  );
	bool CanUnpause(  ) const { return m_canUnpause; }
protected:
	bool ParseSavedProfile( const unsigned char * arg1, int arg2, CCareerProfileData * arg3 );
	bool ParseMedalChunk( CCareerProfileData * arg1, int arg2 );
	bool ParseDifficultyChunk( CCareerProfileDifficultyData * arg1, int arg2 );
	bool ParseTutorMessageDecayChunk( CCareerProfileData * arg1, int arg2 );
	void ApplySavedProfile( CCareerProfileData * arg1, CareerDifficultyType arg2 );
	void ApplyDifficultyChunk( CCareerProfileDifficultyData * arg1 );
	void ApplyTutorMessageData( int * arg1 );
	int CreateProfileBuffer( CCareerProfileData * arg1, unsigned char * arg2, int arg3, bool arg4 );
	void WriteMedalChunk( CCareerProfileData * arg1 );
	void WriteDifficultyChunk( CCareerProfileDifficultyData * arg1 );
	void WriteTutorMessageDecayChunk( bool arg1 );
	bool UpdateSavedProfile(  );
	void UpdateMedalChunk(  );
	void UpdateDifficultyChunk(  );
	void AddSavedCvar( const char * arg1, const char * arg2, bool arg3 );
};

extern CCareerGame *TheCareerGame;
void Career_Printf( const char *fmt, ... );
void ShowCareerMapDescription( vgui2::RichText *pText, CCareerMap *pMap, Color normalColor, Color friendlyFireColor );
#endif // CAREERGAME_H
