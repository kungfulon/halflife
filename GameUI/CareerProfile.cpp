#include "CareerProfile.h"
#include "CareerGame.h"
#include "EngineInterface.h"
#include "CareerDefinitions.h"
#include "simple_checksum.h"
#include "Taskbar.h"
#include "FileSystem.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/MessageBox.h"
#include "parsemsg.h"
#include <stdio.h>
#include <string.h>

void CCareerProfileDifficultyData::Reset()
{
	played = false;
	points = 0;
	hired.clear();
	maps.clear();
	lastMap = "";
	pointsFlashed = 0;
}

void CCareerProfileData::Reset()
{
	name = "";
	sliderPos = 0;
	for ( int i = 0; i < 4; ++i )
	{
		medals[i] = false;
		difficulty[i].Reset();
	}
	memset( tutorData, 0, sizeof( tutorData ) );
}

static unsigned char *ReadFile( const char *pszGameName, int &fileLen )
{
	FileHandle_t fp = vgui2::filesystem()->Open( pszGameName, "rb" );
	if ( !fp )
	{
		fileLen = 0;
		return NULL;
	}
	fileLen = vgui2::filesystem()->Size( fp );
	unsigned char *buf = new unsigned char[fileLen];
	vgui2::filesystem()->Read( buf, fileLen, fp );
	vgui2::filesystem()->Close( fp );
	return buf;
}

static bool WriteFile( const char *pszGameName, unsigned char *lpSaveInfo, unsigned int dwSaveSize )
{
	FileHandle_t fp = vgui2::filesystem()->Open( pszGameName, "wb" );
	if ( !fp )
		return false;
	vgui2::filesystem()->Write( lpSaveInfo, dwSaveSize, fp );
	vgui2::filesystem()->Close( fp );
	return true;
}

bool CCareerGame::ParseSavedProfile( const unsigned char *savedData, int dataLength, CCareerProfileData *save )
{
	if ( !savedData || dataLength <= 4 || !save )
		return false;
	save->Reset();
	BEGIN_READ( (void *)savedData, dataLength );
	bool isSaveOk = false;
	char *stringVal = READ_STRING();
	if ( !stringVal || strcmp( stringVal, "CZP" ) )
		return false;
	int version = READ_LONG();
	if ( version >= 1 && version <= 4 )
	{
		save->name = READ_STRING();
		save->sliderPos = READ_LONG();
		if ( version < 4 )
			save->lastDifficulty = CAREER_DIFFICULTY_EASY;
		else
		{
			save->lastDifficulty = (CareerDifficultyType)READ_BYTE();
			if ( save->lastDifficulty >= CAREER_DIFFICULTY_EASY && save->lastDifficulty <= CAREER_DIFFICULTY_EXPERT )
			{
			}
			else
				save->lastDifficulty = CAREER_DIFFICULTY_EASY;
		}
		isSaveOk = READ_OK();
		isSaveOk = isSaveOk && ParseMedalChunk( save, version );
		int i;
		for ( i = 0; i < 4; ++i )
			isSaveOk = isSaveOk && ParseDifficultyChunk( &save->difficulty[i], version );
		isSaveOk = isSaveOk && ParseTutorMessageDecayChunk( save, version );
		unsigned int checksum = READ_LONG();
		unsigned int computedChecksum = ComputeSimpleChecksum( savedData, dataLength - 4 );
		if ( isSaveOk )
			isSaveOk = checksum == computedChecksum;
	}
	return isSaveOk;
}

bool CCareerGame::ParseMedalChunk( CCareerProfileData *save, int version )
{
	int i;
	if ( version < 1 || version > 4 )
		return false;
	for ( i = 0; i < 4; ++i )
		save->medals[i] = READ_BYTE() != 0;
	return READ_OK();
}

bool CCareerGame::ParseDifficultyChunk( CCareerProfileDifficultyData *save, int version )
{
	if ( version < 1 || version > 4 )
		return false;
	save->played = READ_BYTE() != 0;
	if ( !save->played )
		return READ_OK();
	save->points = READ_BYTE();
	int numHired = READ_BYTE();
	if ( numHired < 0 || numHired > 5 )
		return false;
	int i;
	for ( i = 0; i < numHired; ++i )
		save->hired.push_back( std::string( READ_STRING() ) );
	int numMaps = READ_BYTE();
	if ( numMaps < 3 || numMaps % 3 )
		return false;
	for ( i = 0; i < numMaps; ++i )
	{
		SavedMap m;
		m.name = READ_STRING();
		m.defeated = READ_BYTE() != 0;
		save->maps.push_back( m );
	}
	save->lastMap = READ_STRING();
	if ( version > 2 )
		save->pointsFlashed = READ_BYTE();
	else
		save->pointsFlashed = 0;
	return READ_OK();
}

bool CCareerGame::ParseTutorMessageDecayChunk( CCareerProfileData *save, int version )
{
	int numEntries;
	if ( version < 1 || version > 4 || !save )
		return false;
	memset( save->tutorData, 0, sizeof( save->tutorData ) );
	if ( version != 1 )
	{
		numEntries = READ_LONG();
		for ( int i = 0; i < numEntries; ++i )
		{
			int val = READ_LONG();
			if ( i < 256 )
				save->tutorData[i] = val;
		}
	}
	return true;
}

void CCareerGame::ApplySavedProfile( CCareerProfileData *save, CareerDifficultyType difficulty )
{
	int i;

	if ( save )
	{
		engine->Cvar_Set( "name", (char *)save->name.c_str() );
		m_botPoolSliderPosition = save->sliderPos;
		for ( i = 0; i < 4; ++i )
			m_medals[i] = save->medals[i];
		ApplyDifficultyChunk( &save->difficulty[difficulty] );
		ApplyTutorMessageData( save->tutorData );
	}
}

void CCareerGame::ApplyDifficultyChunk( CCareerProfileDifficultyData *save )
{
	int i;

	if ( !save->played )
		return;
	m_reputationPoints = save->points;
	for ( i = 0; i < save->hired.size(); ++i )
		Hire( save->hired[i].c_str() );
	for ( i = 0; i < save->maps.size(); ++i )
	{
		const char *mapName = save->maps[i].name.c_str();
		CCareerMap *pMap = GetPlayableMap( mapName );
		if ( !pMap )
		{
			const int BufLen = 64;
			char buf[BufLen];
			snprintf( buf, sizeof( buf ), "%s_cz", mapName );
			pMap = GetPlayableMap( buf );
			if ( !pMap )
				continue;
		}
		pMap->SetDefeated( save->maps[i].defeated );
	}
	SetLastMap( save->lastMap.c_str() );
	m_reputationPointsFlashed = save->pointsFlashed;
}

void CCareerGame::ApplyTutorMessageData( int *tutorData )
{
	engine->pfnProcessTutorMessageDecayBuffer( tutorData, 256 );
}

int CCareerGame::CreateProfileBuffer( CCareerProfileData *save, unsigned char *data, int dataLength, bool isNewProfile )
{
	unsigned char *tmp = data;
	int remaining = dataLength;
	m_writer->Init( tmp, remaining );
	m_writer->WriteString( "CZP" );
	m_writer->WriteLong( 4 );
	m_writer->WriteString( save->name.c_str() );
	m_writer->WriteLong( save->sliderPos );
	m_writer->WriteByte( save->lastDifficulty );
	WriteMedalChunk( save );
	for ( int i = 0; i < 4; ++i )
		WriteDifficultyChunk( &save->difficulty[i] );
	WriteTutorMessageDecayChunk( isNewProfile );
	int spaceUsed = m_writer->GetSpaceUsed();
	unsigned int checksum = ComputeSimpleChecksum( data, spaceUsed );
	m_writer->WriteLong( checksum );
	return m_writer->GetSpaceUsed();
}

void CCareerGame::WriteMedalChunk( CCareerProfileData *save )
{
	for ( int i = 0; i < 4; ++i )
		m_writer->WriteByte( save->medals[i] );
}

void CCareerGame::WriteDifficultyChunk( CCareerProfileDifficultyData *save )
{
	m_writer->WriteByte( save->played );
	if ( save->played )
	{
		m_writer->WriteByte( save->points );
		m_writer->WriteByte( save->hired.size() );
		for ( int i = 0; i < save->hired.size(); ++i )
			m_writer->WriteString( save->hired[i].c_str() );
		m_writer->WriteByte( save->maps.size() );
		for ( int i = 0; i < save->maps.size(); ++i )
		{
			m_writer->WriteString( save->maps[i].name.c_str() );
			m_writer->WriteByte( save->maps[i].defeated );
		}
		m_writer->WriteString( save->lastMap.c_str() );
		m_writer->WriteByte( save->pointsFlashed );
	}
}

void CCareerGame::WriteTutorMessageDecayChunk( bool isNewProfile )
{
	int buffer[256];
	if ( isNewProfile )
		memset( buffer, 0, sizeof( buffer ) );
	else
		engine->pfnConstructTutorMessageDecayBuffer( buffer, 256 );
	m_writer->WriteLong( 256 );
	for ( int i = 0; i < 256; ++i )
		m_writer->WriteLong( buffer[i] );
}

bool CCareerGame::UpdateSavedProfile()
{
	m_currentProfile->name = engine->pfnGetCvarString( "name" );
	m_currentProfile->sliderPos = m_botPoolSliderPosition;
	m_currentProfile->lastDifficulty = m_difficulty;
	UpdateMedalChunk();
	UpdateDifficultyChunk();
	return true;
}

void CCareerGame::UpdateMedalChunk()
{
	m_currentProfile->medals[0] = m_medals[0];
	m_currentProfile->medals[1] = m_medals[1];
	m_currentProfile->medals[2] = m_medals[2];
	m_currentProfile->medals[3] = m_medals[3];
}

void CCareerGame::UpdateDifficultyChunk()
{
	CCareerProfileDifficultyData *data = &m_currentProfile->difficulty[m_difficulty];
	data->played = true;
	data->points = m_reputationPoints;
	data->hired.clear();
	for ( CharacterVecIt c = m_hiredCharacters.begin(); c != m_hiredCharacters.end(); ++c )
	{
		CCareerCharacter *character = *c;
		if ( character )
			data->hired.push_back( std::string( character->GetName() ) );
	}
	data->maps.clear();
	for ( MapsVecIt triplets = m_maps.begin(); triplets != m_maps.end(); ++triplets )
	{
		for ( MapVecIt maps = triplets->begin(); maps != triplets->end(); ++maps )
		{
			CCareerMap *m = *maps;
			SavedMap sMap;
			sMap.defeated = m->IsDefeated();
			sMap.name = m->GetName();
			data->maps.push_back( sMap );
		}
	}
	data->lastMap = m_lastMapName;
	data->pointsFlashed = m_reputationPointsFlashed;
}

ProfileVector CCareerGame::BuildProfileList()
{
	char szFileName[4096];
	char szDirectory[4096];
	sprintf( szDirectory, "%s/CZProfile-*.czp", TheCareerDefinitions->GetActiveCareerDefinition()->GetSaveDirectory() );
	ProfileVector profiles;
	FileFindHandle_t handle;
	const char *pFileName = vgui2::filesystem()->FindFirst( szDirectory, &handle, "GAMECONFIG" );
	while ( pFileName )
	{
		sprintf( szFileName, "%s/%s", TheCareerDefinitions->GetActiveCareerDefinition()->GetSaveDirectory(), pFileName );
		int dataLen = 0;
		CCareerProfileData *pProfile = NULL;
		unsigned char *data = ReadFile( szFileName, dataLen );
		if ( data )
		{
			pProfile = new CCareerProfileData;
			if ( !ParseSavedProfile( data, dataLen, pProfile ) )
			{
				delete pProfile;
				pProfile = NULL;
			}
			delete[] data;
		}
		if ( pProfile )
		{
			pProfile->filetime = vgui2::filesystem()->GetFileTime( szFileName );
			profiles.push_back( pProfile );
		}
		pFileName = vgui2::filesystem()->FindNext( handle );
	}
	vgui2::filesystem()->FindClose( handle );
	return profiles;
}

CCareerProfileData *CCareerGame::GetProfileForName( const char *profileName )
{
	char szFileName[4096];
	sprintf( szFileName, "%s/CZProfile-%s.czp", TheCareerDefinitions->GetActiveCareerDefinition()->GetSaveDirectory(), profileName );
	int dataLen = 0;
	CCareerProfileData *pProfile = NULL;
	unsigned char *data = ReadFile( szFileName, dataLen );
	if ( data )
	{
		pProfile = new CCareerProfileData;
		if ( !ParseSavedProfile( data, dataLen, pProfile ) )
		{
			delete pProfile;
			pProfile = NULL;
		}
		delete[] data;
	}
	return pProfile;
}

void CCareerGame::CreateBlankProfile()
{
	CCareerProfileData profile;
	profile.Reset();
	profile.name = engine->pfnGetCvarString( "name" );
	profile.sliderPos = 0;
	for ( int i = 0; i < 4; ++i )
		profile.medals[i] = false;
	vgui2::filesystem()->CreateDirHierarchy( TheCareerDefinitions->GetActiveCareerDefinition()->GetSaveDirectory(), NULL );
	char tmpGameName[4096];
	sprintf( tmpGameName, "%s/CZProfile-%s.czp", TheCareerDefinitions->GetActiveCareerDefinition()->GetSaveDirectory(), GetSaveGamePlayerName( NULL ) );
	const int BufLen = 16384;
	unsigned char *saveBuffer = new unsigned char[BufLen];
	int saveSize = CreateProfileBuffer( &profile, saveBuffer, BufLen, true );
	WriteFile( tmpGameName, saveBuffer, saveSize );
}

void CCareerGame::DeleteProfile( const char *name )
{
	char tmpGameName[4096];
	sprintf( tmpGameName, "%s/CZProfile-%s.czp", TheCareerDefinitions->GetActiveCareerDefinition()->GetSaveDirectory(), GetSaveGamePlayerName( name ) );
	vgui2::filesystem()->RemoveFile( tmpGameName, NULL );
}

const char *CCareerGame::GetSaveGamePlayerName( const char *name )
{
	static char nameBuf[32];
	if ( !name )
		strncpy( nameBuf, engine->pfnGetCvarString( "name" ), sizeof( nameBuf ) );
	else
		strncpy( nameBuf, name, sizeof( nameBuf ) );
	nameBuf[31] = 0;
	char test[2];
	test[1] = 0;
	for ( int i = 0; i < 31; ++i )
	{
		test[0] = nameBuf[i];
		if ( !strstr( "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_-0123456789", test ) )
			nameBuf[i] = '_';
	}
	return nameBuf;
}

bool CCareerGame::SaveProfile( bool updateConfig )
{
	char tmpGameName[4096];
	if ( !m_needAutosave )
		return true;
	const int BufLen = 16384;
	unsigned char *saveBuffer = new unsigned char[BufLen];
	vgui2::filesystem()->CreateDirHierarchy( TheCareerDefinitions->GetActiveCareerDefinition()->GetSaveDirectory(), NULL );
	sprintf( tmpGameName, "%s/CZProfile-%s.czp", TheCareerDefinitions->GetActiveCareerDefinition()->GetSaveDirectory(), GetSaveGamePlayerName( NULL ) );
	UpdateSavedProfile();
	int usedSpace = CreateProfileBuffer( m_currentProfile, saveBuffer, BufLen, false );
	bool ret = WriteFile( tmpGameName, saveBuffer, usedSpace );
	if ( updateConfig )
	{
		snprintf( tmpGameName, sizeof( tmpGameName ), "writecfg Save/%s\n", GetSaveGamePlayerName( NULL ) );
		engine->pfnClientCmd( tmpGameName );
	}
	delete saveBuffer;
	return ret;
}

static void ShowLoadError()
{
	vgui2::MessageBox *box = new vgui2::MessageBox( "#Career_CorruptSaveTitle", "#Career_CorruptSaveText", g_pTaskbar );
	box->DoModal( NULL );
}

bool CCareerGame::LoadProfile( CareerDifficultyType difficulty )
{
	char tmpGameName[4096];
	int fileLen;
	sprintf( tmpGameName, "%s/CZProfile-%s.czp", TheCareerDefinitions->GetActiveCareerDefinition()->GetSaveDirectory(), GetSaveGamePlayerName( NULL ) );
	unsigned char *buf = ReadFile( tmpGameName, fileLen );
	if ( buf )
	{
		SetDifficulty( difficulty );
		Reset();
		bool isOk = ParseSavedProfile( buf, fileLen, m_currentProfile );
		delete[] buf;
		if ( isOk )
		{
			ApplySavedProfile( m_currentProfile, difficulty );
		}
		else
		{
			ShowLoadError();
			return false;
		}
	}
	return true;
}
