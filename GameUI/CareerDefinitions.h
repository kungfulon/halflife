#ifndef CAREERDEFINITIONS_H
#define CAREERDEFINITIONS_H
#ifdef _WIN32
#pragma once
#endif

#include "CareerGame.h"
#include "vgui/Dar.h"
#include "color.h"
class BotProfileManager;

class CareerDifficultyDefinition
{
private:
	int m_basePoints;
	int m_matchNumWins;
	int m_matchWinBy;
	int m_roundTimeMins;
	int m_bombCountdownTimeSecs;
	int m_freezeTimeSecs;
	MapsVec m_maps;
	CharCostVector m_costAvailability;
	CharacterVec m_availableCharacters;
	BotProfileManager * m_botManager;
	char * m_vdfFilename;
	char * m_botFilename;
public:
	CareerDifficultyDefinition(  );
	~CareerDifficultyDefinition(  );
	void Init( const char * arg1, const char * arg2, const char * arg3 );
	void Reset(  );
	BotProfileManager *GetBotProfileManager() { return m_botManager; }
	CharacterVec *GetCharacters() { return &m_availableCharacters; }
	CharCostVector *GetCharacterCostAvailibility() { return &m_costAvailability; }
	int GetBasePoints() const { return m_basePoints; }
	int GetMatchNumWins() const { return m_matchNumWins; }
	int GetMatchWinBy() const { return m_matchWinBy; }
	int GetRoundTimeMins() const { return m_roundTimeMins; }
	int GetBombCountdownTimeSecs() const { return m_bombCountdownTimeSecs; }
	int GetFreezeTimeSecs() const { return m_freezeTimeSecs; }
	MapsVec *GetMaps() { return &m_maps; }
	const char *GetBotProfileDBFilename() const { return m_botFilename; }
};

class CareerDefinition
{
private:
	bool m_isCT;
	wchar_t * m_author;
	wchar_t * m_title;
	wchar_t * m_description;
	char * m_url;
	char * m_careerName;
	char * m_saveDir;
	char * m_asciiTitle;
	char * m_botFilename;
	char * m_versionString;
	Color m_bgStartColor;
	Color m_bgEndColor;
	Color m_textColor;
	CareerDifficultyDefinition m_difficulty[4];
public:
	CareerDefinition(  );
	void Reset(  );
	bool Init( const char * arg1 );
	~CareerDefinition(  );
	const char *GetCareerName() const { return m_careerName; }
	const char *GetSaveDirectory() const { return m_saveDir; }
	BotProfileManager * GetBotProfileManager( CareerDifficultyType arg1 );
	bool IsCT() const { return m_isCT; }
	const wchar_t *GetAuthor() const { return m_author; }
	const wchar_t *GetTitle() const { return m_title; }
	const wchar_t *GetDescription() const { return m_description; }
	const char *GetURL() const { return m_url; }
	const char * GetAsciiTitle(  ) const;
	const char * GetVersion(  ) const;
	Color GetBgStartColor() const { return m_bgStartColor; }
	Color GetBgEndColor() const { return m_bgEndColor; }
	Color GetTextColor() const { return m_textColor; }
	CareerDifficultyDefinition *GetDifficulty( CareerDifficultyType difficulty ) { return &m_difficulty[difficulty]; }
	const CareerDifficultyDefinition *GetDifficulty( CareerDifficultyType difficulty ) const { return &m_difficulty[difficulty]; }
	const char * GetBotFilename(  );
};

class CareerDefinitionManager
{
private:
	vgui2::Dar<CareerDefinition*> m_careers;
	CareerDefinition * m_activeCareer;
public:
	CareerDefinitionManager(  );
	~CareerDefinitionManager(  );
	static void Create(  );
	CareerDefinition * GetCareerDefinition( const char * arg1 );
	CareerDefinition *GetActiveCareerDefinition() { return m_activeCareer; }
	void SetActiveCareerDefinition( const char * arg1 );
	int GetNumCareers(  );
	CareerDefinition * GetCareer( int arg1 );
	void ReloadCareerDefinition( const char * arg1 );
};

extern CareerDefinitionManager *TheCareerDefinitions;

#endif // CAREERDEFINITIONS_H
