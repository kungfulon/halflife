#ifndef CAREERPROFILE_H
#define CAREERPROFILE_H
#ifdef _WIN32
#pragma once
#endif

#include <string>
#include <vector>
#include "GameUI/ICareerUI.h"

typedef std::vector<std::string> StringVector;

class SavedMap
{
public:
	std::string name;
	bool defeated;
};

typedef std::vector<SavedMap> SavedMapVector;

class CCareerProfileDifficultyData
{
public:
	bool played;
	int points;
	StringVector hired;
	SavedMapVector maps;
	std::string lastMap;
	int pointsFlashed;
	void Reset(  );
	CCareerProfileDifficultyData() { Reset(); }
};

class CCareerProfileData
{
public:
	long int filetime;
	std::string name;
	int sliderPos;
	CareerDifficultyType lastDifficulty;
	bool medals[4];
	CCareerProfileDifficultyData difficulty[4];
	int tutorData[256];
	void Reset(  );
};

typedef std::vector<CCareerProfileData *> ProfileVector;

#endif // CAREERPROFILE_H
