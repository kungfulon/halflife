#include "CareerDefinitions.h"
#include "bot/bot_profile.h"
#include <wchar.h>
#include "shared_util.h"
#include "../common/stricmp.h"
#include <stdio.h>
#include <stdlib.h>
#include "CareerGameTasks.h"
#include <vgui/KeyValues.h>
#include <vgui_controls/Controls.h>
#include <FileSystem.h>

CareerDefinitionManager *TheCareerDefinitions = NULL;

static CharacterVec ParseProfilesFromString( BotProfileManager *m_botManager, const char *str )
{
	char *deletableStr = CloneString( str );
	const char *botNamesStr = deletableStr;
	CharacterVec characters;
	SharedSetQuoteChar( '\'' );
	while ( SharedTokenWaiting( botNamesStr ) )
	{
		botNamesStr = SharedParse( botNamesStr );
		const char *name = SharedGetToken();
		if ( name )
		{
			const BotProfile *pProfile = m_botManager->GetProfile( name, BOT_TEAM_ANY );
			if ( pProfile )
				characters.push_back( new CCareerCharacter( pProfile ) );
		}
	}
	delete[] deletableStr;
	SharedSetQuoteChar( '"' );
	return characters;
}

CareerDifficultyDefinition::CareerDifficultyDefinition()
{
	m_botManager = NULL;
	m_vdfFilename = NULL;
	m_botFilename = NULL;
}

CareerDifficultyDefinition::~CareerDifficultyDefinition()
{
	Reset();
}

void CareerDifficultyDefinition::Reset()
{
	if ( m_botManager )
		delete m_botManager;
	if ( m_vdfFilename )
		delete m_vdfFilename;
	if ( m_botFilename )
		delete m_botFilename;
	for ( int i = 0; i < m_availableCharacters.size(); ++i )
		delete m_availableCharacters[i];
	m_availableCharacters.clear();
	m_botManager = NULL;
	m_vdfFilename = NULL;
	m_botFilename = NULL;

	for ( MapsVec::iterator tripletIt = m_maps.begin(); tripletIt != m_maps.end(); ++tripletIt )
	{
		MapVec triplet = *tripletIt;
		for ( MapVecIt it = triplet.begin(); it != triplet.end(); ++it )
			delete *it;
	}
	m_maps.clear();
}

void CareerDifficultyDefinition::Init( const char *careerName, const char *vdfFilename, const char *botFilename )
{
	char szFileName[4096];
	for ( int i = 0; i < m_availableCharacters.size(); ++i )
		delete m_availableCharacters[i];
	m_availableCharacters.clear();
	snprintf( szFileName, sizeof( szFileName ), "MissionPacks/%s/%s", careerName, botFilename );
	if ( !vgui2::filesystem()->FileExists( szFileName ) )
		snprintf( szFileName, sizeof( szFileName ), "BotCampaignProfile.db" );
	m_botManager = new BotProfileManager;
	m_botManager->Init( szFileName );
	KeyValues *data = new KeyValues( "CareerGame" );
	m_botFilename = CloneString( szFileName );
	snprintf( szFileName, sizeof( szFileName ), "MissionPacks/%s/%s", careerName, vdfFilename );
	if ( !data->LoadFromFile( vgui2::filesystem(), szFileName ) )
	{
		snprintf( szFileName, sizeof( szFileName ), "CareerGame%s", vdfFilename );
		if ( !data->LoadFromFile( vgui2::filesystem(), szFileName ) )
		{
			data->deleteThis();
			data = NULL;
		}
	}
	m_basePoints = 2;
	m_matchNumWins = 3;
	m_matchWinBy = 2;
	if ( data )
	{
		m_basePoints = data->GetInt( "InitialPoints", m_basePoints );
		m_matchNumWins = data->GetInt( "MatchWins", m_matchNumWins );
		m_matchWinBy = data->GetInt( "MatchWinBy", m_matchWinBy );
		m_roundTimeMins = data->GetInt( "RoundTimeInMinutes", 5 );
		m_bombCountdownTimeSecs = data->GetInt( "BombCountdownTimeTimeInSeconds", 45 );
		m_freezeTimeSecs = data->GetInt( "FreezeTimeTimeInSeconds", 5 );
		m_availableCharacters = ParseProfilesFromString( m_botManager, data->GetString( "Characters", "" ) );
		KeyValues *costKey = data->FindKey( "CostAvailability" );
		if ( costKey )
		{
			int i = 1;
			int repNeeded;
			char buf[16];
			sprintf( buf, "%d", i );
			repNeeded = costKey->GetInt( buf, 0 );
			m_costAvailability.push_back( 0 );
			while ( repNeeded )
			{
				m_costAvailability.push_back( repNeeded );
				sprintf( buf, "%d", ++i );
				repNeeded = costKey->GetInt( buf, 0 );
			}
		}

		KeyValues *mapsKey = data->FindKey( "Maps" );
		if ( mapsKey )
		{
			KeyValues *mapKey = mapsKey->GetFirstSubKey();
			while ( true )
			{
				MapVec triplet;
				int numMaps = 0;
				for ( ; numMaps < 3; ++numMaps )
				{
					if ( !mapKey )
						break;
					const char *mapName = mapKey->GetName();
					const char *botNamesStr = mapKey->GetString( "bots", "" );
					CharacterVec bots = ParseProfilesFromString( m_botManager, botNamesStr );
					if ( bots.size() == 0 )
					{
						mapKey = mapKey->GetNextKey();
						break;
					}
					bool friendlyFire = mapKey->GetInt( "FriendlyFire", 0 ) != 0;
					SharedSetQuoteChar( '\'' );
					CCareerMap *pMap = new CCareerMap( mapName, bots, friendlyFire );
					ITaskVec tasks;
					const char *tmp = mapKey->GetString( "tasks", "" );
					while ( tmp && SharedTokenWaiting( tmp ) )
					{
						tmp = SharedParse( tmp );
						const char *task = SharedGetToken();
						if ( task )
						{
							char *tmpTask = CloneString( task );
							tasks.push_back( new CCareerUITask( tmpTask ) );
							delete[] tmpTask;
						}
					}
					pMap->SetTasks( tasks );
					SharedSetQuoteChar( '"' );
					const char *minEnemiesString = mapKey->GetString( "minEnemies", "3" );
					pMap->SetMinEnemyCount( atoi( minEnemiesString ) );
					const char *thresholdString = mapKey->GetString( "threshold", "9999" );
					pMap->SetThreshold( atoi( thresholdString ) );
					bool teammatesAllowed = mapKey->GetInt( "teammates", 1 ) != 0;
					pMap->SetTeammatesAllowed( teammatesAllowed );
					const char *extraInitString = mapKey->GetString( "commands", NULL );
					if ( extraInitString )
						pMap->SetExtraInitialization( extraInitString );
					triplet.push_back( pMap );
					mapKey = mapKey->GetNextKey();
				}
				if ( numMaps == 3 )
					m_maps.push_back( triplet );
				else
				{
					for ( MapVecIt it = triplet.begin(); it != triplet.end(); ++it )
						delete *it;
				}
				if ( !mapKey )
					break;
			}
		}
		data->deleteThis();
	}
}

CareerDefinition::CareerDefinition()
{
	m_isCT = true;
	m_description = NULL;
	m_title = NULL;
	m_author = NULL;
	m_url = NULL;
	m_asciiTitle = NULL;
	m_botFilename = NULL;
	m_careerName = NULL;
	m_saveDir = NULL;
	m_versionString = NULL;
}

CareerDefinition::~CareerDefinition()
{
	Reset();
}

void CareerDefinition::Reset()
{
	m_isCT = true;
	if ( m_author )
		delete[] m_author;
	if ( m_title )
		delete[] m_title;
	if ( m_description )
		delete[] m_description;
	if ( m_url )
		delete[] m_url;
	if ( m_careerName )
		delete[] m_careerName;
	if ( m_saveDir )
		delete[] m_saveDir;
	if ( m_asciiTitle )
		delete[] m_asciiTitle;
	if ( m_botFilename )
		delete[] m_botFilename;
	if ( m_versionString )
		delete[] m_versionString;
	m_author = m_title = m_description = NULL;
	m_url = NULL;
	m_asciiTitle = NULL;
	m_botFilename = NULL;
	m_careerName = NULL;
	m_saveDir = NULL;
	m_versionString = NULL;
	m_difficulty[0].Reset();
	m_difficulty[1].Reset();
	m_difficulty[2].Reset();
	m_difficulty[3].Reset();
}

bool CareerDefinition::Init( const char *careerName )
{
	m_isCT = true;
	m_careerName = CloneString( careerName );
	char szFileName[4096];
	if ( !stricmp( careerName, "TurtleRockCounterTerrorist" ) )
		m_saveDir = CloneString( "Save" );
	else
	{
		snprintf( szFileName, sizeof( szFileName ), "MissionPacks/%s/Save", careerName );
		m_saveDir = CloneString( szFileName );
	}

	snprintf( szFileName, sizeof( szFileName ), "MissionPacks/%s/overview.vdf", careerName );
	KeyValues *overview = new KeyValues( "MissionPack" );
	if ( overview->LoadFromFile( vgui2::filesystem(), szFileName ) )
	{
		m_author = CloneWString( overview->GetWString( "Author", L"<unknown>" ) );
		m_title = CloneWString( overview->GetWString( "Title", L"<unknown>" ) );
		m_asciiTitle = CloneString( overview->GetString( "GameName", overview->GetString( "Title", "<unknown>" ) ) );
		m_description = CloneWString( overview->GetWString( "Description", L"" ) );
		m_url = CloneString( overview->GetString( "URL", "" ) );
		m_isCT = !stricmp( "CT", overview->GetString( "Team", "CT" ) );
		m_versionString = CloneString( overview->GetString( "Version", "1" ) );

		m_bgStartColor = overview->GetColor( "BGColor1" );
		if ( m_bgStartColor == Color() )
			m_bgStartColor = Color( 60, 60, 60, 255 );
		m_bgStartColor[3] = 255;
		m_bgEndColor = overview->GetColor( "BGColor2" );
		if ( m_bgEndColor == Color() )
			m_bgEndColor = Color( 60, 60, 60, 255 );
		m_bgEndColor[3] = 255;
		m_textColor = overview->GetColor( "TextColor" );
		if ( m_textColor == Color() )
			m_textColor = Color( 28, 207, 61, 255 );
		m_textColor[3] = 255;

		const char *botDBString = overview->GetString( "BotProfile", "" );
		if ( vgui2::filesystem()->FileExists( SharedVarArgs( "MissionPacks/%s/%s", careerName, botDBString ) ) )
			m_botFilename = CloneString( botDBString );
		m_difficulty[CAREER_DIFFICULTY_EASY].Init( careerName, "Easy.vdf", botDBString );
		m_difficulty[CAREER_DIFFICULTY_NORMAL].Init( careerName, "Normal.vdf", botDBString );
		m_difficulty[CAREER_DIFFICULTY_HARD].Init( careerName, "Hard.vdf", botDBString );
		m_difficulty[CAREER_DIFFICULTY_EXPERT].Init( careerName, "Expert.vdf", botDBString );
	}
	overview->deleteThis();
	if ( !m_versionString )
		m_versionString = CloneString( "1" );
	return m_title && *m_title && m_asciiTitle && *m_asciiTitle;
}

BotProfileManager *CareerDefinition::GetBotProfileManager( CareerDifficultyType difficulty )
{
	return m_difficulty[difficulty].GetBotProfileManager();
}

CareerDefinitionManager::CareerDefinitionManager()
{
	char szDirectory[4096];
	CareerDefinition *careerDef;
	FileFindHandle_t handle;
	sprintf( szDirectory, "MissionPacks/*" );
	const char *pFileName = vgui2::filesystem()->FindFirst( szDirectory, &handle, "GAMECONFIG" );
	while ( pFileName )
	{
		if ( pFileName[0] != '.' && vgui2::filesystem()->FindIsDirectory( handle ) )
		{
			careerDef = new CareerDefinition;
			if ( careerDef->Init( pFileName ) )
			{
				Career_Printf( "Adding MissionPack %s (save dir %s)\n", pFileName, careerDef->GetSaveDirectory() );
				m_careers.AddElement( careerDef );
			}
			else
				delete careerDef;
		}
		pFileName = vgui2::filesystem()->FindNext( handle );
	}
	vgui2::filesystem()->FindClose( handle );
	m_activeCareer = NULL;
	KeyValues *missionPackInfo = new KeyValues( "MissionPackInfo" );
	if ( missionPackInfo->LoadFromFile( vgui2::filesystem(), "MissionPackInfo.vdf" ) )
		m_activeCareer = GetCareerDefinition( missionPackInfo->GetString( "ActiveMissionPack", "TurtleRockCounterTerrorist" ) );
	missionPackInfo->deleteThis();
	if ( !m_activeCareer && m_careers.GetCount() )
		SetActiveCareerDefinition( m_careers[0]->GetCareerName() );
	if ( m_activeCareer )
	{
		CareerDifficultyType difficulty = TheCareerGame->GetDifficulty();
		TheBotProfiles = m_activeCareer->GetBotProfileManager( difficulty );
	}
}

CareerDefinitionManager::~CareerDefinitionManager()
{
	for ( int i = 0; i < m_careers.GetCount(); ++i )
		delete m_careers[i];
	m_careers.RemoveAll();
}

void CareerDefinitionManager::ReloadCareerDefinition( const char *careerName )
{
	CareerDefinition *pCareer = GetCareerDefinition( careerName );
	if ( pCareer )
	{
		pCareer->Reset();
		if ( !pCareer->Init( careerName ) )
		{
			Career_Printf( "Removing MissionPack %s\n", careerName );
			m_careers.RemoveElement( pCareer );
			delete pCareer;
		}
	}
	else
	{
		pCareer = new CareerDefinition;
		if ( pCareer->Init( careerName ) )
		{
			Career_Printf( "Adding MissionPack %s (save dir %s)\n", careerName, pCareer->GetSaveDirectory() );
			m_careers.AddElement( pCareer );
		}
	}
}

CareerDefinition *CareerDefinitionManager::GetCareerDefinition( const char *careerName )
{
	for ( int i = 0; i < m_careers.GetCount(); ++i )
	{
		if ( !stricmp( careerName, m_careers[i]->GetCareerName() ) )
			return m_careers[i];
	}
	return NULL;
}

void CareerDefinitionManager::SetActiveCareerDefinition( const char *careerName )
{
	m_activeCareer = GetCareerDefinition( careerName );
	KeyValues *missionPackInfo = new KeyValues( "MissionPackInfo" );
	missionPackInfo->LoadFromFile( vgui2::filesystem(), "MissionPackInfo.vdf" );
	if ( m_activeCareer )
	{
		missionPackInfo->SetString( "ActiveMissionPack", m_activeCareer->GetCareerName() );
		CareerDifficultyType difficulty = TheCareerGame->GetDifficulty();
		TheBotProfiles = m_activeCareer->GetBotProfileManager( difficulty );
	}
	missionPackInfo->SaveToFile( vgui2::filesystem(), "MissionPackInfo.vdf", "GAMECONFIG" );
	missionPackInfo->deleteThis();
}

void CareerDefinitionManager::Create()
{
	if ( !TheCareerDefinitions )
		TheCareerDefinitions = new CareerDefinitionManager;
}

int CareerDefinitionManager::GetNumCareers()
{
	return m_careers.GetCount();
}

CareerDefinition *CareerDefinitionManager::GetCareer( int index )
{
	return m_careers[index];
}
