#include "CareerGameTasks.h"
#include "../common/compiler.h"
#include "CareerGame.h"
#include "CareerProfile.h"
#include "CareerDefinitions.h"
#include "CareerBaseFrame.h"
#include "CvarLatch.h"
#include "EngineInterface.h"
#include "MusicManager.h"
#include "Taskbar.h"
#include "bot/bot_profile.h"
#include "shared_util.h"
#include "parsemsg.h"
#include "Random.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"
#include "FileSystem.h"
#include <algorithm>
#include <stdio.h>
#include <string.h>
#include <strings.h>

extern char *UTIL_va( char *format, ... );

EXPOSE_SINGLE_INTERFACE( CCareerGame, ICareerUI, "CareerUI001" );

CCareerGame *TheCareerGame = NULL;
bool CCareerGame::m_checksumsOk = true;

void Career_Printf( const char *fmt, ... )
{
}

int __MsgFunc_CZCareer( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	char *pString = READ_STRING();
	if ( !strcmp( pString, "START" ) )
	{
		TheCareerGame->StartMatch();
		TheCareerGame->SetRoundTimeLength( READ_SHORT() );
	}
	else if ( !strcmp( pString, "MATCH" ) )
	{
		int ctWins = READ_LONG();
		int tWins = READ_LONG();
		TheCareerGame->StopMatch( ctWins, tWins );
	}
	else if ( !strcmp( pString, "TASKDONE" ) )
	{
		int index = READ_BYTE();
		CCareerMap *pMap = TheCareerGame->GetPlayableMap( TheCareerGame->GetLastMap() );
		if ( pMap )
		{
			ITaskVec *tasks = pMap->GetTasks();
			for ( ITaskVecIt it = tasks->begin(); it != tasks->end(); ++it )
			{
				if ( --index > 0 ) continue;
				ICareerTask *task = *it;
				task->Set( true );
				break;
			}
		}
	}
	else if ( !strcmp( pString, "TASKPART" ) )
	{
		int index = READ_BYTE();
		int num = READ_SHORT();
		CCareerMap *pMap = TheCareerGame->GetPlayableMap( TheCareerGame->GetLastMap() );
		if ( pMap )
		{
			ITaskVec *tasks = pMap->GetTasks();
			for ( ITaskVecIt it = tasks->begin(); it != tasks->end(); ++it )
			{
				if ( --index > 0 ) continue;
				ICareerTask *task = *it;
				task->SetPartial( num );
				break;
			}
		}
	}
	else if ( !strcmp( pString, "TASKUNDONE" ) )
	{
		int index = READ_BYTE();
		CCareerMap *pMap = TheCareerGame->GetPlayableMap( TheCareerGame->GetLastMap() );
		if ( pMap )
		{
			ITaskVec *tasks = pMap->GetTasks();
			for ( ITaskVecIt it = tasks->begin(); it != tasks->end(); ++it )
			{
				if ( --index > 0 ) continue;
				ICareerTask *task = *it;
				task->Reset();
				break;
			}
		}
	}
	else if ( !strcmp( pString, "GOGOGO" ) )
	{
		CCareerMap *pMap = TheCareerGame->GetPlayableMap( TheCareerGame->GetLastMap() );
		if ( pMap )
		{
			ITaskVec *tasks = pMap->GetTasks();
			for ( ITaskVecIt it = tasks->begin(); it != tasks->end(); ++it )
			{
				ICareerTask *task = *it;
				task->StartRound();
			}
		}
	}
	return 1;
}

int CCareerGame::GetRoundTimeLength() { return m_roundTimeLength; }

CCareerCharacter::CCareerCharacter( const BotProfile *pProfile ) { m_pProfile = pProfile; }

void CCareerCharacter::Print()
{
}

char *CCareerCharacter::Save( char *buf, int &len, int hired )
{
	if ( hired ) return BufPrintf( buf, len, "hire \"%s\"\n", m_pProfile->GetName() );
	return buf;
}

int CCareerCharacter::GetPoints() const { return m_pProfile ? m_pProfile->GetCost() : 0; }
const char *CCareerCharacter::GetName() const { return m_pProfile ? m_pProfile->GetName() : ""; }

bool CCareerCharacter::operator<( const CCareerCharacter &other ) const
{
	if ( !m_pProfile ) return false;
	if ( GetPoints() != other.GetPoints() ) return GetPoints() < other.GetPoints();
	if ( GetRange( GetSkill() ) != other.GetRange( other.GetSkill() ) ) return GetSkill() < other.GetSkill();
	if ( GetRange( GetTeamwork() ) != other.GetRange( other.GetTeamwork() ) ) return GetTeamwork() < other.GetTeamwork();
	if ( GetRange( GetAggression() ) != other.GetRange( other.GetAggression() ) ) return GetAggression() < other.GetAggression();
	return strcmp( GetName(), other.GetName() ) < 0;
}

int CCareerCharacter::GetRange( float val ) const
{
	if ( val >= 0.9f ) return 4;
	if ( val >= 0.65f ) return 3;
	if ( val >= 0.35f ) return 2;
	if ( val >= 0.1f ) return 1;
	return 0;
}

const char *CCareerCharacter::GetSkinThumbnailFname() const
{
	static char imageFname[4096];
	if ( TheBotProfiles->GetCustomSkinModelname( m_pProfile->GetSkin() ) )
	{
		const char *skinName = TheBotProfiles->GetCustomSkinModelname( m_pProfile->GetSkin() );
		snprintf( imageFname, sizeof( imageFname ), "gfx/thumbnails/skins/%s.tga", skinName );
		if ( vgui2::filesystem()->FileExists( imageFname ) )
		{
			imageFname[strlen( imageFname ) - 4] = 0;
			return imageFname;
		}
	}
	if ( TheCareerGame->PlayAsCT() )
	{
		switch ( m_pProfile->GetSkin() )
		{
		case 1: return "gfx/thumbnails/skins/urban";
		case 2: return "gfx/thumbnails/skins/gsg9";
		case 3: return "gfx/thumbnails/skins/sas";
		case 4: return "gfx/thumbnails/skins/gign";
		case 5: return "gfx/thumbnails/skins/spetsnaz";
		default: return "gfx/thumbnails/skins/ct_random";
		}
	}
	switch ( m_pProfile->GetSkin() )
	{
	case 1: return "gfx/thumbnails/skins/terror";
	case 2: return "gfx/thumbnails/skins/leet";
	case 3: return "gfx/thumbnails/skins/arctic";
	case 4: return "gfx/thumbnails/skins/guerilla";
	case 5: return "gfx/thumbnails/skins/militia";
	default: return "gfx/thumbnails/skins/t_random";
	}
}

const char *CCareerCharacter::GetWeaponPreferenceAsString( int i ) const { return m_pProfile ? m_pProfile->GetWeaponPreferenceAsString( i ) : NULL; }
int CCareerCharacter::GetWeaponPreferenceCount() const { return m_pProfile ? m_pProfile->GetWeaponPreferenceCount() : 0; }
float CCareerCharacter::GetSkill() const { return m_pProfile ? m_pProfile->GetSkill() : 0.0f; }
float CCareerCharacter::GetTeamwork() const { return m_pProfile ? m_pProfile->GetTeamwork() : 0.0f; }
float CCareerCharacter::GetAggression() const { return m_pProfile ? m_pProfile->GetAggression() : 0.0f; }

CCareerMap::CCareerMap( const char *name, const CharacterVec &bots, bool friendlyFire )
{
	strncpy( m_name, name, sizeof( m_name ) );
	m_name[63] = 0;
	m_bots = bots;
	m_defeated = false;
	m_friendlyFire = friendlyFire;
	m_extra = NULL;
	m_allowTeammates = true;
}

CCareerMap::~CCareerMap()
{
	for ( ITaskVecIt it = m_tasks.begin(); it != m_tasks.end(); ++it ) delete *it;
	m_tasks.clear();
	if ( m_extra ) delete[] m_extra;
	for ( int i = 0; i < m_bots.size(); ++i ) delete m_bots[i];
	m_bots.clear();
}

int CCareerMap::GetNumBotNames() const { return m_bots.size(); }
const char *CCareerMap::GetBotName( int index ) const
{
	if ( index >= 0 && index < m_bots.size() ) return m_bots[index]->GetName();
	return NULL;
}

void CCareerMap::SetExtraInitialization( const char *extra )
{
	if ( m_extra ) { delete[] m_extra; m_extra = NULL; }
	if ( extra )
	{
		m_extra = CloneString( extra );
	}
}

bool CCareerMap::IsFriendlyFireOn() const { return m_friendlyFire; }
int CCareerMap::GetCurrentEnemyCount() const
{
	int enemyCount = GetMinEnemyCount();
	if ( TheCareerGame->GetPoints() > GetThreshold() ) enemyCount += TheCareerGame->GetPoints() - GetThreshold();
	if ( enemyCount > m_bots.size() ) enemyCount = m_bots.size();
	return enemyCount;
}

void CCareerMap::ResetTaskCompletion()
{
	for ( ITaskVecIt it = m_tasks.begin(); it != m_tasks.end(); ++it )
	{
		ICareerTask *task = *it;
		task->Reset();
	}
}

CCareerGame::CCareerGame()
{
	m_initDone = false;
	m_pLastMap = NULL;
	m_lastMapName[0] = 0;
	m_reputationPoints = 0;
	m_reputationPointsFlashed = 0;
	m_queuedLoadMenu = false;
	m_queuedName[0] = 0;
	m_maps.clear();
	m_isCT = 1;
	m_currentProfile = new CCareerProfileData;
	m_writer = new BufferWriter;
	m_difficulty = CAREER_DIFFICULTY_EASY;
}

CCareerGame::~CCareerGame()
{
	delete m_currentProfile;
	delete m_writer;
	delete TheCareerDefinitions;
	TheCareerDefinitions = NULL;
}

void CCareerGame::Create()
{
	if ( !TheCareerGame )
	{
		vgui2::scheme()->LoadSchemeFromFile( "Resource/CareerScheme.res", "CareerScheme" );
		vgui2::scheme()->LoadSchemeFromFile( "Resource/CareerBoxScheme.res", "CareerBoxScheme" );
		engine->pfnHookUserMsg( "CZCareer", __MsgFunc_CZCareer );
	}
	TheCareerGame = &__g_CCareerGame_singleton;
	CareerDefinitionManager::Create();
	TheBotProfiles = NULL;
	if ( TheCareerDefinitions->GetActiveCareerDefinition() )
	{
		CareerDifficultyType difficulty = TheCareerGame->GetDifficulty();
		TheBotProfiles = TheCareerDefinitions->GetActiveCareerDefinition()->GetBotProfileManager( difficulty );
	}
}

void CCareerGame::Init()
{
	m_hiredCharacters.clear();
	m_availableCharacters.clear();
	m_maps.clear();
	m_initDone = true;
	strcpy( m_lastMapName, "de_dust" );
	m_costAvailability.clear();
	m_basePoints = 0;
	m_matchNumWins = 7;
	m_matchWinBy = 3;
	m_roundTime = 5;
	m_bombCountdownTime = 45;
	m_freezeTime = 5;
	m_isPlaying = false;
	CareerDefinition *pCareer = TheCareerDefinitions->GetActiveCareerDefinition();
	CareerDifficultyDefinition *pCareerData;
	if ( !pCareer )
	{
		Reset();
		return;
	}
	m_isCT = pCareer->IsCT();
	pCareerData = pCareer->GetDifficulty( m_difficulty );
	m_basePoints = pCareerData->GetBasePoints();
	m_matchNumWins = pCareerData->GetMatchNumWins();
	m_matchWinBy = pCareerData->GetMatchWinBy();
	m_roundTime = pCareerData->GetRoundTimeMins();
	m_bombCountdownTime = pCareerData->GetBombCountdownTimeSecs();
	m_freezeTime = pCareerData->GetFreezeTimeSecs();
	m_availableCharacters = *pCareerData->GetCharacters();
	m_costAvailability = *pCareerData->GetCharacterCostAvailibility();
	m_maps = *pCareerData->GetMaps();
	Reset();
}

void CCareerGame::SetDifficulty( CareerDifficultyType difficulty ) { m_difficulty = difficulty; Init(); }

void CCareerGame::Reset()
{
	m_botPoolSliderPosition = 0;
	m_canUnpause = true;
	m_queuedLoadMenu = false;
	m_queuedName[0] = 0;
	m_pLastMap = NULL;
	m_lastMapName[0] = 0;
	m_matchReputationGain = 0;
	m_matchMapsUnlocked = 0;
	m_needAutosave = false;
	m_winfastLength = 0;
	m_ctWins = 0;
	m_tWins = 0;
	for ( int i = 0; i < 4; ++i ) m_medals[i] = false;
	ClearRoster();
	if ( !m_initDone ) { m_difficulty = CAREER_DIFFICULTY_EASY; Init(); }
	bool setLastMap = false;
	m_reputationPoints = m_basePoints;
	m_wasMapDefeatedAtStart = false;
	m_reputationPointsFlashed = 0;
	for ( MapsVecIt mIt = m_maps.begin(); mIt != m_maps.end(); ++mIt )
	{
		for ( int i = 0; i < 3; ++i )
		{
			CCareerMap *m = (*mIt)[i];
			m->SetDefeated( false );
			m->ResetTaskCompletion();
			if ( !setLastMap ) SetLastMap( m->GetName() );
			setLastMap = true;
		}
	}
}

void CCareerGame::Update()
{
	if ( m_queuedLoadMenu )
	{
		const char *lvl = engine->pfnGetLevelName();
		if ( !lvl || !*lvl )
		{
			engine->Cvar_Set( "name", m_queuedName );
			engine->pfnClientCmd( UTIL_va( "name \"%s\"", m_queuedName ) );
			CCareerBaseFrame *pFrame = (CCareerBaseFrame *)g_pTaskbar->OnOpenResumeCareerGameDialog( GetDifficulty() );
			if ( pFrame ) pFrame->ShowAutosaveNotice();
			m_queuedLoadMenu = false;
			m_queuedName[0] = 0;
		}
	}
}

void CCareerGame::ClearRoster()
{
	for ( size_t i = 0; i < GetHiredCharacters().size(); ++i )
	{
		GetAvailableCharacters().push_back( GetHiredCharacters()[i] );
	}
	std::sort( GetAvailableCharacters().begin(), GetAvailableCharacters().end() );
	GetHiredCharacters().clear();
}

bool CCareerGame::Hire( const char *name )
{
	for ( CharacterVecIt it = m_availableCharacters.begin(); it != m_availableCharacters.end(); ++it )
	{
		CCareerCharacter *character = *it;
		if ( !strcasecmp( name, character->GetName() ) )
		{
			if ( character->GetPoints() > GetPointsRemaining() ) return false;
			m_hiredCharacters.push_back( character );
			m_availableCharacters.erase( it );
			std::sort( GetHiredCharacters().begin(), GetHiredCharacters().end() );
			return true;
		}
	}
	return false;
}

bool CCareerGame::Fire( const char *name )
{
	for ( CharacterVecIt it = m_hiredCharacters.begin(); it != m_hiredCharacters.end(); ++it )
	{
		CCareerCharacter *character = *it;
		if ( !strcasecmp( name, character->GetName() ) )
		{
			m_availableCharacters.push_back( character );
			m_hiredCharacters.erase( it );
			std::sort( GetAvailableCharacters().begin(), GetAvailableCharacters().end() );
			return true;
		}
	}
	return false;
}

int CCareerGame::GetPointsRemaining()
{
	int usedRep = 0;
	for ( CharacterVecCIt it = m_hiredCharacters.begin(); it != m_hiredCharacters.end(); ++it )
	{
		CCareerCharacter *character = *it;
		usedRep += character->GetPoints();
	}
	return m_reputationPoints - usedRep;
}

int CCareerGame::GetHighestCostAvailable( int reputationPoints )
{
	if ( reputationPoints < 0 ) reputationPoints = m_reputationPoints;
	if ( m_costAvailability.size() <= 1 ) return 1000;
	for ( int i = 1; i < m_costAvailability.size(); ++i )
		if ( m_costAvailability[i] && m_costAvailability[i] > reputationPoints ) return i - 1;
	return 1000;
}

void CCareerGame::PrintMaps() {}
void CCareerGame::DefeatMap( const char *mapName ) { CCareerMap *map = GetPlayableMap( mapName ); if ( map ) map->SetDefeated( true ); }
const char *CCareerGame::GetLastMap() { return m_lastMapName; }
CCareerMap *CCareerGame::GetLastMapPtr() { return m_pLastMap; }

bool CCareerGame::SetLastMap( const char *mapName )
{
	m_lastMapName[0] = 0;
	m_pLastMap = GetPlayableMap( mapName );
	if ( !m_pLastMap ) return false;
	strncpy( m_lastMapName, mapName, sizeof( m_lastMapName ) );
	m_lastMapName[63] = 0;
	return true;
}

CCareerMap *CCareerGame::GetPlayableMap( const char *name )
{
	for ( MapsVecIt it = m_maps.begin(); it != m_maps.end(); ++it )
	{
		bool passedSet = true;
		for ( int i = 0; i < 3; ++i )
		{
			CCareerMap *map = (*it)[i];
			if ( !strcasecmp( name, map->GetName() ) ) return map;
			if ( !map->IsDefeated() ) passedSet = false;
		}
		if ( !passedSet ) break;
	}
	return NULL;
}

CCareerMap *CCareerGame::GetMap( const char *name )
{
	if ( !name ) return NULL;
	for ( MapsVecIt mIt = m_maps.begin(); mIt != m_maps.end(); ++mIt )
		for ( int i = 0; i < 3; ++i )
		{
			CCareerMap *m = (*mIt)[i];
			if ( !strcasecmp( name, m->GetName() ) ) return m;
		}
	return NULL;
}

int CCareerGame::GetMapTripletNum( const char *name )
{
	if ( !name ) return -1;
	int tripletNum = 0;
	for ( MapsVecIt mIt = m_maps.begin(); mIt != m_maps.end(); ++mIt )
	{
		for ( int i = 0; i < 3; ++i )
		{
			CCareerMap *m = (*mIt)[i];
			if ( !strcasecmp( name, m->GetName() ) ) return tripletNum;
		}
		++tripletNum;
	}
	return -1;
}

int CCareerGame::GetMapTripletOffset( const char *name )
{
	if ( !name ) return -1;
	for ( MapsVecIt mIt = m_maps.begin(); mIt != m_maps.end(); ++mIt )
		for ( int i = 0; i < 3; ++i )
		{
			CCareerMap *m = (*mIt)[i];
			if ( !strcasecmp( name, m->GetName() ) ) return i;
		}
	return -1;
}

int CCareerGame::GetCurrentMapTriplet( MapInfo *maps )
{
	int tripletNum = GetMapTripletNum( GetLastMap() );
	if ( tripletNum < 0 )
		return tripletNum;

	MapVec mapVec = m_maps[tripletNum];
	for ( int i = 0; i < 3; i++ )
	{
		maps[i].name = mapVec[i]->GetName();
		maps[i].defeated = mapVec[i]->IsDefeated();
	}
	return GetMapTripletOffset( GetLastMap() );
}

bool CCareerGame::DoesCurrentMapUnlockTriplet()
{
	int triplet = 0;
	int numTriplets = m_maps.size();
	for ( MapsVecIt mIt = m_maps.begin(); mIt != m_maps.end(); ++mIt, ++triplet )
	{
		bool passedRestOfTriplet = true;
		bool isCurrentSet = false;
		bool passedCurrent;
		for ( int i = 0; i < 3; ++i )
		{
			CCareerMap *m = (*mIt)[i];
			if ( m == m_pLastMap ) isCurrentSet = true;
			else if ( !m->IsDefeated() ) passedRestOfTriplet = false;
		}
		if ( isCurrentSet )
			return passedRestOfTriplet && !m_wasMapDefeatedAtStart && triplet != numTriplets - 1;
	}
	return false;
}
bool CCareerGame::DoesWinUnlockAll()
{
	int triplet = 0;
	int numTriplets = m_maps.size();
	for ( MapsVecIt mIt = m_maps.begin(); mIt != m_maps.end(); ++mIt, ++triplet )
	{
		bool passedRestOfTriplet = true;
		bool isCurrentSet = false;
		bool passedCurrent;
		for ( int i = 0; i < 3; ++i )
		{
			CCareerMap *m = (*mIt)[i];
			if ( m == m_pLastMap ) isCurrentSet = true;
			else if ( !m->IsDefeated() ) passedRestOfTriplet = false;
		}
		if ( isCurrentSet )
			return passedRestOfTriplet && !m_wasMapDefeatedAtStart && triplet == numTriplets - 1;
	}
	return false;
}
CCareerMap *CCareerGame::GetFirstUndefeatedMap()
{
	for ( MapsVecIt it = m_maps.begin(); it != m_maps.end(); ++it )
	{
		for ( int i = 0; i < 3; ++i )
		{
			CCareerMap *map = (*it)[i];
			if ( !map->IsDefeated() ) return map;
		}
	}
	return NULL;
}

ITaskVec *CCareerGame::GetTaskVecForMap( const char *mapName )
{
	CCareerMap *map = GetPlayableMap( mapName );
	return map ? map->GetTasks() : NULL;
}

void CCareerGame::StartMatch() { m_isPlaying = true; m_needAutosave = true; }
int CCareerGame::GetNumTasksOnCurrentMap() { return m_pLastMap->GetTasks()->size(); }
ICareerTask *CCareerGame::GetCurrentTask( int index )
{
	int numTasks = 0;
	ITaskVecIt it;
	for ( it = m_pLastMap->GetTasks()->begin(); it != m_pLastMap->GetTasks()->end(); ++it )
	{
		ICareerTask *task = *it;
		if ( numTasks == index ) return task;
		++numTasks;
	}
	return NULL;
}

void CCareerGame::StopMatch( int ctWins, int tWins )
{
	if ( !m_isPlaying || !m_pLastMap ) return;
	if ( ctWins || tWins ) { m_ctWins = ctWins; m_tWins = tWins; }
	bool tasksCompleted = true;
	ITaskVecIt it;
	int numTasksOnMap = GetNumTasksOnCurrentMap();
	for ( int i = 0; i < numTasksOnMap; ++i )
	{
		ICareerTask *task = GetCurrentTask( i );
		if ( HLSDK_UNLIKELY( !task ) || !task->IsComplete() ) tasksCompleted = false;
	}
	if ( tasksCompleted ?
		( ( m_isCT && m_ctWins - m_tWins >= m_matchWinBy && HLSDK_UNLIKELY( m_ctWins >= m_matchNumWins ) ) ||
		  ( !HLSDK_LIKELY( m_isCT ) && m_tWins - m_ctWins >= m_matchWinBy && m_tWins >= m_matchNumWins ) ) : false )
	{
		CCareerMap *pCurrentMap = m_pLastMap;
		CCareerMap *pNextMap = pCurrentMap;
		if ( DoesWinUnlockAll() ) m_medals[m_difficulty] = true;
		if ( m_pLastMap && !m_pLastMap->IsDefeated() )
		{
			++m_reputationPoints;
			m_pLastMap->SetDefeated( true );
			pNextMap = GetFirstUndefeatedMap();
			if ( !pNextMap ) pNextMap = m_pLastMap;
		}
		SetLastMap( pNextMap->GetName() );
		pCurrentMap->ResetTaskCompletion();
		SaveProfile( true );
		for ( it = pCurrentMap->GetTasks()->begin(); it != pCurrentMap->GetTasks()->end(); ++it )
		{
			ICareerTask *task = *it;
			task->Set( false );
		}
		SetLastMap( pCurrentMap->GetName() );
	}
	else SaveProfile( true );
	if ( ctWins || tWins ) m_needAutosave = false;
	else
	{
		m_isPlaying = false;
		engine->pfnResetTutorMessageDecayData();
		if ( m_savedCvars.size() )
		{
			for ( int i = 0; i < m_savedCvars.size(); ++i ) delete m_savedCvars[i];
			m_savedCvars.clear();
		}
		engine->pfnClientCmd( "exec config.cfg\n" );
	}
}

void CCareerGame::StartLoading() {}
void CCareerGame::AddSavedCvar( const char *cvarName, const char *cvarVal, bool wait )
{
	m_savedCvars.push_back( new CvarLatch( cvarName, cvarVal ) );
	const int BufLen = 128;
	char szCommand[BufLen];
	snprintf( szCommand, BufLen, "%s%s \"%s\"\n", wait ? "wait\n" : "", cvarName, cvarVal );
	engine->pfnClientCmd( szCommand );
}

void CCareerGame::SendMatchCommand()
{
	if ( !m_pLastMap ) return;
	CareerDefinition *pActiveCareer = TheCareerDefinitions->GetActiveCareerDefinition();
	if ( !pActiveCareer ) return;
	char szCommand[1024];
	const CharacterVec &mapBots = m_pLastMap->GetBotList();
	char szPassword[9];
	for ( int i = 0; i < 8; ++i ) szPassword[i] = '0' + RandomLong( 0, 9 );
	szPassword[8] = 0;
	int numPlayers = m_pLastMap->GetCurrentEnemyCount() + 1;
	if ( m_pLastMap->AreTeammatesAllowed() ) numPlayers += m_hiredCharacters.size();
	m_savedCvars.push_back( new CvarLatch( "sv_lan" ) );
	m_savedCvars.push_back( new CvarLatch( "maxplayers" ) );
	m_savedCvars.push_back( new CvarLatch( "sv_password" ) );
	m_savedCvars.push_back( new CvarLatch( "hostname" ) );
	sprintf( szCommand, "disconnect\nsv_lan 1\nsetmaster enable\nmaxplayers %i\nsv_password \"%s\"\nhostname \"%s\"\ncd fadeout\ncareer %s\n", numPlayers, szPassword, "Counter-Strike: Condition Zero", m_lastMapName );
	engine->pfnClientCmd( szCommand );
	engine->pfnClientCmd( "wait\nwait\n" );
	m_savedCvars.push_back( new CvarLatch( "mp_startmoney", "800" ) );
	m_savedCvars.push_back( new CvarLatch( "mp_limitteams" ) );
	m_savedCvars.push_back( new CvarLatch( "humans_join_team", "any" ) );
	m_savedCvars.push_back( new CvarLatch( "mp_autoteambalance" ) );
	m_savedCvars.push_back( new CvarLatch( "bot_auto_vacate" ) );
	m_savedCvars.push_back( new CvarLatch( "bot_quota" ) );
	m_savedCvars.push_back( new CvarLatch( "bot_join_after_player", "1" ) );
	sprintf( szCommand, "mp_startmoney 10000\nmp_limitteams 0\nhumans_join_team \"%s\"\nwait\nmp_autoteambalance 0\nwait\nbot_auto_vacate 0\nbot_quota 0\nwait\n\nwait\nenable_career_mode\n", PlayAsCT() ? "CT" : "T" );
	engine->pfnClientCmd( szCommand );
	m_savedCvars.push_back( new CvarLatch( "bot_defer_to_human" ) );
	sprintf( szCommand, "wait\nbot_defer_to_human 1\nwait\ncareer_matchlimit %d %d\n", GetMatchNumWins(), GetMatchWinBy() );
	engine->pfnClientCmd( szCommand );
	sprintf( szCommand, "wait\nmp_roundtime %d\nmp_c4timer %d\nmp_freezetime %d\n", m_roundTime, m_bombCountdownTime, m_freezeTime );
	engine->pfnClientCmd( szCommand );
	AddSavedCvar( "bot_traceview", "0", true );
	AddSavedCvar( "bot_show_nav", "0", true );
	AddSavedCvar( "bot_show_danger", "0", true );
	AddSavedCvar( "bot_nav_edit", "0", true );
	AddSavedCvar( "bot_walk", "0", true );
	AddSavedCvar( "bot_debug", "0", true );
	AddSavedCvar( "bot_quota_match", "0", true );
	AddSavedCvar( "bot_allow_rogues", "1", true );
	AddSavedCvar( "bot_allow_pistols", "1", true );
	AddSavedCvar( "bot_allow_shotguns", "1", true );
	AddSavedCvar( "bot_allow_sub_machine_guns", "1", true );
	AddSavedCvar( "bot_allow_rifles", "1", true );
	AddSavedCvar( "bot_allow_machine_guns", "1", true );
	AddSavedCvar( "bot_allow_grenades", "1", true );
	AddSavedCvar( "bot_allow_snipers", "1", true );
	AddSavedCvar( "bot_allow_shield", "1", true );
	m_savedCvars.push_back( new CvarLatch( "mp_roundtime" ) );
	m_savedCvars.push_back( new CvarLatch( "mp_c4timer" ) );
	m_savedCvars.push_back( new CvarLatch( "mp_freezetime" ) );
	sprintf( szCommand, "wait\nmp_roundtime %d\nmp_c4timer %d\nmp_freezetime %d\n", m_roundTime, m_bombCountdownTime, m_freezeTime );
	engine->pfnClientCmd( szCommand );
	m_winfastLength = 0;
	{
		ITaskVecIt it = m_pLastMap->GetTasks()->begin();
		if ( it != m_pLastMap->GetTasks()->end() )
		{
			do
			{
				ICareerTask *task = *it;
				sprintf( szCommand, "wait\ncareer_add_task %s \"%s\" %d %d %d %d\n", task->GetTaskName(), task->GetWeaponName(), task->GetRepeat(), task->MustSurvive(), task->InARow(), task->IsComplete() );
				if ( !strcasecmp( task->GetTaskName(), "winfast" ) ) m_winfastLength = task->GetRepeat();
				engine->pfnClientCmd( szCommand );
				++it;
			} while ( it != m_pLastMap->GetTasks()->end() );
		}
	}
	m_savedCvars.push_back( new CvarLatch( "mp_friendlyfire", "0" ) );
	if ( m_pLastMap->IsFriendlyFireOn() ) engine->pfnClientCmd( "wait\nmp_friendlyfire 1\n" );
	else engine->pfnClientCmd( "wait\nmp_friendlyfire 0\n" );
	m_savedCvars.push_back( new CvarLatch( "bot_zombie", "0" ) );
	engine->pfnClientCmd( "wait\nbot_zombie 0\n" );
	m_savedCvars.push_back( new CvarLatch( "bot_stop", "0" ) );
	engine->pfnClientCmd( "wait\nbot_stop 0\n" );
	m_savedCvars.push_back( new CvarLatch( "hostage_stop", "0" ) );
	engine->pfnClientCmd( "wait\nhostage_stop 0\n" );
	if ( m_pLastMap->IsDefeated() ) { m_matchReputationGain = 0; m_matchMapsUnlocked = 0; }
	else { m_matchReputationGain = 1; m_matchMapsUnlocked = DoesCurrentMapUnlockTriplet(); }
	m_wasMapDefeatedAtStart = m_pLastMap->IsDefeated();
	m_needAutosave = true;
	bool enableTutor = engine->pfnGetCvarFloat( "tutor_enable" ) > 0.0f;
	snprintf( szCommand, sizeof( szCommand ), "wait\nexec Save/%s.cfg\n", GetSaveGamePlayerName( NULL ) );
	engine->pfnClientCmd( szCommand );
	snprintf( szCommand, sizeof( szCommand ), "wait\ntutor_enable %d\n", enableTutor );
	engine->pfnClientCmd( szCommand );
	SaveProfile( false );
	vgui2::filesystem()->CreateDirHierarchy( "MissionPacks", NULL );
	FileHandle_t ofp = vgui2::filesystem()->Open( "MissionPacks/BotPackList.db", "w" );
	if ( ofp )
	{
		vgui2::filesystem()->FPrintf( ofp, "\"%s\"\n", TheCareerDefinitions->GetActiveCareerDefinition()->GetDifficulty( m_difficulty )->GetBotProfileDBFilename() );
		vgui2::filesystem()->Close( ofp );
	}
}

void CCareerGame::FinishMatchStart()
{
	const int BufLen = 1024;
	char szCommand[BufLen];
	const CharacterVec &mapBots = m_pLastMap->GetBotList();
	CharacterVecCIt cIt;
	int enemyCount = m_pLastMap->GetCurrentEnemyCount();
	for ( cIt = mapBots.begin(); cIt.base() != mapBots.end().base(); ++cIt )
	{
		const CCareerCharacter *pChar = *cIt;
		if ( PlayAsCT() ) sprintf( szCommand, "wait\nwait\nbot_add_t \"%s\"\n", pChar->GetName() );
		else sprintf( szCommand, "wait\nwait\nbot_add_ct \"%s\"\n", pChar->GetName() );
		engine->pfnClientCmd( szCommand );
		if ( --enemyCount == 0 ) break;
	}
	if ( m_pLastMap->AreTeammatesAllowed() )
	{
		for ( cIt = m_hiredCharacters.begin(); cIt.base() != m_hiredCharacters.end().base(); ++cIt )
		{
			const CCareerCharacter *pChar = *cIt;
			if ( PlayAsCT() ) sprintf( szCommand, "wait\nwait\nbot_add_ct \"%s\"\n", pChar->GetName() );
			else sprintf( szCommand, "wait\nwait\nbot_add_t \"%s\"\n", pChar->GetName() );
			engine->pfnClientCmd( szCommand );
		}
	}
	const char *extra = m_pLastMap->GetExtraInitialization();
	if ( extra )
	{
		snprintf( szCommand, sizeof( szCommand ), "wait\nwait\n%s\n", extra );
		engine->pfnClientCmd( szCommand );
	}
}

bool CCareerGame::IsPlayingMatch() { return engine->pfnIsCareerMatch() != 0; }
ITaskVec *CCareerGame::GetCurrentTaskVec() { return m_pLastMap ? m_pLastMap->GetTasks() : NULL; }
void CCareerGame::SetBotPoolSliderPosition( int position ) { m_botPoolSliderPosition = position; }
int CCareerGame::GetBotPoolSliderPosition() { return m_botPoolSliderPosition; }

void CCareerGame::OnRoundEndMenuOpen( bool didWin )
{
	m_canUnpause = false;
	if ( TheMusicManager )
	{
		if ( didWin ) TheMusicManager->StartTrack( TRACKTYPE_ROUNDWIN, false );
		else TheMusicManager->StartTrack( TRACKTYPE_ROUNDLOSE, false );
	}
}
void CCareerGame::OnMatchEndMenuOpen( bool didWin )
{
	m_canUnpause = false;
	if ( TheMusicManager )
	{
		if ( didWin ) TheMusicManager->StartTrack( TRACKTYPE_MATCHWIN, false );
		else TheMusicManager->StartTrack( TRACKTYPE_MATCHLOSE, false );
	}
}
void CCareerGame::OnRoundEndMenuClose( bool stillPlaying )
{
	m_canUnpause = true;
	if ( TheMusicManager ) TheMusicManager->FadeOutTrack();
	if ( !stillPlaying )
	{
		m_queuedLoadMenu = true;
		strncpy( m_queuedName, engine->pfnGetCvarString( "name" ), sizeof( m_queuedName ) );
		m_queuedName[31] = 0;
	}
}
void CCareerGame::OnMatchEndMenuClose( bool stillPlaying )
{
	m_canUnpause = true;
	if ( TheMusicManager ) TheMusicManager->FadeOutTrack();
	if ( stillPlaying ) m_needAutosave = true;
	else
	{
		m_queuedLoadMenu = true;
		strncpy( m_queuedName, engine->pfnGetCvarString( "name" ), sizeof( m_queuedName ) );
		m_queuedName[31] = 0;
	}
}
